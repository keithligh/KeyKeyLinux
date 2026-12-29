/* KeyKey Ubuntu typing pad: practice with the same chrome as the system IME. */
#include "keykey_linux.h"
#include "keykey_ui.h"

#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

typedef struct {
    KkLinuxSession sess;
    GFileMonitor *reload_monitor;
    KkUiHost *ui;
    GtkWidget *window;
    GtkWidget *text_view;
    GtkWidget *status;
    GtkTextMark *preedit_mark;
    int preedit_chars;
    int reload_deferred;
} PadApp;

static const char *pad_pick(const char *lang, const char *hk, const char *cn, const char *en) {
    if (lang && !strncasecmp(lang, "en", 2)) return en;
    if (lang && (strstr(lang, "CN") || strstr(lang, "cn") || strstr(lang, "Hans"))) return cn;
    return hk;
}

static void pad_boot_language(char *out, size_t out_len) {
    char locale[16];
    char user_dir[4096];
    char path[4200];
    FILE *f;
    kk_linux_detect_system_locale(locale, sizeof(locale));
    snprintf(out, out_len, "%s", !strcmp(locale, "zh_CN") ? "zh-CN" : "zh-HK");
    {
        const char *sys = getenv("LANGUAGE");
        if (!sys || !sys[0]) sys = getenv("LC_ALL");
        if (!sys || !sys[0]) sys = getenv("LC_MESSAGES");
        if (!sys || !sys[0]) sys = getenv("LANG");
        if (sys && !strncasecmp(sys, "en", 2)) {
            snprintf(out, out_len, "en");
        }
    }
    kk_resolve_user_dir(user_dir, sizeof(user_dir));
    snprintf(path, sizeof(path), "%s/com.keykeywin.KeyKey.plist", user_dir);
    f = fopen(path, "r");
    if (!f) return;
    char line[512];
    int saw_key = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "<key>UiLanguage</key>")) {
            saw_key = 1;
            continue;
        }
        if (saw_key) {
            char *start = strstr(line, "<string>");
            char *end = strstr(line, "</string>");
            if (start && end && end > start) {
                start += 8;
                *end = 0;
                if (!strncasecmp(start, "en", 2)) snprintf(out, out_len, "en");
                else if (strstr(start, "CN") || strstr(start, "cn") || strstr(start, "Hans")) {
                    snprintf(out, out_len, "zh-CN");
                } else {
                    snprintf(out, out_len, "zh-HK");
                }
            }
            break;
        }
    }
    fclose(f);
}

static const char *pad_t(PadApp *app, const char *hk, const char *cn, const char *en) {
    KkAppearance appearance;
    kk_linux_get_appearance(&app->sess, &appearance);
    const char *lang = appearance.ui_language[0] ? appearance.ui_language : "zh-HK";
    return pad_pick(lang, hk, cn, en);
}

static void clear_preedit(PadApp *app) {
    if (!app->text_view || !app->preedit_mark || app->preedit_chars <= 0) {
        return;
    }
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->text_view));
    GtkTextIter start, end;
    gtk_text_buffer_get_iter_at_mark(buf, &start, app->preedit_mark);
    end = start;
    gtk_text_iter_forward_chars(&end, app->preedit_chars);
    gtk_text_buffer_delete(buf, &start, &end);
    app->preedit_chars = 0;
}

static void insert_committed(PadApp *app, const char *text) {
    if (!text || !text[0]) {
        return;
    }
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->text_view));
    gtk_text_buffer_insert_at_cursor(buf, text, -1);
}

static void show_preedit(PadApp *app, const KkSnapshot *snap) {
    if (!app->text_view) {
        return;
    }
    clear_preedit(app);
    KkAppearance appearance;
    kk_linux_get_appearance(&app->sess, &appearance);
    if (appearance.use_floating_input_buffer || !snap->composing_text || !snap->composing_text[0]) {
        return;
    }
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->text_view));
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buf, &end);
    gtk_text_buffer_move_mark(buf, app->preedit_mark, &end);
    GtkTextTagTable *tags = gtk_text_buffer_get_tag_table(buf);
    GtkTextTag *single = gtk_text_tag_table_lookup(tags, "kk-preedit");
    GtkTextTag *thick = gtk_text_tag_table_lookup(tags, "kk-preedit-hl");
    GtkTextTag *reading = gtk_text_tag_table_lookup(tags, "kk-preedit-reading");
    unsigned hr = 0, hg = 0, hb = 0;
    kk_ui_highlight_rgb(&appearance, &hr, &hg, &hb);
    char bg[16];
    snprintf(bg, sizeof(bg), "#%02X%02X%02X", hr, hg, hb);
    if (thick) g_object_set(thick, "background", bg, "foreground", "#ffffff", NULL);
    gtk_text_buffer_insert_with_tags(buf, &end, snap->composing_text, -1, single, NULL);
    guint len = (guint)g_utf8_strlen(snap->composing_text, -1);
    app->preedit_chars = (int)len;
    for (uint32_t i = 0; i < snap->highlight_count; i++) {
        guint start = kk_linux_utf16_to_chars(snap->composing_text, snap->highlight_starts[i]);
        guint stop = kk_linux_utf16_to_chars(snap->composing_text, snap->highlight_starts[i] + snap->highlight_lengths[i]);
        if (stop > len) stop = len;
        if (start < stop) {
            GtkTextIter a, b;
            gtk_text_buffer_get_iter_at_mark(buf, &a, app->preedit_mark);
            b = a;
            gtk_text_iter_forward_chars(&a, (gint)start);
            gtk_text_iter_forward_chars(&b, (gint)stop);
            gtk_text_buffer_apply_tag(buf, thick, &a, &b);
        }
    }
    if (snap->reading_length_utf16 > 0) {
        guint start = kk_linux_utf16_to_chars(snap->composing_text, snap->reading_start_utf16);
        guint stop = kk_linux_utf16_to_chars(snap->composing_text, snap->reading_start_utf16 + snap->reading_length_utf16);
        if (stop > len) stop = len;
        if (start < stop) {
            GtkTextIter a, b;
            gtk_text_buffer_get_iter_at_mark(buf, &a, app->preedit_mark);
            b = a;
            gtk_text_iter_forward_chars(&a, (gint)start);
            gtk_text_iter_forward_chars(&b, (gint)stop);
            gtk_text_buffer_apply_tag(buf, reading ? reading : single, &a, &b);
        }
    }
}

static void update_caret(PadApp *app) {
    if (!app->ui || !app->window || !app->text_view) {
        return;
    }
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->text_view));
    GtkTextIter iter;
    gtk_text_buffer_get_iter_at_mark(buf, &iter, gtk_text_buffer_get_insert(buf));
    GdkRectangle loc;
    gtk_text_view_get_iter_location(GTK_TEXT_VIEW(app->text_view), &iter, &loc);
    gint wx = 0, wy = 0;
    gtk_text_view_buffer_to_window_coords(GTK_TEXT_VIEW(app->text_view), GTK_TEXT_WINDOW_WIDGET, loc.x, loc.y, &wx, &wy);
    GdkWindow *gdk_win = gtk_widget_get_window(app->text_view);
    if (!gdk_win) {
        gint x = 0, y = 0;
        gtk_window_get_position(GTK_WINDOW(app->window), &x, &y);
        kk_ui_set_caret(app->ui, x + 28, y + 120, 12, 22);
        return;
    }
    gint ox = 0, oy = 0;
    gdk_window_get_origin(gdk_win, &ox, &oy);
    kk_ui_set_caret(app->ui, ox + wx, oy + wy, loc.width > 0 ? loc.width : 8, loc.height > 0 ? loc.height : 18);
}

static void apply_snap(PadApp *app, KkSnapshot *snap) {
    clear_preedit(app);
    if (snap->committed_text && snap->committed_text[0]) {
        insert_committed(app, snap->committed_text);
    }
    show_preedit(app, snap);
    if (app->ui) {
        update_caret(app);
        kk_ui_apply_snapshot(app->ui, snap);
    }
    char *im = kk_linux_primary_im_localized(&app->sess);
    char status[512];
    snprintf(status, sizeof(status),
             pad_t(app,
                   "目前輸入法：%s    點按 [半/全] 切換全半形    Ctrl+\\ 切換    Ctrl+Alt+. 符號表    Ctrl+Alt+, 標點鍵盤    1–9,0 選字",
                   "当前输入法：%s    点按 [半/全] 切换全半角    Ctrl+\\ 切换    Ctrl+Alt+. 符号表    Ctrl+Alt+, 标点键盘    1–9,0 选字",
                   "Current input method: %s    Click [半/全] Full/Half-width    Ctrl+\\ cycle    Ctrl+Alt+. symbols    Ctrl+Alt+, punctuation    1–9,0 select"),
             im && im[0] ? im : "KeyKey");
    gtk_label_set_text(GTK_LABEL(app->status), status);
    free(im);
}

static void ui_cycle(void *user) {
    PadApp *app = (PadApp *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_cycle_im_toast(&app->sess, &snap);
    apply_snap(app, &snap);
    kk_snapshot_free(&snap);
}
static void ui_select_im(void *user, const char *identifier) {
    PadApp *app = (PadApp *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_select_im(&app->sess, identifier, &snap);
    apply_snap(app, &snap);
    kk_snapshot_free(&snap);
}
static void ui_alpha(void *user) {
    PadApp *app = (PadApp *)user;
    if (app->ui) {
        kk_ui_dismiss_tooltip(app->ui);
    }
    int hw_caps = app->ui ? (kk_ui_hw_caps_lock_on() || app->sess.caps_lock_on) : app->sess.caps_lock_on;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_click_alpha_indicator(&app->sess, hw_caps, &snap);
    apply_snap(app, &snap);
    kk_snapshot_free(&snap);
}
static void ui_width(void *user) {
    PadApp *app = (PadApp *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_toggle_full_width_toast(&app->sess, &snap);
    apply_snap(app, &snap);
    kk_snapshot_free(&snap);
}
static void ui_simp(void *user) {
    PadApp *app = (PadApp *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_toggle_sc_toast(&app->sess, &snap);
    apply_snap(app, &snap);
    kk_snapshot_free(&snap);
}
static void ui_select(void *user, uint32_t idx) {
    PadApp *app = (PadApp *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_select_candidate(&app->sess, idx, &snap);
    apply_snap(app, &snap);
    kk_snapshot_free(&snap);
}
static void ui_page(void *user, int next) {
    PadApp *app = (PadApp *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_change_page(&app->sess, next, &snap);
    apply_snap(app, &snap);
    kk_snapshot_free(&snap);
}
static void ui_commit(void *user, const char *text) {
    PadApp *app = (PadApp *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_commit_text(&app->sess, text, &snap);
    apply_snap(app, &snap);
    kk_snapshot_free(&snap);
}
static void ui_commit_composition(void *user) {
    PadApp *app = (PadApp *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_commit_composition(&app->sess, &snap);
    apply_snap(app, &snap);
    kk_snapshot_free(&snap);
}
static void ui_prefs(void *user) {
    (void)user;
    g_spawn_command_line_async("keykey-preferences", NULL);
}
static void ui_pad(void *user) {
    (void)user;
}

static gboolean on_key(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    (void)widget;
    PadApp *app = (PadApp *)data;
    if (event->type != GDK_KEY_PRESS && event->type != GDK_KEY_RELEASE) {
        return FALSE;
    }
    if ((event->state & GDK_CONTROL_MASK) && (event->keyval == GDK_KEY_c || event->keyval == GDK_KEY_v ||
                                              event->keyval == GDK_KEY_x || event->keyval == GDK_KEY_a ||
                                              event->keyval == GDK_KEY_z)) {
        if (event->type == GDK_KEY_PRESS && app->sess.session) {
            kk_linux_reset_shift_hold(&app->sess);
    kk_session_note_passthrough_key(app->sess.session, KK_KEY_ESC, 0);
        }
        return FALSE;
    }

    if (event->type == GDK_KEY_PRESS && app->ui &&
        event->keyval != GDK_KEY_Shift_L && event->keyval != GDK_KEY_Shift_R &&
        event->keyval != GDK_KEY_Control_L && event->keyval != GDK_KEY_Control_R &&
        event->keyval != GDK_KEY_Alt_L && event->keyval != GDK_KEY_Alt_R &&
        event->keyval != GDK_KEY_Super_L && event->keyval != GDK_KEY_Super_R &&
        event->keyval != GDK_KEY_Caps_Lock) {
        kk_ui_dismiss_tooltip(app->ui);
    }
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_handle_key_ex(&app->sess, event->keyval, event->hardware_keycode, event->state, event->type == GDK_KEY_RELEASE, &snap);
    int pure_mod = event->keyval == GDK_KEY_Shift_L || event->keyval == GDK_KEY_Shift_R ||
                   event->keyval == GDK_KEY_Control_L || event->keyval == GDK_KEY_Control_R ||
                   event->keyval == GDK_KEY_Alt_L || event->keyval == GDK_KEY_Alt_R ||
                   event->keyval == GDK_KEY_Super_L || event->keyval == GDK_KEY_Super_R ||
                   event->keyval == GDK_KEY_Caps_Lock;
    if (pure_mod && (snap.handled || (event->type == GDK_KEY_PRESS && event->keyval == GDK_KEY_Caps_Lock)) && app->ui) {
        kk_ui_dismiss_tooltip(app->ui);
    }
    if (snap.handled || snap.state_changed ||
        (snap.committed_text && snap.committed_text[0]) ||
        (snap.tool_tip_text && snap.tool_tip_text[0]) ||
        (snap.status_toast && snap.status_toast[0]) ||
        snap.beep || snap.open_symbol_window || snap.open_punctuation_keyboard) {
        apply_snap(app, &snap);
    }
    int handled = snap.handled;
    kk_snapshot_free(&snap);
    if (app->reload_deferred && !kk_linux_any_session_busy()) {
        app->reload_deferred = 0;
        kk_linux_check_config_reload(&app->sess, 1);
        if (app->ui) kk_ui_refresh_appearance(app->ui);
    }
    return handled ? TRUE : FALSE;
}

static void on_pad_reload(GFileMonitor *monitor, GFile *file, GFile *other,
                          GFileMonitorEvent event, gpointer data) {
    (void)monitor;
    (void)file;
    (void)other;
    (void)event;
    PadApp *app = (PadApp *)data;
    if (kk_linux_any_session_busy()) {
        app->reload_deferred = 1;
        return;
    }
    app->reload_deferred = 0;
    kk_linux_check_config_reload(&app->sess, 1);
    if (app->ui) kk_ui_refresh_appearance(app->ui);
}

static void on_clear(GtkButton *button, gpointer data) {
    (void)button;
    PadApp *app = (PadApp *)data;
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->text_view));
    gtk_text_buffer_set_text(buf, "", -1);
    app->preedit_chars = 0;
    if (app->preedit_mark) {
        GtkTextIter start;
        gtk_text_buffer_get_start_iter(buf, &start);
        gtk_text_buffer_move_mark(buf, app->preedit_mark, &start);
    }
    kk_linux_reset_shift_hold(&app->sess);
    kk_session_note_passthrough_key(app->sess.session, KK_KEY_ESC, 0);
    kk_session_clear(app->sess.session);
    if (app->ui) {
        kk_ui_hide_transient(app->ui);
    }
}

static void on_destroy(GtkWidget *widget, gpointer data) {
    (void)widget;
    PadApp *app = (PadApp *)data;
    if (app->ui) {
        kk_ui_destroy(app->ui);
        app->ui = NULL;
    }
    kk_linux_session_close(&app->sess);
    gtk_main_quit();
}

static gboolean on_pad_focus(GtkWidget *widget, GdkEventFocus *event, gpointer data) {
    (void)widget;
    PadApp *app = (PadApp *)data;
    if (!app->ui) return FALSE;
    if (event->in) {
        app->sess.caps_lock_on = kk_ui_hw_caps_lock_on();
        if (app->reload_deferred && !kk_linux_any_session_busy()) {
            app->reload_deferred = 0;
            kk_linux_check_config_reload(&app->sess, 1);
        } else {
            kk_linux_check_config_reload(&app->sess, 0);
        }
    } else {
        if (app->ui && kk_ui_gear_menu_open(app->ui)) {
            return FALSE;
        }
        KkSnapshot snap;
        kk_snapshot_init(&snap);
        kk_linux_focus_out(&app->sess, &snap);
        apply_snap(app, &snap);
        kk_snapshot_free(&snap);
        kk_session_activate(app->sess.session, app->sess.runtime);
    }
    kk_ui_set_focused(app->ui, event->in ? 1 : 0);
    return FALSE;
}

int main(int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            printf("Usage: keykey-pad\n");
            return 0;
        }
    }
    /* Typing pad shares KkUiHost parentless GTK_WINDOW_POPUP panels; prefer
     * X11/Xwayland positioning with Wayland fallback unless overridden. */
    setenv("GDK_BACKEND", "x11,wayland", 0);
    gtk_init(&argc, &argv);

    PadApp app;
    memset(&app, 0, sizeof(app));
    if (kk_linux_session_open(&app.sess, NULL, NULL) != 0) {
        char lang[16];
        pad_boot_language(lang, sizeof(lang));
        GtkWidget *dialog = gtk_message_dialog_new(
            NULL, 0, GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE, "%s",
            pad_pick(lang,
                     "無法載入 KeyKey 詞庫。請確認 Databases/KeyKeyLexicon.klm 存在。",
                     "无法加载 KeyKey 词库。请确认 Databases/KeyKeyLexicon.klm 存在。",
                     "Could not load the KeyKey lexicon. Confirm that Databases/KeyKeyLexicon.klm exists."));
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return 1;
    }

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app.window), pad_t(&app, "KeyKey 打字練習", "KeyKey 打字练习", "KeyKey Typing Pad"));
    gtk_window_set_default_size(GTK_WINDOW(app.window), 860, 620);
    g_signal_connect(app.window, "destroy", G_CALLBACK(on_destroy), &app);
    g_signal_connect(app.window, "key-press-event", G_CALLBACK(on_key), &app);
    g_signal_connect(app.window, "key-release-event", G_CALLBACK(on_key), &app);
    g_signal_connect(app.window, "focus-in-event", G_CALLBACK(on_pad_focus), &app);
    g_signal_connect(app.window, "focus-out-event", G_CALLBACK(on_pad_focus), &app);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(root), 18);
    gtk_container_add(GTK_CONTAINER(app.window), root);

    GtkWidget *title = gtk_label_new(pad_t(&app, "KeyKey 打字練習", "KeyKey 打字练习", "KeyKey Typing Pad"));
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), title, FALSE, FALSE, 0);

    GtkWidget *sub = gtk_label_new(pad_t(&app,
        "這是與系統輸入法同一套浮動狀態列、候選窗、符號表和標點鍵盤。先試 mgoi，再按空白鍵，應出現「唔該」。",
        "这是与系统输入法同一套浮动状态栏、候选窗、符号表和标点键盘。先试 mgoi，再按空格键，应出现“唔该”。",
        "This pad uses the same floating bar, candidate panel, symbol table, and punctuation keyboard as the system input method. Type mgoi, then Space, to commit 唔該."));
    gtk_label_set_line_wrap(GTK_LABEL(sub), TRUE);
    gtk_widget_set_halign(sub, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), sub, FALSE, FALSE, 0);

    GtkWidget *clear = gtk_button_new_with_label(pad_t(&app, "清除", "清除", "Clear"));
    g_signal_connect(clear, "clicked", G_CALLBACK(on_clear), &app);
    gtk_box_pack_start(GTK_BOX(root), clear, FALSE, FALSE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    app.text_view = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(app.text_view), GTK_WRAP_WORD_CHAR);
    gtk_widget_set_can_focus(app.text_view, FALSE);
    {
        GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app.text_view));
        gtk_text_buffer_create_tag(buf, "kk-preedit", "underline", PANGO_UNDERLINE_SINGLE, NULL);
        gtk_text_buffer_create_tag(buf, "kk-preedit-hl",
                                   "underline", PANGO_UNDERLINE_DOUBLE,
                                   "foreground", "#ffffff",
                                   NULL);
        gtk_text_buffer_create_tag(buf, "kk-preedit-reading",
                                   "underline", PANGO_UNDERLINE_DOUBLE,
                                   NULL);
        GtkTextIter end;
        gtk_text_buffer_get_end_iter(buf, &end);
        app.preedit_mark = gtk_text_buffer_create_mark(buf, "kk-preedit-mark", &end, TRUE);
    }
    gtk_container_add(GTK_CONTAINER(scroll), app.text_view);
    gtk_box_pack_start(GTK_BOX(root), scroll, TRUE, TRUE, 0);

    app.status = gtk_label_new("");
    gtk_widget_set_halign(app.status, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), app.status, FALSE, FALSE, 0);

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
        .open_prefs = ui_prefs,
        .open_pad = ui_pad,
        .user = &app
    };
    app.ui = kk_ui_create(&app.sess, &cb);
    kk_ui_set_im_active(app.ui, 1);
    kk_ui_set_focused(app.ui, 1);
    {
        char path[4200];
        snprintf(path, sizeof(path), "%s/.keykey_reload_gen", app.sess.user_dir);
        GFile *file = g_file_new_for_path(path);
        app.reload_monitor = g_file_monitor_file(file, G_FILE_MONITOR_NONE, NULL, NULL);
        g_object_unref(file);
        if (app.reload_monitor) {
            g_signal_connect(app.reload_monitor, "changed", G_CALLBACK(on_pad_reload), &app);
        }
    }

    KkSnapshot snap;
    kk_snapshot_init(&snap);
    apply_snap(&app, &snap);
    kk_snapshot_free(&snap);

    gtk_widget_show_all(app.window);
    gtk_widget_grab_focus(app.window);
    gtk_main();
    return 0;
}
