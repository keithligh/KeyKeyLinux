/* KeyKey Ubuntu typing pad: practice with the same chrome as the system IME. */
#include "keykey_linux.h"
#include "keykey_ui.h"

#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    KkLinuxSession sess;
    KkUiHost *ui;
    GtkWidget *window;
    GtkWidget *text_view;
    GtkWidget *status;
} PadApp;

static void insert_committed(PadApp *app, const char *text) {
    if (!text || !text[0]) {
        return;
    }
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->text_view));
    gtk_text_buffer_insert_at_cursor(buf, text, -1);
}

static void update_caret(PadApp *app) {
    if (!app->ui || !app->window) {
        return;
    }
    gint x = 0, y = 0, w = 0, h = 0;
    gtk_window_get_position(GTK_WINDOW(app->window), &x, &y);
    gtk_window_get_size(GTK_WINDOW(app->window), &w, &h);
    kk_ui_set_caret(app->ui, x + 28, y + h - 80, 12, 22);
    (void)w;
    (void)h;
}

static void apply_snap(PadApp *app, KkSnapshot *snap) {
    if (snap->committed_text && snap->committed_text[0]) {
        insert_committed(app, snap->committed_text);
    }
    if (app->ui) {
        update_caret(app);
        kk_ui_apply_snapshot(app->ui, snap);
    }
    char *im = kk_linux_primary_im_localized(&app->sess);
    char status[512];
    snprintf(status, sizeof(status),
             "目前輸入法：%s    Ctrl+\\ 切換    Ctrl+Alt+. 符號表    Ctrl+Alt+, 標點鍵盤    1–9,0 選字",
             im && im[0] ? im : "KeyKey");
    gtk_label_set_text(GTK_LABEL(app->status), status);
    free(im);
}

static void ui_cycle(void *user) {
    PadApp *app = (PadApp *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    if (kk_session_is_composing(app->sess.session) || kk_session_is_candidate_visible(app->sess.session)) {
        char *residue = kk_bytes_to_cstr(kk_session_residue_text(app->sess.session, app->sess.runtime));
        if (residue && residue[0]) {
            free(snap.committed_text);
            snap.committed_text = residue;
        } else {
            free(residue);
        }
    }
    kk_linux_cycle_im(&app->sess);
    app->sess.alphanumeric = 0;
    snap.handled = 1;
    snap.state_changed = 1;
    apply_snap(app, &snap);
    kk_snapshot_free(&snap);
}
static void ui_alpha(void *user) {
    PadApp *app = (PadApp *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_toggle_alphanumeric(&app->sess, &snap);
    apply_snap(app, &snap);
    kk_snapshot_free(&snap);
}
static void ui_width(void *user) {
    PadApp *app = (PadApp *)user;
    kk_linux_toggle_full_width(&app->sess);
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    snap.state_changed = 1;
    apply_snap(app, &snap);
    kk_snapshot_free(&snap);
}
static void ui_simp(void *user) {
    PadApp *app = (PadApp *)user;
    kk_linux_toggle_sc(&app->sess);
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    snap.state_changed = 1;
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
        return FALSE;
    }

    if (event->type == GDK_KEY_PRESS && app->ui && kk_ui_symbols_visible(app->ui)) {
        if (kk_ui_handle_symbol_key(app->ui, event->keyval, event->state)) {
            return TRUE;
        }
    }

    if (event->type == GDK_KEY_PRESS && app->ui && kk_ui_punctuation_visible(app->ui)) {
        const char *glyph = kk_ui_punctuation_for_key(app->ui, event->keyval);
        if (glyph) {
            KkSnapshot snap;
            kk_snapshot_init(&snap);
            kk_linux_commit_text(&app->sess, glyph, &snap);
            apply_snap(app, &snap);
            kk_snapshot_free(&snap);
            return TRUE;
        }
    }

    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_handle_key(&app->sess, event->keyval, event->state, event->type == GDK_KEY_RELEASE, &snap);
    if (snap.handled) {
        apply_snap(app, &snap);
    }
    int handled = snap.handled;
    kk_snapshot_free(&snap);
    return handled ? TRUE : FALSE;
}

static void on_clear(GtkButton *button, gpointer data) {
    (void)button;
    PadApp *app = (PadApp *)data;
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->text_view));
    gtk_text_buffer_set_text(buf, "", -1);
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

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app.window), "KeyKey 打字練習");
    gtk_window_set_default_size(GTK_WINDOW(app.window), 860, 620);
    g_signal_connect(app.window, "destroy", G_CALLBACK(on_destroy), &app);
    g_signal_connect(app.window, "key-press-event", G_CALLBACK(on_key), &app);
    g_signal_connect(app.window, "key-release-event", G_CALLBACK(on_key), &app);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(root), 18);
    gtk_container_add(GTK_CONTAINER(app.window), root);

    GtkWidget *title = gtk_label_new("KeyKey 打字練習");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), title, FALSE, FALSE, 0);

    GtkWidget *sub = gtk_label_new("這是與系統輸入法同一套浮動狀態列、候選窗、符號表和標點鍵盤。先試 mgoi，再按空白鍵，應出現「唔該」。");
    gtk_label_set_line_wrap(GTK_LABEL(sub), TRUE);
    gtk_widget_set_halign(sub, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), sub, FALSE, FALSE, 0);

    GtkWidget *clear = gtk_button_new_with_label("清除");
    g_signal_connect(clear, "clicked", G_CALLBACK(on_clear), &app);
    gtk_box_pack_start(GTK_BOX(root), clear, FALSE, FALSE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    app.text_view = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(app.text_view), GTK_WRAP_WORD_CHAR);
    gtk_widget_set_can_focus(app.text_view, FALSE);
    gtk_container_add(GTK_CONTAINER(scroll), app.text_view);
    gtk_box_pack_start(GTK_BOX(root), scroll, TRUE, TRUE, 0);

    app.status = gtk_label_new("");
    gtk_widget_set_halign(app.status, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), app.status, FALSE, FALSE, 0);

    KkUiCallbacks cb = {
        .cycle_im = ui_cycle,
        .toggle_alpha = ui_alpha,
        .toggle_width = ui_width,
        .toggle_simplified = ui_simp,
        .select_candidate = ui_select,
        .change_page = ui_page,
        .commit_text = ui_commit,
        .open_prefs = ui_prefs,
        .open_pad = ui_pad,
        .user = &app
    };
    app.ui = kk_ui_create(&app.sess, &cb);
    kk_ui_set_focused(app.ui, 1);

    KkSnapshot snap;
    kk_snapshot_init(&snap);
    apply_snap(&app, &snap);
    kk_snapshot_free(&snap);

    gtk_widget_show_all(app.window);
    gtk_widget_grab_focus(app.window);
    gtk_main();
    return 0;
}
