/* KeyKey Ubuntu preferences: primary IM, .cin import, and user-data paths. */
#include "keykey_linux.h"

#include <gtk/gtk.h>
#include <string.h>

typedef struct {
    KkLinuxSession sess;
    GtkWidget *window;
    GtkWidget *im_combo;
    GtkWidget *path_label;
    GtkWidget *status;
} PrefsApp;

static void on_im_changed(GtkComboBox *combo, gpointer data);

static void set_status(PrefsApp *app, const char *text) {
    gtk_label_set_text(GTK_LABEL(app->status), text);
}

static void refresh_im_combo(PrefsApp *app) {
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

static void on_im_changed(GtkComboBox *combo, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    const char *id = gtk_combo_box_get_active_id(combo);
    if (!id) {
        return;
    }
    if (kk_linux_set_primary_im(&app->sess, id)) {
        set_status(app, "已儲存預設輸入法。重新開啟輸入階段後生效。");
    }
}

static void on_import(GtkButton *button, gpointer data) {
    (void)button;
    PrefsApp *app = (PrefsApp *)data;
    GtkWidget *dialog = gtk_file_chooser_dialog_new("匯入 .cin 碼表",
                                                    GTK_WINDOW(app->window),
                                                    GTK_FILE_CHOOSER_ACTION_OPEN,
                                                    "取消", GTK_RESPONSE_CANCEL,
                                                    "匯入", GTK_RESPONSE_ACCEPT,
                                                    NULL);
    GtkFileFilter *filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "CIN tables");
    gtk_file_filter_add_pattern(filter, "*.cin");
    gtk_file_filter_add_pattern(filter, "*.CIN");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), filter);
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        char err[256] = {0};
        if (kk_linux_import_cin(&app->sess, path, err, sizeof(err)) == 0) {
            refresh_im_combo(app);
            set_status(app, "已匯入自訂 .cin 碼表。");
        } else {
            set_status(app, err);
        }
        g_free(path);
    }
    gtk_widget_destroy(dialog);
}

static void on_open_pad(GtkButton *button, gpointer data) {
    (void)button;
    (void)data;
    g_spawn_command_line_async("keykey-pad", NULL);
}

static void on_destroy(GtkWidget *widget, gpointer data) {
    (void)widget;
    PrefsApp *app = (PrefsApp *)data;
    kk_linux_session_close(&app->sess);
    gtk_main_quit();
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    PrefsApp app;
    memset(&app, 0, sizeof(app));
    if (kk_linux_session_open(&app.sess, NULL, NULL) != 0) {
        return 1;
    }

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app.window), "KeyKey 偏好設定");
    gtk_window_set_default_size(GTK_WINDOW(app.window), 640, 420);
    g_signal_connect(app.window, "destroy", G_CALLBACK(on_destroy), &app);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(root), 18);
    gtk_container_add(GTK_CONTAINER(app.window), root);

    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), "<span size='x-large' weight='bold'>KeyKey 偏好設定</span>");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), title, FALSE, FALSE, 0);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_box_pack_start(GTK_BOX(root), grid, FALSE, FALSE, 0);

    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("預設輸入法"), 0, 0, 1, 1);
    app.im_combo = gtk_combo_box_text_new();
    g_signal_connect(app.im_combo, "changed", G_CALLBACK(on_im_changed), &app);
    gtk_grid_attach(GTK_GRID(grid), app.im_combo, 1, 0, 1, 1);

    GtkWidget *import_btn = gtk_button_new_with_label("匯入 .cin 碼表…");
    g_signal_connect(import_btn, "clicked", G_CALLBACK(on_import), &app);
    gtk_grid_attach(GTK_GRID(grid), import_btn, 1, 1, 1, 1);

    GtkWidget *pad_btn = gtk_button_new_with_label("開啟打字練習");
    g_signal_connect(pad_btn, "clicked", G_CALLBACK(on_open_pad), &app);
    gtk_grid_attach(GTK_GRID(grid), pad_btn, 1, 2, 1, 1);

    char paths[9000];
    snprintf(paths, sizeof(paths), "詞庫：%s\n個人資料：%s\n設定與 Windows / macOS 版共用 .plist 與 SQLite 個人詞庫格式。",
             app.sess.data_dir, app.sess.user_dir);
    app.path_label = gtk_label_new(paths);
    gtk_label_set_line_wrap(GTK_LABEL(app.path_label), TRUE);
    gtk_widget_set_halign(app.path_label, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), app.path_label, FALSE, FALSE, 0);

    app.status = gtk_label_new("選擇輸入法後會寫入 com.keykeywin.KeyKey.plist。打字練習窗需重新開啟才會讀到新預設。");
    gtk_widget_set_halign(app.status, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), app.status, TRUE, TRUE, 0);

    refresh_im_combo(&app);
    gtk_widget_show_all(app.window);
    gtk_main();
    return 0;
}
