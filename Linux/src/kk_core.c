/* Shared KeyKey Linux session, path, snapshot, and key-handling logic. */
#include "keykey_linux.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <iconv.h>
#include <pthread.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

/* X11 / GDK / IBus keyvals used by the translator. */
enum {
    XK_BACKSPACE = 0xff08,
    XK_TAB = 0xff09,
    XK_RETURN = 0xff0d,
    XK_ESCAPE = 0xff1b,
    XK_HOME = 0xff50,
    XK_LEFT = 0xff51,
    XK_UP = 0xff52,
    XK_RIGHT = 0xff53,
    XK_DOWN = 0xff54,
    XK_PAGE_UP = 0xff55,
    XK_PAGE_DOWN = 0xff56,
    XK_END = 0xff57,
    XK_DELETE = 0xffff,
    XK_ISO_Left_Tab = 0xfe20,
    XK_F1 = 0xffbe,
    XK_F12 = 0xffc9,
    XK_F20 = 0xffd1,
    XK_KP_ENTER = 0xff8d,
    XK_KP_MULTIPLY = 0xffaa,
    XK_KP_ADD = 0xffab,
    XK_KP_SUBTRACT = 0xffad,
    XK_KP_DECIMAL = 0xffae,
    XK_KP_DIVIDE = 0xffaf,
    XK_KP_0 = 0xffb0,
    XK_KP_9 = 0xffb9,
    XK_SHIFT_L = 0xffe1,
    XK_SHIFT_R = 0xffe2,
    XK_CONTROL_L = 0xffe3,
    XK_CONTROL_R = 0xffe4,
    XK_CAPS_LOCK = 0xffe5,
    XK_ALT_L = 0xffe9,
    XK_ALT_R = 0xffea,
    XK_SUPER_L = 0xffeb,
    XK_SUPER_R = 0xffec
};

enum {
    ST_SHIFT = 1 << 0,
    ST_LOCK = 1 << 1,
    ST_CTRL = 1 << 2,
    ST_ALT = 1 << 3,
    /* IBus reports Super as MOD4 on many X11 backends, and as SUPER/META on others.
     * KeyKey always passes Super chords through. */
    ST_MOD4 = 1 << 6,
    ST_SUPER = 1 << 26,
    ST_META = 1 << 28,
    ST_RELEASE = 1 << 30
};

static uint64_t g_atomic_tmp_seq = 0;
static uint64_t g_reload_gen_seq = 0;
static pthread_mutex_t g_sessions_lock = PTHREAD_MUTEX_INITIALIZER;
static KkLinuxSession **g_sessions = NULL;
static size_t g_sessions_count = 0;
static size_t g_sessions_cap = 0;

static void register_session(KkLinuxSession *sess) {
    if (!sess) return;
    pthread_mutex_lock(&g_sessions_lock);
    for (size_t i = 0; i < g_sessions_count; i++) {
        if (g_sessions[i] == sess) {
            pthread_mutex_unlock(&g_sessions_lock);
            return;
        }
    }
    if (g_sessions_count >= g_sessions_cap) {
        size_t next = g_sessions_cap ? g_sessions_cap * 2 : 8;
        KkLinuxSession **grown = (KkLinuxSession **)realloc(g_sessions, next * sizeof(KkLinuxSession *));
        if (grown) {
            g_sessions = grown;
            g_sessions_cap = next;
        }
    }
    if (g_sessions_count < g_sessions_cap) {
        g_sessions[g_sessions_count++] = sess;
    }
    pthread_mutex_unlock(&g_sessions_lock);
}

static void unregister_session(KkLinuxSession *sess) {
    if (!sess) return;
    pthread_mutex_lock(&g_sessions_lock);
    for (size_t i = 0; i < g_sessions_count; i++) {
        if (g_sessions[i] == sess) {
            g_sessions[i] = g_sessions[g_sessions_count - 1];
            g_sessions_count--;
            break;
        }
    }
    pthread_mutex_unlock(&g_sessions_lock);
}

int kk_linux_any_session_busy(void) {
    int busy = 0;
    pthread_mutex_lock(&g_sessions_lock);
    for (size_t i = 0; i < g_sessions_count; i++) {
        KkLinuxSession *s = g_sessions[i];
        if (s && s->session &&
            (kk_session_is_composing(s->session) != 0 ||
             kk_session_is_candidate_visible(s->session) != 0)) {
            busy = 1;
            break;
        }
    }
    pthread_mutex_unlock(&g_sessions_lock);
    return busy;
}

static int mkdir_p(const char *path);

int kk_linux_sync_parent_dir(const char *target_path) {
    char dir_buf[4096];
    const char *dir = ".";
    if (!target_path || !target_path[0]) {
        errno = EINVAL;
        return -1;
    }
    const char *slash = strrchr(target_path, '/');
    if (slash) {
        if (slash == target_path) {
            dir = "/";
        } else {
            size_t dlen = (size_t)(slash - target_path);
            if (dlen >= sizeof(dir_buf)) {
                errno = ENAMETOOLONG;
                return -1;
            }
            memcpy(dir_buf, target_path, dlen);
            dir_buf[dlen] = '\0';
            dir = dir_buf;
        }
    }
    int dfd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dfd < 0) {
        return -1;
    }
    int rc = 0;
    while (fsync(dfd) != 0) {
        if (errno == EINTR) continue;
        rc = -1;
        break;
    }
    close(dfd);
    return rc;
}

int kk_linux_write_atomic(const char *target_path, const void *bytes, size_t len, int require_non_empty) {
    if (!target_path || !target_path[0]) {
        errno = EINVAL;
        return -1;
    }
    if (require_non_empty && (!bytes || len == 0)) {
        errno = EINVAL;
        return -1;
    }
    struct stat st;
    int had_existing = (stat(target_path, &st) == 0);
    if (had_existing && S_ISDIR(st.st_mode)) {
        errno = EISDIR;
        return -1;
    }
    mode_t existing_mode = had_existing ? (st.st_mode & 0777) : 0600;

    char parent[4096];
    const char *dir_prefix = ".";
    const char *slash = strrchr(target_path, '/');
    if (slash) {
        if (slash == target_path) {
            dir_prefix = "";
        } else {
            size_t plen = (size_t)(slash - target_path);
            if (plen >= sizeof(parent)) {
                errno = ENAMETOOLONG;
                return -1;
            }
            memcpy(parent, target_path, plen);
            parent[plen] = '\0';
            if (mkdir_p(parent) != 0) {
                return -1;
            }
            dir_prefix = parent;
        }
    }

    char tmp_path[4400];
    int fd = -1;
    for (int attempt = 0; attempt < 16; attempt++) {
        uint64_t seq = __atomic_add_fetch(&g_atomic_tmp_seq, 1, __ATOMIC_RELAXED);
        int n = snprintf(tmp_path, sizeof(tmp_path), "%s/.kk.%d.%llu.tmp",
                         dir_prefix, (int)getpid(), (unsigned long long)seq);
        if (n <= 0 || (size_t)n >= sizeof(tmp_path)) {
            errno = ENAMETOOLONG;
            return -1;
        }
        fd = open(tmp_path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        if (fd >= 0) break;
        if (errno != EEXIST) return -1;
    }
    if (fd < 0) {
        return -1;
    }

    const unsigned char *p = (const unsigned char *)bytes;
    size_t off = 0;
    int ok = 1;
    while (off < len) {
        ssize_t w = write(fd, p + off, len - off);
        if (w < 0) {
            if (errno == EINTR) continue;
            ok = 0;
            break;
        }
        if (w == 0) {
            errno = EIO;
            ok = 0;
            break;
        }
        off += (size_t)w;
    }
    if (ok && had_existing && existing_mode != 0600) {
        if (fchmod(fd, existing_mode) != 0) {
            ok = 0;
        }
    }
    while (ok && fsync(fd) != 0) {
        if (errno == EINTR) continue;
        ok = 0;
        break;
    }
    if (close(fd) != 0) {
        ok = 0;
    }
    if (!ok) {
        int saved = errno;
        unlink(tmp_path);
        errno = saved;
        return -1;
    }
    if (rename(tmp_path, target_path) != 0) {
        int saved = errno;
        unlink(tmp_path);
        errno = saved;
        return -1;
    }
    if (kk_linux_sync_parent_dir(target_path) != 0) {
        return -1;
    }
    return 0;
}

static int mkdir_p(const char *path) {
    char tmp[4096];
    size_t len = strlen(path);
    if (len == 0 || len >= sizeof(tmp)) {
        return -1;
    }
    memcpy(tmp, path, len + 1);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
                return -1;
            }
            *p = '/';
        }
    }
    if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
        return -1;
    }
    return 0;
}

static int file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

static int dir_has_lexicon(const char *dir) {
    char klm[4200];
    char db[4200];
    snprintf(klm, sizeof(klm), "%s/Databases/KeyKeyLexicon.klm", dir);
    snprintf(db, sizeof(db), "%s/Databases/KeyKey.db", dir);
    return file_exists(klm) || file_exists(db);
}

void kk_snapshot_init(KkSnapshot *snap) {
    memset(snap, 0, sizeof(*snap));
    snap->committed_text = strdup("");
    snap->composing_text = strdup("");
    snap->selection_keys = strdup("1234567890");
    snap->tool_tip_text = strdup("");
    snap->candidate_header = strdup("");
    snap->status_toast = strdup("");
}

void kk_snapshot_free(KkSnapshot *snap) {
    if (!snap) {
        return;
    }
    free(snap->committed_text);
    free(snap->composing_text);
    free(snap->selection_keys);
    free(snap->tool_tip_text);
    free(snap->candidate_header);
    free(snap->status_toast);
    free(snap->highlight_starts);
    free(snap->highlight_lengths);
    if (snap->candidates) {
        for (uint32_t i = 0; i < snap->candidate_count; i++) {
            free(snap->candidates[i]);
        }
        free(snap->candidates);
    }
    if (snap->candidate_annotations) {
        for (uint32_t i = 0; i < snap->candidate_annotation_count; i++) {
            free(snap->candidate_annotations[i]);
        }
        free(snap->candidate_annotations);
    }
    memset(snap, 0, sizeof(*snap));
}

char *kk_bytes_to_cstr(KkBytes bytes) {
    char *out = (char *)malloc(bytes.len + 1);
    if (!out) {
        kk_bytes_free(bytes);
        return strdup("");
    }
    if (bytes.ptr && bytes.len) {
        memcpy(out, bytes.ptr, bytes.len);
    }
    out[bytes.len] = '\0';
    kk_bytes_free(bytes);
    return out;
}

typedef struct {
    const uint8_t *ptr;
    size_t len;
    size_t pos;
} Wire;

static int wire_u8(Wire *w, uint8_t *out) {
    if (w->pos >= w->len) {
        return 0;
    }
    *out = w->ptr[w->pos++];
    return 1;
}

static int wire_u32(Wire *w, uint32_t *out) {
    if (w->len - w->pos < 4) {
        return 0;
    }
    *out = (uint32_t)w->ptr[w->pos]
         | ((uint32_t)w->ptr[w->pos + 1] << 8)
         | ((uint32_t)w->ptr[w->pos + 2] << 16)
         | ((uint32_t)w->ptr[w->pos + 3] << 24);
    w->pos += 4;
    return 1;
}

static char *wire_str(Wire *w) {
    uint32_t n = 0;
    if (!wire_u32(w, &n) || w->len - w->pos < n) {
        return strdup("");
    }
    char *s = (char *)malloc(n + 1);
    if (!s) {
        return strdup("");
    }
    memcpy(s, w->ptr + w->pos, n);
    s[n] = '\0';
    w->pos += n;
    return s;
}

int kk_snapshot_decode(KkBytes bytes, KkSnapshot *out) {
    kk_snapshot_free(out);
    kk_snapshot_init(out);
    if (!bytes.ptr || bytes.len == 0) {
        kk_bytes_free(bytes);
        return 0;
    }
    Wire w = { bytes.ptr, bytes.len, 0 };
    uint8_t b = 0;
    uint32_t n = 0;
    if (!wire_u8(&w, &b)) goto done;
    out->handled = b != 0;
    if (!wire_u8(&w, &b)) goto done;
    out->state_changed = b != 0;
    if (!wire_u8(&w, &b)) goto done;
    out->beep = b != 0;
    free(out->committed_text);
    out->committed_text = wire_str(&w);
    free(out->composing_text);
    out->composing_text = wire_str(&w);
    if (!wire_u32(&w, &out->cursor_index_utf16)) goto done;
    if (!wire_u32(&w, &n)) goto done;
    out->highlight_count = n;
    out->highlight_starts = (uint32_t *)calloc(n ? n : 1, sizeof(uint32_t));
    out->highlight_lengths = (uint32_t *)calloc(n ? n : 1, sizeof(uint32_t));
    for (uint32_t i = 0; i < n; i++) {
        if (!wire_u32(&w, &out->highlight_starts[i]) || !wire_u32(&w, &out->highlight_lengths[i])) goto done;
    }
    if (!wire_u8(&w, &b)) goto done;
    out->candidate_visible = b != 0;
    if (!wire_u8(&w, &b)) goto done;
    out->candidate_horizontal = b != 0;
    if (!wire_u32(&w, &out->highlighted_candidate_index)) goto done;
    if (!wire_u32(&w, &out->current_page)) goto done;
    if (!wire_u32(&w, &out->page_count)) goto done;
    if (!wire_u32(&w, &out->candidates_per_page)) goto done;
    if (!wire_u32(&w, &out->candidate_count)) goto done;
    out->candidates = (char **)calloc(out->candidate_count ? out->candidate_count : 1, sizeof(char *));
    for (uint32_t i = 0; i < out->candidate_count; i++) {
        out->candidates[i] = wire_str(&w);
    }
    uint32_t all_count = 0;
    if (!wire_u32(&w, &all_count)) goto done;
    for (uint32_t i = 0; i < all_count; i++) {
        char *tmp = wire_str(&w);
        free(tmp);
    }
    free(out->selection_keys);
    out->selection_keys = wire_str(&w);
    free(out->tool_tip_text);
    out->tool_tip_text = wire_str(&w);
    if (!wire_u32(&w, &out->reading_start_utf16) || !wire_u32(&w, &out->reading_length_utf16)) goto done;
    if (!wire_u8(&w, &b)) goto done;
    out->candidate_in_control = b != 0;
    free(out->candidate_header);
    out->candidate_header = wire_str(&w);
    {
        uint32_t ann_count = 0;
        if (wire_u32(&w, &ann_count)) {
            out->candidate_annotation_count = ann_count;
            if (ann_count > 0) {
                out->candidate_annotations = (char **)calloc(ann_count, sizeof(char *));
                if (out->candidate_annotations) {
                    for (uint32_t i = 0; i < ann_count; i++) {
                        out->candidate_annotations[i] = wire_str(&w);
                    }
                } else {
                    out->candidate_annotation_count = 0;
                }
            }
        }
    }
done:
    kk_bytes_free(bytes);
    return 1;
}

int kk_resolve_data_dir(char *out, size_t out_len) {
    const char *env = getenv("KEYKEY_DATA_DIR");
    if (!env || !env[0]) {
        env = getenv("KEYKEYWIN_DATA_DIR");
    }
    if (env && env[0]) {
        if (!dir_has_lexicon(env)) {
            return -1;
        }
        char resolved[4096];
        if (realpath(env, resolved)) {
            snprintf(out, out_len, "%s", resolved);
        } else {
            snprintf(out, out_len, "%s", env);
        }
        return 0;
    }

    char exe[4096];
    ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    if (n > 0) {
        exe[n] = '\0';
        char *slash = strrchr(exe, '/');
        if (slash) {
            *slash = '\0';
        }
        const char *rel[] = { "", "/..", "/../..", "/../../share/keykey", "/../share/keykey" };
        for (size_t i = 0; i < sizeof(rel) / sizeof(rel[0]); i++) {
            char cand[4200];
            snprintf(cand, sizeof(cand), "%s%s", exe, rel[i]);
            if (dir_has_lexicon(cand)) {
                char resolved[4096];
                if (realpath(cand, resolved)) {
                    snprintf(out, out_len, "%s", resolved);
                } else {
                    snprintf(out, out_len, "%s", cand);
                }
                return 0;
            }
        }
    }

    const char *fixed[] = {
        "/usr/share/keykey",
        "/usr/local/share/keykey",
        NULL
    };
    for (int i = 0; fixed[i]; i++) {
        if (dir_has_lexicon(fixed[i])) {
            char resolved[4096];
            if (realpath(fixed[i], resolved)) {
                snprintf(out, out_len, "%s", resolved);
            } else {
                snprintf(out, out_len, "%s", fixed[i]);
            }
            return 0;
        }
    }

    char cwd[4096];
    if (getcwd(cwd, sizeof(cwd)) && dir_has_lexicon(cwd)) {
        snprintf(out, out_len, "%s", cwd);
        return 0;
    }
    return -1;
}

static void resolve_user_dir_path(char *out, size_t out_len) {
    const char *env = getenv("KEYKEY_USER_DIR");
    if (!env || !env[0]) {
        env = getenv("KEYKEYWIN_USER_DIR");
    }
    if (env && env[0]) {
        snprintf(out, out_len, "%s", env);
        return;
    }
    const char *xdg = getenv("XDG_DATA_HOME");
    const char *home = getenv("HOME");
    if (xdg && xdg[0]) {
        snprintf(out, out_len, "%s/KeyKey", xdg);
    } else if (home && home[0]) {
        snprintf(out, out_len, "%s/.local/share/KeyKey", home);
    } else {
        snprintf(out, out_len, "/tmp/KeyKey");
    }
}

int kk_resolve_user_dir(char *out, size_t out_len) {
    resolve_user_dir_path(out, out_len);
    mkdir_p(out);
    return 0;
}

void kk_linux_normalize_ui_lang(const char *raw, char *out, size_t out_len) {
    char buf[80];
    if (!out || out_len == 0) return;
    snprintf(buf, sizeof(buf), "%s", raw ? raw : "");
    char *s = buf;
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    char *colon = strchr(s, ':');
    if (colon) *colon = '\0';
    for (char *p = s; *p; p++) {
        if (*p == '_') *p = '-';
        else *p = (char)tolower((unsigned char)*p);
    }
    if (!strncmp(s, "en", 2)) {
        snprintf(out, out_len, "en");
    } else if (strstr(s, "zh-cn") || strstr(s, "zh-sg") || strstr(s, "hans") ||
               !strcmp(s, "cn") || !strcmp(s, "sg")) {
        snprintf(out, out_len, "zh-CN");
    } else {
        snprintf(out, out_len, "zh-HK");
    }
}

const char *kk_linux_pick_ui_lang(const char *lang, const char *hk, const char *cn, const char *en) {
    char norm[16];
    kk_linux_normalize_ui_lang(lang && lang[0] ? lang : "zh-HK", norm, sizeof(norm));
    if (!strcmp(norm, "en")) return en;
    if (!strcmp(norm, "zh-CN")) return cn;
    return hk;
}

void kk_linux_boot_ui_language(const char *user_dir, char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    const char *env_vars[4] = {
        getenv("LANGUAGE"),
        getenv("LC_ALL"),
        getenv("LC_MESSAGES"),
        getenv("LANG"),
    };
    const char *picked_env = NULL;
    for (int i = 0; i < 4; i++) {
        if (env_vars[i] && env_vars[i][0]) {
            picked_env = env_vars[i];
            break;
        }
    }
    if (picked_env) {
        kk_linux_normalize_ui_lang(picked_env, out, out_len);
    } else {
        char locale[16];
        kk_linux_detect_system_locale(locale, sizeof(locale));
        kk_linux_normalize_ui_lang(locale, out, out_len);
    }

    char dir[4096];
    if (user_dir && user_dir[0]) {
        snprintf(dir, sizeof(dir), "%s", user_dir);
    } else {
        resolve_user_dir_path(dir, sizeof(dir));
    }
    char path[4200];
    snprintf(path, sizeof(path), "%s/com.keykeywin.KeyKey.plist", dir);
    if (access(path, R_OK) != 0) return;
    KkPlist *plist = kk_plist_open((const uint8_t *)path, strlen(path), 1);
    if (!plist) return;
    KkBytes val = kk_plist_get_string(plist, (const uint8_t *)"UiLanguage", 10);
    if (val.ptr && val.len > 0) {
        char *s = kk_bytes_to_cstr(val);
        if (s && s[0]) {
            kk_linux_normalize_ui_lang(s, out, out_len);
        }
        free(s);
    } else {
        kk_bytes_free(val);
    }
    kk_plist_destroy(plist);
}

void kk_linux_detect_system_locale(char *out, size_t out_len) {
    const char *candidates[4];
    const char *tag = "zh_HK";
    int i;
    if (!out || out_len == 0) return;
    candidates[0] = getenv("LANGUAGE");
    candidates[1] = getenv("LC_ALL");
    candidates[2] = getenv("LC_MESSAGES");
    candidates[3] = getenv("LANG");
    for (i = 0; i < 4; i++) {
        char buf[80];
        char *colon;
        size_t n;
        if (!candidates[i] || !candidates[i][0]) continue;
        snprintf(buf, sizeof(buf), "%s", candidates[i]);
        colon = strchr(buf, ':');
        if (colon) *colon = 0;
        for (n = 0; buf[n]; n++) {
            if (buf[n] == '_') buf[n] = '-';
            buf[n] = (char)tolower((unsigned char)buf[n]);
        }
        if (!strncmp(buf, "zh-cn", 5) || !strncmp(buf, "zh-sg", 5) || strstr(buf, "hans")) {
            tag = "zh_CN";
        }
        break;
    }
    snprintf(out, out_len, "%s", tag);
}

int kk_linux_session_open(KkLinuxSession *sess, const char *data_dir, const char *user_dir) {
    memset(sess, 0, sizeof(*sess));
    sess->keycode_evdev = -1;
    if (data_dir && data_dir[0]) {
        snprintf(sess->data_dir, sizeof(sess->data_dir), "%s", data_dir);
    } else if (kk_resolve_data_dir(sess->data_dir, sizeof(sess->data_dir)) != 0) {
        snprintf(sess->runtime_error, sizeof(sess->runtime_error),
                 "KeyKey data directory (Databases/KeyKeyLexicon.klm) not found.");
        fprintf(stderr, "KeyKey runtime failed: %s\n", sess->runtime_error);
        return -1;
    }
    if (user_dir && user_dir[0]) {
        snprintf(sess->user_dir, sizeof(sess->user_dir), "%s", user_dir);
        mkdir_p(sess->user_dir);
    } else {
        kk_resolve_user_dir(sess->user_dir, sizeof(sess->user_dir));
    }

    KkBytes err = {0};
    char locale[16];
    kk_linux_detect_system_locale(locale, sizeof(locale));
    sess->runtime = kk_runtime_create(
        (const uint8_t *)sess->data_dir, strlen(sess->data_dir),
        (const uint8_t *)sess->user_dir, strlen(sess->user_dir),
        (const uint8_t *)locale, strlen(locale),
        &err);
    if (!sess->runtime) {
        char *msg = kk_bytes_to_cstr(err);
        snprintf(sess->runtime_error, sizeof(sess->runtime_error), "%s",
                 (msg && msg[0]) ? msg : "Failed to initialize KeyKey runtime.");
        fprintf(stderr, "KeyKey runtime failed: %s\n", sess->runtime_error);
        free(msg);
        return -1;
    }
    sess->session = kk_session_create();
    if (!sess->session) {
        kk_runtime_destroy(sess->runtime);
        sess->runtime = NULL;
        snprintf(sess->runtime_error, sizeof(sess->runtime_error),
                 "Failed to allocate KeyKey input session.");
        fprintf(stderr, "KeyKey runtime failed: %s\n", sess->runtime_error);
        return -1;
    }
    kk_session_activate(sess->session, sess->runtime);
    kk_runtime_check_reload(sess->runtime, 1, 1);
    KkAppearance appearance;
    if (kk_linux_get_appearance(sess, &appearance) == 0 &&
        !appearance.caps_lock_alphanumeric &&
        !strcmp(appearance.initial_input_mode, "English")) {
        sess->alphanumeric = 1;
    }
    kk_linux_adopt_shared_input_mode(sess);
    kk_linux_reset_shift_hold(sess);
    register_session(sess);
    return 0;
}

void kk_linux_session_close(KkLinuxSession *sess) {
    if (!sess) {
        return;
    }
    unregister_session(sess);
    if (sess->session && sess->runtime) {
        kk_session_deactivate(sess->session, sess->runtime);
    }
    if (sess->session) {
        kk_session_destroy(sess->session);
    }
    if (sess->runtime) {
        kk_runtime_destroy(sess->runtime);
    }
    memset(sess, 0, sizeof(*sess));
}

static int is_modifier_key(uint32_t keyval) {
    switch (keyval) {
        case XK_SHIFT_L: case XK_SHIFT_R:
        case XK_CONTROL_L: case XK_CONTROL_R:
        case XK_CAPS_LOCK:
        case XK_ALT_L: case XK_ALT_R:
        case XK_SUPER_L: case XK_SUPER_R:
            return 1;
        default:
            return 0;
    }
}

static uint32_t ov_mods(uint32_t state, int caps_lock_alphanumeric) {
    uint32_t mods = 0;
    if (state & ST_SHIFT) mods |= KK_MOD_SHIFT;
    if (state & ST_CTRL) mods |= KK_MOD_CTRL;
    if (state & ST_ALT) mods |= KK_MOD_ALT_OPT;
    if ((state & ST_LOCK) && !caps_lock_alphanumeric) mods |= KK_MOD_CAPSLOCK;
    return mods;
}

static int translate_key(uint32_t keyval, uint32_t state, int caps_lock_alphanumeric,
                         uint32_t *ov_key, uint32_t *mods, uint8_t *printable) {
    *mods = ov_mods(state, caps_lock_alphanumeric);
    *printable = 0;
    if (keyval >= XK_KP_0 && keyval <= XK_KP_9) {
        *ov_key = (uint32_t)('0' + (keyval - XK_KP_0));
        *printable = (uint8_t)*ov_key;
        *mods |= KK_MOD_NUMLOCK;
        return 1;
    }
    switch (keyval) {
        case XK_KP_DECIMAL: *ov_key = '.'; *printable = '.'; *mods |= KK_MOD_NUMLOCK; return 1;
        case XK_KP_MULTIPLY: *ov_key = '*'; *printable = '*'; *mods |= KK_MOD_NUMLOCK; return 1;
        case XK_KP_ADD: *ov_key = '+'; *printable = '+'; *mods |= KK_MOD_NUMLOCK; return 1;
        case XK_KP_SUBTRACT: *ov_key = '-'; *printable = '-'; *mods |= KK_MOD_NUMLOCK; return 1;
        case XK_KP_DIVIDE: *ov_key = '/'; *printable = '/'; *mods |= KK_MOD_NUMLOCK; return 1;
        case ' ': *ov_key = KK_KEY_SPACE; return 1;
        case XK_RETURN: case XK_KP_ENTER: *ov_key = KK_KEY_RETURN; return 1;
        case XK_BACKSPACE: *ov_key = KK_KEY_BACKSPACE; return 1;
        case XK_ESCAPE: *ov_key = KK_KEY_ESC; return 1;
        case XK_TAB: case XK_ISO_Left_Tab: *ov_key = KK_KEY_TAB; return 1;
        case XK_DELETE: *ov_key = KK_KEY_DELETE; return 1;
        case XK_HOME: *ov_key = KK_KEY_HOME; return 1;
        case XK_END: *ov_key = KK_KEY_END; return 1;
        case XK_LEFT: *ov_key = KK_KEY_LEFT; return 1;
        case XK_RIGHT: *ov_key = KK_KEY_RIGHT; return 1;
        case XK_UP: *ov_key = KK_KEY_UP; return 1;
        case XK_DOWN: *ov_key = KK_KEY_DOWN; return 1;
        case XK_PAGE_UP: *ov_key = KK_KEY_PAGE_UP; return 1;
        case XK_PAGE_DOWN: *ov_key = KK_KEY_PAGE_DOWN; return 1;
        default: break;
    }
    if (keyval >= 0x20 && keyval <= 0x7e) {
        *ov_key = keyval;
        *printable = (uint8_t)keyval;
        return 1;
    }
    return 0;
}

static void to_fullwidth_ascii(const char *in, char *out, size_t out_len) {
    size_t o = 0;
    if (!out || out_len == 0) return;
    if (!in) {
        out[0] = '\0';
        return;
    }
    for (const unsigned char *p = (const unsigned char *)in; *p; p++) {
        size_t need = (*p >= 0x20 && *p <= 0x7E) ? 3 : 1;
        if (o + need >= out_len) break;
        if (*p == 0x20) {
            out[o++] = (char)0xE3; out[o++] = (char)0x80; out[o++] = (char)0x80;
        } else if (*p >= 0x21 && *p <= 0x7E) {
            unsigned int cp = 0xFF00 + (*p - 0x20);
            out[o++] = (char)(0xE0 | ((cp >> 12) & 0x0F));
            out[o++] = (char)(0x80 | ((cp >> 6) & 0x3F));
            out[o++] = (char)(0x80 | (cp & 0x3F));
        } else {
            out[o++] = (char)*p;
        }
    }
    out[o] = '\0';
}

char *kk_linux_alloc_fullwidth_ascii(const char *in) {
    if (!in) return strdup("");
    size_t n = strlen(in);
    if (n > (SIZE_MAX - 1) / 3) return NULL;
    size_t cap = n * 3 + 1;
    char *out = (char *)malloc(cap);
    if (!out) return NULL;
    to_fullwidth_ascii(in, out, cap);
    return out;
}

static int key_matches_shortcut(uint32_t keyval, const char *configured) {
    if (!configured || !configured[0]) {
        return 0;
    }
    char want = configured[0];
    if (want >= 'a' && want <= 'z') {
        want = (char)(want - 'a' + 'A');
    }
    char got = 0;
    if (keyval >= 'a' && keyval <= 'z') {
        got = (char)(keyval - 'a' + 'A');
    } else if (keyval >= 'A' && keyval <= 'Z') {
        got = (char)keyval;
    } else if (keyval == (uint32_t)configured[0]) {
        return 1;
    }
    return got && got == want;
}

static void toast_alpha(KkLinuxSession *sess, KkSnapshot *out);
static void toast_width(KkLinuxSession *sess, KkSnapshot *out);
static void toast_simp(KkLinuxSession *sess, KkSnapshot *out);
static void toast_im(KkLinuxSession *sess, KkSnapshot *out);
static uint32_t us_ansi_from_keycode(uint32_t keycode, int shift);
static void note_keycode_base(KkLinuxSession *sess, uint32_t keyval, uint32_t keycode);
static void note_modifier_keycode(KkLinuxSession *sess, uint32_t keyval, uint32_t keycode);
static uint32_t hardware_ansi(const KkLinuxSession *sess, uint32_t keycode, int shift);
static int keyval_is_usable_ascii(uint32_t keyval);
static int is_function_key(uint32_t keyval);
static int is_navigation_or_edit_key(uint32_t keyval);
static int keyval_keeps_identity(uint32_t keyval);
static int should_pass_through_when_idle(uint32_t keyval, int ctrl, int alt, int shift_space_claims, int full_width);
static void flush_residue_and_clear(KkLinuxSession *sess, KkSnapshot *out);
static void flush_shift_toggle_and_clear(KkLinuxSession *sess, KkSnapshot *out, const KkAppearance *appearance);
static int dismiss_associated_into(KkLinuxSession *sess, KkSnapshot *out);
static void cancel_shift_tap(KkLinuxSession *sess);

void kk_linux_handle_key(KkLinuxSession *sess,
                         uint32_t keyval,
                         uint32_t state,
                         int is_release,
                         KkSnapshot *out) {
    kk_linux_handle_key_ex(sess, keyval, 0, state, is_release, out);
}

static void handle_key_ex_inner(KkLinuxSession *sess,
                               uint32_t keyval,
                               uint32_t keycode,
                               uint32_t state,
                               int is_release,
                               KkSnapshot *out);

void kk_linux_handle_key_ex(KkLinuxSession *sess,
                            uint32_t keyval,
                            uint32_t keycode,
                            uint32_t state,
                            int is_release,
                            KkSnapshot *out) {
    handle_key_ex_inner(sess, keyval, keycode, state, is_release, out);
    if (sess) kk_linux_share_input_mode(sess);
}

static void handle_key_ex_inner(KkLinuxSession *sess,
                                uint32_t keyval,
                                uint32_t keycode,
                                uint32_t state,
                                int is_release,
                                KkSnapshot *out) {
    kk_snapshot_free(out);
    kk_snapshot_init(out);
    if (!sess || !sess->session || !sess->runtime) {
        return;
    }

    KkAppearance appearance;
    kk_linux_get_appearance(sess, &appearance);
    if (appearance.caps_lock_alphanumeric) {
        int next_alpha = (state & ST_LOCK) ? 1 : 0;
        if (next_alpha && !sess->alphanumeric &&
            (kk_session_is_composing(sess->session) || kk_session_is_candidate_visible(sess->session))) {
            flush_residue_and_clear(sess, out);
        }
        sess->alphanumeric = next_alpha;
    }

    int shift = (state & ST_SHIFT) != 0;
    int ctrl = (state & ST_CTRL) != 0;
    int alt = (state & ST_ALT) != 0;
    int super = (state & (ST_SUPER | ST_MOD4 | ST_META)) != 0;

    if (keyval == XK_SHIFT_L || keyval == XK_SHIFT_R) {
        note_modifier_keycode(sess, keyval, keycode);
        sess->caps_lock_on = (state & ST_LOCK) != 0;
        struct timeval tv;
        gettimeofday(&tv, NULL);
        int64_t now_us = (int64_t)tv.tv_sec * 1000000 + tv.tv_usec;
        int is_left = (keyval == XK_SHIFT_L);
        int used_during_hold = sess->shift_used_during_hold;
        int sibling_held = is_left ? sess->rshift_held : sess->lshift_held;
        int any_shift_still_held = 0;
        if (!is_release) {
            if (is_left) sess->lshift_held = 1;
            else sess->rshift_held = 1;
            any_shift_still_held = 1;
            if (!sibling_held) {
                sess->shift_used_during_hold = 0;
            }
        } else {
            if (is_left) sess->lshift_held = 0;
            else sess->rshift_held = 0;
            any_shift_still_held = sess->lshift_held || sess->rshift_held;
            if (!any_shift_still_held) {
                sess->shift_used_during_hold = 0;
            }
        }
        if (appearance.ignore_shift_toggle || appearance.caps_lock_alphanumeric) {
            sess->shift_down = 0;
            sess->shift_used = 1;
            return;
        }
        if (!is_release) {
            if (!ctrl && !alt && !super && !sibling_held && !used_during_hold) {
                if (!sess->shift_down) {
                    sess->shift_down = 1;
                    sess->shift_used = 0;
                    sess->shift_down_us = now_us;
                }
            } else {
                sess->shift_down = 0;
                sess->shift_used = 1;
            }
        } else if (sess->shift_down && !sess->shift_used && !used_during_hold &&
                   !any_shift_still_held && !ctrl && !alt && !super &&
                   (now_us - sess->shift_down_us) < 300000) {
            if ((state & ST_LOCK) && !sess->alphanumeric) {
                /* Eliminate the Caps Lock + Shift 2x2 trap: never latch alphanumeric
                 * false -> true underneath hardware Caps Lock (true -> false stays allowed). */
                sess->shift_down = 0;
                return;
            }
            flush_shift_toggle_and_clear(sess, out, &appearance);
            sess->alphanumeric = !sess->alphanumeric;
            out->handled = 1;
            out->state_changed = 1;
            toast_alpha(sess, out);
            sess->shift_down = 0;
        } else {
            sess->shift_down = 0;
        }
        return;
    }

    if (keyval == XK_CAPS_LOCK) {
        note_modifier_keycode(sess, keyval, keycode);
        sess->shift_down = 0;
        sess->shift_used = 1;
        if (sess->lshift_held || sess->rshift_held) {
            sess->shift_used_during_hold = 1;
        }
        sess->caps_lock_on = is_release ? ((state & ST_LOCK) != 0) : ((state & ST_LOCK) ? 0 : 1);
        if (!is_release && appearance.caps_lock_alphanumeric) {
            flush_residue_and_clear(sess, out);
            sess->alphanumeric = (state & ST_LOCK) ? 1 : 0;
            out->state_changed = 1;
        } else if (!appearance.caps_lock_alphanumeric) {
            if (kk_session_is_composing(sess->session) || kk_session_is_candidate_visible(sess->session)) {
                kk_linux_snapshot(sess, 0, out);
            }
            out->handled = 0;
            out->state_changed = 1;
        }
        return;
    }

    sess->caps_lock_on = (state & ST_LOCK) != 0;
    if (!shift && !is_release) {
        sess->lshift_held = 0;
        sess->rshift_held = 0;
        sess->shift_used_during_hold = 0;
    }
    if (sess->shift_down) {
        sess->shift_used = 1;
    }
    if (is_release || is_modifier_key(keyval)) {
        if (is_modifier_key(keyval)) {
            note_modifier_keycode(sess, keyval, keycode);
        }
        if (keyval != XK_SHIFT_L && keyval != XK_SHIFT_R) {
            sess->shift_down = 0;
            if (!is_release && (shift || sess->lshift_held || sess->rshift_held)) {
                sess->shift_used_during_hold = 1;
            }
        }
        return;
    }

    if (super) {
        if (shift || sess->lshift_held || sess->rshift_held) {
            sess->shift_used_during_hold = 1;
        }
        kk_session_note_passthrough_key(sess->session, KK_KEY_ESC, 0);
        dismiss_associated_into(sess, out);
        return;
    }
    if (!(ctrl || alt)) {
        note_keycode_base(sess, keyval, keycode);
    }
    if ((ctrl || alt) && keycode && !keyval_keeps_identity(keyval)) {
        /* KeyKey always derives Ctrl/Opt shortcuts from the hardware key. */
        if (sess->keycode_evdev >= 0 || !keyval_is_usable_ascii(keyval)) {
            uint32_t ansi = hardware_ansi(sess, keycode, shift);
            if (ansi) keyval = ansi;
        }
    } else if (shift && keycode && !keyval_keeps_identity(keyval)) {
        uint32_t unshifted = hardware_ansi(sess, keycode, 0);
        uint32_t shifted = hardware_ansi(sess, keycode, 1);
        if (shifted && (keyval == unshifted || keyval == shifted || !keyval_is_usable_ascii(keyval))) {
            keyval = shifted;
        }
    }
    if (!ctrl && !alt && keycode && !keyval_is_usable_ascii(keyval) && !keyval_keeps_identity(keyval)) {
        uint32_t ansi = hardware_ansi(sess, keycode, shift);
        if (ansi) keyval = ansi;
    }

    int composing_text = kk_session_is_composing(sess->session);
    int composing = composing_text || kk_session_is_candidate_visible(sess->session);

    if (!composing) {
        kk_linux_check_config_reload(sess, 0);
        kk_linux_get_appearance(sess, &appearance);
        if (appearance.caps_lock_alphanumeric) {
            sess->alphanumeric = (state & ST_LOCK) ? 1 : 0;
        }
    }

    int eligible_shift_space = (keyval == ' ' && shift && !ctrl && !alt && !super &&
                                appearance.toggle_full_width_with_shift_space &&
                                !sess->shift_used_during_hold);
    if ((sess->lshift_held || sess->rshift_held) && !eligible_shift_space) {
        sess->shift_used_during_hold = 1;
    }

    if (eligible_shift_space) {
        if (composing_text) {
            /* KeyKey consumes Shift+Space mid-composition and keeps the live snapshot. */
            kk_linux_snapshot(sess, 1, out);
            out->state_changed = 0;
            return;
        }
        dismiss_associated_into(sess, out);
        sess->full_width = !sess->full_width;
        out->handled = 1;
        out->state_changed = 1;
        toast_width(sess, out);
        return;
    }

    if ((keyval == '\\' || keyval == '|') && ctrl && !alt) {
        if (!appearance.toggle_im_with_ctrl_backslash) {
            dismiss_associated_into(sess, out);
            return;
        }
        flush_residue_and_clear(sess, out);
        char *name = kk_bytes_to_cstr(kk_runtime_cycle_next_im(sess->runtime));
        free(name);
        sess->alphanumeric = 0;
        out->handled = 1;
        out->state_changed = 1;
        toast_im(sess, out);
        return;
    }

    if (keyval == ',' && ctrl && alt) {
        if (!dismiss_associated_into(sess, out)) {
            kk_linux_snapshot(sess, 1, out);
        }
        out->handled = 1;
        out->open_punctuation_keyboard = 1;
        return;
    }
    if (keyval == '.' && ctrl && alt) {
        if (!dismiss_associated_into(sess, out)) {
            kk_linux_snapshot(sess, 1, out);
        }
        out->handled = 1;
        out->open_symbol_window = 1;
        return;
    }

    if (ctrl && alt && key_matches_shortcut(keyval, appearance.chinese_converter_toggle_key)) {
        kk_linux_toggle_sc_toast(sess, out);
        return;
    }
    if (ctrl && alt && key_matches_shortcut(keyval, appearance.repeat_last_commit_text_key) && !composing) {
        kk_linux_repeat_last(sess, out);
        out->handled = 1;
        return;
    }

    if (sess->alphanumeric && !composing) {
        uint32_t typed = keyval;
        uint32_t kp_mod = 0;
        if (keyval >= XK_KP_0 && keyval <= XK_KP_9) {
            typed = (uint32_t)('0' + (keyval - XK_KP_0));
            kp_mod = KK_MOD_NUMLOCK;
        } else if (keyval == XK_KP_DECIMAL) {
            typed = '.';
            kp_mod = KK_MOD_NUMLOCK;
        } else if (keycode && !keyval_is_usable_ascii(keyval)) {
            uint32_t ansi = hardware_ansi(sess, keycode, shift);
            if (ansi) typed = ansi;
        }
        if (sess->full_width && !ctrl && !alt) {
            if (typed == ' ') {
                kk_session_note_passthrough_key(sess->session, KK_KEY_ESC, 0);
                free(out->committed_text);
                out->committed_text = strdup("\xE3\x80\x80");
                out->handled = 1;
                return;
            }
            if (typed >= 0x21 && typed <= 0x7e) {
                kk_session_note_passthrough_key(sess->session, KK_KEY_ESC, 0);
                char ascii[2] = { (char)typed, 0 };
                char fw[8];
                to_fullwidth_ascii(ascii, fw, sizeof(fw));
                free(out->committed_text);
                out->committed_text = strdup(fw);
                out->handled = 1;
                return;
            }
        }
        if (appearance.caps_lock_alphanumeric && (state & ST_LOCK) && !ctrl && !alt &&
            ((typed >= 'a' && typed <= 'z') || (typed >= 'A' && typed <= 'Z'))) {
            kk_session_note_passthrough_key(sess->session, KK_KEY_ESC, 0);
            char ch = (char)typed;
            if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
            if (!shift) ch = (char)(ch - 'A' + 'a');
            char text[2] = { ch, 0 };
            free(out->committed_text);
            out->committed_text = strdup(text);
            out->handled = 1;
            return;
        }
        if (!ctrl && !alt && !shift && typed >= '0' && typed <= '9') {
            kk_session_note_passthrough_key(sess->session, typed, kp_mod);
        } else if (!ctrl && !alt && (typed == '.' || typed == ',' || typed == ':')) {
            kk_session_note_passthrough_key(sess->session, typed, ov_mods(state, appearance.caps_lock_alphanumeric) | kp_mod);
        } else {
            kk_session_note_passthrough_key(sess->session, KK_KEY_ESC, 0);
        }
        return;
    }

    if (!composing && !ctrl && !alt && keyval == ' ' && sess->full_width) {
        kk_session_note_passthrough_key(sess->session, KK_KEY_SPACE, 0);
        free(out->committed_text);
        out->committed_text = strdup("\xE3\x80\x80");
        out->handled = 1;
        return;
    }

    if (!composing && should_pass_through_when_idle(keyval, ctrl, alt, eligible_shift_space, sess->full_width)) {
        kk_session_note_passthrough_key(sess->session, KK_KEY_ESC, 0);
        return;
    }

    uint32_t ov_key = 0, mods = 0;
    uint8_t printable = 0;
    if (!translate_key(keyval, state, appearance.caps_lock_alphanumeric, &ov_key, &mods, &printable)) {
        kk_session_note_passthrough_key(sess->session, KK_KEY_ESC, 0);
        dismiss_associated_into(sess, out);
        return;
    }

    kk_snapshot_decode(
        kk_session_handle_key(sess->session, sess->runtime, ov_key, mods, NULL, 0),
        out);

    if (!out->handled && sess->full_width && !ctrl && !alt && printable) {
        char ascii[2] = { (char)printable, 0 };
        if (appearance.caps_lock_alphanumeric && (state & ST_LOCK) && keycode) {
            uint32_t uncaps = hardware_ansi(sess, keycode, shift);
            if (uncaps) ascii[0] = (char)uncaps;
        }
        char fw[8];
        to_fullwidth_ascii(ascii, fw, sizeof(fw));
        free(out->committed_text);
        out->committed_text = strdup(fw);
        out->handled = 1;
        out->state_changed = 1;
    } else if (sess->full_width && out->committed_text && out->committed_text[0]) {
        char *fw = kk_linux_alloc_fullwidth_ascii(out->committed_text);
        if (fw) {
            free(out->committed_text);
            out->committed_text = fw;
        }
    }
}

static void set_status_toast(KkSnapshot *out, const char *text) {
    if (!out) return;
    free(out->status_toast);
    out->status_toast = strdup(text ? text : "");
}

static void toast_alpha(KkLinuxSession *sess, KkSnapshot *out) {
    KkAppearance appearance;
    kk_linux_get_appearance(sess, &appearance);
    if (!appearance.show_notify_window) return;
    if (sess->alphanumeric) {
        set_status_toast(out, sess->full_width
            ? kk_linux_pick_ui_lang(appearance.ui_language, "英文（全形）", "英文（全角）", "English (Full-Width)")
            : kk_linux_pick_ui_lang(appearance.ui_language, "英文", "英文", "English"));
    } else {
        set_status_toast(out, sess->full_width
            ? kk_linux_pick_ui_lang(appearance.ui_language, "中文（全形）", "中文（全角）", "Chinese (Full-Width)")
            : kk_linux_pick_ui_lang(appearance.ui_language, "中文", "中文", "Chinese"));
    }
}

static void toast_width(KkLinuxSession *sess, KkSnapshot *out) {
    KkAppearance appearance;
    kk_linux_get_appearance(sess, &appearance);
    if (!appearance.show_notify_window) return;
    set_status_toast(out, sess->full_width
        ? kk_linux_pick_ui_lang(appearance.ui_language, "全形", "全角", "Full-Width")
        : kk_linux_pick_ui_lang(appearance.ui_language, "半形", "半角", "Half-Width"));
}

static void toast_simp(KkLinuxSession *sess, KkSnapshot *out) {
    KkAppearance appearance;
    kk_linux_get_appearance(sess, &appearance);
    if (!appearance.show_notify_window) return;
    set_status_toast(out, kk_linux_is_sc(sess)
        ? kk_linux_pick_ui_lang(appearance.ui_language, "簡體中文", "简体中文", "Simplified Chinese")
        : kk_linux_pick_ui_lang(appearance.ui_language, "繁體中文", "繁体中文", "Traditional Chinese"));
}

static void toast_im(KkLinuxSession *sess, KkSnapshot *out) {
    KkAppearance appearance;
    kk_linux_get_appearance(sess, &appearance);
    if (!appearance.show_notify_window) return;
    char *im = kk_linux_primary_im_localized(sess);
    set_status_toast(out, im && im[0] ? im : "KeyKey");
    free(im);
}

static uint32_t us_ansi_from_keycode(uint32_t keycode, int shift) {
    /* X11 keycodes are evdev + 8. Some IBus backends pass the raw evdev code. */
    switch (keycode) {
        case 65: return ' ';
        case 49: return shift ? '~' : '`';
        case 10: return shift ? '!' : '1';
        case 11: return shift ? '@' : '2';
        case 12: return shift ? '#' : '3';
        case 13: return shift ? '$' : '4';
        case 14: return shift ? '%' : '5';
        case 15: return shift ? '^' : '6';
        case 16: return shift ? '&' : '7';
        case 17: return shift ? '*' : '8';
        case 18: return shift ? '(' : '9';
        case 19: return shift ? ')' : '0';
        case 20: return shift ? '_' : '-';
        case 21: return shift ? '+' : '=';
        case 24: return shift ? 'Q' : 'q';
        case 25: return shift ? 'W' : 'w';
        case 26: return shift ? 'E' : 'e';
        case 27: return shift ? 'R' : 'r';
        case 28: return shift ? 'T' : 't';
        case 29: return shift ? 'Y' : 'y';
        case 30: return shift ? 'U' : 'u';
        case 31: return shift ? 'I' : 'i';
        case 32: return shift ? 'O' : 'o';
        case 33: return shift ? 'P' : 'p';
        case 34: return shift ? '{' : '[';
        case 35: return shift ? '}' : ']';
        case 51: return shift ? '|' : '\\';
        case 38: return shift ? 'A' : 'a';
        case 39: return shift ? 'S' : 's';
        case 40: return shift ? 'D' : 'd';
        case 41: return shift ? 'F' : 'f';
        case 42: return shift ? 'G' : 'g';
        case 43: return shift ? 'H' : 'h';
        case 44: return shift ? 'J' : 'j';
        case 45: return shift ? 'K' : 'k';
        case 46: return shift ? 'L' : 'l';
        case 47: return shift ? ':' : ';';
        case 48: return shift ? '"' : '\'';
        case 52: return shift ? 'Z' : 'z';
        case 53: return shift ? 'X' : 'x';
        case 54: return shift ? 'C' : 'c';
        case 55: return shift ? 'V' : 'v';
        case 56: return shift ? 'B' : 'b';
        case 57: return shift ? 'N' : 'n';
        case 58: return shift ? 'M' : 'm';
        case 59: return shift ? '<' : ',';
        case 60: return shift ? '>' : '.';
        case 61: return shift ? '?' : '/';
        default: return 0;
    }
}

static uint32_t lower_ascii_letter(uint32_t keyval) {
    if (keyval >= 'A' && keyval <= 'Z') return keyval - 'A' + 'a';
    if (keyval >= 'a' && keyval <= 'z') return keyval;
    return 0;
}

static int keycode_matches_keyval(uint32_t keycode, uint32_t keyval) {
    uint32_t unshifted;
    uint32_t shifted;
    uint32_t letter;
    if (!keycode || !keyval_is_usable_ascii(keyval)) return 0;
    unshifted = us_ansi_from_keycode(keycode, 0);
    shifted = us_ansi_from_keycode(keycode, 1);
    if (keyval == unshifted || keyval == shifted) return 1;
    letter = lower_ascii_letter(keyval);
    return letter && (unshifted == letter || shifted == letter);
}

static void note_keycode_base(KkLinuxSession *sess, uint32_t keyval, uint32_t keycode) {
    int x11;
    int evdev;
    if (!sess || !keycode || !keyval_is_usable_ascii(keyval)) return;
    x11 = keycode_matches_keyval(keycode, keyval);
    evdev = keycode_matches_keyval(keycode + 8, keyval);
    if (x11 && !evdev) {
        sess->keycode_evdev = 0;
    } else if (evdev && !x11) {
        sess->keycode_evdev = 1;
    }
}

static void note_modifier_keycode(KkLinuxSession *sess, uint32_t keyval, uint32_t keycode) {
    int x11 = 0;
    int evdev = 0;
    if (!sess || !keycode) return;
    switch (keyval) {
        case XK_CONTROL_L: x11 = keycode == 37; evdev = keycode == 29; break;
        case XK_CONTROL_R: x11 = keycode == 105; evdev = keycode == 97; break;
        case XK_ALT_L: x11 = keycode == 64; evdev = keycode == 56; break;
        case XK_ALT_R: x11 = keycode == 108; evdev = keycode == 100; break;
        case XK_SHIFT_L: x11 = keycode == 50; evdev = keycode == 42; break;
        case XK_SHIFT_R: x11 = keycode == 62; evdev = keycode == 54; break;
        case XK_SUPER_L: x11 = keycode == 133; evdev = keycode == 125; break;
        case XK_SUPER_R: x11 = keycode == 134; evdev = keycode == 126; break;
        case XK_CAPS_LOCK: x11 = keycode == 66; evdev = keycode == 58; break;
        default: return;
    }
    if (x11 && !evdev) {
        sess->keycode_evdev = 0;
    } else if (evdev && !x11) {
        sess->keycode_evdev = 1;
    }
}

static uint32_t hardware_ansi(const KkLinuxSession *sess, uint32_t keycode, int shift) {
    int evdev_flag = sess ? sess->keycode_evdev : -1;
    if (!keycode) return 0;
    if (evdev_flag == 1) return us_ansi_from_keycode(keycode + 8, shift);
    if (evdev_flag == 0) return us_ansi_from_keycode(keycode, shift);
    {
        uint32_t x11 = us_ansi_from_keycode(keycode, shift);
        uint32_t evdev = us_ansi_from_keycode(keycode + 8, shift);
        if (x11 && !evdev) return x11;
        if (evdev && !x11) return evdev;
        return x11 ? x11 : evdev;
    }
}

static int keyval_is_usable_ascii(uint32_t keyval) {
    return keyval >= 0x20 && keyval <= 0x7e;
}

static int is_function_key(uint32_t keyval) {
    return keyval >= XK_F1 && keyval <= XK_F20;
}

static int is_navigation_or_edit_key(uint32_t keyval) {
    switch (keyval) {
        case XK_TAB: case XK_ISO_Left_Tab:
        case XK_RETURN: case XK_KP_ENTER:
        case XK_BACKSPACE: case XK_ESCAPE: case XK_DELETE:
        case XK_HOME: case XK_END: case XK_LEFT: case XK_RIGHT:
        case XK_UP: case XK_DOWN: case XK_PAGE_UP: case XK_PAGE_DOWN:
            return 1;
        default:
            return 0;
    }
}

static int keyval_keeps_identity(uint32_t keyval) {
    /* Hardware-keycode fallback is only for missing or layout-shifted printable
     * keys. Tab, Return, Esc, arrows, and F-keys must keep their own keyvals so
     * Hanyu Pinyin Tab tone cycling and ordinary commit/cancel still work. */
    return is_function_key(keyval) || is_navigation_or_edit_key(keyval) || is_modifier_key(keyval);
}

static int should_pass_through_when_idle(uint32_t keyval, int ctrl, int alt, int shift_space_claims, int full_width) {
    if (is_function_key(keyval) || is_navigation_or_edit_key(keyval)) return 1;
    if (ctrl && !alt && keyval == ' ') return 1;
    if (alt && !ctrl) return 1;
    if (!ctrl && !alt && !shift_space_claims && keyval == ' ' && !full_width) return 1;
    return 0;
}

static void flush_residue_and_clear(KkLinuxSession *sess, KkSnapshot *out) {
    if (!sess || !sess->session || !sess->runtime) return;
    if (!kk_session_is_composing(sess->session) && !kk_session_is_candidate_visible(sess->session)) {
        return;
    }
    char *residue = kk_bytes_to_cstr(kk_session_residue_text(sess->session, sess->runtime));
    if (out && residue && residue[0]) {
        free(out->committed_text);
        out->committed_text = residue;
    } else {
        free(residue);
    }
    kk_session_clear(sess->session);
    if (out) out->state_changed = 1;
}

static void flush_shift_toggle_and_clear(KkLinuxSession *sess, KkSnapshot *out, const KkAppearance *appearance) {
    if (!sess || !sess->session || !sess->runtime) return;
    if (!kk_session_is_composing(sess->session) && !kk_session_is_candidate_visible(sess->session)) {
        return;
    }
    int use_raw = appearance && !sess->alphanumeric && !appearance->ignore_shift_toggle &&
                  !appearance->caps_lock_alphanumeric && appearance->commit_raw_ascii_on_shift_toggle;
    if (use_raw) {
        char *raw = kk_bytes_to_cstr(kk_session_shift_toggle_raw_text(sess->session, sess->runtime));
        if (out && raw && raw[0]) {
            if (sess->full_width) {
                char *fw = kk_linux_alloc_fullwidth_ascii(raw);
                free(out->committed_text);
                out->committed_text = fw ? fw : raw;
                if (fw) free(raw);
            } else {
                free(out->committed_text);
                out->committed_text = raw;
            }
        } else {
            free(raw);
        }
        kk_session_clear(sess->session);
        return;
    }
    if (kk_session_is_composing(sess->session)) {
        flush_residue_and_clear(sess, out);
    } else {
        kk_session_clear(sess->session);
    }
}

static int dismiss_associated_into(KkLinuxSession *sess, KkSnapshot *out) {
    if (!sess || !sess->session || !sess->runtime || !out) return 0;
    KkBytes bytes = kk_session_dismiss_associated_if_any(sess->session, sess->runtime);
    if (!bytes.ptr || bytes.len == 0) {
        kk_bytes_free(bytes);
        return 0;
    }
    char *kept_commit = out->committed_text;
    char *kept_toast = out->status_toast;
    out->committed_text = NULL;
    out->status_toast = NULL;
    kk_snapshot_decode(bytes, out);
    if (kept_commit && kept_commit[0]) {
        free(out->committed_text);
        out->committed_text = kept_commit;
    } else {
        free(kept_commit);
    }
    if (kept_toast && kept_toast[0] && (!out->status_toast || !out->status_toast[0])) {
        free(out->status_toast);
        out->status_toast = kept_toast;
    } else {
        free(kept_toast);
    }
    return 1;
}

void kk_linux_im_badge(const char *identifier, const char *localized_name, char *out, size_t out_len) {
    const char *id = identifier ? identifier : "";
    const char *name = localized_name ? localized_name : "";
    const char *badge = NULL;
    if (!strcmp(id, "SmartCantonese")) badge = "粵";
    else if (!strcmp(id, "Generic-Relaxhk-cin")) badge = "鬆";
    else if (!strcmp(id, "Generic-NewYale-cin")) badge = "耶";
    else if (!strcmp(id, "BlendedMixed")) badge = "混";
    else if (strcasestr(id, "simplex")) badge = "速";
    else if (strcasestr(id, "stroke5")) badge = "筆";
    else if (!strcmp(id, "HanyuPinyin")) badge = "拼";
    else if (strcasestr(id, "cj")) badge = "倉";
    else if (strcasestr(id, "Mandarin")) badge = "注";
    if (!badge && !id[0]) {
        if (!strcmp(name, "智慧粵語") || !strcmp(name, "智慧粤语") || !strcmp(name, "Smart Cantonese")) badge = "粵";
        else if (strstr(name, "鬆馳") || strstr(name, "松驰") || strcasestr(name, "RelaxHK")) badge = "鬆";
        else if (strstr(name, "新耶魯") || strstr(name, "新耶鲁") || strcasestr(name, "NewYale")) badge = "耶";
        else if (strstr(name, "混合") || strcasestr(name, "Mixed")) badge = "混";
        else if (strstr(name, "速成") || strcasestr(name, "Quick")) badge = "速";
        else if (strstr(name, "五筆畫") || strstr(name, "五笔画") || strcasestr(name, "5-Stroke")) badge = "筆";
        else if (!strcmp(name, "漢語拼音") || !strcmp(name, "汉语拼音") || strcasestr(name, "Hanyu Pinyin")) badge = "拼";
        else if (strstr(name, "倉頡") || strstr(name, "仓颉") || strcasestr(name, "Cangjie")) badge = "倉";
        else if (strstr(name, "注音") || strcasestr(name, "Phonetic")) badge = "注";
    }
    if (badge) {
        snprintf(out, out_len, "%s", badge);
        return;
    }
    for (const unsigned char *p = (const unsigned char *)name; *p; ) {
        unsigned int u = 0;
        int n = 1;
        if (*p < 0x80) {
            u = *p;
        } else if ((*p & 0xE0) == 0xC0 && p[1]) {
            u = ((*p & 0x1F) << 6) | (p[1] & 0x3F);
            n = 2;
        } else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) {
            u = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
            n = 3;
        } else if ((*p & 0xF8) == 0xF0 && p[1] && p[2] && p[3]) {
            u = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
            n = 4;
        }
        if ((u >= 0x3400 && u <= 0x9FFF) || (u >= 0xF900 && u <= 0xFAFF)) {
            if (out_len > (size_t)n) {
                memcpy(out, p, (size_t)n);
                out[n] = 0;
            } else if (out_len) {
                out[0] = 0;
            }
            return;
        }
        p += n;
    }
    snprintf(out, out_len, "泛");
}

typedef struct {
    const char *id;
    const char *hk;
    const char *cn;
    const char *runtime_en;
    const char *prefs_en;
} BuiltinImName;

static const BuiltinImName k_builtin_im_names[] = {
    { "SmartCantonese",          "智慧粵語",                     "智慧粤语",                     "Smart Cantonese",                   "Smart Cantonese" },
    { "Generic-Relaxhk-cin",     "鬆馳耶魯",                     "松驰耶鲁",                     "RelaxHK",                           "RelaxHK Cantonese (鬆馳耶魯)" },
    { "Generic-NewYale-cin",     "新耶魯",                       "新耶鲁",                       "NewYale",                           "NewYale Cantonese (新耶魯)" },
    { "Generic-simplex-cin",     "速成三代",                     "速成三代",                     "Quick 3",                           "Quick 3" },
    { "Generic-cj-cin",          "倉頡三代",                     "仓颉三代",                     "Cangjie 3",                         "Cangjie 3" },
    { "Generic-simplex5-hk-cin", "速成五代（香港）",             "速成五代（香港）",             "Quick 5 (HK)",                      "Quick 5 (HK)" },
    { "Generic-cj5-hk-cin",      "倉頡五代（香港）",             "仓颉五代（香港）",             "Cangjie 5 (HK)",                    "Cangjie 5 (HK)" },
    { "BlendedMixed",            "混合輸入（倉頡＋粵語＋英譯）", "混合输入（仓颉＋粤语＋英译）", "Mixed (Cangjie + Cantonese + EN)",  "Mixed (Cangjie + Cantonese + EN)" },
    { "Generic-stroke5-cin",     "五筆畫",                       "五笔画",                       "5-Stroke",                          "5-Stroke" },
    { "HanyuPinyin",             "漢語拼音",                     "汉语拼音",                     "Hanyu Pinyin",                      "Hanyu Pinyin" },
    { "SmartMandarin",           "好打注音",                     "好打注音",                     "Smart Phonetic",                    "Smart Phonetic" },
    { "TraditionalMandarin",     "傳統注音",                     "传统注音",                     "Traditional Phonetic",              "Traditional Phonetic" },
};

static const char *lookup_builtin_im_name(const char *identifier, const char *ui_lang, int prefs_style) {
    if (!identifier || !identifier[0]) return NULL;
    for (size_t i = 0; i < sizeof(k_builtin_im_names) / sizeof(k_builtin_im_names[0]); i++) {
        if (!strcmp(identifier, k_builtin_im_names[i].id)) {
            return kk_linux_pick_ui_lang(ui_lang,
                                         k_builtin_im_names[i].hk,
                                         k_builtin_im_names[i].cn,
                                         prefs_style ? k_builtin_im_names[i].prefs_en
                                                     : k_builtin_im_names[i].runtime_en);
        }
    }
    return NULL;
}

void kk_linux_localize_im_name(const char *identifier, const char *fallback, const char *ui_lang,
                               char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    char fallback_copy[128];
    fallback_copy[0] = 0;
    if (fallback && fallback[0]) {
        snprintf(fallback_copy, sizeof(fallback_copy), "%s", fallback);
        fallback = fallback_copy;
    }
    const char *builtin = lookup_builtin_im_name(identifier, ui_lang, 0);
    if (builtin) {
        snprintf(out, out_len, "%s", builtin);
        return;
    }
    snprintf(out, out_len, "%s", (fallback && fallback[0]) ? fallback : (identifier ? identifier : ""));
}

void kk_linux_prefs_im_name(KkLinuxSession *sess, const char *identifier, const char *fallback,
                            const char *ui_lang, char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    char fallback_copy[128];
    fallback_copy[0] = 0;
    if (fallback && fallback[0]) {
        snprintf(fallback_copy, sizeof(fallback_copy), "%s", fallback);
        fallback = fallback_copy;
    }
    const char *builtin = lookup_builtin_im_name(identifier, ui_lang, 1);
    if (builtin) {
        snprintf(out, out_len, "%s", builtin);
        return;
    }
    if (sess && identifier && strncmp(identifier, "Generic-", 8) == 0 &&
        !kk_linux_is_builtin_generic_module(identifier)) {
        char custom[128];
        if (kk_linux_custom_cin_localized_name(sess, identifier, ui_lang, custom, sizeof(custom))) {
            snprintf(out, out_len, "%s", custom);
            return;
        }
    }
    snprintf(out, out_len, "%s", (fallback && fallback[0]) ? fallback : (identifier ? identifier : ""));
}

static void generic_module_id_from_filename(const char *file, char *out, size_t out_len) {
    size_t used = 0;
    const char *prefix = "Generic-";
    if (!out || out_len == 0) return;
    out[0] = 0;
    while (prefix[used] && used + 1 < out_len) {
        out[used] = prefix[used];
        used++;
    }
    for (const char *p = file ? file : ""; *p && used + 1 < out_len; p++) {
        out[used++] = (*p == '.') ? '-' : *p;
    }
    out[used] = 0;
}

static int find_cin_in_dir(const char *dir, const char *module_id,
                           char *path_out, size_t path_len, char *file_out, size_t file_len) {
    DIR *d;
    struct dirent *ent;
    if (!dir || !module_id || !module_id[0]) return 0;
    d = opendir(dir);
    if (!d) return 0;
    while ((ent = readdir(d)) != NULL) {
        const char *name = ent->d_name;
        size_t len = strlen(name);
        char mid[160];
        if (len < 5 || strcasecmp(name + len - 4, ".cin") != 0) continue;
        generic_module_id_from_filename(name, mid, sizeof(mid));
        if (!strcasecmp(mid, module_id)) {
            if (path_out && path_len) snprintf(path_out, path_len, "%s/%s", dir, name);
            if (file_out && file_len) snprintf(file_out, file_len, "%s", name);
            closedir(d);
            return 1;
        }
    }
    closedir(d);
    return 0;
}

static int find_generic_cin_path(KkLinuxSession *sess, const char *module_id,
                                 char *path_out, size_t path_len, char *file_out, size_t file_len) {
    char dir[4200];
    char name[256];
    size_t n;
    if (!sess || !module_id || strncmp(module_id, "Generic-", 8) != 0) return 0;
    snprintf(dir, sizeof(dir), "%s/DataTables/Generic", sess->user_dir);
    if (find_cin_in_dir(dir, module_id, path_out, path_len, file_out, file_len)) return 1;
    /* Built-in tables live in the data directory; reverse-map only as a fallback. */
    snprintf(name, sizeof(name), "%s", module_id + 8);
    n = strlen(name);
    if (n > 4 && !strcmp(name + n - 4, "-cin")) {
        name[n - 4] = '\0';
        for (char *p = name; *p; p++) {
            if (*p == '-') *p = '.';
        }
    }
    if (path_out && path_len) {
        snprintf(path_out, path_len, "%s/DataTables/Generic/%s.cin", sess->user_dir, name);
        if (access(path_out, R_OK) == 0) {
            if (file_out && file_len) snprintf(file_out, file_len, "%s.cin", name);
            return 1;
        }
        snprintf(path_out, path_len, "%s/DataTables/%s.cin", sess->data_dir, name);
        if (access(path_out, R_OK) == 0) {
            if (file_out && file_len) snprintf(file_out, file_len, "%s.cin", name);
            return 1;
        }
    }
    return 0;
}

int kk_linux_list_ims(KkLinuxSession *sess, KkImInfo *out, int max_out, int include_suppressed) {
    KkBytes bytes = kk_runtime_available_ims(sess->runtime);
    if (!bytes.ptr || bytes.len < 4) {
        kk_bytes_free(bytes);
        return 0;
    }
    Wire w = { bytes.ptr, bytes.len, 0 };
    uint32_t count = 0;
    wire_u32(&w, &count);
    int n = 0;
    for (uint32_t i = 0; i < count && n < max_out; i++) {
        char *id = wire_str(&w);
        char *name = wire_str(&w);
        uint8_t suppressed = 0;
        wire_u8(&w, &suppressed);
        if (include_suppressed || !suppressed) {
            KkAppearance appearance;
            kk_linux_get_appearance(sess, &appearance);
            snprintf(out[n].identifier, sizeof(out[n].identifier), "%s", id);
            kk_linux_localize_im_name(id, name, appearance.ui_language,
                                      out[n].localized_name, sizeof(out[n].localized_name));
            out[n].suppressed = suppressed != 0;
            n++;
        }
        free(id);
        free(name);
    }
    kk_bytes_free(bytes);
    return n;
}

int kk_linux_available_ims(KkLinuxSession *sess, KkImInfo *out, int max_out) {
    return kk_linux_list_ims(sess, out, max_out, 0);
}

int kk_linux_list_ims_all(KkLinuxSession *sess, int include_suppressed, KkImInfo **out) {
    if (out) *out = NULL;
    if (!sess || !sess->runtime || !out) return 0;
    KkBytes bytes = kk_runtime_available_ims(sess->runtime);
    if (!bytes.ptr || bytes.len < 4) {
        kk_bytes_free(bytes);
        return 0;
    }
    Wire w = { bytes.ptr, bytes.len, 0 };
    uint32_t count = 0;
    wire_u32(&w, &count);
    KkImInfo *ims = NULL;
    int n = 0;
    int cap = 0;
    for (uint32_t i = 0; i < count; i++) {
        char *id = wire_str(&w);
        char *name = wire_str(&w);
        uint8_t suppressed = 0;
        wire_u8(&w, &suppressed);
        if (include_suppressed || !suppressed) {
            if (n >= cap) {
                int next = cap ? cap * 2 : 16;
                KkImInfo *grown = (KkImInfo *)realloc(ims, (size_t)next * sizeof(KkImInfo));
                if (!grown) {
                    free(id);
                    free(name);
                    break;
                }
                ims = grown;
                cap = next;
            }
            KkAppearance appearance;
            kk_linux_get_appearance(sess, &appearance);
            snprintf(ims[n].identifier, sizeof(ims[n].identifier), "%s", id ? id : "");
            kk_linux_localize_im_name(id, name, appearance.ui_language,
                                      ims[n].localized_name, sizeof(ims[n].localized_name));
            ims[n].suppressed = suppressed != 0;
            n++;
        }
        free(id);
        free(name);
    }
    kk_bytes_free(bytes);
    *out = ims;
    return n;
}

void kk_linux_ims_free(KkImInfo *ims) {
    free(ims);
}

int kk_linux_set_primary_im(KkLinuxSession *sess, const char *identifier) {
    return kk_runtime_set_primary_im(sess->runtime, (const uint8_t *)identifier, strlen(identifier));
}

static void cancel_shift_tap(KkLinuxSession *sess) {
    if (!sess) return;
    sess->shift_down = 0;
    sess->shift_used = 1;
}

void kk_linux_select_im(KkLinuxSession *sess, const char *identifier, KkSnapshot *out) {
    if (out) {
        kk_snapshot_free(out);
        kk_snapshot_init(out);
    }
    if (!sess || !identifier || !identifier[0]) return;
    cancel_shift_tap(sess);
    if (out && (kk_session_is_composing(sess->session) || kk_session_is_candidate_visible(sess->session))) {
        char *residue = kk_bytes_to_cstr(kk_session_residue_text(sess->session, sess->runtime));
        if (residue && residue[0]) {
            free(out->committed_text);
            out->committed_text = residue;
        } else {
            free(residue);
        }
        kk_session_clear(sess->session);
    }
    if (!kk_linux_set_primary_im(sess, identifier)) return;
    sess->alphanumeric = 0;
    if (out) {
        out->handled = 1;
        out->state_changed = 1;
        toast_im(sess, out);
    }
}

char *kk_linux_primary_im_localized(KkLinuxSession *sess) {
    char *engine_name = kk_bytes_to_cstr(kk_runtime_primary_im_localized(sess->runtime));
    char *id = kk_bytes_to_cstr(kk_runtime_primary_im(sess->runtime));
    KkAppearance appearance;
    kk_linux_get_appearance(sess, &appearance);
    char localized[128];
    kk_linux_localize_im_name(id, engine_name, appearance.ui_language, localized, sizeof(localized));
    free(engine_name);
    free(id);
    return strdup(localized);
}

int kk_linux_cycle_im(KkLinuxSession *sess) {
    char *name = kk_bytes_to_cstr(kk_runtime_cycle_next_im(sess->runtime));
    int ok = name && name[0];
    free(name);
    return ok;
}

void kk_linux_cycle_im_toast(KkLinuxSession *sess, KkSnapshot *out) {
    cancel_shift_tap(sess);
    if (out) {
        kk_snapshot_free(out);
        kk_snapshot_init(out);
        flush_residue_and_clear(sess, out);
    }
    kk_linux_cycle_im(sess);
    sess->alphanumeric = 0;
    if (out) {
        out->handled = 1;
        out->state_changed = 1;
        toast_im(sess, out);
    }
}

static int bytes_have_nul(const unsigned char *bytes, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (bytes[i] == 0) return 1;
    }
    return 0;
}

static int utf8_strict(const unsigned char *bytes, size_t n) {
    for (size_t i = 0; i < n; ) {
        unsigned char c = bytes[i];
        int len = 1;
        if (c < 0x80) len = 1;
        else if ((c & 0xE0) == 0xC0) len = 2;
        else if ((c & 0xF0) == 0xE0) len = 3;
        else if ((c & 0xF8) == 0xF0) len = 4;
        else return 0;
        if (i + (size_t)len > n) return 0;
        for (int k = 1; k < len; k++) {
            if ((bytes[i + (size_t)k] & 0xC0) != 0x80) return 0;
        }
        i += (size_t)len;
    }
    return 1;
}

static char *iconv_to_utf8(const char *from, const unsigned char *bytes, size_t n) {
    iconv_t cd = iconv_open("UTF-8", from);
    if (cd == (iconv_t)-1) return NULL;
    size_t inleft = n;
    char *inbuf = (char *)bytes;
    size_t outcap = n * 4 + 8;
    char *out = (char *)malloc(outcap);
    if (!out) {
        iconv_close(cd);
        return NULL;
    }
    char *outbuf = out;
    size_t outleft = outcap - 1;
    if (iconv(cd, &inbuf, &inleft, &outbuf, &outleft) == (size_t)-1 || inleft != 0) {
        iconv_close(cd);
        free(out);
        return NULL;
    }
    iconv_close(cd);
    *outbuf = 0;
    return out;
}

static char *decode_cin_bytes(const unsigned char *bytes, size_t n, char *err, size_t err_len) {
    if (!bytes || n == 0) {
        snprintf(err, err_len, "The text file is empty.");
        return NULL;
    }
    if (n >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) {
        if (bytes_have_nul(bytes + 3, n - 3) || !utf8_strict(bytes + 3, n - 3)) {
            snprintf(err, err_len, bytes_have_nul(bytes + 3, n - 3)
                                       ? "Binary NUL byte detected in UTF-8 file."
                                       : "Invalid UTF-8 byte sequence after BOM.");
            return NULL;
        }
        char *out = (char *)malloc(n - 2);
        if (!out) return NULL;
        memcpy(out, bytes + 3, n - 3);
        out[n - 3] = 0;
        return out;
    }
    if (n >= 2 && ((bytes[0] == 0xFF && bytes[1] == 0xFE) || (bytes[0] == 0xFE && bytes[1] == 0xFF))) {
        int le = bytes[0] == 0xFF;
        if ((n - 2) % 2 != 0) {
            snprintf(err, err_len, le ? "Truncated UTF-16LE encoding." : "Truncated UTF-16BE encoding.");
            return NULL;
        }
        /* KeyKey CinHelper rejects UTF-16 files that contain a NUL code unit. */
        for (size_t i = 2; i + 1 < n; i += 2) {
            if (bytes[i] == 0 && bytes[i + 1] == 0) {
                snprintf(err, err_len, le
                                           ? "Binary NUL code unit detected in UTF-16LE file."
                                           : "Binary NUL code unit detected in UTF-16BE file.");
                return NULL;
            }
        }
        char *out = iconv_to_utf8(le ? "UTF-16LE" : "UTF-16BE", bytes + 2, n - 2);
        if (!out) {
            snprintf(err, err_len, le ? "Invalid UTF-16LE encoding." : "Invalid UTF-16BE encoding.");
        }
        return out;
    }
    if (bytes_have_nul(bytes, n)) {
        snprintf(err, err_len, "Binary NUL byte detected; file is not a valid plain-text file.");
        return NULL;
    }
    if (utf8_strict(bytes, n)) {
        char *out = (char *)malloc(n + 1);
        if (!out) return NULL;
        memcpy(out, bytes, n);
        out[n] = 0;
        return out;
    }
    char *out = iconv_to_utf8("BIG5-HKSCS", bytes, n);
    if (!out) out = iconv_to_utf8("CP950", bytes, n);
    if (!out) snprintf(err, err_len, "Unsupported or corrupt text encoding (expected UTF-8, UTF-16, or Big5/CP950).");
    return out;
}

static void normalize_newlines(char *text) {
    char *r = text, *w = text;
    while (*r) {
        if (r[0] == '\r' && r[1] == '\n') {
            *w++ = '\n';
            r += 2;
        } else if (*r == '\r') {
            *w++ = '\n';
            r++;
        } else {
            *w++ = *r++;
        }
    }
    *w = 0;
}

static int cin_chardef_count(const char *text) {
    int section = 0;
    int entries = 0;
    const char *p = text;
    while (*p) {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        char line[1024];
        if (len >= sizeof(line)) len = sizeof(line) - 1;
        memcpy(line, p, len);
        line[len] = 0;
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (section == 0) {
            if (*s && *s != '#') {
                if (!strncasecmp(s, "%keyname", 8) && (s[8] == 0 || s[8] == ' ' || s[8] == '\t')) {
                    const char *rest = s + 8;
                    while (*rest == ' ' || *rest == '\t') rest++;
                    if (!strncasecmp(rest, "begin", 5)) section = 1;
                } else if (!strncasecmp(s, "%chardef", 8) && (s[8] == 0 || s[8] == ' ' || s[8] == '\t')) {
                    const char *rest = s + 8;
                    while (*rest == ' ' || *rest == '\t') rest++;
                    if (!strncasecmp(rest, "begin", 5)) section = 2;
                }
            }
        } else {
            if (!strncasecmp(s, "%keyname", 8) || !strncasecmp(s, "%chardef", 8)) {
                const char *rest = s + 8;
                while (*rest == ' ' || *rest == '\t') rest++;
                if (!strncasecmp(rest, "end", 3)) section = 0;
            } else if (section == 2 && *s && *s != '#') {
                const char *sp = s;
                while (*sp && *sp != ' ' && *sp != '\t') sp++;
                while (*sp == ' ' || *sp == '\t') sp++;
                if (*sp) entries++;
            }
        }
        if (!eol) break;
        p = eol + 1;
    }
    return entries;
}

typedef struct {
    char ename[128];
    char cname[128];
    char tcname[128];
    char scname[128];
    int max_key;
    int auto_compose;
    int have_auto;
    int radical_matches;
    int max_observed_key;
} CinSeedInfo;

int kk_linux_is_builtin_generic_module(const char *module_id) {
    static const char *const ids[] = {
        "Generic-Relaxhk-cin", "Generic-NewYale-cin", "Generic-simplex-cin",
        "Generic-cj-cin", "Generic-simplex5-hk-cin", "Generic-cj5-hk-cin",
        "Generic-stroke5-cin", NULL
    };
    if (!module_id) return 0;
    for (int i = 0; ids[i]; i++) {
        if (!strcasecmp(module_id, ids[i])) return 1;
    }
    return 0;
}

static int is_builtin_cangjie_or_quick_module(const char *module_id) {
    return module_id && (
        !strcasecmp(module_id, "Generic-cj-cin") ||
        !strcasecmp(module_id, "Generic-simplex-cin") ||
        !strcasecmp(module_id, "Generic-cj5-hk-cin") ||
        !strcasecmp(module_id, "Generic-simplex5-hk-cin"));
}

static const char *canonical_cangjie_radical(const char *key) {
    static const char *map[] = {
        "a", "日", "b", "月", "c", "金", "d", "木", "e", "水", "f", "火",
        "g", "土", "h", "竹", "i", "戈", "j", "十", "k", "大", "l", "中",
        "m", "一", "n", "弓", "o", "人", "p", "心", "q", "手", "r", "口",
        "s", "尸", "t", "廿", "u", "山", "v", "女", "w", "田", "y", "卜", NULL
    };
    if (!key) return NULL;
    for (int i = 0; map[i]; i += 2) {
        if (!strcasecmp(key, map[i])) return map[i + 1];
    }
    return NULL;
}

static void cin_seed_info_from_text(const char *text, CinSeedInfo *info) {
    memset(info, 0, sizeof(*info));
    if (!text) return;
    int section = 0;
    const char *p = text;
    while (*p) {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        char line[512];
        if (len >= sizeof(line)) len = sizeof(line) - 1;
        memcpy(line, p, len);
        line[len] = 0;
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (section == 0) {
            if (!strncasecmp(s, "%keyname", 8)) {
                const char *rest = s + 8;
                while (*rest == ' ' || *rest == '\t') rest++;
                if (!strncasecmp(rest, "begin", 5)) section = 1;
                if (!eol) break;
                p = eol + 1;
                continue;
            }
            if (!strncasecmp(s, "%chardef", 8)) {
                const char *rest = s + 8;
                while (*rest == ' ' || *rest == '\t') rest++;
                if (!strncasecmp(rest, "begin", 5)) section = 2;
                if (!eol) break;
                p = eol + 1;
                continue;
            }
            if (s[0] == '%' && s[1]) {
                char *sp = s;
                while (*sp && *sp != ' ' && *sp != '\t') sp++;
                char key[32];
                size_t klen = (size_t)(sp - s);
                if (klen >= sizeof(key)) klen = sizeof(key) - 1;
                memcpy(key, s, klen);
                key[klen] = 0;
                while (*sp == ' ' || *sp == '\t') sp++;
                if (sp[0] == '"') {
                    sp++;
                    size_t n = strlen(sp);
                    if (n && sp[n - 1] == '"') sp[n - 1] = 0;
                }
                if (!strcasecmp(key, "%ename")) snprintf(info->ename, sizeof(info->ename), "%s", sp);
                else if (!strcasecmp(key, "%cname")) snprintf(info->cname, sizeof(info->cname), "%s", sp);
                else if (!strcasecmp(key, "%tcname")) snprintf(info->tcname, sizeof(info->tcname), "%s", sp);
                else if (!strcasecmp(key, "%scname")) snprintf(info->scname, sizeof(info->scname), "%s", sp);
                else if (!strcasecmp(key, "%max_keystroke")) {
                    int v = atoi(sp);
                    if (v >= 1 && v <= 100) info->max_key = v;
                } else if (!strcasecmp(key, "%auto_compose")) {
                    info->have_auto = 1;
                    info->auto_compose = !strcasecmp(sp, "true") || !strcmp(sp, "1") || !strcasecmp(sp, "yes");
                }
            }
        } else {
            char *body = s;
            if (!strncasecmp(body, "%keyname", 8) && strstr(body, "end")) {
                section = 0;
            } else if (!strncasecmp(body, "%chardef", 8) && strstr(body, "end")) {
                section = 0;
            } else if (body[0] && body[0] != '#') {
                char *sp = body;
                while (*sp && *sp != ' ' && *sp != '\t') sp++;
                char key[64];
                size_t klen = (size_t)(sp - body);
                if (klen >= sizeof(key)) klen = sizeof(key) - 1;
                memcpy(key, body, klen);
                key[klen] = 0;
                while (*sp == ' ' || *sp == '\t') sp++;
                if (section == 1 && sp[0]) {
                    const char *rad = canonical_cangjie_radical(key);
                    if (rad && !strcmp(rad, sp)) info->radical_matches++;
                } else if (section == 2 && sp[0]) {
                    int klen_i = (int)strlen(key);
                    if (klen_i > info->max_observed_key) info->max_observed_key = klen_i;
                }
            }
        }
        if (!eol) break;
        p = eol + 1;
    }
}

int kk_linux_custom_cin_localized_name(KkLinuxSession *sess, const char *identifier, const char *ui_lang,
                                       char *out, size_t out_len) {
    char path[4400];
    char file[256];
    char *text = NULL;
    CinSeedInfo info;
    const char *name = NULL;
    const char *lang = ui_lang ? ui_lang : "zh-HK";
    if (!out || out_len == 0) return 0;
    out[0] = 0;
    if (!sess || !identifier || strncmp(identifier, "Generic-", 8) != 0) return 0;
    if (kk_linux_is_builtin_generic_module(identifier)) return 0;
    if (!find_generic_cin_path(sess, identifier, path, sizeof(path), file, sizeof(file))) return 0;
    {
        FILE *in = fopen(path, "rb");
        long sz;
        unsigned char *raw;
        size_t got;
        char err[160];
        if (!in) return 0;
        if (fseek(in, 0, SEEK_END) != 0 || (sz = ftell(in)) < 0 || fseek(in, 0, SEEK_SET) != 0) {
            fclose(in);
            return 0;
        }
        raw = (unsigned char *)malloc(sz > 0 ? (size_t)sz : 1);
        got = raw ? fread(raw, 1, (size_t)sz, in) : 0;
        fclose(in);
        if (!raw || got != (size_t)sz) {
            free(raw);
            return 0;
        }
        text = kk_linux_decode_traditional_text(raw, got, err, sizeof(err));
        free(raw);
    }
    if (!text) return 0;
    memset(&info, 0, sizeof(info));
    cin_seed_info_from_text(text, &info);
    free(text);
    if (strncasecmp(lang, "en", 2)) {
        if (strstr(lang, "CN") || strstr(lang, "cn") || strstr(lang, "Hans") ||
            strstr(lang, "SG") || strstr(lang, "sg")) {
            if (info.scname[0]) name = info.scname;
            else if (info.cname[0]) name = info.cname;
        } else {
            if (info.tcname[0]) name = info.tcname;
            else if (info.cname[0]) name = info.cname;
        }
    }
    if (!name && info.ename[0]) name = info.ename;
    if (!name && info.cname[0]) name = info.cname;
    if (!name && info.tcname[0]) name = info.tcname;
    if (!name && info.scname[0]) name = info.scname;
    if (!name && file[0]) {
        size_t flen = strlen(file);
        if (flen > 4 && !strcasecmp(file + flen - 4, ".cin")) file[flen - 4] = 0;
        if (file[0]) name = file;
    }
    if (!name) name = identifier;
    snprintf(out, out_len, "%s", name);
    return 1;
}

static int name_contains_ci(const char *name, const char *ascii) {
    if (!name || !ascii) return 0;
    size_t n = strlen(ascii);
    for (const char *p = name; *p; p++) {
        size_t i = 0;
        while (i < n && p[i] && tolower((unsigned char)p[i]) == tolower((unsigned char)ascii[i])) i++;
        if (i == n) return 1;
    }
    return 0;
}

static int is_cangjie_like_cin(const char *module_id, const CinSeedInfo *info) {
    char lower[160];
    snprintf(lower, sizeof(lower), "%s", module_id ? module_id : "");
    for (char *p = lower; *p; p++) *p = (char)tolower((unsigned char)*p);
    if (!strcmp(lower, "generic-relaxhk-cin") || !strcmp(lower, "generic-newyale-cin") ||
        !strcmp(lower, "generic-stroke5-cin")) {
        return 0;
    }
    const char *names[5] = {
        module_id,
        info ? info->ename : NULL,
        info ? info->cname : NULL,
        info ? info->tcname : NULL,
        info ? info->scname : NULL
    };
    for (int i = 0; i < 5; i++) {
        const char *n = names[i];
        if (!n || !n[0]) continue;
        if (name_contains_ci(n, "simplex") || name_contains_ci(n, "quick") ||
            strstr(n, "速成") || strstr(n, "簡易") || strstr(n, "简易")) {
            return 0;
        }
    }
    size_t llen = strlen(lower);
    if (strstr(lower, "cj") && llen >= 3 && !strcmp(lower + llen - 3, "cin")) return 1;
    for (int i = 0; i < 5; i++) {
        const char *n = names[i];
        if (!n || !n[0]) continue;
        if (name_contains_ci(n, "cangjie") || name_contains_ci(n, "chajei") ||
            name_contains_ci(n, "changjie") || strstr(n, "倉頡") || strstr(n, "仓颉")) {
            return 1;
        }
    }
    if (info && info->radical_matches >= 20) {
        int max_len = info->max_key > 0 ? info->max_key : (info->max_observed_key > 0 ? info->max_observed_key : 5);
        if (max_len >= 3) return 1;
    }
    return 0;
}

static char *read_generic_cin_text(KkLinuxSession *sess, const char *module_id) {
    char path[4400];
    FILE *in;
    if (!sess || !module_id || strncmp(module_id, "Generic-", 8) != 0) return NULL;
    if (!find_generic_cin_path(sess, module_id, path, sizeof(path), NULL, 0)) return NULL;
    in = fopen(path, "rb");
    if (!in) return NULL;
    if (fseek(in, 0, SEEK_END) != 0) {
        fclose(in);
        return NULL;
    }
    long sz = ftell(in);
    if (sz < 0 || fseek(in, 0, SEEK_SET) != 0) {
        fclose(in);
        return NULL;
    }
    unsigned char *raw = (unsigned char *)malloc(sz > 0 ? (size_t)sz : 1);
    size_t got = raw ? fread(raw, 1, (size_t)sz, in) : 0;
    fclose(in);
    if (!raw || got != (size_t)sz) {
        free(raw);
        return NULL;
    }
    char err[160];
    char *decoded = kk_linux_decode_traditional_text(raw, got, err, sizeof(err));
    free(raw);
    return decoded;
}

char *kk_linux_decode_traditional_text(const unsigned char *bytes, size_t n, char *err, size_t err_len) {
    if (err && err_len) err[0] = 0;
    return decode_cin_bytes(bytes, n, err, err_len);
}

void kk_linux_seed_generic_doc(KkLinuxSession *sess, KkPlist *doc, const char *module_id) {
    if (!sess || !doc || !module_id || !module_id[0]) return;
    char lower[160];
    snprintf(lower, sizeof(lower), "%s", module_id);
    for (char *p = lower; *p; p++) *p = (char)tolower((unsigned char)*p);

    int def_max = 20;
    int def_commit = 0;
    int def_dyn = 1;
    int def_clear = 0;
    int def_auto = 0;
    int def_send_first = 0;
    const char *def_one = "?";
    const char *def_more = "*";
    int seed_cj_extras = 0;
    int is_stroke5 = !strcmp(lower, "generic-stroke5-cin");
    CinSeedInfo info;
    memset(&info, 0, sizeof(info));
    char *owned = NULL;
    if (!kk_linux_is_builtin_generic_module(module_id)) {
        owned = read_generic_cin_text(sess, module_id);
        if (owned) cin_seed_info_from_text(owned, &info);
    }

    if (!strcmp(lower, "generic-relaxhk-cin")) {
        def_max = 20;
        def_auto = 1;
    } else if (!strcmp(lower, "generic-newyale-cin")) {
        def_max = 12;
        def_auto = 1;
    } else if (!strcmp(lower, "generic-simplex5-hk-cin")) {
        def_max = 2;
        def_commit = 1;
        def_dyn = 1;
        def_clear = 1;
        def_auto = 0;
        def_one = "";
        def_more = "";
        seed_cj_extras = 1;
    } else if (is_stroke5) {
        def_max = 24;
        def_auto = 1;
    } else if (is_cangjie_like_cin(module_id, owned ? &info : NULL)) {
        def_max = info.max_key > 0 ? info.max_key : 5;
        def_commit = 0;
        def_dyn = 0;
        def_auto = info.have_auto ? info.auto_compose : 0;
        def_clear = !def_auto;
        def_send_first = 1;
        seed_cj_extras = 1;
    } else if (strstr(lower, "simplex") && strlen(lower) >= 3 && !strcmp(lower + strlen(lower) - 3, "cin")) {
        def_max = 2;
        def_commit = 1;
        def_dyn = 0;
        def_clear = 1;
        def_auto = 0;
        def_one = "";
        def_more = "";
        seed_cj_extras = 1;
    } else {
        def_max = info.max_key > 0 ? info.max_key : 20;
        def_auto = info.have_auto ? info.auto_compose : 0;
        def_clear = 0;
    }

    int changed = 0;
    if (!kk_linux_plist_has(doc, "MaximumRadicalLength")) {
        char num[16];
        snprintf(num, sizeof(num), "%d", def_max);
        kk_linux_plist_set(doc, "MaximumRadicalLength", num);
        changed = 1;
    }
    if (!kk_linux_plist_has(doc, "ShouldCommitAtMaximumRadicalLength")) {
        kk_linux_plist_set_bool(doc, "ShouldCommitAtMaximumRadicalLength", def_commit);
        changed = 1;
    }
    if (!kk_linux_plist_has(doc, "UseDynamicFrequency")) {
        kk_linux_plist_set_bool(doc, "UseDynamicFrequency", def_dyn);
        changed = 1;
    }
    if (!kk_linux_plist_has(doc, "ClearReadingBufferAtCompositionError")) {
        kk_linux_plist_set_bool(doc, "ClearReadingBufferAtCompositionError", def_clear);
        changed = 1;
    }
    if (!kk_linux_plist_has(doc, "ComposeWhileTyping")) {
        kk_linux_plist_set_bool(doc, "ComposeWhileTyping", def_auto);
        changed = 1;
    }
    if (!kk_linux_plist_has(doc, "UseSpaceAsFirstCandidateSelectionKey")) {
        kk_linux_plist_set_bool(doc, "UseSpaceAsFirstCandidateSelectionKey", 0);
        changed = 1;
    }
    if (!kk_linux_plist_has(doc, "ShiftKeyAlwaysCommitUppercaseCharacters")) {
        kk_linux_plist_set_bool(doc, "ShiftKeyAlwaysCommitUppercaseCharacters", 0);
        changed = 1;
    }
    if (def_send_first && !kk_linux_plist_has(doc, "SendFirstCandidateWithSpaceWithOnePageList")) {
        kk_linux_plist_set_bool(doc, "SendFirstCandidateWithSpaceWithOnePageList", 1);
        changed = 1;
    }
    if (!kk_linux_plist_has(doc, "MatchOneChar")) {
        kk_linux_plist_set(doc, "MatchOneChar", def_one);
        changed = 1;
    }
    if (!kk_linux_plist_has(doc, "MatchZeroOrMoreChar")) {
        kk_linux_plist_set(doc, "MatchZeroOrMoreChar", def_more);
        changed = 1;
    }
    if (seed_cj_extras) {
        if (!kk_linux_plist_has(doc, "UseOverrideTable")) {
            kk_linux_plist_set(doc, "UseOverrideTable", "");
            changed = 1;
        }
        if (!kk_linux_plist_has(doc, "UseCharactersSupportedByEncoding")) {
            kk_linux_plist_set(doc, "UseCharactersSupportedByEncoding",
                               is_builtin_cangjie_or_quick_module(module_id) ? "BIG5-HKSCS" : "");
            changed = 1;
        }
    }
    if (is_stroke5) {
        if (!kk_linux_plist_has(doc, "UseNumpadStrokeKeys")) {
            kk_linux_plist_set_bool(doc, "UseNumpadStrokeKeys", 0);
            changed = 1;
        }
        if (!kk_linux_plist_has(doc, "UseUiojklStrokeKeys")) {
            kk_linux_plist_set_bool(doc, "UseUiojklStrokeKeys", 0);
            changed = 1;
        }
    }
    (void)changed;
    free(owned);
}

int kk_linux_seed_generic_plist(KkLinuxSession *sess, const char *module_id, int write_if_changed) {
    if (!sess || !module_id || !module_id[0]) return 0;
    KkPlist *doc = kk_linux_plist_open(sess, module_id);
    if (!doc) return 0;
    kk_linux_seed_generic_doc(sess, doc, module_id);
    int ok = write_if_changed ? kk_linux_plist_write(doc) : 1;
    kk_linux_plist_close(doc);
    return ok ? 1 : 0;
}

int kk_linux_import_cin(KkLinuxSession *sess, const char *path, char *err, size_t err_len) {
    if (err && err_len) err[0] = 0;
    if (!sess || !path || !path[0]) {
        snprintf(err, err_len, "Source .cin file does not exist.");
        return -1;
    }
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    size_t blen = strlen(base);
    if (blen < 4 || strcasecmp(base + blen - 4, ".cin") != 0) {
        snprintf(err, err_len, "File does not have a .cin extension.");
        return -1;
    }
    FILE *in = fopen(path, "rb");
    if (!in) {
        snprintf(err, err_len, "Source .cin file does not exist.");
        return -1;
    }
    if (fseek(in, 0, SEEK_END) != 0) {
        fclose(in);
        snprintf(err, err_len, "Unable to read .cin file.");
        return -1;
    }
    long sz = ftell(in);
    if (sz < 0 || fseek(in, 0, SEEK_SET) != 0) {
        fclose(in);
        snprintf(err, err_len, "Unable to read .cin file.");
        return -1;
    }
    unsigned char *raw = (unsigned char *)malloc(sz > 0 ? (size_t)sz : 1);
    size_t got = raw ? fread(raw, 1, (size_t)sz, in) : 0;
    fclose(in);
    if (!raw || got != (size_t)sz) {
        free(raw);
        snprintf(err, err_len, "Unable to read .cin file.");
        return -1;
    }
    char *decoded = kk_linux_decode_traditional_text(raw, got, err, err_len);
    free(raw);
    if (!decoded) return -1;
    normalize_newlines(decoded);
    if (cin_chardef_count(decoded) <= 0) {
        free(decoded);
        snprintf(err, err_len, "No valid %%chardef entries found in .cin table.");
        return -1;
    }

    char dest_dir[4200];
    snprintf(dest_dir, sizeof(dest_dir), "%s/DataTables/Generic", sess->user_dir);
    mkdir_p(dest_dir);
    char dest[4400];
    snprintf(dest, sizeof(dest), "%s/%s", dest_dir, base);

    int had_prev = (access(dest, F_OK) == 0);
    char *prev_bytes = NULL;
    size_t prev_len = 0;
    if (had_prev) {
        FILE *pf = fopen(dest, "rb");
        if (!pf || fseek(pf, 0, SEEK_END) != 0) {
            if (pf) fclose(pf);
            free(decoded);
            snprintf(err, err_len, "Unable to back up existing .cin table.");
            return -1;
        }
        long psz = ftell(pf);
        if (psz < 0 || fseek(pf, 0, SEEK_SET) != 0) {
            fclose(pf);
            free(decoded);
            snprintf(err, err_len, "Unable to back up existing .cin table.");
            return -1;
        }
        prev_bytes = (char *)malloc((size_t)psz + 1);
        if (!prev_bytes) {
            fclose(pf);
            free(decoded);
            snprintf(err, err_len, "Unable to back up existing .cin table.");
            return -1;
        }
        prev_len = (psz > 0) ? fread(prev_bytes, 1, (size_t)psz, pf) : 0;
        int read_err = ferror(pf) || prev_len != (size_t)psz;
        fclose(pf);
        if (read_err) {
            free(prev_bytes);
            free(decoded);
            snprintf(err, err_len, "Unable to back up existing .cin table.");
            return -1;
        }
        prev_bytes[prev_len] = '\0';
    }

    if (kk_linux_write_atomic(dest, decoded, strlen(decoded), 1) != 0) {
        free(prev_bytes);
        free(decoded);
        snprintf(err, err_len, "Unable to write imported .cin table.");
        return -1;
    }

    char module_id[280];
    snprintf(module_id, sizeof(module_id), "Generic-");
    size_t o = strlen(module_id);
    for (const char *p = base; *p && o + 1 < sizeof(module_id); p++) {
        module_id[o++] = (*p == '.') ? '-' : *p;
    }
    module_id[o] = 0;

    char global_plist_path[4400];
    struct stat gst;
    int config_ok = 1;
    kk_linux_plist_path(sess, NULL, global_plist_path, sizeof(global_plist_path));
    if (stat(global_plist_path, &gst) == 0) {
        if (!S_ISREG(gst.st_mode) || access(global_plist_path, R_OK | W_OK) != 0) {
            config_ok = 0;
        }
    } else if (errno != ENOENT) {
        config_ok = 0;
    }
    if (config_ok) {
        KkPlist *g = kk_linux_plist_open(sess, NULL);
        if (g) {
            char **sup = NULL;
            int sn = 0;
            kk_linux_plist_get_array(g, "ModulesSuppressedFromUI", &sup, &sn);
            char *keep[64];
            int kn = 0;
            int changed = 0;
            for (int i = 0; i < sn && kn < 64; i++) {
                if (sup[i] && !strcasecmp(sup[i], module_id)) {
                    changed = 1;
                    continue;
                }
                keep[kn++] = sup[i];
            }
            if (changed) {
                kk_linux_plist_set_array(g, "ModulesSuppressedFromUI", keep, kn);
                if (!kk_linux_plist_write(g)) {
                    config_ok = 0;
                }
            }
            kk_linux_string_list_free(sup, sn);
            kk_linux_plist_close(g);
        } else {
            config_ok = 0;
        }
    }

    char plist_path[4400];
    struct stat pst;
    kk_linux_plist_path(sess, module_id, plist_path, sizeof(plist_path));
    if (config_ok) {
        if (stat(plist_path, &pst) == 0) {
            if (!S_ISREG(pst.st_mode) || access(plist_path, R_OK | W_OK) != 0) {
                config_ok = 0;
            }
        } else if (errno == ENOENT) {
            if (!kk_linux_seed_generic_plist(sess, module_id, 1)) {
                config_ok = 0;
            }
        } else {
            config_ok = 0;
        }
    }
    free(decoded);
    if (!config_ok) {
        if (!had_prev) {
            unlink(dest);
            (void)kk_linux_sync_parent_dir(dest);
        } else if (kk_linux_write_atomic(dest, prev_bytes, prev_len, 0) != 0) {
            kk_runtime_check_reload(sess->runtime, 1, 1);
            kk_linux_signal_config_reload(sess->user_dir);
        }
        free(prev_bytes);
        snprintf(err, err_len, "Unable to persist .cin module configuration.");
        return -1;
    }
    free(prev_bytes);
    kk_runtime_check_reload(sess->runtime, 1, 1);
    kk_linux_signal_config_reload(sess->user_dir);
    return 0;
}

int kk_linux_remove_cin(KkLinuxSession *sess, const char *identifier, char *err, size_t err_len) {
    if (!identifier || strncmp(identifier, "Generic-", 8) != 0) {
        KkAppearance appearance;
        kk_linux_get_appearance(sess, &appearance);
        snprintf(err, err_len, "%s", kk_linux_pick_ui_lang(appearance.ui_language, "只能移除自訂 .cin 碼表", "只能移除自定义 .cin 码表", "Only custom .cin tables can be removed"));
        return -1;
    }
    if (kk_linux_is_builtin_generic_module(identifier)) {
        KkAppearance appearance;
        kk_linux_get_appearance(sess, &appearance);
        snprintf(err, err_len, "%s", kk_linux_pick_ui_lang(appearance.ui_language, "內建碼表不能移除", "内置码表不能移除", "Built-in tables cannot be removed"));
        return -1;
    }
    char path[4400];
    /* Match KeyKey: resolve the installed filename instead of reversing dashes. */
    if (!find_generic_cin_path(sess, identifier, path, sizeof(path), NULL, 0)) {
        KkAppearance appearance;
        kk_linux_get_appearance(sess, &appearance);
        snprintf(err, err_len, kk_linux_pick_ui_lang(appearance.ui_language, "無法移除 %s", "无法移除 %s", "Unable to remove %s"), identifier);
        return -1;
    }
    if (unlink(path) != 0) {
        KkAppearance appearance;
        kk_linux_get_appearance(sess, &appearance);
        snprintf(err, err_len, kk_linux_pick_ui_lang(appearance.ui_language, "無法移除 %s", "无法移除 %s", "Unable to remove %s"), path);
        return -1;
    }
    (void)kk_linux_sync_parent_dir(path);
    kk_runtime_check_reload(sess->runtime, 1, 1);
    kk_linux_signal_config_reload(sess->user_dir);
    return 0;
}

static int appearance_u8(Wire *w, int *out) {
    uint8_t b = 0;
    if (!wire_u8(w, &b)) {
        return 0;
    }
    *out = b != 0;
    return 1;
}

static int appearance_str(Wire *w, char *out, size_t out_len) {
    char *s = wire_str(w);
    snprintf(out, out_len, "%s", s ? s : "");
    free(s);
    return 1;
}

static int appearance_i32(Wire *w, int *out) {
    uint32_t v = 0;
    if (!wire_u32(w, &v)) {
        return 0;
    }
    *out = (int)v;
    return 1;
}

int kk_linux_get_appearance(KkLinuxSession *sess, KkAppearance *out) {
    memset(out, 0, sizeof(*out));
    out->candidate_font_size = 14;
    snprintf(out->theme_mode, sizeof(out->theme_mode), "Auto");
    snprintf(out->initial_input_mode, sizeof(out->initial_input_mode), "Chinese");
    snprintf(out->ui_language, sizeof(out->ui_language), "zh_HK");
    out->ignore_shift_toggle = 1;
    out->commit_raw_ascii_on_shift_toggle = 0;
    out->toggle_full_width_with_shift_space = 0;
    out->toggle_im_with_ctrl_backslash = 1;
    out->show_floating_bar = 1;
    out->keyboard_follow_cursor = 1;
    out->play_sound_on_typing_error = 1;
    out->floating_bar_pos_x = -1;
    out->floating_bar_pos_y = -1;
    if (!sess || !sess->runtime) {
        return -1;
    }
    KkBytes bytes = kk_runtime_get_appearance(sess->runtime);
    if (!bytes.ptr || bytes.len == 0) {
        kk_bytes_free(bytes);
        return -1;
    }
    Wire w = { bytes.ptr, bytes.len, 0 };
    appearance_u8(&w, &out->horizontal_candidate_panel);
    appearance_str(&w, out->theme_mode, sizeof(out->theme_mode));
    uint32_t font = 14;
    wire_u32(&w, &font);
    out->candidate_font_size = (int)font;
    appearance_u8(&w, &out->show_notify_window);
    appearance_u8(&w, &out->ignore_shift_toggle);
    appearance_u8(&w, &out->caps_lock_alphanumeric);
    appearance_str(&w, out->initial_input_mode, sizeof(out->initial_input_mode));
    appearance_str(&w, out->chinese_converter_toggle_key, sizeof(out->chinese_converter_toggle_key));
    appearance_str(&w, out->ui_language, sizeof(out->ui_language));
    appearance_u8(&w, &out->toggle_im_with_ctrl_backslash);
    appearance_str(&w, out->repeat_last_commit_text_key, sizeof(out->repeat_last_commit_text_key));
    appearance_str(&w, out->one_key_trigger, sizeof(out->one_key_trigger));
    appearance_u8(&w, &out->play_sound_on_typing_error);
    appearance_u8(&w, &out->show_floating_bar);
    appearance_u8(&w, &out->floating_bar_mini_mode);
    appearance_i32(&w, &out->floating_bar_pos_x);
    appearance_i32(&w, &out->floating_bar_pos_y);
    appearance_u8(&w, &out->transparent_status_bar);
    appearance_u8(&w, &out->use_floating_input_buffer);
    appearance_u8(&w, &out->keyboard_follow_cursor);
    appearance_str(&w, out->highlight_color, sizeof(out->highlight_color));
    appearance_str(&w, out->background_color, sizeof(out->background_color));
    appearance_str(&w, out->text_color, sizeof(out->text_color));
    appearance_i32(&w, &out->last_symbol_table_page);
    appearance_u8(&w, &out->commit_raw_ascii_on_shift_toggle);
    appearance_u8(&w, &out->toggle_full_width_with_shift_space);
    kk_bytes_free(bytes);
    return 0;
}

void kk_linux_reload(KkLinuxSession *sess) {
    if (sess && sess->runtime) {
        kk_runtime_check_reload(sess->runtime, 1, 1);
    }
}

static void reload_marker_path(const char *user_dir, char *out, size_t out_len) {
    snprintf(out, out_len, "%s/.keykey_reload_gen", user_dir ? user_dir : "");
}

void kk_linux_signal_config_reload(const char *user_dir) {
    if (!user_dir || !user_dir[0]) return;
    char path[4200];
    char token[128];
    reload_marker_path(user_dir, path, sizeof(path));
    struct timeval tv;
    gettimeofday(&tv, NULL);
    uint64_t seq = __atomic_add_fetch(&g_reload_gen_seq, 1, __ATOMIC_RELAXED);
    int n = snprintf(token, sizeof(token), "%ld:%ld:%d:%llu\n",
                     (long)tv.tv_sec, (long)tv.tv_usec, (int)getpid(),
                     (unsigned long long)seq);
    if (n > 0 && (size_t)n < sizeof(token)) {
        (void)kk_linux_write_atomic(path, token, (size_t)n, 1);
    }
}

int kk_linux_check_config_reload(KkLinuxSession *sess, int now) {
    if (!sess || !sess->runtime) return 0;
    /* Match KeyKeyWin checkAndReloadConfigIfNeeded(false): never swap shared
     * module_plists/user_cins while any tracked session is composing or showing
     * candidates, and leave sess->reload_gen unconsumed so the deferred signal
     * fires as soon as all tracked sessions become idle. */
    if (kk_linux_any_session_busy()) return 0;
    char path[4200];
    char token[160] = {0};
    reload_marker_path(sess->user_dir, path, sizeof(path));
    FILE *f = fopen(path, "r");
    if (f) {
        if (fgets(token, sizeof(token), f)) {
            size_t n = strlen(token);
            while (n > 0 && (token[n - 1] == '\n' || token[n - 1] == '\r' || token[n - 1] == ' ')) {
                token[--n] = 0;
            }
        }
        fclose(f);
    }
    int signaled = 0;
    if (token[0] && strcmp(token, sess->reload_gen) != 0) {
        snprintf(sess->reload_gen, sizeof(sess->reload_gen), "%s", token);
        signaled = 1;
    }
    if (now || signaled) {
        return kk_runtime_check_reload(sess->runtime, 2, 1);
    }
    return kk_runtime_check_reload(sess->runtime, 0, 0);
}

void kk_linux_snapshot(KkLinuxSession *sess, int handled, KkSnapshot *out) {
    kk_snapshot_decode(kk_session_snapshot(sess->session, sess->runtime, handled), out);
}

int kk_linux_dismiss_associated(KkLinuxSession *sess, KkSnapshot *out) {
    KkSnapshot local;
    KkSnapshot *dst = out;
    if (!dst) {
        kk_snapshot_init(&local);
        dst = &local;
    } else {
        kk_snapshot_free(dst);
        kk_snapshot_init(dst);
    }
    int dismissed = dismiss_associated_into(sess, dst);
    if (!dismissed && out) {
        kk_linux_snapshot(sess, 1, out);
    }
    if (!out) {
        kk_snapshot_free(&local);
    }
    return dismissed;
}

void kk_linux_select_candidate(KkLinuxSession *sess, uint32_t page_local_idx, KkSnapshot *out) {
    kk_snapshot_decode(kk_session_select_candidate(sess->session, sess->runtime, page_local_idx), out);
}

void kk_linux_change_page(KkLinuxSession *sess, int next_page, KkSnapshot *out) {
    kk_snapshot_decode(kk_session_change_page(sess->session, sess->runtime, next_page), out);
}

void kk_linux_commit_text(KkLinuxSession *sess, const char *text, KkSnapshot *out) {
    const char *src = text ? text : "";
    kk_snapshot_decode(
        kk_session_commit_direct(sess->session, sess->runtime, (const uint8_t *)src, strlen(src)),
        out);
}

void kk_linux_repeat_last(KkLinuxSession *sess, KkSnapshot *out) {
    kk_snapshot_decode(kk_session_repeat_last_commit(sess->session, sess->runtime), out);
}

int kk_linux_toggle_sc(KkLinuxSession *sess) {
    return kk_runtime_toggle_sc(sess->runtime);
}

int kk_linux_is_sc(KkLinuxSession *sess) {
    return kk_runtime_is_sc_enabled(sess->runtime);
}

void kk_linux_reset_shift_hold(KkLinuxSession *sess) {
    if (!sess) return;
    sess->shift_down = 0;
    sess->shift_used = 1;
    sess->lshift_held = 0;
    sess->rshift_held = 0;
    sess->shift_used_during_hold = 0;
}

int kk_linux_is_caps_lock_upper(const KkLinuxSession *sess, const KkAppearance *appearance) {
    return sess && appearance && !appearance->caps_lock_alphanumeric &&
           !sess->alphanumeric && sess->caps_lock_on;
}

void kk_linux_click_alpha_indicator(KkLinuxSession *sess, int hw_caps_on, KkSnapshot *out) {
    if (out) {
        kk_snapshot_free(out);
        kk_snapshot_init(out);
    }
    if (!sess || !sess->runtime) return;
    KkAppearance appearance;
    kk_linux_get_appearance(sess, &appearance);
    sess->caps_lock_on = hw_caps_on ? 1 : 0;
    if (appearance.caps_lock_alphanumeric) {
        return;
    }
    if (hw_caps_on) {
        cancel_shift_tap(sess);
        if (sess->alphanumeric) {
            if (out) {
                if (kk_session_is_composing(sess->session)) {
                    flush_residue_and_clear(sess, out);
                } else if (kk_session_is_candidate_visible(sess->session)) {
                    kk_session_clear(sess->session);
                }
            }
            sess->alphanumeric = 0;
            kk_linux_share_input_mode(sess);
        } else if (out && sess->session &&
                   (kk_session_is_composing(sess->session) || kk_session_is_candidate_visible(sess->session))) {
            kk_linux_snapshot(sess, 1, out);
        }
        if (out) {
            out->handled = 1;
            out->state_changed = 1;
            free(out->tool_tip_text);
            out->tool_tip_text = strdup(kk_linux_pick_ui_lang(
                appearance.ui_language,
                "Caps Lock 已開啟，請按鍵盤 Caps Lock 鍵恢復中文輸入",
                "Caps Lock 已开启，请按键盘 Caps Lock 键恢复中文输入",
                "Caps Lock is ON - press Caps Lock on your keyboard to resume Chinese input"));
        }
        return;
    }
    kk_linux_toggle_alphanumeric(sess, out);
}

void kk_linux_toggle_alphanumeric(KkLinuxSession *sess, KkSnapshot *out) {
    if (out) {
        kk_snapshot_free(out);
        kk_snapshot_init(out);
    }
    if (!sess || !sess->runtime) return;
    KkAppearance appearance;
    kk_linux_get_appearance(sess, &appearance);
    if (appearance.caps_lock_alphanumeric) {
        return;
    }
    cancel_shift_tap(sess);
    if (out) {
        if (kk_session_is_composing(sess->session)) {
            flush_residue_and_clear(sess, out);
        } else if (kk_session_is_candidate_visible(sess->session)) {
            kk_session_clear(sess->session);
        }
        out->handled = 1;
        out->state_changed = 1;
    }
    sess->alphanumeric = !sess->alphanumeric;
    kk_linux_share_input_mode(sess);
    if (out) toast_alpha(sess, out);
}

void kk_linux_toggle_full_width(KkLinuxSession *sess) {
    sess->full_width = !sess->full_width;
    kk_linux_share_input_mode(sess);
}

void kk_linux_toggle_full_width_toast(KkLinuxSession *sess, KkSnapshot *out) {
    cancel_shift_tap(sess);
    if (out) {
        kk_snapshot_free(out);
        kk_snapshot_init(out);
        dismiss_associated_into(sess, out);
        kk_linux_snapshot(sess, 1, out);
    }
    sess->full_width = !sess->full_width;
    kk_linux_share_input_mode(sess);
    if (out) {
        out->handled = 1;
        out->state_changed = 1;
        toast_width(sess, out);
    }
}

void kk_linux_toggle_sc_toast(KkLinuxSession *sess, KkSnapshot *out) {
    cancel_shift_tap(sess);
    if (out) {
        kk_snapshot_free(out);
        kk_snapshot_init(out);
        if (!dismiss_associated_into(sess, out)) {
            kk_linux_snapshot(sess, 1, out);
        }
    } else {
        KkSnapshot discarded;
        kk_snapshot_init(&discarded);
        dismiss_associated_into(sess, &discarded);
        kk_snapshot_free(&discarded);
    }
    kk_linux_toggle_sc(sess);
    if (out) {
        out->handled = 1;
        out->state_changed = 1;
        toast_simp(sess, out);
    }
}

int kk_linux_symbol_categories(KkLinuxSession *sess, KkSymbolCategory **out, int *count) {
    *out = NULL;
    *count = 0;
    KkBytes bytes = kk_runtime_symbol_categories(sess->runtime);
    if (!bytes.ptr || bytes.len < 4) {
        kk_bytes_free(bytes);
        return 0;
    }
    Wire w = { bytes.ptr, bytes.len, 0 };
    uint32_t n = 0;
    wire_u32(&w, &n);
    KkSymbolCategory *cats = (KkSymbolCategory *)calloc(n ? n : 1, sizeof(KkSymbolCategory));
    for (uint32_t i = 0; i < n; i++) {
        char *name = wire_str(&w);
        uint8_t buttons = 0;
        wire_u8(&w, &buttons);
        uint32_t items = 0;
        wire_u32(&w, &items);
        snprintf(cats[i].name, sizeof(cats[i].name), "%s", name);
        free(name);
        cats[i].is_button_list = buttons != 0;
        cats[i].count = items;
        cats[i].items = (char **)calloc(items ? items : 1, sizeof(char *));
        cats[i].labels = (char **)calloc(items ? items : 1, sizeof(char *));
        for (uint32_t j = 0; j < items; j++) {
            cats[i].items[j] = wire_str(&w);
            cats[i].labels[j] = wire_str(&w);
        }
    }
    kk_bytes_free(bytes);
    *out = cats;
    *count = (int)n;
    return (int)n;
}

void kk_linux_symbol_categories_free(KkSymbolCategory *cats, int count) {
    if (!cats) {
        return;
    }
    for (int i = 0; i < count; i++) {
        for (uint32_t j = 0; j < cats[i].count; j++) {
            free(cats[i].items[j]);
            free(cats[i].labels[j]);
        }
        free(cats[i].items);
        free(cats[i].labels);
    }
    free(cats);
}

void kk_linux_plist_path(KkLinuxSession *sess, const char *suffix, char *out, size_t out_len) {
    if (suffix && suffix[0]) {
        snprintf(out, out_len, "%s/com.keykeywin.KeyKey.%s.plist", sess->user_dir, suffix);
    } else {
        snprintf(out, out_len, "%s/com.keykeywin.KeyKey.plist", sess->user_dir);
    }
}

KkPlist *kk_linux_plist_open(KkLinuxSession *sess, const char *suffix) {
    char path[4200];
    kk_linux_plist_path(sess, suffix, path, sizeof(path));
    mkdir_p(sess->user_dir);
    return kk_plist_open((const uint8_t *)path, strlen(path), 1);
}

char *kk_linux_plist_get(KkPlist *plist, const char *key, const char *fallback) {
    if (!plist) {
        return strdup(fallback ? fallback : "");
    }
    KkBytes bytes = kk_plist_get_string(plist, (const uint8_t *)key, strlen(key));
    if (!bytes.ptr || bytes.len == 0) {
        kk_bytes_free(bytes);
        return strdup(fallback ? fallback : "");
    }
    return kk_bytes_to_cstr(bytes);
}

int kk_linux_plist_has(KkPlist *plist, const char *key) {
    if (!plist || !key) return 0;
    KkBytes bytes = kk_plist_get_string(plist, (const uint8_t *)key, strlen(key));
    int has = bytes.ptr != NULL;
    kk_bytes_free(bytes);
    return has;
}

char *kk_linux_plist_get_keep_empty(KkPlist *plist, const char *key, const char *fallback) {
    if (!kk_linux_plist_has(plist, key)) {
        return strdup(fallback ? fallback : "");
    }
    KkBytes bytes = kk_plist_get_string(plist, (const uint8_t *)key, strlen(key));
    if (!bytes.ptr) {
        return strdup("");
    }
    return kk_bytes_to_cstr(bytes);
}

int kk_linux_plist_keyboard_follow_cursor(KkPlist *plist) {
    /* KeyKey Preferences and the shared engine prefer KeyboardFormShouldFollowCursor. */
    char *canonical = kk_linux_plist_get(plist, "KeyboardFormShouldFollowCursor", NULL);
    if (canonical && canonical[0]) {
        int on = !strcasecmp(canonical, "true") || !strcmp(canonical, "1");
        free(canonical);
        return on;
    }
    free(canonical);
    return kk_linux_plist_get_bool(plist, "ShouldKeyboardFollowCursor", 1);
}

int kk_linux_plist_get_bool(KkPlist *plist, const char *key, int fallback) {
    char *v = kk_linux_plist_get(plist, key, NULL);
    int out = fallback;
    if (v && v[0]) {
        out = !strcasecmp(v, "true") || !strcmp(v, "1");
    }
    free(v);
    return out;
}

int kk_linux_plist_get_int(KkPlist *plist, const char *key, int fallback) {
    char *v = kk_linux_plist_get(plist, key, NULL);
    int out = fallback;
    if (v && v[0]) {
        out = atoi(v);
    }
    free(v);
    return out;
}

void kk_linux_plist_set(KkPlist *plist, const char *key, const char *value) {
    if (!plist || !key) {
        return;
    }
    const char *v = value ? value : "";
    kk_plist_set_string(plist, (const uint8_t *)key, strlen(key), (const uint8_t *)v, strlen(v));
}

void kk_linux_plist_set_bool(KkPlist *plist, const char *key, int value) {
    kk_linux_plist_set(plist, key, value ? "true" : "false");
}

void kk_linux_plist_remove(KkPlist *plist, const char *key) {
    if (!plist || !key) {
        return;
    }
    kk_plist_remove(plist, (const uint8_t *)key, strlen(key));
}

int kk_linux_plist_get_array(KkPlist *plist, const char *key, char ***out, int *count) {
    *out = NULL;
    *count = 0;
    if (!plist) {
        return 0;
    }
    KkBytes bytes = kk_plist_get_string_array(plist, (const uint8_t *)key, strlen(key));
    if (!bytes.ptr || bytes.len < 4) {
        kk_bytes_free(bytes);
        return 0;
    }
    Wire w = { bytes.ptr, bytes.len, 0 };
    uint32_t n = 0;
    wire_u32(&w, &n);
    char **vals = (char **)calloc(n ? n : 1, sizeof(char *));
    for (uint32_t i = 0; i < n; i++) {
        vals[i] = wire_str(&w);
    }
    kk_bytes_free(bytes);
    *out = vals;
    *count = (int)n;
    return (int)n;
}

void kk_linux_plist_set_array(KkPlist *plist, const char *key, char **vals, int count) {
    if (!plist || !key) {
        return;
    }
    size_t cap = 4;
    for (int i = 0; i < count; i++) {
        cap += 4 + strlen(vals[i] ? vals[i] : "");
    }
    uint8_t *wire = (uint8_t *)malloc(cap);
    size_t pos = 0;
    uint32_t n = (uint32_t)count;
    wire[pos++] = (uint8_t)(n & 0xff);
    wire[pos++] = (uint8_t)((n >> 8) & 0xff);
    wire[pos++] = (uint8_t)((n >> 16) & 0xff);
    wire[pos++] = (uint8_t)((n >> 24) & 0xff);
    for (int i = 0; i < count; i++) {
        const char *s = vals[i] ? vals[i] : "";
        uint32_t len = (uint32_t)strlen(s);
        wire[pos++] = (uint8_t)(len & 0xff);
        wire[pos++] = (uint8_t)((len >> 8) & 0xff);
        wire[pos++] = (uint8_t)((len >> 16) & 0xff);
        wire[pos++] = (uint8_t)((len >> 24) & 0xff);
        memcpy(wire + pos, s, len);
        pos += len;
    }
    kk_plist_set_string_array(plist, (const uint8_t *)key, strlen(key), wire, pos);
    free(wire);
}

int kk_linux_plist_write(KkPlist *plist) {
    return plist ? kk_plist_write(plist) : 0;
}

void kk_linux_plist_close(KkPlist *plist) {
    if (plist) {
        kk_plist_destroy(plist);
    }
}

void kk_linux_string_list_free(char **vals, int count) {
    if (!vals) {
        return;
    }
    for (int i = 0; i < count; i++) {
        free(vals[i]);
    }
    free(vals);
}

static int phrase_is_sep(const char *p, size_t *width) {
    unsigned char c = (unsigned char)*p;
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == ',') {
        if (width) *width = 1;
        return 1;
    }
    /* KeyKey also splits phrase readings on the full-width comma. */
    if (c == 0xEF && (unsigned char)p[1] == 0xBC && (unsigned char)p[2] == 0x8C) {
        if (width) *width = 3;
        return 1;
    }
    return 0;
}

static int phrase_has_explicit_prefix(const char *s) {
    for (; s && *s; s++) {
        if (*s == ':') return 1;
        if ((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBC && (unsigned char)s[2] == 0x9A) return 1;
    }
    return 0;
}

static void phrase_trim_copy(const char *raw, char *out, size_t out_len) {
    const char *start;
    size_t n;
    if (!out || out_len == 0) return;
    out[0] = 0;
    if (!raw) return;
    start = raw;
    while (*start == ' ' || *start == '\t' || *start == '\n' || *start == '\r') start++;
    n = strlen(start);
    while (n > 0 && (start[n - 1] == ' ' || start[n - 1] == '\t' || start[n - 1] == '\n' || start[n - 1] == '\r')) n--;
    if (n >= out_len) n = out_len - 1;
    memcpy(out, start, n);
    out[n] = 0;
}

static void phrase_join_tokens(const char *raw, char *out, size_t out_len) {
    size_t used = 0;
    const char *p = raw ? raw : "";
    if (!out || out_len == 0) return;
    out[0] = 0;
    while (*p) {
        size_t width = 0;
        const char *start;
        size_t len;
        while (*p && phrase_is_sep(p, &width)) p += width;
        if (!*p) break;
        start = p;
        while (*p && !phrase_is_sep(p, &width)) p++;
        len = (size_t)(p - start);
        if (used && used + 1 < out_len) out[used++] = ',';
        if (used + len >= out_len) len = out_len - used - 1;
        memcpy(out + used, start, len);
        used += len;
        out[used] = 0;
    }
}

void kk_linux_normalize_phrase_add(const char *mode, const char *scheme, const char *raw, char *out, size_t out_len) {
    char trimmed[512];
    char tokens[512];
    char scheme_id[32];
    const char *use_mode = mode && mode[0] ? mode : "Cantonese";
    if (!out || out_len == 0) return;
    phrase_trim_copy(raw, trimmed, sizeof(trimmed));
    /* KeyKey keeps an explicit 拼: / 拼調: / scheme prefix instead of rewriting it. */
    if (phrase_has_explicit_prefix(trimmed)) {
        snprintf(out, out_len, "%s", trimmed);
        return;
    }
    phrase_join_tokens(trimmed, tokens, sizeof(tokens));
    if (!strcmp(use_mode, "Cantonese")) {
        snprintf(scheme_id, sizeof(scheme_id), "%s", scheme && scheme[0] ? scheme : "newyale");
        for (char *s = scheme_id; *s; s++) *s = (char)tolower((unsigned char)*s);
        snprintf(out, out_len, "%s:%s", scheme_id, tokens);
    } else if (!strcmp(use_mode, "Pinyin")) {
        snprintf(out, out_len, "pinyin:%s", tokens);
    } else {
        snprintf(out, out_len, "%s", tokens);
    }
}

void kk_linux_normalize_phrase_update(const char *old_reading, const char *scheme, const char *raw, char *out, size_t out_len) {
    char trimmed[512];
    char tokens[512];
    char scheme_id[32];
    if (!out || out_len == 0) return;
    phrase_trim_copy(raw, trimmed, sizeof(trimmed));
    if (phrase_has_explicit_prefix(trimmed)) {
        snprintf(out, out_len, "%s", trimmed);
        return;
    }
    phrase_join_tokens(trimmed, tokens, sizeof(tokens));
    if (old_reading && !strncmp(old_reading, "拼調:", strlen("拼調:"))) {
        snprintf(out, out_len, "拼調:%s", tokens);
    } else if (old_reading && !strncmp(old_reading, "拼:", strlen("拼:"))) {
        snprintf(out, out_len, "pinyin:%s", tokens);
    } else if (old_reading && !strncmp(old_reading, "粵", strlen("粵"))) {
        snprintf(scheme_id, sizeof(scheme_id), "%s", scheme && scheme[0] ? scheme : "newyale");
        for (char *s = scheme_id; *s; s++) *s = (char)tolower((unsigned char)*s);
        snprintf(out, out_len, "%s:%s", scheme_id, tokens);
    } else {
        snprintf(out, out_len, "%s", trimmed);
    }
}

void kk_linux_phrase_db_path(KkLinuxSession *sess, char *out, size_t out_len) {
    snprintf(out, out_len, "%s/OVIMMandarinPackage/SmartMandarinUserData.db", sess->user_dir);
    char dir[4200];
    snprintf(dir, sizeof(dir), "%s/OVIMMandarinPackage", sess->user_dir);
    mkdir_p(dir);
}

int kk_linux_phrase_count(KkLinuxSession *sess) {
    char path[4200];
    kk_linux_phrase_db_path(sess, path, sizeof(path));
    return kk_phrase_get_count((const uint8_t *)path, strlen(path));
}

int kk_linux_phrase_row(KkLinuxSession *sess, int index, char **phrase, char **reading) {
    char path[4200];
    kk_linux_phrase_db_path(sess, path, sizeof(path));
    KkBytes bytes = kk_phrase_get_row((const uint8_t *)path, strlen(path), index);
    if (!bytes.ptr || bytes.len < 8) {
        kk_bytes_free(bytes);
        return -1;
    }
    Wire w = { bytes.ptr, bytes.len, 0 };
    *phrase = wire_str(&w);
    *reading = wire_str(&w);
    kk_bytes_free(bytes);
    return 0;
}

int kk_linux_phrase_add(KkLinuxSession *sess, const char *phrase, const char *reading) {
    char path[4200];
    kk_linux_phrase_db_path(sess, path, sizeof(path));
    return kk_phrase_add_or_update(
        (const uint8_t *)path, strlen(path),
        (const uint8_t *)phrase, strlen(phrase),
        (const uint8_t *)reading, strlen(reading));
}

int kk_linux_phrase_delete(KkLinuxSession *sess, int index) {
    char path[4200];
    kk_linux_phrase_db_path(sess, path, sizeof(path));
    return kk_phrase_delete_row((const uint8_t *)path, strlen(path), index);
}

int kk_linux_phrase_delete_phrase(KkLinuxSession *sess, const char *phrase, const char *reading) {
    char path[4200];
    kk_linux_phrase_db_path(sess, path, sizeof(path));
    return kk_phrase_delete_phrase(
        (const uint8_t *)path, strlen(path),
        (const uint8_t *)phrase, strlen(phrase),
        (const uint8_t *)reading, strlen(reading));
}

int kk_linux_set_reverse_lookup(KkLinuxSession *sess, const char *identifier) {
    const char *id = identifier ? identifier : "";
    return kk_runtime_set_reverse_lookup(sess->runtime, (const uint8_t *)id, strlen(id));
}

char *kk_linux_active_reverse_lookup(KkLinuxSession *sess) {
    return kk_bytes_to_cstr(kk_runtime_active_reverse_lookup(sess->runtime));
}

typedef struct {
    char id[128];
    char fallback_name[128];
    char filename[256];
} RevCustomEntry;

int kk_linux_list_reverse_lookups(KkLinuxSession *sess, const char *ui_lang,
                                  KkReverseLookupOption **out) {
    static const struct {
        const char *key;
        const char *menu_hk, *menu_cn, *menu_en;
        const char *prefs_hk, *prefs_cn, *prefs_en;
    } builtins[] = {
        { "", "關閉反查", "关闭反查", "Off",
          "停用字根反查", "停用字根反查", "Disabled" },
        { "ReverseLookup-Generic-NewYale-cin",
          "新耶魯 (NewYale)", "新耶鲁 (NewYale)", "NewYale Cantonese",
          "反查新耶魯 (NewYale)", "反查新耶鲁 (NewYale)", "Reverse Lookup: NewYale Cantonese" },
        { "ReverseLookup-Cantonese-Yale",
          "粵語耶魯拼音 (Yale)", "粤语耶鲁拼音 (Yale)", "Cantonese Yale",
          "反查粵語耶魯拼音 (Yale)", "反查粤语耶鲁拼音 (Yale)", "Reverse Lookup: Cantonese Yale" },
        { "ReverseLookup-Cantonese-SidneyLau",
          "劉錫祥拼音 (Sidney Lau)", "刘锡祥拼音 (Sidney Lau)", "Sidney Lau",
          "反查劉錫祥拼音 (Sidney Lau)", "反查刘锡祥拼音 (Sidney Lau)", "Reverse Lookup: Sidney Lau" },
        { "ReverseLookup-Cantonese-EduHK",
          "教育學院拼音 (EduHK)", "教育学院拼音 (EduHK)", "EduHK / ILE",
          "反查教育學院拼音 (EduHK)", "反查教育学院拼音 (EduHK)", "Reverse Lookup: EduHK / ILE" },
        { "ReverseLookup-Generic-Relaxhk-cin",
          "鬆馳耶魯 (RelaxHK)", "松驰耶鲁 (RelaxHK)", "RelaxHK Cantonese",
          "反查鬆馳耶魯 (RelaxHK)", "反查松驰耶鲁 (RelaxHK)", "Reverse Lookup: RelaxHK Cantonese" },
        { "ReverseLookup-Generic-cj-cin",
          "倉頡三代", "仓颉三代", "Cangjie 3",
          "反查倉頡三代", "反查仓颉三代", "Reverse Lookup: Cangjie 3" },
        { "ReverseLookup-Generic-cj5-hk-cin",
          "倉頡五代（香港）", "仓颉五代（香港）", "Cangjie 5 (HK)",
          "反查倉頡五代（香港）", "反查仓颉五代（香港）", "Reverse Lookup: Cangjie 5 (HK)" },
        { "ReverseLookup-Generic-stroke5-cin",
          "五筆畫", "五笔画", "5-Stroke",
          "反查五筆畫", "反查五笔画", "Reverse Lookup: 5-Stroke" },
        { "ReverseLookup-Mandarin-bpmf-cin",
          "注音讀音", "注音读音", "Bopomofo",
          "反查注音讀音", "反查注音读音", "Reverse Lookup: Bopomofo" },
        { "ReverseLookup-Mandarin-bpmf-cin-HanyuPinyin",
          "漢語拼音", "汉语拼音", "Hanyu Pinyin",
          "反查漢語拼音", "反查汉语拼音", "Reverse Lookup: Hanyu Pinyin" },
        { "ReverseLookup-Cantonese-Jyutping",
          "粵語粵拼 (Jyutping)", "粤语粤拼 (Jyutping)", "Cantonese Jyutping",
          "反查粵語粵拼 (Jyutping)", "反查粤语粤拼 (Jyutping)", "Reverse Lookup: Cantonese Jyutping" },
    };
    const int builtin_n = (int)(sizeof(builtins) / sizeof(builtins[0]));
    if (out) *out = NULL;
    if (!out) return 0;

    char lang_buf[16] = "zh-HK";
    if (ui_lang && ui_lang[0]) {
        snprintf(lang_buf, sizeof(lang_buf), "%s", ui_lang);
    } else if (sess && sess->runtime) {
        KkAppearance appearance;
        if (kk_linux_get_appearance(sess, &appearance) == 0 && appearance.ui_language[0]) {
            snprintf(lang_buf, sizeof(lang_buf), "%s", appearance.ui_language);
        }
    }

    RevCustomEntry *customs = NULL;
    int custom_n = 0;
    int custom_cap = 0;
    if (sess && sess->runtime) {
        KkImInfo *ims = NULL;
        int im_n = kk_linux_list_ims_all(sess, 1, &ims);
        for (int i = 0; i < im_n; i++) {
            const char *id = ims[i].identifier;
            if (strncmp(id, "Generic-", 8) != 0 || kk_linux_is_builtin_generic_module(id)) {
                continue;
            }
            if (custom_n >= custom_cap) {
                int next = custom_cap ? custom_cap * 2 : 8;
                RevCustomEntry *grown = (RevCustomEntry *)realloc(customs, (size_t)next * sizeof(RevCustomEntry));
                if (!grown) break;
                customs = grown;
                custom_cap = next;
            }
            memset(&customs[custom_n], 0, sizeof(customs[custom_n]));
            snprintf(customs[custom_n].id, sizeof(customs[custom_n].id), "%s", id);
            snprintf(customs[custom_n].fallback_name, sizeof(customs[custom_n].fallback_name), "%s", ims[i].localized_name);
            char path_buf[4400];
            if (!find_generic_cin_path(sess, id, path_buf, sizeof(path_buf),
                                       customs[custom_n].filename, sizeof(customs[custom_n].filename)) ||
                !customs[custom_n].filename[0]) {
                snprintf(customs[custom_n].filename, sizeof(customs[custom_n].filename), "%s.cin", id + 8);
            }
            custom_n++;
        }
        kk_linux_ims_free(ims);
        for (int i = 0; i < custom_n; i++) {
            for (int j = i + 1; j < custom_n; j++) {
                int cmp = strcasecmp(customs[j].filename, customs[i].filename);
                if (cmp < 0 || (cmp == 0 && strcmp(customs[j].id, customs[i].id) < 0)) {
                    RevCustomEntry tmp = customs[i];
                    customs[i] = customs[j];
                    customs[j] = tmp;
                }
            }
        }
    }

    int total = builtin_n + custom_n;
    KkReverseLookupOption *opts = (KkReverseLookupOption *)calloc((size_t)total, sizeof(KkReverseLookupOption));
    if (!opts) {
        free(customs);
        return 0;
    }
    for (int i = 0; i < builtin_n; i++) {
        snprintf(opts[i].key, sizeof(opts[i].key), "%s", builtins[i].key);
        snprintf(opts[i].menu_label, sizeof(opts[i].menu_label), "%s",
                 kk_linux_pick_ui_lang(lang_buf, builtins[i].menu_hk, builtins[i].menu_cn, builtins[i].menu_en));
        snprintf(opts[i].prefs_label, sizeof(opts[i].prefs_label), "%s",
                 kk_linux_pick_ui_lang(lang_buf, builtins[i].prefs_hk, builtins[i].prefs_cn, builtins[i].prefs_en));
    }
    const char *prefix = kk_linux_pick_ui_lang(lang_buf, "反查：", "反查：", "Reverse Lookup: ");
    for (int i = 0; i < custom_n; i++) {
        KkReverseLookupOption *opt = &opts[builtin_n + i];
        char disp[160] = {0};
        if (!kk_linux_custom_cin_localized_name(sess, customs[i].id, lang_buf, disp, sizeof(disp))) {
            kk_linux_localize_im_name(customs[i].id, customs[i].fallback_name, lang_buf, disp, sizeof(disp));
        }
        snprintf(opt->key, sizeof(opt->key), "ReverseLookup-%s", customs[i].id);
        snprintf(opt->menu_label, sizeof(opt->menu_label), "%s", disp);
        snprintf(opt->prefs_label, sizeof(opt->prefs_label), "%s%s", prefix, disp);
    }
    free(customs);
    *out = opts;
    return total;
}

void kk_linux_reverse_lookups_free(KkReverseLookupOption *opts) {
    free(opts);
}

int kk_linux_reverse_lookup_matches(const char *active_rev, const char *opt_key) {
    if (!opt_key || !opt_key[0]) {
        return (!active_rev || !active_rev[0]) ? 1 : 0;
    }
    if (!active_rev || !active_rev[0]) {
        return 0;
    }
    if (!strcmp(active_rev, opt_key)) {
        return 1;
    }
    if (strncmp(opt_key, "ReverseLookup-", 14) == 0 && !strcmp(active_rev, opt_key + 14)) {
        return 1;
    }
    return 0;
}

int kk_linux_phrase_import(KkLinuxSession *sess, const char *path) {
    char db[4200];
    kk_linux_phrase_db_path(sess, db, sizeof(db));
    return kk_phrase_import_file((const uint8_t *)db, strlen(db), (const uint8_t *)path, strlen(path));
}

int kk_linux_phrase_export(KkLinuxSession *sess, const char *path) {
    char db[4200];
    kk_linux_phrase_db_path(sess, db, sizeof(db));
    return kk_phrase_export_file((const uint8_t *)db, strlen(db), (const uint8_t *)path, strlen(path));
}

char *kk_linux_phrase_reading_for_char(KkLinuxSession *sess, const char *ch) {
    char sys[4200];
    snprintf(sys, sizeof(sys), "%s/Databases/KeyKey.db", sess->data_dir);
    return kk_bytes_to_cstr(kk_phrase_get_readings_for_char(
        (const uint8_t *)sys, strlen(sys),
        (const uint8_t *)ch, strlen(ch)));
}

int kk_linux_exclusion_count(KkLinuxSession *sess) {
    char path[4200];
    kk_linux_phrase_db_path(sess, path, sizeof(path));
    return kk_phrase_get_exclusion_count((const uint8_t *)path, strlen(path));
}

int kk_linux_exclusion_row(KkLinuxSession *sess, int index, char **phrase, char **reading) {
    char path[4200];
    kk_linux_phrase_db_path(sess, path, sizeof(path));
    KkBytes bytes = kk_phrase_get_exclusion_row((const uint8_t *)path, strlen(path), index);
    if (!bytes.ptr || bytes.len < 8) {
        kk_bytes_free(bytes);
        return -1;
    }
    Wire w = { bytes.ptr, bytes.len, 0 };
    *phrase = wire_str(&w);
    *reading = wire_str(&w);
    kk_bytes_free(bytes);
    return 0;
}

int kk_linux_exclusion_add(KkLinuxSession *sess, const char *phrase, const char *reading) {
    char path[4200];
    kk_linux_phrase_db_path(sess, path, sizeof(path));
    return kk_phrase_add_exclusion(
        (const uint8_t *)path, strlen(path),
        (const uint8_t *)phrase, strlen(phrase),
        (const uint8_t *)reading, strlen(reading));
}

int kk_linux_exclusion_remove(KkLinuxSession *sess, const char *phrase, const char *reading) {
    char path[4200];
    kk_linux_phrase_db_path(sess, path, sizeof(path));
    return kk_phrase_remove_exclusion(
        (const uint8_t *)path, strlen(path),
        (const uint8_t *)phrase, strlen(phrase),
        (const uint8_t *)reading, strlen(reading));
}

void kk_linux_on_global_click(KkLinuxSession *sess, KkSnapshot *out) {
    if (out) {
        kk_snapshot_free(out);
        kk_snapshot_init(out);
    }
    if (!sess) return;
    kk_linux_reset_shift_hold(sess);
    if (!sess->session) return;
    kk_session_note_passthrough_key(sess->session, KK_KEY_ESC, 0);
    if (!kk_session_is_composing(sess->session) && kk_session_is_candidate_visible(sess->session)) {
        kk_session_clear(sess->session);
        if (out) {
            kk_linux_snapshot(sess, 0, out);
            out->state_changed = 1;
        }
    }
}

void kk_linux_focus_out(KkLinuxSession *sess, KkSnapshot *out) {
    if (out) {
        kk_snapshot_free(out);
        kk_snapshot_init(out);
    }
    if (!sess || !sess->session || !sess->runtime) return;
    kk_linux_reset_shift_hold(sess);
    kk_session_note_passthrough_key(sess->session, KK_KEY_ESC, 0);
    if (kk_session_is_composing(sess->session)) {
        flush_residue_and_clear(sess, out);
    } else if (kk_session_is_candidate_visible(sess->session)) {
        kk_session_clear(sess->session);
    }
    kk_session_deactivate(sess->session, sess->runtime);
    kk_linux_share_input_mode(sess);
    if (out) out->state_changed = 1;
}

typedef struct {
    int valid;
    char user_dir[4096];
    int alphanumeric;
    int full_width;
} SharedModeEntry;

#define SHARED_MODE_SLOTS 16
static pthread_mutex_t g_shared_mode_lock = PTHREAD_MUTEX_INITIALIZER;
static SharedModeEntry g_shared_modes[SHARED_MODE_SLOTS];
static int g_shared_mode_next = 0;

static void canonical_user_dir(const char *dir, char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    out[0] = '\0';
    if (!dir || !dir[0]) return;
    char resolved[4096];
    if (realpath(dir, resolved)) {
        snprintf(out, out_len, "%s", resolved);
    } else {
        snprintf(out, out_len, "%s", dir);
    }
    size_t n = strlen(out);
    while (n > 1 && out[n - 1] == '/') out[--n] = '\0';
}

void kk_linux_share_input_mode(KkLinuxSession *sess) {
    if (!sess || !sess->user_dir[0]) return;
    char key[4096];
    canonical_user_dir(sess->user_dir, key, sizeof(key));
    pthread_mutex_lock(&g_shared_mode_lock);
    int slot = -1;
    for (int i = 0; i < SHARED_MODE_SLOTS; i++) {
        if (g_shared_modes[i].valid && !strcmp(g_shared_modes[i].user_dir, key)) {
            slot = i;
            break;
        }
        if (slot < 0 && !g_shared_modes[i].valid) {
            slot = i;
        }
    }
    if (slot < 0) {
        slot = g_shared_mode_next % SHARED_MODE_SLOTS;
        g_shared_mode_next = (g_shared_mode_next + 1) % SHARED_MODE_SLOTS;
    }
    g_shared_modes[slot].valid = 1;
    snprintf(g_shared_modes[slot].user_dir, sizeof(g_shared_modes[slot].user_dir), "%s", key);
    g_shared_modes[slot].alphanumeric = sess->alphanumeric;
    g_shared_modes[slot].full_width = sess->full_width;
    pthread_mutex_unlock(&g_shared_mode_lock);
}

void kk_linux_adopt_shared_input_mode(KkLinuxSession *sess) {
    if (!sess || !sess->user_dir[0]) return;
    char key[4096];
    canonical_user_dir(sess->user_dir, key, sizeof(key));
    int found = 0;
    int shared_alpha = 0;
    int shared_fw = 0;
    pthread_mutex_lock(&g_shared_mode_lock);
    for (int i = 0; i < SHARED_MODE_SLOTS; i++) {
        if (g_shared_modes[i].valid && !strcmp(g_shared_modes[i].user_dir, key)) {
            found = 1;
            shared_alpha = g_shared_modes[i].alphanumeric;
            shared_fw = g_shared_modes[i].full_width;
            break;
        }
    }
    pthread_mutex_unlock(&g_shared_mode_lock);
    if (!found) return;
    sess->full_width = shared_fw;
    if (shared_alpha && sess->session &&
        (kk_session_is_composing(sess->session) || kk_session_is_candidate_visible(sess->session))) {
        kk_session_clear(sess->session);
    }
    sess->alphanumeric = shared_alpha;
}

char *kk_linux_residue_text(KkLinuxSession *sess) {
    if (!sess || !sess->session || !sess->runtime) {
        return strdup("");
    }
    return kk_bytes_to_cstr(kk_session_residue_text(sess->session, sess->runtime));
}

void kk_linux_commit_composition(KkLinuxSession *sess, KkSnapshot *out) {
    if (out) {
        kk_snapshot_free(out);
        kk_snapshot_init(out);
    }
    if (!sess || !sess->session || !sess->runtime) return;
    kk_linux_reset_shift_hold(sess);
    kk_session_note_passthrough_key(sess->session, KK_KEY_ESC, 0);
    if (kk_session_is_composing(sess->session)) {
        flush_residue_and_clear(sess, out);
    } else if (kk_session_is_candidate_visible(sess->session)) {
        kk_session_clear(sess->session);
    }
    if (out) out->state_changed = 1;
}

static const char *skip_ws(const char *s) {
    while (s && (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r')) s++;
    return s ? s : "";
}

static int token_eq_ci(const char *a, size_t n, const char *want) {
    size_t i = 0;
    for (; i < n && want[i]; i++) {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)want[i])) return 0;
    }
    return i == n && want[i] == 0;
}

int kk_linux_parse_candidate_color(const char *raw, unsigned *r, unsigned *g, unsigned *b) {
    if (!raw || !r || !g || !b) return 0;
    raw = skip_ws(raw);
    if (!raw[0]) return 0;

    const char *tok[4] = {0};
    size_t tlen[4] = {0};
    int ntok = 0;
    const char *p = raw;
    while (*p && ntok < 4) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        tok[ntok] = p;
        while (*p && *p != ' ' && *p != '\t') p++;
        tlen[ntok] = (size_t)(p - tok[ntok]);
        ntok++;
    }
    if (ntok == 2 && token_eq_ci(tok[0], tlen[0], "Color")) {
        char num[32];
        if (tlen[1] >= sizeof(num)) return 0;
        memcpy(num, tok[1], tlen[1]);
        num[tlen[1]] = 0;
        char *end = NULL;
        long long signed_val = strtoll(num, &end, 10);
        if (end && !*end && signed_val >= -2147483648LL && signed_val <= 4294967295LL) {
            uint32_t argb = (uint32_t)signed_val;
            *r = (argb >> 16) & 0xFFu;
            *g = (argb >> 8) & 0xFFu;
            *b = argb & 0xFFu;
            return 1;
        }
        return 0;
    }
    if (ntok == 4 && token_eq_ci(tok[0], tlen[0], "Color")) {
        unsigned vals[3] = {0, 0, 0};
        for (int i = 0; i < 3; i++) {
            if (tlen[i + 1] == 0 || tlen[i + 1] > 3) return 0;
            for (size_t j = 0; j < tlen[i + 1]; j++) {
                if (!isdigit((unsigned char)tok[i + 1][j])) return 0;
            }
            char num[8];
            memcpy(num, tok[i + 1], tlen[i + 1]);
            num[tlen[i + 1]] = 0;
            vals[i] = (unsigned)atoi(num);
            if (vals[i] > 255) return 0;
        }
        *r = vals[0];
        *g = vals[1];
        *b = vals[2];
        return 1;
    }

    char compact[96];
    size_t n = 0;
    for (const char *q = raw; *q && n + 1 < sizeof(compact); q++) {
        if (*q != ' ' && *q != '\t') compact[n++] = *q;
    }
    compact[n] = 0;
    if (!compact[0]) return 0;
    if (!strcasecmp(compact, "default") || !strcasecmp(compact, "auto") || !strcasecmp(compact, "themedefault")) {
        return 0;
    }
    if (!strcasecmp(compact, "purple")) { *r = 128; *g = 0; *b = 128; return 1; }
    if (!strcasecmp(compact, "blue")) { *r = 37; *g = 99; *b = 235; return 1; }
    if (!strcasecmp(compact, "green")) { *r = 22; *g = 163; *b = 74; return 1; }
    if (!strcasecmp(compact, "red")) { *r = 220; *g = 38; *b = 38; return 1; }
    if (!strcasecmp(compact, "orange")) { *r = 234; *g = 88; *b = 12; return 1; }
    if (!strcasecmp(compact, "yellow")) { *r = 202; *g = 138; *b = 4; return 1; }
    if (!strcasecmp(compact, "black")) { *r = 24; *g = 24; *b = 28; return 1; }
    if (!strcasecmp(compact, "darkgray") || !strcasecmp(compact, "darkgrey")) { *r = 51; *g = 51; *b = 58; return 1; }
    if (!strcasecmp(compact, "lightgray") || !strcasecmp(compact, "lightgrey")) { *r = 226; *g = 232; *b = 240; return 1; }
    if (!strcasecmp(compact, "gray") || !strcasecmp(compact, "grey")) { *r = 82; *g = 84; *b = 92; return 1; }
    if (!strcasecmp(compact, "white")) { *r = 252; *g = 252; *b = 254; return 1; }
    if (compact[0] == '#' && strlen(compact) == 4 &&
        isxdigit((unsigned char)compact[1]) && isxdigit((unsigned char)compact[2]) &&
        isxdigit((unsigned char)compact[3])) {
        unsigned v = 0;
        sscanf(compact + 1, "%x", &v);
        *r = ((v >> 8) & 0xF) * 17;
        *g = ((v >> 4) & 0xF) * 17;
        *b = (v & 0xF) * 17;
        return 1;
    }
    const char *hex = compact[0] == '#' ? compact + 1 : compact;
    if (strlen(hex) == 6 && sscanf(hex, "%02x%02x%02x", r, g, b) == 3) return 1;
    return 0;
}

void kk_linux_normalize_candidate_color(const char *raw, char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    out[0] = 0;
    if (!raw) return;
    raw = skip_ws(raw);
    if (!raw[0]) return;

    char compact[96];
    size_t n = 0;
    for (const char *q = raw; *q && n + 1 < sizeof(compact); q++) {
        if (*q != ' ' && *q != '\t') compact[n++] = (char)tolower((unsigned char)*q);
    }
    compact[n] = 0;
    if (!compact[0] || !strcmp(compact, "default") || !strcmp(compact, "auto") || !strcmp(compact, "themedefault")) {
        return;
    }
    const char *named = NULL;
    if (!strcmp(compact, "purple")) named = "Purple";
    else if (!strcmp(compact, "blue")) named = "Blue";
    else if (!strcmp(compact, "green")) named = "Green";
    else if (!strcmp(compact, "red")) named = "Red";
    else if (!strcmp(compact, "orange")) named = "Orange";
    else if (!strcmp(compact, "yellow")) named = "Yellow";
    else if (!strcmp(compact, "black")) named = "Black";
    else if (!strcmp(compact, "darkgray") || !strcmp(compact, "darkgrey")) named = "DarkGray";
    else if (!strcmp(compact, "lightgray") || !strcmp(compact, "lightgrey")) named = "LightGray";
    else if (!strcmp(compact, "white")) named = "White";
    if (named) {
        snprintf(out, out_len, "%s", named);
        return;
    }
    unsigned r = 0, g = 0, b = 0;
    if (kk_linux_parse_candidate_color(raw, &r, &g, &b)) {
        snprintf(out, out_len, "#%02X%02X%02X", r, g, b);
    }
}

uint32_t kk_linux_utf16_to_chars(const char *utf8, uint32_t utf16_off) {
    if (!utf8 || !utf8[0] || utf16_off == 0) return 0;
    uint32_t chars = 0;
    uint32_t units = 0;
    const unsigned char *p = (const unsigned char *)utf8;
    while (*p && units < utf16_off) {
        uint32_t cp = 0;
        int len = 1;
        if (*p < 0x80) {
            cp = *p;
            len = 1;
        } else if ((*p & 0xE0) == 0xC0 && p[1]) {
            cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F);
            len = 2;
        } else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) {
            cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
            len = 3;
        } else if ((*p & 0xF8) == 0xF0 && p[1] && p[2] && p[3]) {
            cp = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
            len = 4;
        }
        units += (cp >= 0x10000) ? 2 : 1;
        chars++;
        p += len;
    }
    return chars;
}
