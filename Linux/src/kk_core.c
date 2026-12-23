/* Shared KeyKey Linux session, path, snapshot, and key-handling logic. */
#include "keykey_linux.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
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
    ST_CTRL = 1 << 2,
    ST_ALT = 1 << 3,
    ST_SUPER = 1 << 26,
    ST_RELEASE = 1 << 30
};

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
    if (snap->candidates) {
        for (uint32_t i = 0; i < snap->candidate_count; i++) {
            free(snap->candidates[i]);
        }
        free(snap->candidates);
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
    for (uint32_t i = 0; i < n; i++) {
        uint32_t a = 0, c = 0;
        if (!wire_u32(&w, &a) || !wire_u32(&w, &c)) goto done;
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
    uint32_t r0 = 0, r1 = 0;
    if (!wire_u32(&w, &r0) || !wire_u32(&w, &r1)) goto done;
    if (!wire_u8(&w, &b)) goto done;
    free(out->candidate_header);
    out->candidate_header = wire_str(&w);
done:
    kk_bytes_free(bytes);
    return 1;
}

int kk_resolve_data_dir(char *out, size_t out_len) {
    const char *env = getenv("KEYKEY_DATA_DIR");
    if (!env || !env[0]) {
        env = getenv("KEYKEYWIN_DATA_DIR");
    }
    if (env && env[0] && dir_has_lexicon(env)) {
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

int kk_resolve_user_dir(char *out, size_t out_len) {
    const char *env = getenv("KEYKEY_USER_DIR");
    if (!env || !env[0]) {
        env = getenv("KEYKEYWIN_USER_DIR");
    }
    if (env && env[0]) {
        snprintf(out, out_len, "%s", env);
        mkdir_p(out);
        return 0;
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
    mkdir_p(out);
    return 0;
}

int kk_linux_session_open(KkLinuxSession *sess, const char *data_dir, const char *user_dir) {
    memset(sess, 0, sizeof(*sess));
    if (data_dir && data_dir[0]) {
        snprintf(sess->data_dir, sizeof(sess->data_dir), "%s", data_dir);
    } else if (kk_resolve_data_dir(sess->data_dir, sizeof(sess->data_dir)) != 0) {
        return -1;
    }
    if (user_dir && user_dir[0]) {
        snprintf(sess->user_dir, sizeof(sess->user_dir), "%s", user_dir);
        mkdir_p(sess->user_dir);
    } else {
        kk_resolve_user_dir(sess->user_dir, sizeof(sess->user_dir));
    }

    KkBytes err = {0};
    const char *locale = "zh_HK";
    sess->runtime = kk_runtime_create(
        (const uint8_t *)sess->data_dir, strlen(sess->data_dir),
        (const uint8_t *)sess->user_dir, strlen(sess->user_dir),
        (const uint8_t *)locale, strlen(locale),
        &err);
    if (!sess->runtime) {
        char *msg = kk_bytes_to_cstr(err);
        fprintf(stderr, "KeyKey runtime failed: %s\n", msg);
        free(msg);
        return -1;
    }
    sess->session = kk_session_create();
    kk_session_activate(sess->session, sess->runtime);
    return 0;
}

void kk_linux_session_close(KkLinuxSession *sess) {
    if (!sess) {
        return;
    }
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

static uint32_t ov_mods(uint32_t state) {
    uint32_t mods = 0;
    if (state & ST_SHIFT) mods |= KK_MOD_SHIFT;
    if (state & ST_CTRL) mods |= KK_MOD_CTRL;
    if (state & ST_ALT) mods |= KK_MOD_ALT_OPT;
    return mods;
}

static int translate_key(uint32_t keyval, uint32_t state, uint32_t *ov_key, uint32_t *mods, uint8_t *printable) {
    *mods = ov_mods(state);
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
        case XK_TAB: *ov_key = KK_KEY_TAB; return 1;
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
    for (const unsigned char *p = (const unsigned char *)in; *p && o + 4 < out_len; p++) {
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

void kk_linux_handle_key(KkLinuxSession *sess,
                         uint32_t keyval,
                         uint32_t state,
                         int is_release,
                         KkSnapshot *out) {
    kk_snapshot_free(out);
    kk_snapshot_init(out);
    if (!sess || !sess->session || !sess->runtime || is_release || is_modifier_key(keyval)) {
        return;
    }

    int shift = (state & ST_SHIFT) != 0;
    int ctrl = (state & ST_CTRL) != 0;
    int alt = (state & ST_ALT) != 0;
    int super = (state & ST_SUPER) != 0;
    if (super) {
        return;
    }

    int composing = kk_session_is_composing(sess->session) || kk_session_is_candidate_visible(sess->session);

    if (keyval == ' ' && shift && !ctrl && !alt) {
        if (composing) {
            out->handled = 1;
            return;
        }
        sess->full_width = !sess->full_width;
        out->handled = 1;
        out->state_changed = 1;
        return;
    }

    if ((keyval == '\\' || keyval == '|') && ctrl && !alt) {
        char *name = kk_bytes_to_cstr(kk_runtime_cycle_next_im(sess->runtime));
        free(name);
        kk_snapshot_decode(kk_session_snapshot(sess->session, sess->runtime, 1), out);
        out->handled = 1;
        out->state_changed = 1;
        return;
    }

    if (keyval == ',' && ctrl && alt) {
        out->handled = 1;
        out->open_punctuation_keyboard = 1;
        return;
    }
    if (keyval == '.' && ctrl && alt) {
        out->handled = 1;
        out->open_symbol_window = 1;
        return;
    }

    if (sess->alphanumeric && !composing) {
        if (sess->full_width && !ctrl && !alt) {
            if (keyval == ' ') {
                free(out->committed_text);
                out->committed_text = strdup("\xE3\x80\x80");
                out->handled = 1;
                return;
            }
            if (keyval >= 0x21 && keyval <= 0x7e) {
                char ascii[2] = { (char)keyval, 0 };
                char fw[8];
                to_fullwidth_ascii(ascii, fw, sizeof(fw));
                free(out->committed_text);
                out->committed_text = strdup(fw);
                out->handled = 1;
                return;
            }
        }
        return;
    }

    if (!composing && !ctrl && !alt && keyval == ' ' && sess->full_width) {
        free(out->committed_text);
        out->committed_text = strdup("\xE3\x80\x80");
        out->handled = 1;
        return;
    }

    uint32_t ov_key = 0, mods = 0;
    uint8_t printable = 0;
    if (!translate_key(keyval, state, &ov_key, &mods, &printable)) {
        return;
    }

    kk_snapshot_decode(
        kk_session_handle_key(sess->session, sess->runtime, ov_key, mods, NULL, 0),
        out);

    if (!out->handled && sess->full_width && !ctrl && !alt && printable) {
        char ascii[2] = { (char)printable, 0 };
        char fw[8];
        to_fullwidth_ascii(ascii, fw, sizeof(fw));
        free(out->committed_text);
        out->committed_text = strdup(fw);
        out->handled = 1;
        out->state_changed = 1;
    } else if (sess->full_width && out->committed_text && out->committed_text[0]) {
        char fw[1024];
        to_fullwidth_ascii(out->committed_text, fw, sizeof(fw));
        free(out->committed_text);
        out->committed_text = strdup(fw);
    }
}

int kk_linux_available_ims(KkLinuxSession *sess, KkImInfo *out, int max_out) {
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
        if (!suppressed) {
            snprintf(out[n].identifier, sizeof(out[n].identifier), "%s", id);
            snprintf(out[n].localized_name, sizeof(out[n].localized_name), "%s", name);
            out[n].suppressed = 0;
            n++;
        }
        free(id);
        free(name);
    }
    kk_bytes_free(bytes);
    return n;
}

int kk_linux_set_primary_im(KkLinuxSession *sess, const char *identifier) {
    return kk_runtime_set_primary_im(sess->runtime, (const uint8_t *)identifier, strlen(identifier));
}

char *kk_linux_primary_im_localized(KkLinuxSession *sess) {
    return kk_bytes_to_cstr(kk_runtime_primary_im_localized(sess->runtime));
}

int kk_linux_cycle_im(KkLinuxSession *sess) {
    char *name = kk_bytes_to_cstr(kk_runtime_cycle_next_im(sess->runtime));
    int ok = name && name[0];
    free(name);
    return ok;
}

int kk_linux_import_cin(KkLinuxSession *sess, const char *path, char *err, size_t err_len) {
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    if (!strstr(base, ".cin") && !strstr(base, ".CIN")) {
        snprintf(err, err_len, "請選擇 .cin 碼表檔案");
        return -1;
    }
    char dest_dir[4200];
    snprintf(dest_dir, sizeof(dest_dir), "%s/DataTables/Generic", sess->user_dir);
    mkdir_p(dest_dir);
    char dest[4400];
    snprintf(dest, sizeof(dest), "%s/%s", dest_dir, base);

    FILE *in = fopen(path, "rb");
    if (!in) {
        snprintf(err, err_len, "無法讀取 %s", path);
        return -1;
    }
    FILE *out = fopen(dest, "wb");
    if (!out) {
        fclose(in);
        snprintf(err, err_len, "無法寫入 %s", dest);
        return -1;
    }
    char buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        fwrite(buf, 1, n, out);
    }
    fclose(in);
    fclose(out);
    kk_runtime_check_reload(sess->runtime, 1, 1);
    return 0;
}
