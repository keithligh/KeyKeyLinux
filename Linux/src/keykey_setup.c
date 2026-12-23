/* KeyKey first-run setup: get a desktop user typing with as little ceremony as possible. */
#include "keykey_linux.h"

#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
    GtkWidget *window;
    GtkWidget *install_status;
    GtkWidget *source_status;
    GtkWidget *try_status;
    GtkWidget *hint;
    int first_run;
} SetupApp;

static const char *SETUP_CSS =
    "window { background: #f6f1ea; }"
    ".kk-title { font-size: 26px; font-weight: 700; color: #2b1840; }"
    ".kk-lead { font-size: 15px; color: #4a3a58; }"
    ".kk-card { background: #ffffff; border-radius: 12px; padding: 14px; }"
    ".kk-ok { color: #1f7a3a; font-weight: 700; }"
    ".kk-wait { color: #8a5a00; font-weight: 700; }"
    ".kk-bad { color: #a12626; font-weight: 700; }"
    "button.kk-primary { background: #5b2d86; color: white; font-weight: 700; padding: 8px 16px; }";

static int command_exists(const char *name) {
    char *path = g_find_program_in_path(name);
    int ok = path != NULL;
    g_free(path);
    return ok;
}

static char *run_capture(const char *cmd) {
    gchar *out = NULL;
    gchar *err = NULL;
    gint status = 0;
    if (!g_spawn_command_line_sync(cmd, &out, &err, &status, NULL) || status != 0) {
        g_free(out);
        g_free(err);
        return NULL;
    }
    g_free(err);
    return out;
}

static int engine_visible(void) {
    char *out = run_capture("ibus list-engine");
    int ok = out && strstr(out, "keykey") != NULL;
    g_free(out);
    return ok;
}

static int source_enabled(void) {
    char *out = run_capture("gsettings get org.gnome.desktop.input-sources sources");
    int ok = out && strstr(out, "keykey") != NULL;
    g_free(out);
    return ok;
}

static char *setup_flag_path(void) {
    char user_dir[4096];
    kk_resolve_user_dir(user_dir, sizeof(user_dir));
    return g_strdup_printf("%s/setup-complete", user_dir);
}

static void mark_setup_complete(void) {
    char *path = setup_flag_path();
    FILE *f = fopen(path, "w");
    if (f) {
        fputs("1\n", f);
        fclose(f);
    }
    g_free(path);
}

static int setup_already_complete(void) {
    char *path = setup_flag_path();
    int ok = access(path, F_OK) == 0;
    g_free(path);
    return ok;
}

static void set_label_state(GtkWidget *label, const char *text, const char *css) {
    gtk_style_context_remove_class(gtk_widget_get_style_context(label), "kk-ok");
    gtk_style_context_remove_class(gtk_widget_get_style_context(label), "kk-wait");
    gtk_style_context_remove_class(gtk_widget_get_style_context(label), "kk-bad");
    gtk_style_context_add_class(gtk_widget_get_style_context(label), css);
    gtk_label_set_text(GTK_LABEL(label), text);
}

static void refresh_status(SetupApp *app) {
    if (engine_visible()) {
        set_label_state(app->install_status, "已就緒：系統搵到 KeyKey。", "kk-ok");
    } else {
        set_label_state(app->install_status, "未完成：請登出再登入，然後撳「再檢查一次」。", "kk-bad");
    }

    if (source_enabled()) {
        set_label_state(app->source_status, "已加入輸入來源。之後用 Super+Space 切換。", "kk-ok");
    } else if (!command_exists("gsettings")) {
        set_label_state(app->source_status, "呢部電腦未有 GNOME 輸入來源設定。可以先用打字練習。", "kk-wait");
    } else {
        set_label_state(app->source_status, "未加入。撳「加入輸入來源」，之後就可以喺任何視窗打字。", "kk-wait");
    }
}

static int add_input_source(char *err, size_t err_len) {
    if (!command_exists("gsettings")) {
        snprintf(err, err_len, "呢部電腦未有 GNOME 設定工具。請先用打字練習，或者喺系統設定加入 KeyKey。");
        return -1;
    }
    if (!engine_visible()) {
        g_spawn_command_line_sync("ibus restart", NULL, NULL, NULL, NULL);
        g_usleep(400000);
    }
    if (!engine_visible()) {
        snprintf(err, err_len, "系統仍未見到 KeyKey。請登出再登入，然後再試一次。");
        return -1;
    }
    if (source_enabled()) {
        return 0;
    }

    char *current = run_capture("gsettings get org.gnome.desktop.input-sources sources");
    if (!current) {
        snprintf(err, err_len, "讀取輸入來源失敗。");
        return -1;
    }
    g_strstrip(current);

    char next[2048];
    if (strstr(current, "@a(ss) []") || !strcmp(current, "[]")) {
        snprintf(next, sizeof(next), "[('xkb', 'us'), ('ibus', 'keykey')]");
    } else {
        size_t n = strlen(current);
        if (n < 2 || current[n - 1] != ']') {
            g_free(current);
            snprintf(err, err_len, "輸入來源格式未能辨識。請到設定 → 鍵盤 → 輸入來源加入 KeyKey。");
            return -1;
        }
        current[n - 1] = '\0';
        snprintf(next, sizeof(next), "%s, ('ibus', 'keykey')]", current);
    }
    g_free(current);

    char *cmd = g_strdup_printf("gsettings set org.gnome.desktop.input-sources sources \"%s\"", next);
    gint status = 0;
    gboolean spawned = g_spawn_command_line_sync(cmd, NULL, NULL, &status, NULL);
    g_free(cmd);
    if (!spawned || status != 0 || !source_enabled()) {
        snprintf(err, err_len, "未能自動加入。請開啟設定 → 鍵盤 → 輸入來源 → + → KeyKey。");
        return -1;
    }
    return 0;
}

static void on_try(GtkButton *button, gpointer data) {
    (void)button;
    SetupApp *app = (SetupApp *)data;
    GError *error = NULL;
    if (!g_spawn_command_line_async("keykey-pad", &error)) {
        gtk_label_set_text(GTK_LABEL(app->hint), error ? error->message : "未能開啟打字練習。");
        if (error) {
            g_error_free(error);
        }
        return;
    }
    set_label_state(app->try_status, "打字練習已開啟。試下 mgoi，再按空白鍵，應該出現「唔該」。", "kk-ok");
    mark_setup_complete();
}

static void on_add_source(GtkButton *button, gpointer data) {
    (void)button;
    SetupApp *app = (SetupApp *)data;
    char err[256] = {0};
    if (add_input_source(err, sizeof(err)) == 0) {
        gtk_label_set_text(GTK_LABEL(app->hint), "已加入。而家可以撳 Super+Space，切換到 KeyKey，然後喺任何視窗打字。");
        mark_setup_complete();
    } else {
        gtk_label_set_text(GTK_LABEL(app->hint), err);
    }
    refresh_status(app);
}

static void on_recheck(GtkButton *button, gpointer data) {
    (void)button;
    SetupApp *app = (SetupApp *)data;
    g_spawn_command_line_sync("ibus write-cache", NULL, NULL, NULL, NULL);
    refresh_status(app);
    if (engine_visible()) {
        gtk_label_set_text(GTK_LABEL(app->hint), "已重新檢查。KeyKey 已就緒。你可以試打，或者加入輸入來源。");
    } else {
        gtk_label_set_text(GTK_LABEL(app->hint), "仍然未見到 KeyKey。請登出再登入，然後再開啟「開始使用 KeyKey」。");
    }
}

static void on_start(GtkButton *button, gpointer data) {
    SetupApp *app = (SetupApp *)data;
    char err[256] = {0};
    add_input_source(err, sizeof(err));
    refresh_status(app);
    on_try(button, data);
}

static void on_later(GtkButton *button, gpointer data) {
    (void)button;
    (void)data;
    mark_setup_complete();
    gtk_main_quit();
}

static GtkWidget *make_card(const char *title, GtkWidget **status_out) {
    GtkWidget *card = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(card), "kk-card");
    GtkWidget *heading = gtk_label_new(title);
    gtk_widget_set_halign(heading, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(card), heading, FALSE, FALSE, 0);
    *status_out = gtk_label_new("");
    gtk_widget_set_halign(*status_out, GTK_ALIGN_START);
    gtk_label_set_line_wrap(GTK_LABEL(*status_out), TRUE);
    gtk_box_pack_start(GTK_BOX(card), *status_out, FALSE, FALSE, 0);
    return card;
}

int main(int argc, char **argv) {
    int first_run = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--first-run")) {
            first_run = 1;
        }
    }
    if (first_run && setup_already_complete()) {
        return 0;
    }

    gtk_init(&argc, &argv);
    SetupApp app;
    memset(&app, 0, sizeof(app));
    app.first_run = first_run;

    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css, SETUP_CSS, -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
                                              GTK_STYLE_PROVIDER(css),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app.window), "開始使用 KeyKey");
    gtk_window_set_default_size(GTK_WINDOW(app.window), 640, 500);
    gtk_window_set_position(GTK_WINDOW(app.window), GTK_WIN_POS_CENTER);
    g_signal_connect(app.window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(root), 22);
    gtk_container_add(GTK_CONTAINER(app.window), root);

    GtkWidget *title = gtk_label_new("開始使用 KeyKey");
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(title), "kk-title");
    gtk_box_pack_start(GTK_BOX(root), title, FALSE, FALSE, 0);

    GtkWidget *lead = gtk_label_new("你唔使識 IBus，亦唔使開終端機。先試打一句，再決定幾時加入系統輸入來源。");
    gtk_label_set_line_wrap(GTK_LABEL(lead), TRUE);
    gtk_widget_set_halign(lead, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lead), "kk-lead");
    gtk_box_pack_start(GTK_BOX(root), lead, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(root), make_card("1. 確認 KeyKey 已安裝", &app.install_status), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), make_card("2. 先試打，確認自己用得", &app.try_status), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), make_card("3. 加入 Ubuntu 輸入來源", &app.source_status), FALSE, FALSE, 0);
    set_label_state(app.try_status, "建議先試打。成功見到「唔該」，就代表輸入法本身冇問題。", "kk-wait");

    GtkWidget *buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(root), buttons, FALSE, FALSE, 0);

    GtkWidget *start = gtk_button_new_with_label("開始使用");
    gtk_style_context_add_class(gtk_widget_get_style_context(start), "kk-primary");
    g_signal_connect(start, "clicked", G_CALLBACK(on_start), &app);
    gtk_box_pack_start(GTK_BOX(buttons), start, FALSE, FALSE, 0);

    GtkWidget *try_btn = gtk_button_new_with_label("只試打");
    g_signal_connect(try_btn, "clicked", G_CALLBACK(on_try), &app);
    gtk_box_pack_start(GTK_BOX(buttons), try_btn, FALSE, FALSE, 0);

    GtkWidget *add_btn = gtk_button_new_with_label("加入輸入來源");
    g_signal_connect(add_btn, "clicked", G_CALLBACK(on_add_source), &app);
    gtk_box_pack_start(GTK_BOX(buttons), add_btn, FALSE, FALSE, 0);

    GtkWidget *recheck = gtk_button_new_with_label("再檢查一次");
    g_signal_connect(recheck, "clicked", G_CALLBACK(on_recheck), &app);
    gtk_box_pack_start(GTK_BOX(buttons), recheck, FALSE, FALSE, 0);

    GtkWidget *later = gtk_button_new_with_label("稍後再說");
    g_signal_connect(later, "clicked", G_CALLBACK(on_later), &app);
    gtk_box_pack_end(GTK_BOX(buttons), later, FALSE, FALSE, 0);

    app.hint = gtk_label_new("完成之後，日常用法係：撳 Super+Space 切換到 KeyKey，然後直接打字。");
    gtk_label_set_line_wrap(GTK_LABEL(app.hint), TRUE);
    gtk_widget_set_halign(app.hint, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), app.hint, FALSE, FALSE, 0);

    refresh_status(&app);
    gtk_widget_show_all(app.window);
    gtk_main();
    return 0;
}
