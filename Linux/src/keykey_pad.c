/* KeyKey Ubuntu typing pad: try Cantonese and the rest of the suite offline. */
#include "keykey_linux.h"

#include <gtk/gtk.h>
#include <string.h>

typedef struct {
    KkLinuxSession sess;
    GtkWidget *window;
    GtkWidget *text_view;
    GtkWidget *preedit;
    GtkWidget *candidates;
    GtkWidget *status;
    GtkWidget *im_combo;
    GtkCssProvider *css;
} PadApp;

static void on_im_changed(GtkComboBox *combo, gpointer data);

static const char *PAD_CSS =
    "window { background: #1b1224; }"
    ".kk-title { color: #f4e9ff; font-size: 22px; font-weight: 700; }"
    ".kk-sub { color: #cbb6de; }"
    ".kk-preedit { background: #2a1b38; color: #ffe9a8; padding: 10px; border-radius: 8px; font-size: 20px; }"
    ".kk-cand { background: #24162f; color: #f7f1ff; padding: 8px; border-radius: 8px; font-size: 18px; }"
    ".kk-status { color: #d7c4ea; }"
    "textview, textview text { background: #120c18; color: #f7f1ff; font-size: 18px; }"
    "button { background: #5b2d86; color: white; }";

static void refresh_im_combo(PadApp *app) {
    g_signal_handlers_block_by_func(app->im_combo, G_CALLBACK(on_im_changed), app);
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(app->im_combo));
    KkImInfo ims[32];
    int n = kk_linux_available_ims(&app->sess, ims, 32);
    char *current = kk_bytes_to_cstr(kk_runtime_primary_im(app->sess.runtime));
    int active = 0;
    for (int i = 0; i < n; i++) {
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->im_combo), ims[i].identifier, ims[i].localized_name);
        if (!strcmp(ims[i].identifier, current)) {
            active = i;
        }
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->im_combo), active);
    free(current);
    g_signal_handlers_unblock_by_func(app->im_combo, G_CALLBACK(on_im_changed), app);
}

static void update_chrome(PadApp *app, KkSnapshot *snap) {
    char *im = kk_linux_primary_im_localized(&app->sess);
    char status[512];
    snprintf(status, sizeof(status), "目前輸入法：%s    Ctrl+\\ 切換    1–9,0 選字    空白鍵送出或翻頁", im);
    gtk_label_set_text(GTK_LABEL(app->status), status);

    if (snap && snap->composing_text && snap->composing_text[0]) {
        gtk_label_set_text(GTK_LABEL(app->preedit), snap->composing_text);
    } else if (im && strstr(im, "智慧粵語")) {
        gtk_label_set_text(GTK_LABEL(app->preedit), "在下方輸入。例如：mgoi 然後空白鍵 → 唔該");
    } else {
        gtk_label_set_text(GTK_LABEL(app->preedit), "在下方輸入。候選字出現後可用 1–9、0 選字；部分碼表需先按空白鍵叫出候選。");
    }
    free(im);

    GString *line = g_string_new("");
    if (snap && snap->candidate_visible) {
        if (snap->candidate_header && snap->candidate_header[0]) {
            g_string_append_printf(line, "%s\n", snap->candidate_header);
        }
        const char *sel = snap->selection_keys && snap->selection_keys[0] ? snap->selection_keys : "1234567890";
        for (uint32_t i = 0; i < snap->candidate_count; i++) {
            char key = i < strlen(sel) ? sel[i] : '?';
            int hi = (int)i == (int)snap->highlighted_candidate_index;
            g_string_append_printf(line, "%s%c %s%s   ", hi ? "▶" : " ", key, snap->candidates[i], hi ? " ◀" : "");
        }
        if (snap->page_count > 1) {
            g_string_append_printf(line, "\n第 %u / %u 頁", snap->current_page + 1, snap->page_count);
        }
    } else {
        g_string_append(line, "候選字會顯示在這裡。");
    }
    gtk_label_set_text(GTK_LABEL(app->candidates), line->str);
    g_string_free(line, TRUE);
}

static void insert_committed(PadApp *app, const char *text) {
    if (!text || !text[0]) {
        return;
    }
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->text_view));
    gtk_text_buffer_insert_at_cursor(buf, text, -1);
}

static gboolean on_key(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    (void)widget;
    PadApp *app = (PadApp *)data;
    if (event->type != GDK_KEY_PRESS) {
        return FALSE;
    }
    /* Let standard editing shortcuts through. */
    if ((event->state & GDK_CONTROL_MASK) && (event->keyval == GDK_KEY_c || event->keyval == GDK_KEY_v ||
                                              event->keyval == GDK_KEY_x || event->keyval == GDK_KEY_a ||
                                              event->keyval == GDK_KEY_z)) {
        return FALSE;
    }

    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_handle_key(&app->sess, event->keyval, event->state, 0, &snap);
    if (snap.open_symbol_window || snap.open_punctuation_keyboard) {
        gtk_label_set_text(GTK_LABEL(app->candidates),
                           snap.open_symbol_window ? "符號表：請用 Ctrl+Alt+. 對應的候選，或繼續打字。"
                                                   : "標點鍵盤：請繼續輸入標點鍵。");
    }
    if (snap.committed_text && snap.committed_text[0]) {
        insert_committed(app, snap.committed_text);
    }
    update_chrome(app, &snap);
    int handled = snap.handled;
    kk_snapshot_free(&snap);
    return handled ? TRUE : FALSE;
}

static void on_im_changed(GtkComboBox *combo, gpointer data) {
    PadApp *app = (PadApp *)data;
    const char *id = gtk_combo_box_get_active_id(combo);
    if (!id) {
        return;
    }
    kk_linux_set_primary_im(&app->sess, id);
    kk_session_clear(app->sess.session);
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    update_chrome(app, &snap);
    kk_snapshot_free(&snap);
}

static void on_clear(GtkButton *button, gpointer data) {
    (void)button;
    PadApp *app = (PadApp *)data;
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->text_view));
    gtk_text_buffer_set_text(buf, "", -1);
    kk_session_clear(app->sess.session);
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    update_chrome(app, &snap);
    kk_snapshot_free(&snap);
}

static void on_destroy(GtkWidget *widget, gpointer data) {
    (void)widget;
    PadApp *app = (PadApp *)data;
    kk_linux_session_close(&app->sess);
    gtk_main_quit();
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);

    PadApp app;
    memset(&app, 0, sizeof(app));
    if (kk_linux_session_open(&app.sess, NULL, NULL) != 0) {
        GtkWidget *dialog = gtk_message_dialog_new(NULL, 0, GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE,
                                                   "無法載入 KeyKey 詞庫。請確認 Databases/KeyKeyLexicon.klm 存在。");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return 1;
    }

    app.css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(app.css, PAD_CSS, -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
                                              GTK_STYLE_PROVIDER(app.css),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app.window), "KeyKey 打字練習");
    gtk_window_set_default_size(GTK_WINDOW(app.window), 860, 620);
    g_signal_connect(app.window, "destroy", G_CALLBACK(on_destroy), &app);
    g_signal_connect(app.window, "key-press-event", G_CALLBACK(on_key), &app);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(root), 18);
    gtk_container_add(GTK_CONTAINER(app.window), root);

    GtkWidget *title = gtk_label_new("KeyKey for Ubuntu");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(title), "kk-title");
    gtk_box_pack_start(GTK_BOX(root), title, FALSE, FALSE, 0);

    GtkWidget *sub = gtk_label_new("粵語優先的繁體中文輸入法。這個練習窗可直接試打，不必先把 IBus 設成系統輸入法。");
    gtk_label_set_line_wrap(GTK_LABEL(sub), TRUE);
    gtk_widget_set_halign(sub, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(sub), "kk-sub");
    gtk_box_pack_start(GTK_BOX(root), sub, FALSE, FALSE, 0);

    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(root), row, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row), gtk_label_new("輸入法"), FALSE, FALSE, 0);
    app.im_combo = gtk_combo_box_text_new();
    g_signal_connect(app.im_combo, "changed", G_CALLBACK(on_im_changed), &app);
    gtk_box_pack_start(GTK_BOX(row), app.im_combo, TRUE, TRUE, 0);
    GtkWidget *clear = gtk_button_new_with_label("清除");
    g_signal_connect(clear, "clicked", G_CALLBACK(on_clear), &app);
    gtk_box_pack_start(GTK_BOX(row), clear, FALSE, FALSE, 0);

    app.preedit = gtk_label_new("");
    gtk_widget_set_halign(app.preedit, GTK_ALIGN_START);
    gtk_label_set_line_wrap(GTK_LABEL(app.preedit), TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(app.preedit), "kk-preedit");
    gtk_box_pack_start(GTK_BOX(root), app.preedit, FALSE, FALSE, 0);

    app.candidates = gtk_label_new("");
    gtk_widget_set_halign(app.candidates, GTK_ALIGN_START);
    gtk_label_set_line_wrap(GTK_LABEL(app.candidates), TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(app.candidates), "kk-cand");
    gtk_box_pack_start(GTK_BOX(root), app.candidates, FALSE, FALSE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    app.text_view = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(app.text_view), GTK_WRAP_WORD_CHAR);
    gtk_widget_set_can_focus(app.text_view, FALSE);
    gtk_container_add(GTK_CONTAINER(scroll), app.text_view);
    gtk_box_pack_start(GTK_BOX(root), scroll, TRUE, TRUE, 0);

    app.status = gtk_label_new("");
    gtk_widget_set_halign(app.status, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(app.status), "kk-status");
    gtk_box_pack_start(GTK_BOX(root), app.status, FALSE, FALSE, 0);

    refresh_im_combo(&app);
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    update_chrome(&app, &snap);
    kk_snapshot_free(&snap);

    gtk_widget_show_all(app.window);
    gtk_widget_grab_focus(app.window);
    gtk_main();
    return 0;
}
