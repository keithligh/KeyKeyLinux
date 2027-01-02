/* KeyKey first-run setup: get a desktop user typing with as little ceremony as possible. */
#include "keykey_linux.h"
#include "keykey_ui.h"

#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct {
    GtkWidget *window;
    GtkWidget *install_status;
    GtkWidget *source_status;
    GtkWidget *try_status;
    GtkWidget *hint;
    GtkCssProvider *css;
    int first_run;
    char ui_lang[16];
} SetupApp;

static const char *setup_t(const SetupApp *app, const char *hk, const char *cn, const char *en) {
    return kk_linux_pick_ui_lang(app && app->ui_lang[0] ? app->ui_lang : "zh-HK", hk, cn, en);
}

static void load_setup_language(SetupApp *app) {
    kk_linux_boot_ui_language(NULL, app->ui_lang, sizeof(app->ui_lang));
}

static const char *SETUP_CSS_LIGHT =
    "window { background: #f6f1ea; }"
    ".kk-title { font-size: 26px; font-weight: 700; color: #2b1840; }"
    ".kk-lead { font-size: 15px; color: #4a3a58; }"
    ".kk-card { background: #ffffff; border-radius: 12px; padding: 14px; }"
    ".kk-ok { color: #1f7a3a; font-weight: 700; }"
    ".kk-wait { color: #8a5a00; font-weight: 700; }"
    ".kk-bad { color: #a12626; font-weight: 700; }"
    "button.kk-primary { background: #5b2d86; color: white; font-weight: 700; padding: 8px 16px; }";

static const char *SETUP_CSS_DARK =
    "window { background: #1e1d24; }"
    ".kk-title { font-size: 26px; font-weight: 700; color: #e9d5ff; }"
    ".kk-lead { font-size: 15px; color: #cbd5e1; }"
    ".kk-card { background: #2a2933; border-radius: 12px; padding: 14px; }"
    ".kk-ok { color: #4ade80; font-weight: 700; }"
    ".kk-wait { color: #fbbf24; font-weight: 700; }"
    ".kk-bad { color: #f87171; font-weight: 700; }"
    "button.kk-primary { background: #7c3aed; color: white; font-weight: 700; padding: 8px 16px; }";

static void apply_setup_theme(void *user) {
    SetupApp *app = (SetupApp *)user;
    int dark = kk_ui_system_prefers_dark();
    kk_ui_sync_gtk_dark_theme(dark);
    if (app && app->css) {
        gtk_css_provider_load_from_data(app->css, dark ? SETUP_CSS_DARK : SETUP_CSS_LIGHT, -1, NULL);
    }
}

static int command_exists(const char *name) {
    char *path = g_find_program_in_path(name);
    int ok = path != NULL;
    g_free(path);
    return ok;
}

static char *run_argv_capture(char *const argv[]) {
    gchar *out = NULL;
    gchar *err = NULL;
    gint status = 0;
    if (!g_spawn_sync(NULL, (gchar **)argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL,
                      &out, &err, &status, NULL) ||
        !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        g_free(out);
        g_free(err);
        return NULL;
    }
    g_free(err);
    return out;
}

static int run_argv_sync(char *const argv[]) {
    gint status = 0;
    if (!g_spawn_sync(NULL, (gchar **)argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL,
                      NULL, NULL, &status, NULL)) {
        return 0;
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static int engine_visible(void) {
    char *const argv[] = {"ibus", "list-engine", NULL};
    char *out = run_argv_capture(argv);
    if (!out) return 0;
    int found = 0;
    const char *p = out;
    while (*p) {
        const char *nl = strchr(p, '\n');
        const char *line_end = nl ? nl : (p + strlen(p));
        const char *s = p;
        while (s < line_end && (*s == ' ' || *s == '\t')) s++;
        const char *tok_end = s;
        while (tok_end < line_end && *tok_end != ' ' && *tok_end != '\t' && *tok_end != ':') tok_end++;
        if ((size_t)(tok_end - s) == 6 && !strncmp(s, "keykey", 6)) {
            found = 1;
            break;
        }
        p = nl ? (nl + 1) : line_end;
    }
    g_free(out);
    return found;
}

static int variant_has_ibus_keykey(GVariant *sources) {
    if (!sources) return 0;
    GVariantIter iter;
    const gchar *kind = NULL;
    const gchar *id = NULL;
    g_variant_iter_init(&iter, sources);
    while (g_variant_iter_next(&iter, "(&s&s)", &kind, &id)) {
        if (kind && id && !strcmp(kind, "ibus") && !strcmp(id, "keykey")) {
            return 1;
        }
    }
    return 0;
}

static int source_enabled(void) {
    char *const argv[] = {"gsettings", "get", "org.gnome.desktop.input-sources", "sources", NULL};
    char *out = run_argv_capture(argv);
    if (!out) return 0;
    g_strstrip(out);
    GVariant *parsed = g_variant_parse(G_VARIANT_TYPE("a(ss)"), out, NULL, NULL, NULL);
    int ok = variant_has_ibus_keykey(parsed);
    if (parsed) g_variant_unref(parsed);
    g_free(out);
    return ok;
}

static char *setup_flag_path(void) {
    char user_dir[4096];
    kk_resolve_user_dir(user_dir, sizeof(user_dir));
    return g_strdup_printf("%s/setup-complete", user_dir);
}

static void set_label_state(GtkWidget *label, const char *text, const char *css);

static void clear_hint_state(GtkWidget *label, const char *text) {
    GtkStyleContext *ctx = gtk_widget_get_style_context(label);
    gtk_style_context_remove_class(ctx, "kk-ok");
    gtk_style_context_remove_class(ctx, "kk-wait");
    gtk_style_context_remove_class(ctx, "kk-bad");
    gtk_label_set_text(GTK_LABEL(label), text);
}

static int mark_setup_complete(SetupApp *app) {
    char *path = setup_flag_path();
    int rc = kk_linux_write_atomic(path, "1\n", 2, 1);
    g_free(path);
    if (rc != 0 && app && app->hint) {
        set_label_state(app->hint, setup_t(app,
            "無法寫入完成標記（setup-complete），請檢查 ~/.local/share/KeyKey 權限。",
            "无法写入完成标记（setup-complete），请检查 ~/.local/share/KeyKey 权限。",
            "Could not save setup-complete marker. Check write permissions in ~/.local/share/KeyKey."), "kk-bad");
        return -1;
    }
    return 0;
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
        set_label_state(app->install_status, setup_t(app, "已就緒：系統搵到 KeyKey。", "已就绪：系统找到了 KeyKey。", "Ready: KeyKey is available."), "kk-ok");
    } else {
        set_label_state(app->install_status, setup_t(app, "未完成：請登出再登入，然後撳「再檢查一次」。", "未完成：请注销再登录，然后点“再检查一次”。", "Not ready yet: log out and back in, then click Check Again."), "kk-bad");
    }

    if (source_enabled()) {
        set_label_state(app->source_status, setup_t(app, "已加入輸入來源。之後用 Super+Space 切換。", "已加入输入来源。之后用 Super+Space 切换。", "Added to input sources. Switch with Super+Space."), "kk-ok");
    } else if (!command_exists("gsettings")) {
        set_label_state(app->source_status, setup_t(app, "呢部電腦未有 GNOME 輸入來源設定。可以先用打字練習。", "这台电脑没有 GNOME 输入来源设置。可以先用打字练习。", "This computer has no GNOME input-source settings. You can still use the typing pad."), "kk-wait");
    } else {
        set_label_state(app->source_status, setup_t(app, "未加入。撳「加入輸入來源」，之後就可以喺任何視窗打字。", "未加入。点“加入输入来源”，之后就可以在任何窗口打字。", "Not added yet. Click Add Input Source to type in any window."), "kk-wait");
    }
}

static int add_input_source(SetupApp *app, char *err, size_t err_len) {
    if (!command_exists("gsettings")) {
        snprintf(err, err_len, "%s", setup_t(app, "呢部電腦未有 GNOME 設定工具。請先用打字練習，或者喺系統設定加入 KeyKey。", "这台电脑没有 GNOME 设置工具。请先用打字练习，或者在系统设置中加入 KeyKey。", "This computer has no GNOME settings tool. Use the typing pad first, or add KeyKey in system settings."));
        return -1;
    }
    if (!engine_visible()) {
        char *const restart_argv[] = {"ibus", "restart", NULL};
        (void)run_argv_sync(restart_argv);
        g_usleep(400000);
    }
    if (!engine_visible()) {
        snprintf(err, err_len, "%s", setup_t(app, "系統仍未見到 KeyKey。請登出再登入，然後再試一次。", "系统仍未找到 KeyKey。请注销再登录，然后再试一次。", "KeyKey is still not visible. Log out and back in, then try again."));
        return -1;
    }
    if (source_enabled()) {
        return 0;
    }

    char *const get_argv[] = {"gsettings", "get", "org.gnome.desktop.input-sources", "sources", NULL};
    char *current = run_argv_capture(get_argv);
    if (!current) {
        snprintf(err, err_len, "%s", setup_t(app, "讀取輸入來源失敗。", "读取输入来源失败。", "Could not read the input sources."));
        return -1;
    }
    g_strstrip(current);

    GVariant *parsed = g_variant_parse(G_VARIANT_TYPE("a(ss)"), current, NULL, NULL, NULL);
    g_free(current);
    if (!parsed) {
        snprintf(err, err_len, "%s", setup_t(app, "輸入來源格式未能辨識。請到設定 → 鍵盤 → 輸入來源加入 KeyKey。", "输入来源格式无法识别。请到设置 → 键盘 → 输入来源加入 KeyKey。", "The input-source list could not be read. Add KeyKey in Settings → Keyboard → Input Sources."));
        return -1;
    }

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a(ss)"));
    GVariantIter iter;
    const gchar *kind = NULL;
    const gchar *id = NULL;
    gsize count = 0;
    g_variant_iter_init(&iter, parsed);
    while (g_variant_iter_next(&iter, "(&s&s)", &kind, &id)) {
        g_variant_builder_add(&builder, "(ss)", kind, id);
        count++;
    }
    if (count == 0) {
        g_variant_builder_add(&builder, "(ss)", "xkb", "us");
    }
    g_variant_builder_add(&builder, "(ss)", "ibus", "keykey");
    g_variant_unref(parsed);

    GVariant *updated = g_variant_ref_sink(g_variant_builder_end(&builder));
    gchar *serialized = g_variant_print(updated, FALSE);
    g_variant_unref(updated);
    if (!serialized) {
        snprintf(err, err_len, "%s", setup_t(app, "無法產生輸入來源清單。", "无法生成输入来源列表。", "Could not serialize the updated input-source list."));
        return -1;
    }

    char *const set_argv[] = {"gsettings", "set", "org.gnome.desktop.input-sources", "sources", serialized, NULL};
    int ok = run_argv_sync(set_argv);
    g_free(serialized);
    if (!ok || !source_enabled()) {
        snprintf(err, err_len, "%s", setup_t(app, "未能自動加入。請開啟設定 → 鍵盤 → 輸入來源 → + → KeyKey。", "未能自动加入。请打开设置 → 键盘 → 输入来源 → + → KeyKey。", "Could not add KeyKey automatically. Open Settings → Keyboard → Input Sources → + → KeyKey."));
        return -1;
    }
    return 0;
}

static int launch_typing_pad(SetupApp *app) {
    gchar *pad_argv[] = {"keykey-pad", NULL};
    GError *error = NULL;
    if (!g_spawn_async(NULL, pad_argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, &error)) {
        set_label_state(app->hint, error ? error->message : setup_t(app, "未能開啟打字練習。", "未能打开打字练习。", "Could not open the typing pad."), "kk-bad");
        if (error) {
            g_error_free(error);
        }
        return -1;
    }
    set_label_state(app->try_status, setup_t(app, "打字練習已開啟。試下 mgoi，再按 1 或 Enter（空白鍵可翻頁），應該出現「唔該」。", "打字练习已打开。试试 mgoi，再按 1 或 Enter（空格键可翻页），应该出现“唔該”。", "The typing pad is open. Type mgoi, then press 1 or Enter (Space flips pages), and you should see 唔該."), "kk-ok");
    return 0;
}

static void on_try(GtkButton *button, gpointer data) {
    (void)button;
    SetupApp *app = (SetupApp *)data;
    (void)launch_typing_pad(app);
}

static void on_add_source(GtkButton *button, gpointer data) {
    (void)button;
    SetupApp *app = (SetupApp *)data;
    char err[256] = {0};
    if (add_input_source(app, err, sizeof(err)) == 0) {
        clear_hint_state(app->hint, setup_t(app, "已加入。而家可以撳 Super+Space，切換到 KeyKey，然後喺任何視窗打字。", "已加入。现在可以按 Super+Space，切换到 KeyKey，然后在任何窗口打字。", "Added. Press Super+Space to switch to KeyKey, then type in any window."));
        (void)mark_setup_complete(app);
    } else {
        set_label_state(app->hint, err, "kk-bad");
    }
    refresh_status(app);
}

static void on_recheck(GtkButton *button, gpointer data) {
    (void)button;
    SetupApp *app = (SetupApp *)data;
    char *const cache_argv[] = {"ibus", "write-cache", NULL};
    if (!run_argv_sync(cache_argv)) {
        g_warning("KeyKey setup: ibus write-cache exited with non-zero status");
    }
    refresh_status(app);
    if (engine_visible()) {
        clear_hint_state(app->hint, setup_t(app, "已重新檢查。KeyKey 已就緒。你可以試打，或者加入輸入來源。", "已重新检查。KeyKey 已就绪。你可以试打，或者加入输入来源。", "Checked again. KeyKey is ready. You can try typing or add the input source."));
    } else {
        set_label_state(app->hint, setup_t(app, "仍然未見到 KeyKey。請登出再登入，然後再開啟「開始使用 KeyKey」。", "仍然没有找到 KeyKey。请注销再登录，然后重新打开“开始使用 KeyKey”。", "KeyKey is still not visible. Log out and back in, then open Start KeyKey again."), "kk-bad");
    }
}

static void on_start(GtkButton *button, gpointer data) {
    (void)button;
    SetupApp *app = (SetupApp *)data;
    char err[256] = {0};
    int rc = add_input_source(app, err, sizeof(err));
    refresh_status(app);
    if (rc != 0) {
        set_label_state(app->hint, err[0] ? err : setup_t(app,
            "未能自動加入輸入來源，請查看上方狀態或先按「只試打」。",
            "未能自动加入输入来源，请查看上方状态或先点“只试打”。",
            "Could not add the input source automatically. Check the status above or click Try Typing."), "kk-bad");
        return;
    }
    if (mark_setup_complete(app) == 0) {
        clear_hint_state(app->hint, setup_t(app,
            "已加入輸入來源並開啟打字練習。之後可按 Super+Space 切換到 KeyKey。",
            "已加入输入来源并打开打字练习。之后可按 Super+Space 切换到 KeyKey。",
            "Added to input sources and opened the typing pad. Press Super+Space to switch to KeyKey."));
    }
    (void)launch_typing_pad(app);
}

static void on_later(GtkButton *button, gpointer data) {
    (void)button;
    SetupApp *app = (SetupApp *)data;
    (void)mark_setup_complete(app);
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
        if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            printf("Usage: keykey-setup [--first-run]\n");
            return 0;
        }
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
    load_setup_language(&app);

    app.css = gtk_css_provider_new();
    apply_setup_theme(&app);
    kk_ui_watch_system_theme(apply_setup_theme, &app);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
                                              GTK_STYLE_PROVIDER(app.css),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app.window), setup_t(&app, "開始使用 KeyKey", "开始使用 KeyKey", "Start KeyKey"));
    gtk_window_set_default_size(GTK_WINDOW(app.window), 640, 500);
    gtk_window_set_position(GTK_WINDOW(app.window), GTK_WIN_POS_CENTER);
    g_signal_connect(app.window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(root), 22);
    gtk_container_add(GTK_CONTAINER(app.window), root);

    GtkWidget *title = gtk_label_new(setup_t(&app, "開始使用 KeyKey", "开始使用 KeyKey", "Start KeyKey"));
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(title), "kk-title");
    gtk_box_pack_start(GTK_BOX(root), title, FALSE, FALSE, 0);

    GtkWidget *lead = gtk_label_new(setup_t(&app, "你唔使識 IBus，亦唔使開終端機。先試打一句，再決定幾時加入系統輸入來源。", "你不必了解 IBus，也不必打开终端。先试打一句，再决定何时加入系统输入来源。", "You do not need to know IBus or open a terminal. Try one sentence first, then add KeyKey to input sources when you are ready."));
    gtk_label_set_line_wrap(GTK_LABEL(lead), TRUE);
    gtk_widget_set_halign(lead, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lead), "kk-lead");
    gtk_box_pack_start(GTK_BOX(root), lead, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(root), make_card(setup_t(&app, "1. 確認 KeyKey 已安裝", "1. 确认 KeyKey 已安装", "1. Confirm KeyKey is installed"), &app.install_status), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), make_card(setup_t(&app, "2. 先試打，確認自己用得", "2. 先试打，确认自己用得了", "2. Try typing first"), &app.try_status), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), make_card(setup_t(&app, "3. 加入 Ubuntu 輸入來源", "3. 加入 Ubuntu 输入来源", "3. Add the Ubuntu input source"), &app.source_status), FALSE, FALSE, 0);
    set_label_state(app.try_status, setup_t(&app, "建議先試打。成功見到「唔該」，就代表輸入法本身冇問題。", "建议先试打。成功看到“唔該”，就代表输入法本身没有问题。", "Try typing first. If you see 唔該, the input method itself is working."), "kk-wait");

    GtkWidget *buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(root), buttons, FALSE, FALSE, 0);

    GtkWidget *start = gtk_button_new_with_label(setup_t(&app, "開始使用", "开始使用", "Get Started"));
    gtk_style_context_add_class(gtk_widget_get_style_context(start), "kk-primary");
    g_signal_connect(start, "clicked", G_CALLBACK(on_start), &app);
    gtk_box_pack_start(GTK_BOX(buttons), start, FALSE, FALSE, 0);

    GtkWidget *try_btn = gtk_button_new_with_label(setup_t(&app, "只試打", "只试打", "Try Typing"));
    g_signal_connect(try_btn, "clicked", G_CALLBACK(on_try), &app);
    gtk_box_pack_start(GTK_BOX(buttons), try_btn, FALSE, FALSE, 0);

    GtkWidget *add_btn = gtk_button_new_with_label(setup_t(&app, "加入輸入來源", "加入输入来源", "Add Input Source"));
    g_signal_connect(add_btn, "clicked", G_CALLBACK(on_add_source), &app);
    gtk_box_pack_start(GTK_BOX(buttons), add_btn, FALSE, FALSE, 0);

    GtkWidget *recheck = gtk_button_new_with_label(setup_t(&app, "再檢查一次", "再检查一次", "Check Again"));
    g_signal_connect(recheck, "clicked", G_CALLBACK(on_recheck), &app);
    gtk_box_pack_start(GTK_BOX(buttons), recheck, FALSE, FALSE, 0);

    GtkWidget *later = gtk_button_new_with_label(setup_t(&app, "稍後再說", "稍后再说", "Later"));
    g_signal_connect(later, "clicked", G_CALLBACK(on_later), &app);
    gtk_box_pack_end(GTK_BOX(buttons), later, FALSE, FALSE, 0);

    app.hint = gtk_label_new(setup_t(&app,
        "完成之後，日常用法係：撳 Super+Space 切換到 KeyKey，點按浮動列 [中/英] 或 [半/全] 切換模式，然後直接打字。",
        "完成之后，日常用法是：按 Super+Space 切换到 KeyKey，点按浮动栏 [中/英] 或 [半/全] 切换模式，然后直接打字。",
        "After setup, press Super+Space to switch to KeyKey, click [中/英] or [半/全] on the floating bar to switch modes, and start typing."));
    gtk_label_set_line_wrap(GTK_LABEL(app.hint), TRUE);
    gtk_widget_set_halign(app.hint, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), app.hint, FALSE, FALSE, 0);

    refresh_status(&app);
    gtk_widget_show_all(app.window);
    gtk_main();
    kk_ui_unwatch_system_theme(apply_setup_theme, &app);
    if (app.css) g_object_unref(app.css);
    return 0;
}
