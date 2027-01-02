/* KeyKey IBus engine for Ubuntu. Offline; talks only to the local IBus daemon. */
#include "keykey_linux.h"
#include "keykey_ui.h"

#include <gtk/gtk.h>
#include <ibus.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/extensions/XInput2.h>
#include <glib-unix.h>
#include <unistd.h>
#include <stdio.h>
#include <pthread.h>
#include <fcntl.h>
#include <time.h>

#define KEYKEY_TYPE_ENGINE (keykey_engine_get_type())

typedef struct _KeyKeyEngine {
    IBusEngine parent;
    KkLinuxSession sess;
    KkUiHost *ui;
    GFileMonitor *reload_monitor;
    IBusPropList *prop_list;
    char prop_ui_lang[16];
    char prop_primary_im[160];
    char *prop_custom_sig;
    int ready;
    int secure;
    /* GTK/IBus commits or clears a visible preedit on the departing client.
     * Engine CommitText after that lands in the newly focused field. */
    int client_handles_focus_preedit;
    int preedit_hold;
    int residue_staged;
    int reload_deferred;
} KeyKeyEngine;

typedef struct _KeyKeyEngineClass {
    IBusEngineClass parent;
} KeyKeyEngineClass;

G_DEFINE_TYPE(KeyKeyEngine, keykey_engine, IBUS_TYPE_ENGINE)

static IBusBus *g_bus = NULL;
static KeyKeyEngine *g_active = NULL;

/* IBus shares one engine object across clients. CommitText during FocusOut can
 * land in the next field, or nowhere. Watch the focused X window on a private
 * connection and flush KeyKey residue while the original client is still bound. */
static Display *g_watch_dpy = NULL;
static Window g_watch_win = 0;
static Window g_watch_top = 0;
static KeyKeyEngine *g_watch_engine = NULL;
static int g_xi_opcode = 0;
static int g_wake_pipe[2] = {-1, -1};
static pthread_t g_press_thread;
static int g_press_thread_started = 0;
static pthread_mutex_t g_engine_lock = PTHREAD_MUTEX_INITIALIZER;
/* Leaf lock strictly below g_engine_lock: guards ONLY {g_watch_win, g_watch_top, g_watch_poll_active}.
 * Never held across X11 IPC, GTK/IBus calls, or Rust FFI. */
static pthread_mutex_t g_watch_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_watch_cond = PTHREAD_COND_INITIALIZER;
static int g_watch_poll_active = 0;
static void debug_focus_line(const char *line);
static void sync_engine_properties(KeyKeyEngine *engine, int force_register);
static void update_watch_poll_state(KeyKeyEngine *engine);
static void clear_watch_target(void);

static void apply_snapshot(KeyKeyEngine *engine, KkSnapshot *snap) {
    IBusEngine *ibus = IBUS_ENGINE(engine);
    KkAppearance appearance;
    kk_linux_get_appearance(&engine->sess, &appearance);

    if (snap->committed_text && snap->committed_text[0]) {
        IBusText *text = ibus_text_new_from_string(snap->committed_text);
        ibus_engine_commit_text(ibus, text);
    }

    if (!appearance.use_floating_input_buffer && snap->composing_text && snap->composing_text[0]) {
        guint len = (guint)g_utf8_strlen(snap->composing_text, -1);
        IBusText *preedit = ibus_text_new_from_string(snap->composing_text);
        ibus_text_append_attribute(preedit, IBUS_ATTR_TYPE_UNDERLINE, IBUS_ATTR_UNDERLINE_SINGLE, 0, len);
        unsigned hr = 0, hg = 0, hb = 0;
        unsigned fr = 255, fg = 255, fb = 255;
        kk_ui_highlight_rgb(&appearance, &hr, &hg, &hb);
        kk_ui_palette_rgb(&appearance, "highlight_fg", &fr, &fg, &fb);
        guint hi_rgb = (hr << 16) | (hg << 8) | hb;
        guint hi_fg_rgb = (fr << 16) | (fg << 8) | fb;
        for (uint32_t i = 0; i < snap->highlight_count; i++) {
            guint start = kk_linux_utf16_to_chars(snap->composing_text, snap->highlight_starts[i]);
            guint end = kk_linux_utf16_to_chars(snap->composing_text, snap->highlight_starts[i] + snap->highlight_lengths[i]);
            if (end > len) end = len;
            if (start < end) {
                ibus_text_append_attribute(preedit, IBUS_ATTR_TYPE_UNDERLINE, IBUS_ATTR_UNDERLINE_DOUBLE, start, end);
                ibus_text_append_attribute(preedit, IBUS_ATTR_TYPE_BACKGROUND, hi_rgb, start, end);
                ibus_text_append_attribute(preedit, IBUS_ATTR_TYPE_FOREGROUND, hi_fg_rgb, start, end);
            }
        }
        if (snap->reading_length_utf16 > 0) {
            guint start = kk_linux_utf16_to_chars(snap->composing_text, snap->reading_start_utf16);
            guint end = kk_linux_utf16_to_chars(snap->composing_text, snap->reading_start_utf16 + snap->reading_length_utf16);
            if (end > len) end = len;
            if (start < end) {
                ibus_text_append_attribute(preedit, IBUS_ATTR_TYPE_UNDERLINE, IBUS_ATTR_UNDERLINE_DOUBLE, start, end);
            }
        }
        guint cursor = kk_linux_utf16_to_chars(snap->composing_text, snap->cursor_index_utf16);
        if (cursor > len) cursor = len;
        /* Match KeyKey focus-loss residue: commit the marked text only when
         * it is exactly the residue KeyKey would insert. Otherwise clear it, so a
         * .cin radical or pinyin reading is not left in the departing field. */
        char *residue = kk_linux_residue_text(&engine->sess);
        IBusPreeditFocusMode mode = IBUS_ENGINE_PREEDIT_CLEAR;
        if (!engine->preedit_hold && residue && residue[0] && snap->composing_text &&
            strcmp(residue, snap->composing_text) == 0) {
            mode = IBUS_ENGINE_PREEDIT_COMMIT;
        }
        ibus_engine_update_preedit_text_with_mode(ibus, preedit, cursor, TRUE, mode);
        engine->client_handles_focus_preedit = 1;
        engine->residue_staged = 0;
        free(residue);
    } else {
        ibus_engine_hide_preedit_text(ibus);
        engine->client_handles_focus_preedit = 0;
    }

    /* KeyKey draws its own candidate panel. Hide the generic IBus lookup table. */
    ibus_engine_hide_lookup_table(ibus);
    ibus_engine_hide_auxiliary_text(ibus);

    if (engine->ui) {
        kk_ui_set_caret(engine->ui, ibus->cursor_area.x, ibus->cursor_area.y,
                        ibus->cursor_area.width, ibus->cursor_area.height);
        kk_ui_apply_snapshot(engine->ui, snap);
    }
    update_watch_poll_state(engine);
}

static void ui_cycle(void *user) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_cycle_im_toast(&engine->sess, &snap);
    kk_linux_signal_config_reload(engine->sess.user_dir);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
    sync_engine_properties(engine, 0);
}
static void ui_select_im(void *user, const char *identifier) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_select_im(&engine->sess, identifier, &snap);
    kk_linux_signal_config_reload(engine->sess.user_dir);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
    sync_engine_properties(engine, 0);
}
static void ui_alpha(void *user) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    if (engine->ui) {
        kk_ui_dismiss_tooltip(engine->ui);
    }
    int hw_caps = engine->ui ? (kk_ui_hw_caps_lock_on() || engine->sess.caps_lock_on) : engine->sess.caps_lock_on;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_click_alpha_indicator(&engine->sess, hw_caps, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
    sync_engine_properties(engine, 0);
}
static void ui_width(void *user) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_toggle_full_width_toast(&engine->sess, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
    sync_engine_properties(engine, 0);
}
static void ui_simp(void *user) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_toggle_sc_toast(&engine->sess, &snap);
    kk_linux_signal_config_reload(engine->sess.user_dir);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
    sync_engine_properties(engine, 0);
}
static void ui_state_changed(void *user) {
    sync_engine_properties((KeyKeyEngine *)user, 0);
}
static void ui_select(void *user, uint32_t idx) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_select_candidate(&engine->sess, idx, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}
static void ui_page(void *user, int next) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_change_page(&engine->sess, next, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}
static void ui_commit(void *user, const char *text) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_commit_text(&engine->sess, text, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}
static void ui_commit_composition(void *user) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    if (!engine->ready) {
        return;
    }
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_commit_composition(&engine->sess, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}

static void ui_hold_preedit(void *user, int hold) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    if (!engine->ready) {
        return;
    }
    engine->preedit_hold = hold ? 1 : 0;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_snapshot(&engine->sess, 1, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
    if (g_bus) {
        GDBusConnection *conn = ibus_bus_get_connection(g_bus);
        if (conn) {
            g_dbus_connection_flush_sync(conn, NULL, NULL);
        }
    }
}

static int x_ignore_error(Display *dpy, XErrorEvent *event) {
    (void)dpy;
    (void)event;
    return 0;
}

static Window x_toplevel_window(Display *dpy, Window win) {
    Window root = 0, parent = 0, *children = NULL;
    unsigned n = 0;
    Window top = win;
    if (!dpy || !win || win == PointerRoot) {
        return 0;
    }
    while (XQueryTree(dpy, top, &root, &parent, &children, &n)) {
        if (children) {
            XFree(children);
            children = NULL;
        }
        if (!parent || parent == root) {
            break;
        }
        top = parent;
    }
    return top;
}

static int x_window_pid(Display *dpy, Window win) {
    Atom atom;
    Atom type = None;
    int format = 0;
    unsigned long nitems = 0, after = 0;
    unsigned char *prop = NULL;
    Window top;
    int pid = 0;
    if (!dpy || !win) {
        return 0;
    }
    atom = XInternAtom(dpy, "_NET_WM_PID", True);
    if (atom == None) {
        return 0;
    }
    top = win;
    while (top) {
        if (XGetWindowProperty(dpy, top, atom, 0, 1, False, XA_CARDINAL,
                               &type, &format, &nitems, &after, &prop) == Success && prop) {
            if (format == 32 && nitems >= 1) {
                pid = (int)(*(unsigned long *)prop);
            }
            XFree(prop);
            prop = NULL;
            if (pid) {
                return pid;
            }
        }
        {
            Window root = 0, parent = 0, *children = NULL;
            unsigned n = 0;
            if (!XQueryTree(dpy, top, &root, &parent, &children, &n)) {
                break;
            }
            if (children) {
                XFree(children);
            }
            if (!parent || parent == root) {
                break;
            }
            top = parent;
        }
    }
    return 0;
}

static int focus_still_with_keykey_client(void) {
    Window focus = None;
    int revert = 0;
    Window top;
    if (!g_watch_dpy) {
        return 0;
    }
    XGetInputFocus(g_watch_dpy, &focus, &revert);
    if (focus == None || focus == PointerRoot) {
        return 0;
    }
    if (focus == g_watch_win || focus == g_watch_top) {
        return 1;
    }
    top = x_toplevel_window(g_watch_dpy, focus);
    if (top && (top == g_watch_top || top == g_watch_win)) {
        return 1;
    }
    /* Floating bar, candidate panel, and GtkMenu belong to this engine process. */
    return x_window_pid(g_watch_dpy, focus) == (int)getpid();
}

static int is_wayland_session(void) {
    const char *wl = getenv("WAYLAND_DISPLAY");
    if (wl && wl[0]) {
        return 1;
    }
    const char *st = getenv("XDG_SESSION_TYPE");
    return st && !strcasecmp(st, "wayland");
}

/* IBus can FocusIn a 1x1 InputOnly dummy at -1,-1 when the desktop is clicked.
 * KeyKey treats that as idle: the floating bar stays, but the gear menu
 * omits mode, width, symbols, keyboard, and reverse lookup.
 * A maximized GTK client can also park its 1x1 IM window at x=-1, so only the
 * off-screen dummy at both coordinates negative counts as idle.
 * Under Wayland, native Wayland clients do not hold Xwayland input focus
 * (XGetInputFocus returns PointerRoot/None -> g_watch_win == 0); treat an IBus
 * FocusIn with no X11 focus window as focused rather than idle. */
static int client_im_window_onscreen(void) {
    XWindowAttributes attr;
    Window child = None;
    int x = 0, y = 0;
    if (!g_watch_dpy) {
        return 1;
    }
    if (!g_watch_win) {
        return is_wayland_session() ? 1 : 0;
    }
    if (!XGetWindowAttributes(g_watch_dpy, g_watch_win, &attr) ||
        attr.map_state != IsViewable) {
        return 0;
    }
    if (!XTranslateCoordinates(g_watch_dpy, g_watch_win, DefaultRootWindow(g_watch_dpy),
                               0, 0, &x, &y, &child)) {
        return 0;
    }
    return !(x < 0 && y < 0);
}

static void flush_dbus(void) {
    if (!g_bus) {
        return;
    }
    GDBusConnection *conn = ibus_bus_get_connection(g_bus);
    if (conn) {
        g_dbus_connection_flush_sync(conn, NULL, NULL);
    }
}

static int x_key_down(Display *dpy, KeySym sym) {
    char keys[32];
    KeyCode code;
    if (!dpy) {
        return 0;
    }
    code = XKeysymToKeycode(dpy, sym);
    if (!code) {
        return 0;
    }
    XQueryKeymap(dpy, keys);
    return (keys[code / 8] & (1 << (code % 8))) != 0;
}

static int pointer_on_keykey_or_client(void) {
    Window root = 0, child = 0;
    int rx = 0, ry = 0, wx = 0, wy = 0;
    unsigned mask = 0;
    Window target;
    Window top;
    if (!g_watch_dpy) {
        return 0;
    }
    if (!XQueryPointer(g_watch_dpy, DefaultRootWindow(g_watch_dpy),
                       &root, &child, &rx, &ry, &wx, &wy, &mask)) {
        return 0;
    }
    target = child ? child : root;
    if (!target) {
        return 0;
    }
    top = x_toplevel_window(g_watch_dpy, target);
    if (target == g_watch_win || target == g_watch_top ||
        (top && (top == g_watch_top || top == g_watch_win))) {
        return 1;
    }
    {
        int client_pid = x_window_pid(g_watch_dpy, g_watch_top ? g_watch_top : g_watch_win);
        int pointer_pid = x_window_pid(g_watch_dpy, target);
        if (client_pid && pointer_pid && client_pid == pointer_pid) {
            return 1;
        }
        if (pointer_pid == (int)getpid()) {
            return 1;
        }
    }
    (void)top;
    return 0;
}

static int pointer_on_keykey_chrome(void) {
    Window root = 0, child = 0;
    int rx = 0, ry = 0, wx = 0, wy = 0;
    unsigned mask = 0;
    Window target;
    if (!g_watch_dpy) {
        return 0;
    }
    if (!XQueryPointer(g_watch_dpy, DefaultRootWindow(g_watch_dpy),
                       &root, &child, &rx, &ry, &wx, &wy, &mask)) {
        return 0;
    }
    target = child ? child : root;
    if (!target) {
        return 0;
    }
    return x_window_pid(g_watch_dpy, target) == (int)getpid();
}

static void flush_residue_while_client_bound(KeyKeyEngine *engine, const char *why) {
    KkSnapshot snap;
    if (!engine || !engine->ready || engine->secure || engine->preedit_hold) {
        debug_focus_line("early-residue-skip guard");
        return;
    }
    if (engine->ui && kk_ui_gear_menu_open(engine->ui)) {
        debug_focus_line("early-residue-skip gear");
        return;
    }
    if (!focus_still_with_keykey_client()) {
        debug_focus_line("early-residue-skip focus-moved");
        return;
    }
    if (!engine->sess.session || !kk_session_is_composing(engine->sess.session)) {
        return;
    }
    /* IBus disable inserts residue into the departing client. */
    kk_snapshot_init(&snap);
    kk_linux_commit_composition(&engine->sess, &snap);
    apply_snapshot(engine, &snap);
    engine->client_handles_focus_preedit = 0;
    engine->residue_staged = 0;
    kk_snapshot_free(&snap);
    flush_dbus();
    if (getenv("KEYKEY_DEBUG_FOCUS")) {
        FILE *fp = fopen("/tmp/keykey-focus.log", "a");
        if (fp) {
            fprintf(fp, "early-residue-flush why=%s\n", why ? why : "");
            fclose(fp);
        }
    }
}

static void debug_focus_line(const char *line) {
    FILE *fp;
    struct timespec ts;
    if (!getenv("KEYKEY_DEBUG_FOCUS") || !line) {
        return;
    }
    clock_gettime(CLOCK_MONOTONIC, &ts);
    fp = fopen("/tmp/keykey-focus.log", "a");
    if (fp) {
        fprintf(fp, "%.6f %s\n", ts.tv_sec + ts.tv_nsec / 1e9, line);
        fclose(fp);
    }
}

static void dismiss_chrome_on_global_click(KeyKeyEngine *engine) {
    KkSnapshot snap;
    if (!engine || !engine->ready || !engine->ui) {
        return;
    }
    kk_ui_dismiss_tooltip(engine->ui);
    if (!kk_ui_gear_menu_open(engine->ui) &&
        engine->sess.session &&
        !kk_session_is_composing(engine->sess.session) &&
        kk_session_is_candidate_visible(engine->sess.session)) {
        kk_snapshot_init(&snap);
        kk_linux_on_global_click(&engine->sess, &snap);
        if (snap.state_changed) {
            apply_snapshot(engine, &snap);
        }
        kk_snapshot_free(&snap);
    }
}

static void handle_raw_button_press(XIRawEvent *raw) {
    KeyKeyEngine *engine = g_watch_engine ? g_watch_engine : g_active;
    if (!raw || raw->detail < 1 || raw->detail > 3) {
        return;
    }
    /* KeyKey's global mouse monitor does not see clicks on KeyKey chrome.
     * Floating-bar 中/英, 半/全, and 繁/簡 therefore keep the reverse-lookup
     * tooltip; the tooltip bubble still dismisses itself on click. */
    if (engine && engine->ui && !pointer_on_keykey_chrome()) {
        kk_ui_dismiss_tooltip(engine->ui);
    }
    if (pointer_on_keykey_or_client()) {
        debug_focus_line("raw-button on-client-or-keykey");
        return;
    }
    debug_focus_line("raw-button outside");
    dismiss_chrome_on_global_click(engine);
    flush_residue_while_client_bound(engine, "button");
}

static void stage_residue_preedit(KeyKeyEngine *engine) {
    char *residue;
    guint rlen;
    IBusText *staged;
    if (!engine || !engine->ready || engine->preedit_hold || engine->residue_staged) {
        return;
    }
    if (engine->ui && kk_ui_gear_menu_open(engine->ui)) {
        return;
    }
    if (!engine->sess.session || !kk_session_is_composing(engine->sess.session)) {
        return;
    }
    residue = kk_linux_residue_text(&engine->sess);
    if (!residue || !residue[0]) {
        free(residue);
        return;
    }
    {
        KkSnapshot snap;
        KkAppearance appearance;
        kk_linux_get_appearance(&engine->sess, &appearance);
        kk_snapshot_init(&snap);
        kk_linux_snapshot(&engine->sess, 1, &snap);
        if (engine->ui && !appearance.use_floating_input_buffer &&
            snap.composing_text && snap.composing_text[0] &&
            strcmp(snap.composing_text, residue) != 0) {
            kk_ui_show_reading_cover(engine->ui, snap.composing_text);
        }
        kk_snapshot_free(&snap);
    }
    rlen = (guint)g_utf8_strlen(residue, -1);
    staged = ibus_text_new_from_string(residue);
    ibus_text_append_attribute(staged, IBUS_ATTR_TYPE_UNDERLINE, IBUS_ATTR_UNDERLINE_SINGLE, 0, rlen);
    ibus_engine_update_preedit_text_with_mode(IBUS_ENGINE(engine), staged, rlen, TRUE,
                                              IBUS_ENGINE_PREEDIT_COMMIT);
    engine->client_handles_focus_preedit = 1;
    engine->residue_staged = 1;
    free(residue);
    flush_dbus();
    debug_focus_line("stage-residue-preedit");
}

static void restore_reading_preedit(KeyKeyEngine *engine) {
    KkSnapshot snap;
    if (!engine || !engine->ready || !engine->residue_staged) {
        return;
    }
    engine->residue_staged = 0;
    if (engine->ui) {
        kk_ui_hide_reading_cover(engine->ui);
    }
    if (!engine->sess.session || !kk_session_is_composing(engine->sess.session)) {
        return;
    }
    kk_snapshot_init(&snap);
    kk_linux_snapshot(&engine->sess, 1, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
    debug_focus_line("restore-reading-preedit");
}

static gboolean on_press_wake(gint fd, GIOCondition condition, gpointer data) {
    KeyKeyEngine *engine = g_watch_engine ? g_watch_engine : g_active;
    char buf[32];
    (void)condition;
    (void)data;
    while (read(fd, buf, sizeof(buf)) > 0) {
    }
    if (!engine || !engine->ready) {
        return TRUE;
    }
    if (!focus_still_with_keykey_client()) {
        debug_focus_line("wake skip focus-moved");
        return TRUE;
    }
    if (pointer_on_keykey_or_client() &&
        !x_key_down(g_watch_dpy, XK_Alt_L) && !x_key_down(g_watch_dpy, XK_Alt_R) &&
        !x_key_down(g_watch_dpy, XK_Super_L) && !x_key_down(g_watch_dpy, XK_Super_R)) {
        debug_focus_line("wake pointer-inside");
        if (engine->ui) {
            kk_ui_hide_reading_cover(engine->ui);
        }
        restore_reading_preedit(engine);
        return TRUE;
    }
    /* Pointer left the field, or an app-switch modifier is down. Stage
     * residue so the departing client can commit it. The reading cover keeps
     * the live reading visible until focus leaves or the pointer returns. */
    debug_focus_line("wake stage-residue");
    stage_residue_preedit(engine);
    return TRUE;
}

static int thread_pointer_outside_client(Display *dpy, Window watch_win, Window watch_top, int *buttons_out) {
    Window root = 0, child = 0;
    int rx = 0, ry = 0, wx = 0, wy = 0;
    unsigned mask = 0;
    int client_pid;
    int pointer_pid;
    if (buttons_out) *buttons_out = 0;
    if (!dpy || (!watch_top && !watch_win)) {
        return 0;
    }
    if (!XQueryPointer(dpy, DefaultRootWindow(dpy), &root, &child, &rx, &ry, &wx, &wy, &mask)) {
        return 0;
    }
    if (buttons_out) {
        *buttons_out = (mask & (Button1Mask | Button2Mask | Button3Mask)) != 0;
    }
    if (!child) {
        return 1;
    }
    {
        Window top = x_toplevel_window(dpy, child);
        if (child == watch_win || child == watch_top ||
            (top && (top == watch_top || top == watch_win))) {
            return 0;
        }
    }
    client_pid = x_window_pid(dpy, watch_win ? watch_win : watch_top);
    pointer_pid = x_window_pid(dpy, child);
    if (pointer_pid && client_pid && pointer_pid == client_pid) {
        return 0;
    }
    if (pointer_pid == (int)getpid()) {
        return 0;
    }
    return 1;
}

static void wake_main_loop(void) {
    if (g_wake_pipe[1] >= 0) {
        char b = 'p';
        if (write(g_wake_pipe[1], &b, 1) < 0) {
            /* Main loop still drains the pipe on the next wake. */
        }
    }
}

static int keysym_in_keymap(Display *dpy, const char keys[32], KeySym sym) {
    KeyCode code = XKeysymToKeycode(dpy, sym);
    return code && ((keys[code / 8] & (1 << (code % 8))) != 0);
}

static void *press_poll_thread(void *arg) {
    Display *dpy;
    int last_outside = -1;
    int last_mod = -1;
    int last_buttons = -1;
    (void)arg;
    dpy = XOpenDisplay(NULL);
    if (!dpy) {
        return NULL;
    }
    XSetErrorHandler(x_ignore_error);
    while (1) {
        Window watch_win = 0;
        Window watch_top = 0;
        pthread_mutex_lock(&g_watch_lock);
        while (!g_watch_poll_active || (!g_watch_win && !g_watch_top)) {
            last_outside = -1;
            last_mod = -1;
            last_buttons = -1;
            pthread_cond_wait(&g_watch_cond, &g_watch_lock);
        }
        watch_win = g_watch_win;
        watch_top = g_watch_top;
        pthread_mutex_unlock(&g_watch_lock);

        Window focus = None;
        int revert = 0;
        int outside;
        int mod;
        int buttons = 0;
        char keys[32];
        XGetInputFocus(dpy, &focus, &revert);
        outside = thread_pointer_outside_client(dpy, watch_win, watch_top, &buttons);
        XQueryKeymap(dpy, keys);
        mod = (keysym_in_keymap(dpy, keys, XK_Alt_L) || keysym_in_keymap(dpy, keys, XK_Alt_R) ||
               keysym_in_keymap(dpy, keys, XK_Super_L) || keysym_in_keymap(dpy, keys, XK_Super_R) ||
               keysym_in_keymap(dpy, keys, XK_Tab)) ? 1 : 0;
        {
            int focus_on_client = (focus == watch_win || focus == watch_top);
            if (!focus_on_client && focus != None && focus != PointerRoot) {
                Window top = x_toplevel_window(dpy, focus);
                focus_on_client = top && (top == watch_top || top == watch_win);
            }
            if (focus_on_client &&
                (outside != last_outside || mod != last_mod || buttons != last_buttons)) {
                last_outside = outside;
                last_mod = mod;
                last_buttons = buttons;
                wake_main_loop();
            } else if (!focus_on_client) {
                last_outside = -1;
                last_mod = -1;
                last_buttons = -1;
            }
        }
        usleep(10000);
    }
    return NULL;
}

static void start_press_poll_thread(void) {
    int flags;
    if (g_press_thread_started) {
        return;
    }
    if (pipe(g_wake_pipe) != 0) {
        g_wake_pipe[0] = g_wake_pipe[1] = -1;
        return;
    }
    flags = fcntl(g_wake_pipe[0], F_GETFL, 0);
    if (flags >= 0) {
        fcntl(g_wake_pipe[0], F_SETFL, flags | O_NONBLOCK);
    }
    flags = fcntl(g_wake_pipe[1], F_GETFL, 0);
    if (flags >= 0) {
        fcntl(g_wake_pipe[1], F_SETFL, flags | O_NONBLOCK);
    }
    g_unix_fd_add(g_wake_pipe[0], G_IO_IN, on_press_wake, NULL);
    if (pthread_create(&g_press_thread, NULL, press_poll_thread, NULL) == 0) {
        pthread_detach(g_press_thread);
        g_press_thread_started = 1;
        debug_focus_line("press-thread started");
    }
}

static void update_watch_poll_state(KeyKeyEngine *engine) {
    if (g_active && engine && engine != g_active) {
        return;
    }
    KeyKeyEngine *active = g_active;
    int composing = (active && active->ready &&
                     !active->secure && !active->preedit_hold &&
                     active->sess.session && kk_session_is_composing(active->sess.session)) ? 1 : 0;
    int need_start = 0;
    pthread_mutex_lock(&g_watch_lock);
    int want = (composing && (g_watch_win || g_watch_top)) ? 1 : 0;
    int was = g_watch_poll_active;
    g_watch_poll_active = want;
    if (want && !g_press_thread_started && g_watch_dpy) {
        need_start = 1;
    }
    if (want && !was) {
        pthread_cond_signal(&g_watch_cond);
    }
    pthread_mutex_unlock(&g_watch_lock);
    if (need_start) {
        start_press_poll_thread();
        pthread_mutex_lock(&g_watch_lock);
        if (g_watch_poll_active) {
            pthread_cond_signal(&g_watch_cond);
        }
        pthread_mutex_unlock(&g_watch_lock);
    }
}

static void clear_watch_target(void) {
    Window old_win = 0;
    Window old_top = 0;
    pthread_mutex_lock(&g_watch_lock);
    old_win = g_watch_win;
    old_top = g_watch_top;
    g_watch_win = 0;
    g_watch_top = 0;
    g_watch_poll_active = 0;
    pthread_mutex_unlock(&g_watch_lock);
    g_watch_engine = NULL;
    if (g_watch_dpy) {
        if (old_win) XSelectInput(g_watch_dpy, old_win, 0);
        if (old_top && old_top != old_win) XSelectInput(g_watch_dpy, old_top, 0);
        XFlush(g_watch_dpy);
    }
}

static void handle_raw_key_press(XIRawEvent *raw) {
    KeyKeyEngine *engine = g_watch_engine ? g_watch_engine : g_active;
    KeyCode tab;
    if (!raw || !g_watch_dpy) {
        return;
    }
    tab = XKeysymToKeycode(g_watch_dpy, XK_Tab);
    if (!tab || raw->detail != tab) {
        return;
    }
    if (!x_key_down(g_watch_dpy, XK_Alt_L) && !x_key_down(g_watch_dpy, XK_Alt_R) &&
        !x_key_down(g_watch_dpy, XK_Super_L) && !x_key_down(g_watch_dpy, XK_Super_R)) {
        return;
    }
    flush_residue_while_client_bound(engine, "app-switch");
}

static void setup_raw_input_watch(void) {
    int event = 0, error = 0;
    int maj = 2, min = 2;
    unsigned char mask_bits[XIMaskLen(XI_LASTEVENT)];
    XIEventMask mask;
    if (!g_watch_dpy) {
        return;
    }
    if (!XQueryExtension(g_watch_dpy, "XInputExtension", &g_xi_opcode, &event, &error)) {
        g_xi_opcode = 0;
        debug_focus_line("xi-setup missing");
        return;
    }
    if (XIQueryVersion(g_watch_dpy, &maj, &min) != Success) {
        g_xi_opcode = 0;
        debug_focus_line("xi-setup version-fail");
        return;
    }
    debug_focus_line("xi-setup ok");
    memset(mask_bits, 0, sizeof(mask_bits));
    XISetMask(mask_bits, XI_RawButtonPress);
    XISetMask(mask_bits, XI_RawKeyPress);
    mask.deviceid = XIAllMasterDevices;
    mask.mask_len = sizeof(mask_bits);
    mask.mask = mask_bits;
    XISelectEvents(g_watch_dpy, DefaultRootWindow(g_watch_dpy), &mask, 1);
    XFlush(g_watch_dpy);
}

static gboolean on_watch_x_event(gint fd, GIOCondition condition, gpointer data) {
    (void)fd;
    (void)condition;
    (void)data;
    if (!g_watch_dpy) {
        return TRUE;
    }
    while (XPending(g_watch_dpy)) {
        XEvent ev;
        XNextEvent(g_watch_dpy, &ev);
        if (g_xi_opcode && ev.xcookie.type == GenericEvent &&
            ev.xcookie.extension == g_xi_opcode &&
            XGetEventData(g_watch_dpy, &ev.xcookie)) {
            XIRawEvent *raw = (XIRawEvent *)ev.xcookie.data;
            if (raw && raw->evtype == XI_RawButtonPress) {
                handle_raw_button_press(raw);
            } else if (raw && raw->evtype == XI_RawKeyPress) {
                handle_raw_key_press(raw);
            }
            XFreeEventData(g_watch_dpy, &ev.xcookie);
            continue;
        }
        if (ev.type != FocusOut ||
            (ev.xfocus.window != g_watch_win && ev.xfocus.window != g_watch_top)) {
            continue;
        }
        if (ev.xfocus.detail == NotifyInferior ||
            ev.xfocus.detail == NotifyGrab ||
            ev.xfocus.detail == NotifyUngrab) {
            continue;
        }
        /* Keyboard focus changes can beat the raw-key path. Commit only while
         * this client is still focused; IBus FocusOut is already too late. */
        flush_residue_while_client_bound(g_watch_engine, "focus-out");
    }
    return TRUE;
}

static void watch_focused_client_window(KeyKeyEngine *engine) {
    if (!g_watch_dpy) {
        g_watch_dpy = XOpenDisplay(NULL);
        if (!g_watch_dpy) {
            return;
        }
        XSetErrorHandler(x_ignore_error);
        g_unix_fd_add(ConnectionNumber(g_watch_dpy), G_IO_IN, on_watch_x_event, NULL);
        setup_raw_input_watch();
    }
    Window focus = None;
    int revert = 0;
    XGetInputFocus(g_watch_dpy, &focus, &revert);
    Window next_win = (focus != None && focus != PointerRoot) ? focus : 0;
    Window next_top = next_win ? x_toplevel_window(g_watch_dpy, next_win) : 0;
    if (g_watch_win && g_watch_win != next_win) {
        XSelectInput(g_watch_dpy, g_watch_win, 0);
    }
    if (g_watch_top && g_watch_top != g_watch_win && g_watch_top != next_win && g_watch_top != next_top) {
        XSelectInput(g_watch_dpy, g_watch_top, 0);
    }
    g_watch_engine = engine;
    pthread_mutex_lock(&g_watch_lock);
    g_watch_win = next_win;
    g_watch_top = next_top;
    pthread_mutex_unlock(&g_watch_lock);
    if (next_win) {
        XSelectInput(g_watch_dpy, next_win, FocusChangeMask);
        if (next_top && next_top != next_win) {
            XSelectInput(g_watch_dpy, next_top, FocusChangeMask);
        }
        XFlush(g_watch_dpy);
    }
    update_watch_poll_state(engine);
}
static void ui_prefs(void *user) {
    (void)user;
    gchar *argv[] = {"keykey-preferences", NULL};
    (void)g_spawn_async(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
}
static void ui_pad(void *user) {
    (void)user;
    gchar *argv[] = {"keykey-pad", NULL};
    (void)g_spawn_async(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
}

static const char *engine_t(const KkAppearance *app, const char *hk, const char *cn, const char *en) {
    const char *lang = (app && app->ui_language[0]) ? app->ui_language : "zh-HK";
    return kk_linux_pick_ui_lang(lang, hk, cn, en);
}

static void register_unready_properties(KeyKeyEngine *engine) {
    if (!engine || engine->ready) return;
    char lang[16];
    kk_linux_boot_ui_language(NULL, lang, sizeof(lang));
    const char *detail = engine->sess.runtime_error[0]
        ? engine->sess.runtime_error
        : kk_linux_pick_ui_lang(lang, "詞庫或執行環境載入失敗", "词库或运行环境加载失败", "Lexicon or runtime initialization failed");
    char label[640];
    snprintf(label, sizeof(label), "%s%s",
             kk_linux_pick_ui_lang(lang, "KeyKey 無法啟動：", "KeyKey 无法启动：", "KeyKey failed to start: "),
             detail);
    if (engine->prop_list) {
        g_object_unref(engine->prop_list);
        engine->prop_list = NULL;
    }
    IBusPropList *props = ibus_prop_list_new();
    g_object_ref_sink(props);
    IBusProperty *err_prop = ibus_property_new(
        "KeyKey.Error.Init", PROP_TYPE_NORMAL,
        ibus_text_new_from_string(label),
        NULL, ibus_text_new_from_string(detail),
        FALSE, TRUE, PROP_STATE_UNCHECKED, NULL);
    ibus_property_set_symbol(err_prop, ibus_text_new_from_string("!"));
    ibus_prop_list_append(props, err_prop);
    ibus_prop_list_append(props, ibus_property_new(
        "KeyKey.Action.Preferences", PROP_TYPE_NORMAL,
        ibus_text_new_from_string(kk_linux_pick_ui_lang(lang, "偏好設定...", "偏好设置...", "Preferences...")),
        NULL, NULL, TRUE, TRUE, PROP_STATE_UNCHECKED, NULL));
    engine->prop_list = props;
    ibus_engine_register_properties(IBUS_ENGINE(engine), engine->prop_list);
}

static char *alloc_custom_im_signature(const KkImInfo *ims, int im_n) {
    size_t need = 1;
    for (int i = 0; i < im_n; i++) {
        const char *id = ims[i].identifier;
        if (strncmp(id, "Generic-", 8) != 0 || kk_linux_is_builtin_generic_module(id)) {
            continue;
        }
        need += strlen(id) + 1;
    }
    char *sig = (char *)malloc(need);
    if (!sig) return NULL;
    size_t used = 0;
    sig[0] = 0;
    for (int i = 0; i < im_n; i++) {
        const char *id = ims[i].identifier;
        if (strncmp(id, "Generic-", 8) != 0 || kk_linux_is_builtin_generic_module(id)) {
            continue;
        }
        size_t len = strlen(id);
        if (used) sig[used++] = '|';
        memcpy(sig + used, id, len);
        used += len;
        sig[used] = 0;
    }
    return sig;
}

static const char *alpha_prop_label(const KkAppearance *appearance) {
    return appearance->ignore_shift_toggle
        ? engine_t(appearance, "中/英（英數模式）", "中/英（英数模式）", "中/英 (English Mode)")
        : engine_t(appearance, "中/英 · 英數模式 (Shift)", "中/英 · 英数模式 (Shift)", "中/英 · English Mode (Shift)");
}

static const char *full_width_prop_label(const KkAppearance *appearance) {
    if (appearance->toggle_full_width_with_shift_space) {
        return engine_t(appearance, "全形模式 (Shift+Space)", "全角模式 (Shift+Space)", "Full-Width Mode (Shift+Space)");
    }
    return engine_t(appearance, "全形模式", "全角模式", "Full-Width Mode");
}

static void update_leaf_property(KeyKeyEngine *engine, IBusProperty *p,
                                 const char *want_label, const char *want_sym,
                                 gboolean want_vis, IBusPropState want_state) {
    int changed = 0;
    if (!engine || !p) return;
    if (want_label) {
        IBusText *cur_t = ibus_property_get_label(p);
        const char *cur = cur_t ? ibus_text_get_text(cur_t) : "";
        if (!cur || strcmp(cur, want_label) != 0) {
            ibus_property_set_label(p, ibus_text_new_from_string(want_label));
            changed = 1;
        }
    }
    if (want_sym) {
        IBusText *cur_s = ibus_property_get_symbol(p);
        const char *cur = cur_s ? ibus_text_get_text(cur_s) : "";
        if (!cur || strcmp(cur, want_sym) != 0) {
            ibus_property_set_symbol(p, ibus_text_new_from_string(want_sym));
            changed = 1;
        }
    }
    if (ibus_property_get_visible(p) != want_vis) {
        ibus_property_set_visible(p, want_vis);
        changed = 1;
    }
    if (ibus_property_get_state(p) != want_state) {
        ibus_property_set_state(p, want_state);
        changed = 1;
    }
    if (changed) {
        ibus_engine_update_property(IBUS_ENGINE(engine), p);
    }
}

static IBusPropList *build_engine_prop_list(KeyKeyEngine *engine,
                                            const KkAppearance *appearance,
                                            const KkImInfo *all_ims, int all_im_n,
                                            char *owned_custom_sig) {
    /* Retain a non-floating owned reference on KeyKeyEngine via g_object_ref_sink
     * so ibus_engine_register_properties and ibus_engine_update_property can
     * borrow props without consuming engine->prop_list. */
    IBusPropList *props = ibus_prop_list_new();
    g_object_ref_sink(props);

    char *primary = kk_bytes_to_cstr(kk_runtime_primary_im(engine->sess.runtime));
    snprintf(engine->prop_primary_im, sizeof(engine->prop_primary_im), "%s", primary ? primary : "");
    for (int i = 0; i < all_im_n; i++) {
        char key[160];
        char badge[16];
        char label[160];
        snprintf(key, sizeof(key), "KeyKey.IM.%s", all_ims[i].identifier);
        kk_linux_im_badge(all_ims[i].identifier, all_ims[i].localized_name, badge, sizeof(badge));
        if (badge[0]) {
            snprintf(label, sizeof(label), "%s  %s", all_ims[i].localized_name, badge);
        } else {
            snprintf(label, sizeof(label), "%s", all_ims[i].localized_name);
        }
        gboolean vis = all_ims[i].suppressed ? FALSE : TRUE;
        IBusPropState st = (vis && primary && !strcmp(all_ims[i].identifier, primary))
            ? PROP_STATE_CHECKED
            : PROP_STATE_UNCHECKED;
        IBusProperty *p = ibus_property_new(
            key, PROP_TYPE_RADIO, ibus_text_new_from_string(label),
            NULL, NULL, TRUE, vis, st, NULL);
        const char *sym = engine->sess.alphanumeric
            ? "英"
            : (kk_linux_is_caps_lock_upper(&engine->sess, appearance) ? "A" : (badge[0] ? badge : "粵"));
        ibus_property_set_symbol(p, ibus_text_new_from_string(sym));
        ibus_prop_list_append(props, p);
    }
    free(primary);

    ibus_prop_list_append(props, ibus_property_new(
        "KeyKey.Sep.IM", PROP_TYPE_SEPARATOR, NULL, NULL, NULL, TRUE, TRUE, PROP_STATE_UNCHECKED, NULL));

    ibus_prop_list_append(props, ibus_property_new(
        "KeyKey.Mode.Alpha", PROP_TYPE_TOGGLE,
        ibus_text_new_from_string(alpha_prop_label(appearance)),
        NULL, NULL, TRUE, appearance->caps_lock_alphanumeric ? FALSE : TRUE,
        engine->sess.alphanumeric ? PROP_STATE_CHECKED : PROP_STATE_UNCHECKED, NULL));

    ibus_prop_list_append(props, ibus_property_new(
        "KeyKey.Mode.FullWidth", PROP_TYPE_TOGGLE,
        ibus_text_new_from_string(full_width_prop_label(appearance)),
        NULL, NULL, TRUE, TRUE,
        engine->sess.full_width ? PROP_STATE_CHECKED : PROP_STATE_UNCHECKED, NULL));

    ibus_prop_list_append(props, ibus_property_new(
        "KeyKey.Mode.Simplified", PROP_TYPE_TOGGLE,
        ibus_text_new_from_string(engine_t(appearance, "簡體中文輸出", "简体中文输出", "Simplified Chinese Output")),
        NULL, NULL, TRUE, TRUE,
        kk_linux_is_sc(&engine->sess) ? PROP_STATE_CHECKED : PROP_STATE_UNCHECKED, NULL));

    ibus_prop_list_append(props, ibus_property_new(
        "KeyKey.Sep.Tools", PROP_TYPE_SEPARATOR, NULL, NULL, NULL, TRUE, TRUE, PROP_STATE_UNCHECKED, NULL));

    ibus_prop_list_append(props, ibus_property_new(
        "KeyKey.Tool.Symbols", PROP_TYPE_NORMAL,
        ibus_text_new_from_string(engine_t(appearance, "符號與罐頭訊息表", "符号与罐头讯息表", "Symbols & Snippets")),
        NULL, NULL, TRUE, TRUE, PROP_STATE_UNCHECKED, NULL));

    ibus_prop_list_append(props, ibus_property_new(
        "KeyKey.Tool.Punctuation", PROP_TYPE_NORMAL,
        ibus_text_new_from_string(engine_t(appearance, "標點符號鍵盤", "标点符号键盘", "Punctuation Keyboard")),
        NULL, NULL, TRUE, TRUE, PROP_STATE_UNCHECKED, NULL));

    IBusPropList *rev_props = ibus_prop_list_new();
    char *active_rev = kk_linux_active_reverse_lookup(&engine->sess);
    KkReverseLookupOption *rev_opts = NULL;
    int rev_n = kk_linux_list_reverse_lookups(&engine->sess, appearance->ui_language, &rev_opts);
    for (int i = 0; i < rev_n; i++) {
        char rkey[192];
        if (rev_opts[i].key[0]) {
            snprintf(rkey, sizeof(rkey), "KeyKey.Rev.%s", rev_opts[i].key);
        } else {
            snprintf(rkey, sizeof(rkey), "KeyKey.Rev.Off");
        }
        IBusPropState rst = kk_linux_reverse_lookup_matches(active_rev, rev_opts[i].key)
            ? PROP_STATE_CHECKED
            : PROP_STATE_UNCHECKED;
        ibus_prop_list_append(rev_props, ibus_property_new(
            rkey, PROP_TYPE_RADIO, ibus_text_new_from_string(rev_opts[i].menu_label),
            NULL, NULL, TRUE, TRUE, rst, NULL));
    }
    kk_linux_reverse_lookups_free(rev_opts);
    free(active_rev);
    ibus_prop_list_append(props, ibus_property_new(
        "KeyKey.Menu.ReverseLookup", PROP_TYPE_MENU,
        ibus_text_new_from_string(engine_t(appearance, "反查編碼", "反查编码", "Reverse Lookup")),
        NULL, NULL, TRUE, TRUE, PROP_STATE_UNCHECKED, rev_props));

    ibus_prop_list_append(props, ibus_property_new(
        "KeyKey.Sep.UI", PROP_TYPE_SEPARATOR, NULL, NULL, NULL, TRUE, TRUE, PROP_STATE_UNCHECKED, NULL));

    ibus_prop_list_append(props, ibus_property_new(
        "KeyKey.UI.FloatingBar", PROP_TYPE_TOGGLE,
        ibus_text_new_from_string(engine_t(appearance, "顯示浮動語言列", "显示浮动语言栏", "Show Floating Language Bar")),
        NULL, NULL, TRUE, TRUE,
        appearance->show_floating_bar ? PROP_STATE_CHECKED : PROP_STATE_UNCHECKED, NULL));

    ibus_prop_list_append(props, ibus_property_new(
        "KeyKey.Action.Preferences", PROP_TYPE_NORMAL,
        ibus_text_new_from_string(engine_t(appearance, "偏好設定...", "偏好设置...", "Preferences...")),
        NULL, NULL, TRUE, TRUE, PROP_STATE_UNCHECKED, NULL));

    snprintf(engine->prop_ui_lang, sizeof(engine->prop_ui_lang), "%s", appearance->ui_language);
    free(engine->prop_custom_sig);
    engine->prop_custom_sig = owned_custom_sig ? owned_custom_sig : strdup("");
    return props;
}

static void sync_engine_properties(KeyKeyEngine *engine, int force_register) {
    if (!engine || !engine->ready) {
        return;
    }
    KkAppearance appearance;
    kk_linux_get_appearance(&engine->sess, &appearance);
    KkImInfo *all_ims = NULL;
    int all_im_n = kk_linux_list_ims_all(&engine->sess, 1, &all_ims);
    char *custom_sig = alloc_custom_im_signature(all_ims, all_im_n);
    const char *cur_sig = custom_sig ? custom_sig : "";

    if (!engine->prop_list || !engine->prop_custom_sig || strcmp(cur_sig, engine->prop_custom_sig) != 0) {
        if (engine->prop_list) {
            g_object_unref(engine->prop_list);
            engine->prop_list = NULL;
        }
        engine->prop_list = build_engine_prop_list(engine, &appearance, all_ims, all_im_n, custom_sig);
        ibus_engine_register_properties(IBUS_ENGINE(engine), engine->prop_list);
        kk_linux_ims_free(all_ims);
        return;
    }
    free(custom_sig);

    int lang_changed = strcmp(appearance.ui_language, engine->prop_ui_lang) != 0;
    KkReverseLookupOption *rev_opts = NULL;
    int rev_n = 0;
    if (lang_changed) {
        rev_n = kk_linux_list_reverse_lookups(&engine->sess, appearance.ui_language, &rev_opts);
        snprintf(engine->prop_ui_lang, sizeof(engine->prop_ui_lang), "%s", appearance.ui_language);
    }

    char *primary = kk_bytes_to_cstr(kk_runtime_primary_im(engine->sess.runtime));
    snprintf(engine->prop_primary_im, sizeof(engine->prop_primary_im), "%s", primary ? primary : "");
    char *active_rev = kk_linux_active_reverse_lookup(&engine->sess);
    int sc_on = kk_linux_is_sc(&engine->sess) ? 1 : 0;

    for (guint idx = 0; ; idx++) {
        IBusProperty *p = ibus_prop_list_get(engine->prop_list, idx);
        if (!p) break;
        const gchar *k = ibus_property_get_key(p);
        if (!k) continue;

        if (strncmp(k, "KeyKey.IM.", 10) == 0) {
            const char *im_id = k + 10;
            const KkImInfo *found = NULL;
            for (int i = 0; i < all_im_n; i++) {
                if (!strcmp(all_ims[i].identifier, im_id)) {
                    found = &all_ims[i];
                    break;
                }
            }
            if (!found) {
                update_leaf_property(engine, p, NULL, NULL, FALSE, PROP_STATE_UNCHECKED);
                continue;
            }
            char badge[16];
            char label[160];
            kk_linux_im_badge(found->identifier, found->localized_name, badge, sizeof(badge));
            if (badge[0]) {
                snprintf(label, sizeof(label), "%s  %s", found->localized_name, badge);
            } else {
                snprintf(label, sizeof(label), "%s", found->localized_name);
            }
            gboolean vis = found->suppressed ? FALSE : TRUE;
            IBusPropState st = (vis && primary && !strcmp(found->identifier, primary))
                ? PROP_STATE_CHECKED
                : PROP_STATE_UNCHECKED;
            const char *sym = engine->sess.alphanumeric
                ? "英"
                : (kk_linux_is_caps_lock_upper(&engine->sess, &appearance) ? "A" : (badge[0] ? badge : "粵"));
            update_leaf_property(engine, p, label, sym, vis, st);
        } else if (!strcmp(k, "KeyKey.Mode.Alpha")) {
            update_leaf_property(engine, p, alpha_prop_label(&appearance), NULL,
                                 appearance.caps_lock_alphanumeric ? FALSE : TRUE,
                                 engine->sess.alphanumeric ? PROP_STATE_CHECKED : PROP_STATE_UNCHECKED);
        } else if (!strcmp(k, "KeyKey.Mode.FullWidth")) {
            update_leaf_property(engine, p,
                                 full_width_prop_label(&appearance),
                                 NULL, TRUE,
                                 engine->sess.full_width ? PROP_STATE_CHECKED : PROP_STATE_UNCHECKED);
        } else if (!strcmp(k, "KeyKey.Mode.Simplified")) {
            update_leaf_property(engine, p,
                                 engine_t(&appearance, "簡體中文輸出", "简体中文输出", "Simplified Chinese Output"),
                                 NULL, TRUE,
                                 sc_on ? PROP_STATE_CHECKED : PROP_STATE_UNCHECKED);
        } else if (!strcmp(k, "KeyKey.Tool.Symbols")) {
            update_leaf_property(engine, p,
                                 engine_t(&appearance, "符號與罐頭訊息表", "符号与罐头讯息表", "Symbols & Snippets"),
                                 NULL, TRUE, PROP_STATE_UNCHECKED);
        } else if (!strcmp(k, "KeyKey.Tool.Punctuation")) {
            update_leaf_property(engine, p,
                                 engine_t(&appearance, "標點符號鍵盤", "标点符号键盘", "Punctuation Keyboard"),
                                 NULL, TRUE, PROP_STATE_UNCHECKED);
        } else if (!strcmp(k, "KeyKey.Menu.ReverseLookup")) {
            update_leaf_property(engine, p,
                                 engine_t(&appearance, "反查編碼", "反查编码", "Reverse Lookup"),
                                 NULL, TRUE, PROP_STATE_UNCHECKED);
            IBusPropList *sub = ibus_property_get_sub_props(p);
            for (guint j = 0; sub; j++) {
                IBusProperty *sp = ibus_prop_list_get(sub, j);
                if (!sp) break;
                const gchar *sk = ibus_property_get_key(sp);
                if (!sk || strncmp(sk, "KeyKey.Rev.", 11) != 0) continue;
                const char *opt_key = !strcmp(sk + 11, "Off") ? "" : sk + 11;
                const char *want_label = NULL;
                if (rev_opts) {
                    for (int r = 0; r < rev_n; r++) {
                        if (!strcmp(rev_opts[r].key, opt_key)) {
                            want_label = rev_opts[r].menu_label;
                            break;
                        }
                    }
                }
                IBusPropState rst = kk_linux_reverse_lookup_matches(active_rev, opt_key)
                    ? PROP_STATE_CHECKED
                    : PROP_STATE_UNCHECKED;
                update_leaf_property(engine, sp, want_label, NULL, TRUE, rst);
            }
        } else if (!strcmp(k, "KeyKey.UI.FloatingBar")) {
            update_leaf_property(engine, p,
                                 engine_t(&appearance, "顯示浮動語言列", "显示浮动语言栏", "Show Floating Language Bar"),
                                 NULL, TRUE,
                                 appearance.show_floating_bar ? PROP_STATE_CHECKED : PROP_STATE_UNCHECKED);
        } else if (!strcmp(k, "KeyKey.Action.Preferences")) {
            update_leaf_property(engine, p,
                                 engine_t(&appearance, "偏好設定...", "偏好设置...", "Preferences..."),
                                 NULL, TRUE, PROP_STATE_UNCHECKED);
        }
    }

    if (force_register) {
        ibus_engine_register_properties(IBUS_ENGINE(engine), engine->prop_list);
    }
    kk_linux_reverse_lookups_free(rev_opts);
    kk_linux_ims_free(all_ims);
    free(primary);
    free(active_rev);
}

static void ensure_ui(KeyKeyEngine *engine) {
    if (engine->ui || !engine->ready) {
        return;
    }
    /* Custom GTK_WINDOW_POPUP panels require X11/Xwayland positioning;
     * ubuntu-session guarantees Xwayland, with Wayland fallback if absent. */
    setenv("GDK_BACKEND", "x11,wayland", 0);
    if (!gtk_init_check(NULL, NULL)) {
        return;
    }
    KkUiCallbacks cb = {
        .cycle_im = ui_cycle,
        .select_im = ui_select_im,
        .toggle_alpha = ui_alpha,
        .toggle_width = ui_width,
        .toggle_simplified = ui_simp,
        .select_candidate = ui_select,
        .change_page = ui_page,
        .commit_text = ui_commit,
        .commit_composition = ui_commit_composition,
        .hold_preedit = ui_hold_preedit,
        .open_prefs = ui_prefs,
        .open_pad = ui_pad,
        .state_changed = ui_state_changed,
        .user = engine
    };
    engine->ui = kk_ui_create(&engine->sess, &cb);
}

static gboolean keykey_engine_process_key_event(IBusEngine *ibus, guint keyval, guint keycode, guint state) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        return FALSE;
    }
    if (engine->secure) {
        return FALSE;
    }
    ensure_ui(engine);
    if (engine->ui && !kk_ui_is_focused(engine->ui)) {
        kk_ui_set_focused(engine->ui, 1);
    }
    int is_release = (state & IBUS_RELEASE_MASK) ? 1 : 0;
    int pure_mod = keyval == IBUS_KEY_Shift_L || keyval == IBUS_KEY_Shift_R ||
                   keyval == IBUS_KEY_Control_L || keyval == IBUS_KEY_Control_R ||
                   keyval == IBUS_KEY_Alt_L || keyval == IBUS_KEY_Alt_R ||
                   keyval == IBUS_KEY_Super_L || keyval == IBUS_KEY_Super_R ||
                   keyval == IBUS_KEY_Caps_Lock;
    if (!is_release && engine->ui && !pure_mod) {
        kk_ui_dismiss_tooltip(engine->ui);
    }
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    pthread_mutex_lock(&g_engine_lock);
    int prev_alpha = engine->sess.alphanumeric;
    int prev_fw = engine->sess.full_width;
    int prev_sc = kk_linux_is_sc(&engine->sess);
    int prev_caps = engine->sess.caps_lock_on;
    char prev_gen[160];
    snprintf(prev_gen, sizeof(prev_gen), "%s", engine->sess.reload_gen);
    kk_linux_handle_key_ex(&engine->sess, keyval, keycode, state, is_release, &snap);
    if (pure_mod && (snap.handled || (!is_release && keyval == IBUS_KEY_Caps_Lock)) && engine->ui) {
        kk_ui_dismiss_tooltip(engine->ui);
    }
    if (snap.handled || snap.state_changed ||
        (snap.committed_text && snap.committed_text[0]) ||
        (snap.tool_tip_text && snap.tool_tip_text[0]) ||
        (snap.status_toast && snap.status_toast[0]) ||
        snap.beep || snap.open_symbol_window || snap.open_punctuation_keyboard) {
        apply_snapshot(engine, &snap);
    }
    int gen_changed = strcmp(engine->sess.reload_gen, prev_gen) != 0;
    if (engine->reload_deferred && !kk_linux_any_session_busy()) {
        engine->reload_deferred = 0;
        kk_linux_check_config_reload(&engine->sess, 1);
        if (engine->ui) {
            kk_ui_refresh_appearance(engine->ui);
        }
        gen_changed = 1;
    }
    int im_changed = 0;
    if (snap.state_changed) {
        char *cur_im = kk_bytes_to_cstr(kk_runtime_primary_im(engine->sess.runtime));
        im_changed = !cur_im || strcmp(cur_im, engine->prop_primary_im) != 0;
        free(cur_im);
        if (im_changed) {
            kk_linux_signal_config_reload(engine->sess.user_dir);
        }
    }
    if (im_changed ||
        engine->sess.alphanumeric != prev_alpha ||
        engine->sess.full_width != prev_fw ||
        engine->sess.caps_lock_on != prev_caps ||
        kk_linux_is_sc(&engine->sess) != prev_sc ||
        gen_changed ||
        (snap.status_toast && snap.status_toast[0])) {
        sync_engine_properties(engine, 0);
    }
    int handled = snap.handled;
    kk_snapshot_free(&snap);
    pthread_mutex_unlock(&g_engine_lock);
    return handled ? TRUE : FALSE;
}

static int ibus_purpose_is_secure(IBusEngine *ibus) {
    guint purpose = IBUS_INPUT_PURPOSE_FREE_FORM;
    guint hints = IBUS_INPUT_HINT_NONE;
    ibus_engine_get_content_type(ibus, &purpose, &hints);
    return (purpose == IBUS_INPUT_PURPOSE_PASSWORD || purpose == IBUS_INPUT_PURPOSE_PIN) ? 1 : 0;
}

static void scrub_secure_session(KeyKeyEngine *engine, IBusEngine *ibus) {
    kk_linux_reset_shift_hold(&engine->sess);
    if (engine->sess.session) {
        kk_session_note_passthrough_key(engine->sess.session, KK_KEY_ESC, 0);
        kk_session_clear(engine->sess.session);
    }
    engine->client_handles_focus_preedit = 0;
    engine->residue_staged = 0;
    ibus_engine_hide_preedit_text(ibus);
    ibus_engine_hide_lookup_table(ibus);
    ibus_engine_hide_auxiliary_text(ibus);
    if (engine->ui) {
        kk_ui_hide_transient(engine->ui);
        kk_ui_set_focused(engine->ui, 0);
    }
    update_watch_poll_state(engine);
}

static void keykey_engine_enable(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        register_unready_properties(engine);
        return;
    }
    pthread_mutex_lock(&g_engine_lock);
    engine->secure = ibus_purpose_is_secure(ibus);
    kk_linux_check_config_reload(&engine->sess, 0);
    ensure_ui(engine);
    if (engine->ui) {
        engine->sess.caps_lock_on = kk_ui_hw_caps_lock_on();
        kk_ui_refresh_appearance(engine->ui);
        kk_ui_set_im_active(engine->ui, 1);
    }
    if (engine->secure) {
        scrub_secure_session(engine, ibus);
    }
    sync_engine_properties(engine, 1);
    pthread_mutex_unlock(&g_engine_lock);
}

static void keykey_engine_disable(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (engine->ready) {
        pthread_mutex_lock(&g_engine_lock);
        if (engine->secure) {
            if (engine->sess.session) {
                kk_session_note_passthrough_key(engine->sess.session, KK_KEY_ESC, 0);
                kk_session_clear(engine->sess.session);
            }
        } else {
            KkSnapshot snap;
            kk_snapshot_init(&snap);
            kk_linux_commit_composition(&engine->sess, &snap);
            if (snap.committed_text && snap.committed_text[0]) {
                ibus_engine_commit_text(ibus, ibus_text_new_from_string(snap.committed_text));
            }
            kk_snapshot_free(&snap);
        }
        engine->client_handles_focus_preedit = 0;
        engine->residue_staged = 0;
        engine->secure = 0;
        kk_linux_share_input_mode(&engine->sess);
        /* IBus disable flushes learned phrases when the IM deactivates. */
        kk_session_deactivate(engine->sess.session, engine->sess.runtime);
        ibus_engine_hide_preedit_text(ibus);
        ibus_engine_hide_lookup_table(ibus);
        if (engine->ui) {
            kk_ui_hide_reading_cover(engine->ui);
            kk_ui_set_im_active(engine->ui, 0);
        }
        if (g_active == engine) {
            g_active = NULL;
        }
        if (g_watch_engine == engine) {
            clear_watch_target();
        } else {
            update_watch_poll_state(engine);
        }
        pthread_mutex_unlock(&g_engine_lock);
    }
}

static void keykey_engine_focus_in(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        register_unready_properties(engine);
        IBUS_ENGINE_CLASS(keykey_engine_parent_class)->focus_in(ibus);
        return;
    }
    if (engine->ready) {
        pthread_mutex_lock(&g_engine_lock);
        engine->secure = ibus_purpose_is_secure(ibus);
        kk_linux_check_config_reload(&engine->sess, 0);
        kk_linux_adopt_shared_input_mode(&engine->sess);
        if (engine->secure) {
            scrub_secure_session(engine, ibus);
        } else if (engine->sess.session &&
            !kk_session_is_composing(engine->sess.session) &&
            !kk_session_is_candidate_visible(engine->sess.session)) {
            kk_session_activate(engine->sess.session, engine->sess.runtime);
        }
        ensure_ui(engine);
        g_active = engine;
        watch_focused_client_window(engine);
        if (getenv("KEYKEY_DEBUG_FOCUS")) {
            FILE *fp = fopen("/tmp/keykey-focus.log", "a");
            if (fp) {
                fprintf(fp, "ibus-focus-in watch=0x%lx top=0x%lx onscreen=%d\n",
                        (unsigned long)g_watch_win, (unsigned long)g_watch_top,
                        client_im_window_onscreen());
                fclose(fp);
            }
        }
        if (engine->ui) {
            engine->sess.caps_lock_on = kk_ui_hw_caps_lock_on();
            kk_ui_refresh_appearance(engine->ui);
            kk_ui_set_im_active(engine->ui, 1);
            kk_ui_set_focused(engine->ui, engine->secure ? 0 : client_im_window_onscreen());
        }
        sync_engine_properties(engine, 1);
        if (!engine->secure && engine->sess.session &&
            (kk_session_is_composing(engine->sess.session) ||
             kk_session_is_candidate_visible(engine->sess.session))) {
            KkSnapshot snap;
            kk_snapshot_init(&snap);
            kk_linux_snapshot(&engine->sess, 1, &snap);
            apply_snapshot(engine, &snap);
            kk_snapshot_free(&snap);
        }
        pthread_mutex_unlock(&g_engine_lock);
    }
    IBUS_ENGINE_CLASS(keykey_engine_parent_class)->focus_in(ibus);
}

static void drain_watch_x_events(void) {
    if (!g_watch_dpy) {
        return;
    }
    on_watch_x_event(0, G_IO_IN, NULL);
}

static void keykey_engine_focus_out(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    drain_watch_x_events();
    if (getenv("KEYKEY_DEBUG_FOCUS")) {
        FILE *fp = fopen("/tmp/keykey-focus.log", "a");
        if (fp) {
            Window focus = None;
            int revert = 0;
            if (g_watch_dpy) XGetInputFocus(g_watch_dpy, &focus, &revert);
            fprintf(fp, "ibus-focus-out watch=0x%lx top=0x%lx xfocus=0x%lx composing=%d gear=%d\n",
                    (unsigned long)g_watch_win, (unsigned long)g_watch_top, (unsigned long)focus,
                    engine->sess.session ? kk_session_is_composing(engine->sess.session) : -1,
                    engine->ui ? kk_ui_gear_menu_open(engine->ui) : -1);
            fclose(fp);
        }
    }
    if (engine->ready && engine->ui && kk_ui_gear_menu_open(engine->ui)) {
        /* GtkMenu grab is not a KeyKey field change; keep composition. */
        IBUS_ENGINE_CLASS(keykey_engine_parent_class)->focus_out(ibus);
        return;
    }
    if (engine->ready && focus_still_with_keykey_client()) {
        /* Menu close / chrome grab can emit IBus FocusOut while Mousepad is still
         * the client. KeyKey keeps composition until the field actually changes. */
        IBUS_ENGINE_CLASS(keykey_engine_parent_class)->focus_out(ibus);
        return;
    }
    if (engine->ready) {
        int client_handled = engine->client_handles_focus_preedit;
        pthread_mutex_lock(&g_engine_lock);
        if (engine->secure) {
            if (engine->sess.session) {
                kk_session_note_passthrough_key(engine->sess.session, KK_KEY_ESC, 0);
                kk_session_clear(engine->sess.session);
            }
            if (engine->sess.session && engine->sess.runtime) {
                kk_session_deactivate(engine->sess.session, engine->sess.runtime);
            }
            kk_linux_share_input_mode(&engine->sess);
        } else {
            KkSnapshot snap;
            kk_snapshot_init(&snap);
            kk_linux_focus_out(&engine->sess, &snap);
            /* Prefer the early raw-input flush, which still targets the departing
             * client. CommitText here only when that client never showed preedit
             * (floating buffer) and the early flush did not already insert residue. */
            if (!client_handled && snap.committed_text && snap.committed_text[0]) {
                ibus_engine_commit_text(ibus, ibus_text_new_from_string(snap.committed_text));
            }
            kk_snapshot_free(&snap);
        }
        engine->client_handles_focus_preedit = 0;
        engine->residue_staged = 0;
        engine->secure = 0;
        if (engine->ui) {
            kk_ui_hide_reading_cover(engine->ui);
        }
        ibus_engine_hide_preedit_text(ibus);
        ibus_engine_hide_lookup_table(ibus);
        if (engine->ui) {
            kk_ui_set_focused(engine->ui, 0);
            kk_ui_refresh_appearance(engine->ui);
        }
        if (g_active == engine) {
            g_active = NULL;
        }
        if (g_watch_engine == engine) {
            clear_watch_target();
        } else {
            update_watch_poll_state(engine);
        }
        pthread_mutex_unlock(&g_engine_lock);
    }
    IBUS_ENGINE_CLASS(keykey_engine_parent_class)->focus_out(ibus);
}

static void keykey_engine_reset(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (engine->ready) {
        pthread_mutex_lock(&g_engine_lock);
        if (engine->secure) {
            if (engine->sess.session) {
                kk_session_note_passthrough_key(engine->sess.session, KK_KEY_ESC, 0);
                kk_session_clear(engine->sess.session);
            }
        } else {
            KkSnapshot snap;
            kk_snapshot_init(&snap);
            kk_linux_commit_composition(&engine->sess, &snap);
            if (snap.committed_text && snap.committed_text[0]) {
                ibus_engine_commit_text(ibus, ibus_text_new_from_string(snap.committed_text));
            }
            kk_snapshot_free(&snap);
        }
        engine->client_handles_focus_preedit = 0;
        engine->residue_staged = 0;
        ibus_engine_hide_preedit_text(ibus);
        ibus_engine_hide_lookup_table(ibus);
        if (engine->ui) {
            kk_ui_hide_transient(engine->ui);
        }
        update_watch_poll_state(engine);
        pthread_mutex_unlock(&g_engine_lock);
    }
}

static void keykey_engine_candidate_clicked(IBusEngine *ibus, guint index, guint button, guint state) {
    (void)button;
    (void)state;
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        return;
    }
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_select_candidate(&engine->sess, index, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}

static void keykey_engine_page_down(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        return;
    }
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_change_page(&engine->sess, 1, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}

static void keykey_engine_page_up(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        return;
    }
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_change_page(&engine->sess, 0, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}

static void on_reload_marker(GFileMonitor *monitor, GFile *file, GFile *other,
                             GFileMonitorEvent event, gpointer data) {
    (void)monitor;
    (void)file;
    (void)other;
    (void)event;
    KeyKeyEngine *engine = (KeyKeyEngine *)data;
    if (!engine->ready) return;
    pthread_mutex_lock(&g_engine_lock);
    if (kk_linux_any_session_busy()) {
        engine->reload_deferred = 1;
        pthread_mutex_unlock(&g_engine_lock);
        return;
    }
    engine->reload_deferred = 0;
    kk_linux_check_config_reload(&engine->sess, 1);
    if (engine->ui) kk_ui_refresh_appearance(engine->ui);
    sync_engine_properties(engine, 0);
    pthread_mutex_unlock(&g_engine_lock);
}

static void keykey_engine_init(KeyKeyEngine *engine) {
    engine->ready = kk_linux_session_open(&engine->sess, NULL, NULL) == 0;
    engine->ui = NULL;
    engine->reload_monitor = NULL;
    engine->prop_list = NULL;
    engine->prop_ui_lang[0] = 0;
    engine->prop_primary_im[0] = 0;
    engine->prop_custom_sig = NULL;
    engine->reload_deferred = 0;
    if (!engine->ready) {
        g_printerr("KeyKey IBus engine failed to initialize: %s\n",
                   engine->sess.runtime_error[0] ? engine->sess.runtime_error : "unknown error");
        return;
    }
    if (engine->ready) {
        char path[4200];
        snprintf(path, sizeof(path), "%s/.keykey_reload_gen", engine->sess.user_dir);
        GFile *file = g_file_new_for_path(path);
        engine->reload_monitor = g_file_monitor_file(file, G_FILE_MONITOR_WATCH_MOVES, NULL, NULL);
        g_object_unref(file);
        if (engine->reload_monitor) {
            g_signal_connect(engine->reload_monitor, "changed", G_CALLBACK(on_reload_marker), engine);
        }
    }
}

static void keykey_engine_finalize(GObject *object) {
    KeyKeyEngine *engine = (KeyKeyEngine *)object;
    if (g_active == engine) {
        g_active = NULL;
    }
    if (g_watch_engine == engine) {
        clear_watch_target();
    }
    if (engine->prop_list) {
        g_object_unref(engine->prop_list);
        engine->prop_list = NULL;
    }
    free(engine->prop_custom_sig);
    engine->prop_custom_sig = NULL;
    if (engine->ui) {
        kk_ui_destroy(engine->ui);
        engine->ui = NULL;
    }
    if (engine->reload_monitor) {
        g_file_monitor_cancel(engine->reload_monitor);
        g_object_unref(engine->reload_monitor);
        engine->reload_monitor = NULL;
    }
    if (engine->ready) {
        kk_linux_session_close(&engine->sess);
        engine->ready = 0;
    }
    G_OBJECT_CLASS(keykey_engine_parent_class)->finalize(object);
}

static void keykey_engine_set_cursor_location(IBusEngine *ibus, gint x, gint y, gint w, gint h) {
    IBUS_ENGINE_CLASS(keykey_engine_parent_class)->set_cursor_location(ibus, x, y, w, h);
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (engine->ready && !engine->secure && engine->ui) {
        kk_ui_set_caret(engine->ui, x, y, w, h);
    }
}

static void keykey_engine_set_content_type(IBusEngine *ibus, guint purpose, guint hints) {
    (void)hints;
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    int next_secure = (purpose == IBUS_INPUT_PURPOSE_PASSWORD || purpose == IBUS_INPUT_PURPOSE_PIN) ? 1 : 0;
    pthread_mutex_lock(&g_engine_lock);
    int was_secure = engine->secure;
    engine->secure = next_secure;
    if (next_secure) {
        scrub_secure_session(engine, ibus);
    } else if (was_secure && engine->ready) {
        if (engine->sess.session && engine->sess.runtime) {
            kk_session_activate(engine->sess.session, engine->sess.runtime);
        }
        if (engine->ui && g_active == engine) {
            kk_ui_set_focused(engine->ui, client_im_window_onscreen());
        }
    }
    pthread_mutex_unlock(&g_engine_lock);
}

static void keykey_engine_property_activate(IBusEngine *ibus, const gchar *prop_name, guint prop_state) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine || !prop_name || !prop_name[0]) {
        return;
    }
    if (!engine->ready) {
        if (!strcmp(prop_name, "KeyKey.Action.Preferences")) {
            ui_prefs(engine);
        }
        return;
    }
    if (strncmp(prop_name, "KeyKey.IM.", 10) == 0) {
        /* Guard against re-entrant PROP_STATE_UNCHECKED firing on radio deselection. */
        if (prop_state != PROP_STATE_CHECKED) {
            return;
        }
        const char *im_id = prop_name + 10;
        if (!im_id[0]) {
            return;
        }
        ensure_ui(engine);
        ui_select_im(engine, im_id);
        return;
    }
    if (strncmp(prop_name, "KeyKey.Rev.", 11) == 0) {
        /* Guard against re-entrant PROP_STATE_UNCHECKED firing on radio deselection. */
        if (prop_state != PROP_STATE_CHECKED) {
            return;
        }
        const char *sub = prop_name + 11;
        const char *rev_id = !strcmp(sub, "Off") ? "" : sub;
        if (engine->ui) {
            kk_ui_dismiss_tooltip(engine->ui);
        }
        kk_linux_set_reverse_lookup(&engine->sess, rev_id);
        kk_linux_signal_config_reload(engine->sess.user_dir);
        sync_engine_properties(engine, 0);
        return;
    }
    if (!strcmp(prop_name, "KeyKey.Mode.Alpha")) {
        int want = (prop_state == PROP_STATE_CHECKED) ? 1 : 0;
        KkAppearance appearance;
        kk_linux_get_appearance(&engine->sess, &appearance);
        int hw_caps = engine->ui ? (kk_ui_hw_caps_lock_on() || engine->sess.caps_lock_on) : engine->sess.caps_lock_on;
        if (!appearance.caps_lock_alphanumeric && hw_caps) {
            ensure_ui(engine);
            ui_alpha(engine);
            if (engine->prop_list) {
                for (guint idx = 0; ; idx++) {
                    IBusProperty *p = ibus_prop_list_get(engine->prop_list, idx);
                    if (!p) break;
                    const gchar *k = ibus_property_get_key(p);
                    if (k && !strcmp(k, "KeyKey.Mode.Alpha")) {
                        ibus_property_set_state(p, engine->sess.alphanumeric ? PROP_STATE_CHECKED : PROP_STATE_UNCHECKED);
                        ibus_engine_update_property(IBUS_ENGINE(engine), p);
                        break;
                    }
                }
            }
        } else if (engine->sess.alphanumeric != want) {
            ensure_ui(engine);
            ui_alpha(engine);
        } else {
            sync_engine_properties(engine, 0);
        }
        return;
    }
    if (!strcmp(prop_name, "KeyKey.Mode.FullWidth")) {
        int want = (prop_state == PROP_STATE_CHECKED) ? 1 : 0;
        if (engine->sess.full_width != want) {
            ensure_ui(engine);
            ui_width(engine);
        } else {
            sync_engine_properties(engine, 0);
        }
        return;
    }
    if (!strcmp(prop_name, "KeyKey.Mode.Simplified")) {
        int want = (prop_state == PROP_STATE_CHECKED) ? 1 : 0;
        if ((kk_linux_is_sc(&engine->sess) ? 1 : 0) != want) {
            ensure_ui(engine);
            ui_simp(engine);
        } else {
            sync_engine_properties(engine, 0);
        }
        return;
    }
    if (!strcmp(prop_name, "KeyKey.UI.FloatingBar")) {
        int show = (prop_state == PROP_STATE_CHECKED) ? 1 : 0;
        KkPlist *plist = kk_linux_plist_open(&engine->sess, NULL);
        kk_linux_plist_set_bool(plist, "ShouldShowFloatingBar", show);
        int wrote = kk_linux_plist_write(plist);
        kk_linux_plist_close(plist);
        if (!wrote) {
            g_warning("KeyKey IBus: failed to persist ShouldShowFloatingBar in %s/com.keykeywin.KeyKey.plist",
                      engine->sess.user_dir);
            sync_engine_properties(engine, 0);
            return;
        }
        kk_linux_reload(&engine->sess);
        kk_linux_signal_config_reload(engine->sess.user_dir);
        ensure_ui(engine);
        if (engine->ui) {
            kk_ui_refresh_appearance(engine->ui);
            kk_ui_set_im_active(engine->ui, 1);
            kk_ui_set_focused(engine->ui, g_active == engine ? client_im_window_onscreen() : kk_ui_is_focused(engine->ui));
            kk_ui_set_bar_visible(engine->ui, show);
        }
        sync_engine_properties(engine, 0);
        return;
    }
    if (!strcmp(prop_name, "KeyKey.Tool.Symbols")) {
        ensure_ui(engine);
        if (engine->ui) {
            kk_ui_toggle_symbols(engine->ui);
        }
        return;
    }
    if (!strcmp(prop_name, "KeyKey.Tool.Punctuation")) {
        ensure_ui(engine);
        if (engine->ui) {
            kk_ui_toggle_punctuation(engine->ui);
        }
        return;
    }
    if (!strcmp(prop_name, "KeyKey.Action.Preferences")) {
        ui_prefs(engine);
        return;
    }
}

static void keykey_engine_class_init(KeyKeyEngineClass *klass) {
    IBusEngineClass *engine_class = IBUS_ENGINE_CLASS(klass);
    GObjectClass *object_class = G_OBJECT_CLASS(klass);
    engine_class->process_key_event = keykey_engine_process_key_event;
    engine_class->enable = keykey_engine_enable;
    engine_class->disable = keykey_engine_disable;
    engine_class->focus_in = keykey_engine_focus_in;
    engine_class->focus_out = keykey_engine_focus_out;
    engine_class->reset = keykey_engine_reset;
    engine_class->candidate_clicked = keykey_engine_candidate_clicked;
    engine_class->page_up = keykey_engine_page_up;
    engine_class->page_down = keykey_engine_page_down;
    engine_class->property_activate = keykey_engine_property_activate;
    engine_class->set_cursor_location = keykey_engine_set_cursor_location;
    engine_class->set_content_type = keykey_engine_set_content_type;
    object_class->finalize = keykey_engine_finalize;
}

static void start_ibus(void) {
    /* KeyKey draws parentless GTK_WINDOW_POPUP IME chrome positioned via
     * gtk_window_move(). Prefer X11/Xwayland (ubuntu-session Depends: xwayland)
     * with Wayland fallback unless the user explicitly overrides GDK_BACKEND. */
    setenv("GDK_BACKEND", "x11,wayland", 0);
    XInitThreads();
    ibus_init();
    gtk_init_check(NULL, NULL);
    g_bus = ibus_bus_new();
    if (!ibus_bus_is_connected(g_bus)) {
        g_printerr("KeyKey: cannot connect to IBus daemon\n");
        exit(1);
    }
    IBusFactory *factory = ibus_factory_new(ibus_bus_get_connection(g_bus));
    ibus_factory_add_engine(factory, "keykey", KEYKEY_TYPE_ENGINE);
    ibus_bus_request_name(g_bus, "org.freedesktop.IBus.KeyKey", 0);
    ibus_main();
}

int main(int argc, char **argv) {
    int ibus_mode = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            printf("Usage: ibus-engine-keykey --ibus\n");
            return 0;
        }
        if (!strcmp(argv[i], "--ibus")) {
            ibus_mode = 1;
        }
    }
    if (!ibus_mode) {
        g_printerr("ibus-engine-keykey is started by IBus. Use --ibus.\n");
        return 1;
    }
    start_ibus();
    return 0;
}
