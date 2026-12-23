/* KeyKey GTK chrome: floating bar, candidate panel, symbols, punctuation keyboard. */
#include "keykey_ui.h"

#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *key;
    const char *glyph;
} PunctKey;

/* Windows 46-key map from PunctuationKeyboardWindow.cpp (BIKeyboardForm parity). */
static const PunctKey WIN_PUNCT_ROWS[][13] = {
    {{"1", "┌"}, {"2", "┬"}, {"3", "┐"}, {"4", "〝"}, {"5", "〞"}, {"6", "‘"}, {"7", "’"},
     {"8", "“"}, {"9", "”"}, {"0", "『"}, {"-", "』"}, {"=", "「"}, {"\\", "」"}},
    {{"Q", "├"}, {"W", "┼"}, {"E", "┤"}, {"R", "※"}, {"T", "〈"}, {"Y", "〉"}, {"U", "《"},
     {"I", "》"}, {"O", "【"}, {"P", "】"}, {"[", "﹝"}, {"]", "﹞"}, {NULL, NULL}},
    {{"A", "└"}, {"S", "┴"}, {"D", "┘"}, {"F", "○"}, {"G", "●"}, {"H", "↑"}, {"J", "↓"},
     {"K", "！"}, {"L", "："}, {";", "；"}, {"'", "、"}, {NULL, NULL}, {NULL, NULL}},
    {{"Z", "─"}, {"X", "│"}, {"C", "◎"}, {"V", "§"}, {"B", "←"}, {"N", "→"}, {"M", "。"},
     {",", "，"}, {".", "‧"}, {"/", "？"}, {NULL, NULL}, {NULL, NULL}, {NULL, NULL}}
};
static const int WIN_PUNCT_ROW_LEN[] = {13, 12, 11, 10};

/* Mac 4x13 map from PunctuationKeyboardPanel.swift. */
static const PunctKey MAC_PUNCT_ROWS[][13] = {
    {{"`", "～"}, {"1", "！"}, {"2", "＠"}, {"3", "＃"}, {"4", "＄"}, {"5", "％"}, {"6", "︿"},
     {"7", "＆"}, {"8", "＊"}, {"9", "（"}, {"0", "）"}, {"-", "—"}, {"=", "＝"}},
    {{"Q", "『"}, {"W", "』"}, {"E", "「"}, {"R", "」"}, {"T", "【"}, {"Y", "】"}, {"U", "《"},
     {"I", "》"}, {"O", "〈"}, {"P", "〉"}, {"[", "〔"}, {"]", "〕"}, {"\\", "＼"}},
    {{"A", "。"}, {"S", "，"}, {"D", "、"}, {"F", "；"}, {"G", "："}, {"H", "？"}, {"J", "！"},
     {"K", "…"}, {"L", "‧"}, {";", "；"}, {"'", "「"}, {NULL, NULL}, {NULL, NULL}},
    {{"Z", "＂"}, {"X", "＇"}, {"C", "‘"}, {"V", "’"}, {"B", "“"}, {"N", "”"}, {"M", "～"},
     {",", "，"}, {".", "。"}, {"/", "／"}, {NULL, NULL}, {NULL, NULL}, {NULL, NULL}}
};
static const int MAC_PUNCT_ROW_LEN[] = {13, 13, 11, 10};

struct KkUiHost {
    KkLinuxSession *sess;
    KkUiCallbacks cb;
    KkAppearance appearance;
    GtkWidget *bar;
    GtkWidget *bar_box;
    GtkWidget *im_btn;
    GtkWidget *alpha_btn;
    GtkWidget *width_btn;
    GtkWidget *simp_btn;
    GtkWidget *sym_btn;
    GtkWidget *kbd_btn;
    GtkWidget *gear_btn;
    GtkWidget *cand;
    GtkWidget *cand_box;
    GtkWidget *cand_header;
    GtkWidget *cand_items;
    GtkWidget *cand_page;
    GtkWidget *buffer;
    GtkWidget *buffer_label;
    GtkWidget *tooltip;
    GtkWidget *tooltip_label;
    GtkWidget *toast;
    GtkWidget *toast_label;
    GtkWidget *symbols;
    GtkWidget *symbol_combo;
    GtkWidget *symbol_flow;
    GtkWidget *punct;
    GtkWidget *punct_grid;
    GtkWidget *punct_layout;
    int punct_mac;
    int symbol_sel;
    GtkCssProvider *css;
    guint toast_id;
    guint tooltip_id;
    int caret_x;
    int caret_y;
    int caret_w;
    int caret_h;
    int focused;
    int dragging;
    int drag_x;
    int drag_y;
    KkSymbolCategory *cats;
    int cat_count;
};

int kk_ui_handle_symbol_key(KkUiHost *ui, uint32_t keyval, uint32_t state);
const char *kk_ui_punctuation_for_key(KkUiHost *ui, uint32_t keyval);

static int is_dark_theme(const KkAppearance *a) {
    if (!strcmp(a->theme_mode, "Dark") || !strcmp(a->theme_mode, "Classic")) {
        return 1;
    }
    if (!strcmp(a->theme_mode, "Light")) {
        return 0;
    }
    GtkSettings *settings = gtk_settings_get_default();
    gchar *name = NULL;
    gboolean prefer_dark = FALSE;
    if (settings) {
        g_object_get(settings, "gtk-theme-name", &name, "gtk-application-prefer-dark-theme", &prefer_dark, NULL);
    }
    int dark = prefer_dark || (name && (strstr(name, "dark") || strstr(name, "Dark")));
    g_free(name);
    return dark;
}

static void theme_colors(const KkAppearance *a, char *bg, char *fg, char *hi, char *border, char *pill) {
    int dark = is_dark_theme(a);
    if (!strcmp(a->theme_mode, "Classic")) {
        strcpy(bg, "#1b1224");
        strcpy(fg, "#f4e9ff");
        strcpy(hi, "#5b2d86");
        strcpy(border, "#7a4aa8");
        strcpy(pill, "#2a1b38");
    } else if (dark) {
        strcpy(bg, "#1e1e22");
        strcpy(fg, "#f3f3f6");
        strcpy(hi, "#3d6df2");
        strcpy(border, "#3a3a44");
        strcpy(pill, "#2a2a32");
    } else {
        strcpy(bg, "#f7f4ef");
        strcpy(fg, "#24182e");
        strcpy(hi, "#5b2d86");
        strcpy(border, "#d5c7e0");
        strcpy(pill, "#ece4f3");
    }
    if (a->background_color[0] == '#') {
        snprintf(bg, 16, "%s", a->background_color);
    }
    if (a->text_color[0] == '#') {
        snprintf(fg, 16, "%s", a->text_color);
    }
    if (a->highlight_color[0] == '#') {
        snprintf(hi, 16, "%s", a->highlight_color);
    }
}

static void apply_css(KkUiHost *ui) {
    char bg[16], fg[16], hi[16], border[16], pill[16];
    theme_colors(&ui->appearance, bg, fg, hi, border, pill);
    int font = ui->appearance.candidate_font_size;
    if (font < 10) font = 10;
    if (font > 32) font = 32;
    double alpha = ui->appearance.transparent_status_bar ? 0.82 : 0.97;
    char css[4608];
    snprintf(css, sizeof(css),
             ".kk-bar { background: %s; border: 1px solid %s; border-radius: 10px; padding: 4px 6px; opacity: %.2f; }"
             ".kk-bar button { background: %s; color: %s; border: none; border-radius: 6px; padding: 2px 8px; min-height: 22px; }"
             ".kk-bar button.kk-on { background: %s; color: #ffffff; }"
             ".kk-cand { background: %s; color: %s; border: 1px solid %s; border-radius: 8px; padding: 6px; }"
             ".kk-cand-header { color: %s; font-size: %dpx; font-weight: 600; padding: 2px 4px; }"
             ".kk-cand button { background: transparent; color: %s; border: none; border-radius: 5px; padding: 3px 8px; font-size: %dpx; }"
             ".kk-cand button.kk-hi { background: %s; color: #ffffff; }"
             ".kk-cand button.kk-live { background: %s; color: %s; }"
             ".kk-tip, .kk-toast, .kk-buffer { background: %s; color: %s; border: 1px solid %s; border-radius: 8px; padding: 6px 10px; }"
             ".kk-panel { background: %s; color: %s; }"
             ".kk-panel button { font-size: 16px; }"
             "button.kk-hi { background: %s; color: #ffffff; }",
             bg, border, alpha, pill, fg, hi,
             bg, fg, border, fg, font > 11 ? font - 1 : 11,
             fg, font, hi, pill, fg,
             bg, fg, border,
             bg, fg, hi);
    gtk_css_provider_load_from_data(ui->css, css, -1, NULL);
}

static GtkWidget *make_float_window(const char *title) {
    GtkWidget *win = gtk_window_new(GTK_WINDOW_POPUP);
    gtk_window_set_title(GTK_WINDOW(win), title);
    gtk_window_set_decorated(GTK_WINDOW(win), FALSE);
    gtk_window_set_keep_above(GTK_WINDOW(win), TRUE);
    gtk_window_set_skip_taskbar_hint(GTK_WINDOW(win), TRUE);
    gtk_window_set_skip_pager_hint(GTK_WINDOW(win), TRUE);
    gtk_window_set_accept_focus(GTK_WINDOW(win), FALSE);
    gtk_window_set_type_hint(GTK_WINDOW(win), GDK_WINDOW_TYPE_HINT_UTILITY);
    gtk_window_set_resizable(GTK_WINDOW(win), FALSE);
    return win;
}

static void clamp_to_monitor(GtkWidget *win, int *x, int *y) {
    int ww = 280, wh = 180;
    GtkRequisition req;
    gtk_widget_get_preferred_size(win, NULL, &req);
    if (req.width > 1) ww = req.width;
    if (req.height > 1) wh = req.height;
    if (gtk_widget_get_realized(win)) {
        gtk_window_get_size(GTK_WINDOW(win), &ww, &wh);
    }
    GdkDisplay *display = gdk_display_get_default();
    GdkMonitor *mon = NULL;
    if (display) {
        mon = gdk_display_get_monitor_at_point(display, *x, *y);
        if (!mon) {
            mon = gdk_display_get_primary_monitor(display);
        }
    }
    GdkRectangle geo = {0, 0, 1280, 800};
    if (mon) {
        gdk_monitor_get_workarea(mon, &geo);
    }
    if (*x < geo.x + 8) *x = geo.x + 8;
    if (*y < geo.y + 8) *y = geo.y + 8;
    if (*x + ww > geo.x + geo.width - 8) *x = geo.x + geo.width - ww - 8;
    if (*y + wh > geo.y + geo.height - 8) *y = geo.y + geo.height - wh - 8;
    if (*x < geo.x + 8) *x = geo.x + 8;
    if (*y < geo.y + 8) *y = geo.y + 8;
}

static void place_near_caret(KkUiHost *ui, GtkWidget *win, int prefer_below) {
    int x = ui->caret_x;
    int y = prefer_below ? ui->caret_y + ui->caret_h + 6 : ui->caret_y - 8;
    if (x <= 0 && y <= 0) {
        GdkDisplay *display = gdk_display_get_default();
        GdkMonitor *mon = display ? gdk_display_get_primary_monitor(display) : NULL;
        if (mon) {
            GdkRectangle geo;
            gdk_monitor_get_workarea(mon, &geo);
            x = geo.x + 24;
            y = geo.y + geo.height - 220;
        } else {
            x = 80;
            y = 80;
        }
    }
    clamp_to_monitor(win, &x, &y);
    gtk_window_move(GTK_WINDOW(win), x, y);
}

static void persist_bar_pos(KkUiHost *ui) {
    int x = 0, y = 0;
    gtk_window_get_position(GTK_WINDOW(ui->bar), &x, &y);
    KkPlist *plist = kk_linux_plist_open(ui->sess, NULL);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", x);
    kk_linux_plist_set(plist, "FloatingBarPosX", buf);
    snprintf(buf, sizeof(buf), "%d", y);
    kk_linux_plist_set(plist, "FloatingBarPosY", buf);
    kk_linux_plist_write(plist);
    kk_linux_plist_close(plist);
}

static gboolean on_bar_press(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    if (event->button == 1) {
        ui->dragging = 1;
        ui->drag_x = (int)event->x_root;
        ui->drag_y = (int)event->y_root;
    }
    return FALSE;
}

static gboolean on_bar_motion(GtkWidget *widget, GdkEventMotion *event, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    if (!ui->dragging) {
        return FALSE;
    }
    int dx = (int)event->x_root - ui->drag_x;
    int dy = (int)event->y_root - ui->drag_y;
    if (dx * dx + dy * dy < 9) {
        return FALSE;
    }
    int x = 0, y = 0;
    gtk_window_get_position(GTK_WINDOW(ui->bar), &x, &y);
    gtk_window_move(GTK_WINDOW(ui->bar), x + dx, y + dy);
    ui->drag_x = (int)event->x_root;
    ui->drag_y = (int)event->y_root;
    return TRUE;
}

static gboolean on_bar_release(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    (void)widget;
    (void)event;
    KkUiHost *ui = (KkUiHost *)data;
    if (ui->dragging) {
        ui->dragging = 0;
        persist_bar_pos(ui);
    }
    return FALSE;
}

static void on_cycle(GtkButton *button, gpointer data) {
    (void)button;
    KkUiHost *ui = (KkUiHost *)data;
    if (ui->cb.cycle_im) ui->cb.cycle_im(ui->cb.user);
}
static void on_alpha(GtkButton *button, gpointer data) {
    (void)button;
    KkUiHost *ui = (KkUiHost *)data;
    if (ui->cb.toggle_alpha) ui->cb.toggle_alpha(ui->cb.user);
}
static void on_width(GtkButton *button, gpointer data) {
    (void)button;
    KkUiHost *ui = (KkUiHost *)data;
    if (ui->cb.toggle_width) ui->cb.toggle_width(ui->cb.user);
}
static void on_simp(GtkButton *button, gpointer data) {
    (void)button;
    KkUiHost *ui = (KkUiHost *)data;
    if (ui->cb.toggle_simplified) ui->cb.toggle_simplified(ui->cb.user);
}
static void on_sym(GtkButton *button, gpointer data) {
    (void)button;
    kk_ui_toggle_symbols((KkUiHost *)data);
}
static void on_kbd(GtkButton *button, gpointer data) {
    (void)button;
    kk_ui_toggle_punctuation((KkUiHost *)data);
}

static void on_menu_prefs(GtkMenuItem *item, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    const char *label = gtk_menu_item_get_label(item);
    if (label && strstr(label, "更新")) {
        g_spawn_command_line_async("keykey-preferences --tab update", NULL);
        return;
    }
    if (ui->cb.open_prefs) ui->cb.open_prefs(ui->cb.user);
}
static void on_menu_pad(GtkMenuItem *item, gpointer data) {
    (void)item;
    KkUiHost *ui = (KkUiHost *)data;
    if (ui->cb.open_pad) ui->cb.open_pad(ui->cb.user);
}

static void refresh_bar_labels(KkUiHost *ui);

static void on_menu_reverse(GtkMenuItem *item, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    const char *id = (const char *)g_object_get_data(G_OBJECT(item), "kk-rev");
    kk_linux_set_reverse_lookup(ui->sess, id ? id : "");
}

static void on_menu_float(GtkCheckMenuItem *item, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    int show = gtk_check_menu_item_get_active(item);
    KkPlist *plist = kk_linux_plist_open(ui->sess, NULL);
    kk_linux_plist_set_bool(plist, "ShouldShowFloatingBar", show);
    kk_linux_plist_write(plist);
    kk_linux_plist_close(plist);
    kk_linux_reload(ui->sess);
    kk_ui_refresh_appearance(ui);
    kk_ui_set_focused(ui, ui->focused);
}

static void on_menu_im(GtkMenuItem *item, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    const char *id = (const char *)g_object_get_data(G_OBJECT(item), "kk-im");
    if (id) {
        kk_linux_set_primary_im(ui->sess, id);
        if (ui->cb.cycle_im) {
            /* Refresh chrome through the host after a direct IM pick. */
        }
        refresh_bar_labels(ui);
    }
}

static void on_gear(GtkButton *button, gpointer data) {
    (void)button;
    KkUiHost *ui = (KkUiHost *)data;
    GtkWidget *menu = gtk_menu_new();
    KkImInfo ims[32];
    int n = kk_linux_available_ims(ui->sess, ims, 32);
    char *primary = kk_bytes_to_cstr(kk_runtime_primary_im(ui->sess->runtime));
    for (int i = 0; i < n; i++) {
        GtkWidget *item = gtk_check_menu_item_new_with_label(ims[i].localized_name);
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item), !strcmp(ims[i].identifier, primary));
        g_object_set_data_full(G_OBJECT(item), "kk-im", g_strdup(ims[i].identifier), g_free);
        g_signal_connect(item, "activate", G_CALLBACK(on_menu_im), ui);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
    }
    free(primary);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
    if (!ui->appearance.caps_lock_alphanumeric) {
        GtkWidget *alpha = gtk_menu_item_new_with_label(ui->sess->alphanumeric ? "切換至中文模式" : "切換至英文模式");
        g_signal_connect(alpha, "activate", G_CALLBACK(on_alpha), ui);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), alpha);
    }
    GtkWidget *width = gtk_menu_item_new_with_label(ui->sess->full_width ? "切換至半形模式 (Shift+Space)" : "切換至全形模式 (Shift+Space)");
    GtkWidget *simp = gtk_check_menu_item_new_with_label("簡體中文輸出");
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(simp), kk_linux_is_sc(ui->sess));
    GtkWidget *sym = gtk_menu_item_new_with_label("符號與罐頭訊息表 (Ctrl+Alt+.)");
    GtkWidget *kbd = gtk_menu_item_new_with_label("標點符號鍵盤 (Ctrl+Alt+,)");
    g_signal_connect(width, "activate", G_CALLBACK(on_width), ui);
    g_signal_connect(simp, "activate", G_CALLBACK(on_simp), ui);
    g_signal_connect(sym, "activate", G_CALLBACK(on_sym), ui);
    g_signal_connect(kbd, "activate", G_CALLBACK(on_kbd), ui);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), width);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), simp);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), sym);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), kbd);
    GtkWidget *rev_parent = gtk_menu_item_new_with_label("反查編碼");
    GtkWidget *rev_menu = gtk_menu_new();
    char *active_rev = kk_linux_active_reverse_lookup(ui->sess);
    GtkWidget *off = gtk_check_menu_item_new_with_label("關閉反查");
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(off), !active_rev || !active_rev[0]);
    g_object_set_data_full(G_OBJECT(off), "kk-rev", g_strdup(""), g_free);
    g_signal_connect(off, "activate", G_CALLBACK(on_menu_reverse), ui);
    gtk_menu_shell_append(GTK_MENU_SHELL(rev_menu), off);
    static const char *rev_ids[] = {
        "ReverseLookup-Generic-NewYale-cin", "ReverseLookup-Cantonese-Yale",
        "ReverseLookup-Cantonese-SidneyLau", "ReverseLookup-Cantonese-EduHK",
        "ReverseLookup-Generic-Relaxhk-cin", "ReverseLookup-Generic-cj-cin",
        "ReverseLookup-Generic-cj5-hk-cin", "ReverseLookup-Generic-stroke5-cin",
        "ReverseLookup-Mandarin-bpmf-cin", "ReverseLookup-Mandarin-bpmf-cin-HanyuPinyin",
        "ReverseLookup-Cantonese-Jyutping", NULL
    };
    static const char *rev_labels[] = {
        "反查新耶魯", "反查粵語耶魯拼音", "反查劉錫祥拼音", "反查教育學院拼音",
        "反查鬆馳粵拼", "反查倉頡三代", "反查倉頡五代（香港）", "反查五筆畫",
        "反查注音讀音", "反查漢語拼音", "反查粵語粵拼"
    };
    for (int i = 0; rev_ids[i]; i++) {
        GtkWidget *ri = gtk_check_menu_item_new_with_label(rev_labels[i]);
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(ri), active_rev && !strcmp(active_rev, rev_ids[i]));
        g_object_set_data_full(G_OBJECT(ri), "kk-rev", g_strdup(rev_ids[i]), g_free);
        g_signal_connect(ri, "activate", G_CALLBACK(on_menu_reverse), ui);
        gtk_menu_shell_append(GTK_MENU_SHELL(rev_menu), ri);
    }
    KkImInfo rev_ims[32];
    int rev_n = kk_linux_available_ims(ui->sess, rev_ims, 32);
    for (int i = 0; i < rev_n; i++) {
        if (strncmp(rev_ims[i].identifier, "Generic-", 8) != 0) continue;
        if (!strcmp(rev_ims[i].identifier, "Generic-Relaxhk-cin") ||
            !strcmp(rev_ims[i].identifier, "Generic-NewYale-cin") ||
            !strcmp(rev_ims[i].identifier, "Generic-cj-cin") ||
            !strcmp(rev_ims[i].identifier, "Generic-cj5-hk-cin") ||
            !strcmp(rev_ims[i].identifier, "Generic-stroke5-cin") ||
            !strcmp(rev_ims[i].identifier, "Generic-simplex-cin") ||
            !strcmp(rev_ims[i].identifier, "Generic-simplex5-hk-cin")) {
            continue;
        }
        char key[160];
        snprintf(key, sizeof(key), "ReverseLookup-%s", rev_ims[i].identifier);
        GtkWidget *ri = gtk_check_menu_item_new_with_label(rev_ims[i].localized_name);
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(ri), active_rev && !strcmp(active_rev, key));
        g_object_set_data_full(G_OBJECT(ri), "kk-rev", g_strdup(key), g_free);
        g_signal_connect(ri, "activate", G_CALLBACK(on_menu_reverse), ui);
        gtk_menu_shell_append(GTK_MENU_SHELL(rev_menu), ri);
    }
    free(active_rev);
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(rev_parent), rev_menu);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), rev_parent);
    GtkWidget *float_item = gtk_check_menu_item_new_with_label("顯示浮動狀態列");
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(float_item), ui->appearance.show_floating_bar);
    g_signal_connect(float_item, "activate", G_CALLBACK(on_menu_float), ui);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), float_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
    GtkWidget *updates = gtk_menu_item_new_with_label("檢查更新…");
    g_signal_connect(updates, "activate", G_CALLBACK(on_menu_prefs), ui);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), updates);
    GtkWidget *prefs = gtk_menu_item_new_with_label("偏好設定…");
    GtkWidget *pad = gtk_menu_item_new_with_label("打字練習");
    g_signal_connect(prefs, "activate", G_CALLBACK(on_menu_prefs), ui);
    g_signal_connect(pad, "activate", G_CALLBACK(on_menu_pad), ui);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), prefs);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), pad);
    gtk_widget_show_all(menu);
    gtk_menu_popup_at_widget(GTK_MENU(menu), ui->gear_btn, GDK_GRAVITY_SOUTH_WEST, GDK_GRAVITY_NORTH_WEST, NULL);
}

static void refresh_bar_labels(KkUiHost *ui) {
    char *im = kk_linux_primary_im_localized(ui->sess);
    const char *label = im && im[0] ? im : "KeyKey";
    if (ui->appearance.floating_bar_mini_mode && g_utf8_strlen(label, -1) > 2) {
        gchar *mini = g_utf8_substring(label, 0, 2);
        gtk_button_set_label(GTK_BUTTON(ui->im_btn), mini);
        g_free(mini);
    } else {
        gtk_button_set_label(GTK_BUTTON(ui->im_btn), label);
    }
    free(im);
    gtk_button_set_label(GTK_BUTTON(ui->alpha_btn), ui->sess->alphanumeric ? "英" : "中");
    gtk_button_set_label(GTK_BUTTON(ui->width_btn), ui->sess->full_width ? "全" : "半");
    gtk_button_set_label(GTK_BUTTON(ui->simp_btn), kk_linux_is_sc(ui->sess) ? "簡" : "繁");
    gtk_widget_set_visible(ui->alpha_btn, !ui->appearance.caps_lock_alphanumeric);
    gtk_widget_set_visible(ui->simp_btn, !ui->appearance.floating_bar_mini_mode);
    gtk_widget_set_visible(ui->sym_btn, !ui->appearance.floating_bar_mini_mode);
    gtk_widget_set_visible(ui->kbd_btn, !ui->appearance.floating_bar_mini_mode);
    GtkStyleContext *alpha = gtk_widget_get_style_context(ui->alpha_btn);
    if (!ui->sess->alphanumeric) gtk_style_context_add_class(alpha, "kk-on");
    else gtk_style_context_remove_class(alpha, "kk-on");
}

static void clear_container(GtkWidget *box) {
    GList *children = gtk_container_get_children(GTK_CONTAINER(box));
    for (GList *it = children; it; it = it->next) {
        gtk_widget_destroy(GTK_WIDGET(it->data));
    }
    g_list_free(children);
}

static void on_cand_clicked(GtkButton *button, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    uint32_t idx = (uint32_t)GPOINTER_TO_UINT(g_object_get_data(G_OBJECT(button), "kk-idx"));
    if (ui->cb.select_candidate) ui->cb.select_candidate(ui->cb.user, idx);
}

static void on_page_prev(GtkButton *button, gpointer data) {
    (void)button;
    KkUiHost *ui = (KkUiHost *)data;
    if (ui->cb.change_page) ui->cb.change_page(ui->cb.user, 0);
}
static void on_page_next(GtkButton *button, gpointer data) {
    (void)button;
    KkUiHost *ui = (KkUiHost *)data;
    if (ui->cb.change_page) ui->cb.change_page(ui->cb.user, 1);
}

static void format_selection_key(char key, char *out, size_t out_len) {
    switch (key) {
        case '!': snprintf(out, out_len, "⇧1"); break;
        case '@': snprintf(out, out_len, "⇧2"); break;
        case '#': snprintf(out, out_len, "⇧3"); break;
        case '$': snprintf(out, out_len, "⇧4"); break;
        case '%': snprintf(out, out_len, "⇧5"); break;
        case '^': snprintf(out, out_len, "⇧6"); break;
        case '&': snprintf(out, out_len, "⇧7"); break;
        case '*': snprintf(out, out_len, "⇧8"); break;
        case '(': snprintf(out, out_len, "⇧9"); break;
        case ' ': snprintf(out, out_len, "␣"); break;
        default: snprintf(out, out_len, "%c", key); break;
    }
}

static void rebuild_candidates(KkUiHost *ui, const KkSnapshot *snap) {
    clear_container(ui->cand_items);
    gtk_orientable_set_orientation(GTK_ORIENTABLE(ui->cand_items),
                                   (snap->candidate_horizontal || ui->appearance.horizontal_candidate_panel)
                                       ? GTK_ORIENTATION_HORIZONTAL
                                       : GTK_ORIENTATION_VERTICAL);
    if (snap->candidate_header && snap->candidate_header[0]) {
        gtk_label_set_text(GTK_LABEL(ui->cand_header), snap->candidate_header);
        gtk_widget_show(ui->cand_header);
    } else {
        gtk_widget_hide(ui->cand_header);
    }
    const char *sel = snap->selection_keys && snap->selection_keys[0] ? snap->selection_keys : "1234567890";
    for (uint32_t i = 0; i < snap->candidate_count; i++) {
        char key = i < strlen(sel) ? sel[i] : '?';
        char key_label[16];
        format_selection_key(key, key_label, sizeof(key_label));
        char label[256];
        snprintf(label, sizeof(label), "%s  %s", key_label, snap->candidates[i] ? snap->candidates[i] : "");
        GtkWidget *btn = gtk_button_new_with_label(label);
        g_object_set_data(G_OBJECT(btn), "kk-idx", GUINT_TO_POINTER(i));
        g_signal_connect(btn, "clicked", G_CALLBACK(on_cand_clicked), ui);
        if (i == snap->highlighted_candidate_index) {
            gtk_style_context_add_class(gtk_widget_get_style_context(btn),
                                        snap->candidate_in_control ? "kk-hi" : "kk-live");
        }
        gtk_box_pack_start(GTK_BOX(ui->cand_items), btn, FALSE, FALSE, 0);
    }
    char page[64];
    snprintf(page, sizeof(page), "%u / %u", snap->current_page + 1, snap->page_count ? snap->page_count : 1);
    gtk_label_set_text(GTK_LABEL(ui->cand_page), page);
    gtk_widget_show_all(ui->cand_items);
}

static void on_symbol_pick(GtkButton *button, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    const char *text = (const char *)g_object_get_data(G_OBJECT(button), "kk-text");
    if (text && ui->cb.commit_text) {
        ui->cb.commit_text(ui->cb.user, text);
    }
}

static void highlight_symbol_sel(KkUiHost *ui) {
    GList *children = gtk_container_get_children(GTK_CONTAINER(ui->symbol_flow));
    int i = 0;
    for (GList *it = children; it; it = it->next, i++) {
        GtkWidget *child = GTK_WIDGET(it->data);
        GtkWidget *btn = gtk_bin_get_child(GTK_BIN(child));
        if (!btn) btn = child;
        GtkStyleContext *ctx = gtk_widget_get_style_context(btn);
        if (i == ui->symbol_sel) gtk_style_context_add_class(ctx, "kk-hi");
        else gtk_style_context_remove_class(ctx, "kk-hi");
    }
    g_list_free(children);
}

static void fill_symbol_page(KkUiHost *ui, int page) {
    clear_container(ui->symbol_flow);
    if (page < 0 || page >= ui->cat_count) {
        return;
    }
    KkSymbolCategory *cat = &ui->cats[page];
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(ui->symbol_flow), cat->is_button_list ? 8 : 1);
    for (uint32_t i = 0; i < cat->count; i++) {
        const char *label = cat->labels[i] && cat->labels[i][0] ? cat->labels[i] : cat->items[i];
        GtkWidget *btn = gtk_button_new_with_label(label);
        gtk_widget_set_tooltip_text(btn, cat->items[i]);
        if (!cat->is_button_list) {
            gtk_widget_set_halign(btn, GTK_ALIGN_FILL);
            gtk_widget_set_hexpand(btn, TRUE);
        }
        g_object_set_data_full(G_OBJECT(btn), "kk-text", g_strdup(cat->items[i]), g_free);
        g_signal_connect(btn, "clicked", G_CALLBACK(on_symbol_pick), ui);
        gtk_container_add(GTK_CONTAINER(ui->symbol_flow), btn);
    }
    if (ui->symbol_sel < 0 || (uint32_t)ui->symbol_sel >= cat->count) ui->symbol_sel = 0;
    gtk_widget_show_all(ui->symbol_flow);
    highlight_symbol_sel(ui);
}

static void on_symbol_cat(GtkComboBox *combo, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    int page = gtk_combo_box_get_active(combo);
    fill_symbol_page(ui, page);
    KkPlist *plist = kk_linux_plist_open(ui->sess, NULL);
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", page);
    kk_linux_plist_set(plist, "LastSymbolTablePage", buf);
    kk_linux_plist_write(plist);
    kk_linux_plist_close(plist);
}

static gboolean on_symbols_key(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    if (event->type != GDK_KEY_PRESS) return FALSE;
    return kk_ui_handle_symbol_key(ui, event->keyval, event->state) ? TRUE : FALSE;
}

static gboolean on_punct_key(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    if (event->type != GDK_KEY_PRESS) return FALSE;
    if (event->keyval == GDK_KEY_Escape) {
        gtk_widget_hide(ui->punct);
        return TRUE;
    }
    const char *glyph = kk_ui_punctuation_for_key(ui, event->keyval);
    if (glyph && ui->cb.commit_text) {
        ui->cb.commit_text(ui->cb.user, glyph);
        return TRUE;
    }
    return FALSE;
}

static void ensure_symbols(KkUiHost *ui) {
    if (ui->symbols) {
        return;
    }
    ui->symbols = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(ui->symbols), "KeyKey 符號表");
    gtk_window_set_default_size(GTK_WINDOW(ui->symbols), 420, 320);
    gtk_window_set_keep_above(GTK_WINDOW(ui->symbols), TRUE);
    gtk_window_set_type_hint(GTK_WINDOW(ui->symbols), GDK_WINDOW_TYPE_HINT_UTILITY);
    g_signal_connect(ui->symbols, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(ui->symbols, "key-press-event", G_CALLBACK(on_symbols_key), ui);
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(root), 10);
    gtk_container_add(GTK_CONTAINER(ui->symbols), root);
    ui->symbol_combo = gtk_combo_box_text_new();
    g_signal_connect(ui->symbol_combo, "changed", G_CALLBACK(on_symbol_cat), ui);
    gtk_box_pack_start(GTK_BOX(root), ui->symbol_combo, FALSE, FALSE, 0);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    ui->symbol_flow = gtk_flow_box_new();
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(ui->symbol_flow), 8);
    gtk_container_add(GTK_CONTAINER(scroll), ui->symbol_flow);
    gtk_box_pack_start(GTK_BOX(root), scroll, TRUE, TRUE, 0);
}

static void reload_symbols(KkUiHost *ui) {
    ensure_symbols(ui);
    kk_linux_symbol_categories_free(ui->cats, ui->cat_count);
    ui->cats = NULL;
    ui->cat_count = 0;
    kk_linux_symbol_categories(ui->sess, &ui->cats, &ui->cat_count);
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(ui->symbol_combo));
    for (int i = 0; i < ui->cat_count; i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui->symbol_combo), ui->cats[i].name);
    }
    int page = ui->appearance.last_symbol_table_page;
    if (page < 0 || page >= ui->cat_count) {
        page = 0;
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui->symbol_combo), page);
}

static void on_punct_pick(GtkButton *button, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    const char *text = gtk_button_get_label(button);
    if (text && ui->cb.commit_text) {
        ui->cb.commit_text(ui->cb.user, text);
    }
}

static const PunctKey *punct_rows(KkUiHost *ui, int row) {
    return ui->punct_mac ? MAC_PUNCT_ROWS[row] : WIN_PUNCT_ROWS[row];
}

static int punct_row_len(KkUiHost *ui, int row) {
    return ui->punct_mac ? MAC_PUNCT_ROW_LEN[row] : WIN_PUNCT_ROW_LEN[row];
}

static void rebuild_punct_grid(KkUiHost *ui) {
    if (!ui->punct_grid) return;
    clear_container(ui->punct_grid);
    for (int r = 0; r < 4; r++) {
        const PunctKey *row = punct_rows(ui, r);
        for (int c = 0; c < punct_row_len(ui, r); c++) {
            GtkWidget *btn = gtk_button_new_with_label(row[c].glyph);
            gtk_widget_set_tooltip_text(btn, row[c].key);
            gtk_widget_set_size_request(btn, 40, 36);
            g_signal_connect(btn, "clicked", G_CALLBACK(on_punct_pick), ui);
            gtk_grid_attach(GTK_GRID(ui->punct_grid), btn, c, r + 1, 1, 1);
        }
    }
    gtk_widget_show_all(ui->punct_grid);
}

static void on_punct_layout(GtkComboBox *combo, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    ui->punct_mac = gtk_combo_box_get_active(combo) == 1;
    KkPlist *plist = kk_linux_plist_open(ui->sess, NULL);
    kk_linux_plist_set(plist, "PunctuationKeyboardLayout", ui->punct_mac ? "Mac" : "Windows");
    kk_linux_plist_write(plist);
    kk_linux_plist_close(plist);
    rebuild_punct_grid(ui);
}

static void ensure_punct(KkUiHost *ui) {
    if (ui->punct) {
        return;
    }
    KkPlist *plist = kk_linux_plist_open(ui->sess, NULL);
    char *layout = kk_linux_plist_get(plist, "PunctuationKeyboardLayout", "Windows");
    ui->punct_mac = layout && !strcmp(layout, "Mac");
    free(layout);
    kk_linux_plist_close(plist);

    ui->punct = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(ui->punct), "標點符號鍵盤");
    gtk_window_set_keep_above(GTK_WINDOW(ui->punct), TRUE);
    gtk_window_set_type_hint(GTK_WINDOW(ui->punct), GDK_WINDOW_TYPE_HINT_UTILITY);
    g_signal_connect(ui->punct, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(ui->punct, "key-press-event", G_CALLBACK(on_punct_key), ui);
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(root), 10);
    gtk_container_add(GTK_CONTAINER(ui->punct), root);
    ui->punct_layout = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui->punct_layout), "經典 46 鍵（Windows）");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui->punct_layout), "粵語標點（macOS）");
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui->punct_layout), ui->punct_mac ? 1 : 0);
    g_signal_connect(ui->punct_layout, "changed", G_CALLBACK(on_punct_layout), ui);
    gtk_box_pack_start(GTK_BOX(root), ui->punct_layout, FALSE, FALSE, 0);
    ui->punct_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(ui->punct_grid), 4);
    gtk_grid_set_column_spacing(GTK_GRID(ui->punct_grid), 4);
    gtk_box_pack_start(GTK_BOX(root), ui->punct_grid, FALSE, FALSE, 0);
    rebuild_punct_grid(ui);
}

static gboolean hide_toast(gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    ui->toast_id = 0;
    gtk_widget_hide(ui->toast);
    return G_SOURCE_REMOVE;
}

static gboolean hide_tooltip(gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    ui->tooltip_id = 0;
    gtk_widget_hide(ui->tooltip);
    return G_SOURCE_REMOVE;
}

static gboolean on_tooltip_click(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    (void)widget;
    (void)event;
    KkUiHost *ui = (KkUiHost *)data;
    if (ui->tooltip_id) {
        g_source_remove(ui->tooltip_id);
        ui->tooltip_id = 0;
    }
    gtk_widget_hide(ui->tooltip);
    return TRUE;
}

KkUiHost *kk_ui_create(KkLinuxSession *sess, const KkUiCallbacks *cb) {
    KkUiHost *ui = (KkUiHost *)calloc(1, sizeof(KkUiHost));
    ui->sess = sess;
    if (cb) {
        ui->cb = *cb;
    }
    kk_linux_get_appearance(sess, &ui->appearance);
    ui->css = gtk_css_provider_new();
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
                                              GTK_STYLE_PROVIDER(ui->css),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    apply_css(ui);

    ui->bar = make_float_window("KeyKey");
    gtk_style_context_add_class(gtk_widget_get_style_context(ui->bar), "kk-bar");
    ui->bar_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_container_add(GTK_CONTAINER(ui->bar), ui->bar_box);
    GtkWidget *emblem = gtk_label_new("鑰");
    gtk_box_pack_start(GTK_BOX(ui->bar_box), emblem, FALSE, FALSE, 2);
    ui->im_btn = gtk_button_new_with_label("智慧粵語");
    ui->alpha_btn = gtk_button_new_with_label("中");
    ui->width_btn = gtk_button_new_with_label("半");
    ui->simp_btn = gtk_button_new_with_label("繁");
    ui->sym_btn = gtk_button_new_with_label("☺");
    ui->kbd_btn = gtk_button_new_with_label("⌨");
    ui->gear_btn = gtk_button_new_with_label("⚙");
    g_signal_connect(ui->im_btn, "clicked", G_CALLBACK(on_cycle), ui);
    g_signal_connect(ui->alpha_btn, "clicked", G_CALLBACK(on_alpha), ui);
    g_signal_connect(ui->width_btn, "clicked", G_CALLBACK(on_width), ui);
    g_signal_connect(ui->simp_btn, "clicked", G_CALLBACK(on_simp), ui);
    g_signal_connect(ui->sym_btn, "clicked", G_CALLBACK(on_sym), ui);
    g_signal_connect(ui->kbd_btn, "clicked", G_CALLBACK(on_kbd), ui);
    g_signal_connect(ui->gear_btn, "clicked", G_CALLBACK(on_gear), ui);
    gtk_box_pack_start(GTK_BOX(ui->bar_box), ui->im_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui->bar_box), ui->alpha_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui->bar_box), ui->width_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui->bar_box), ui->simp_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui->bar_box), ui->sym_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui->bar_box), ui->kbd_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui->bar_box), ui->gear_btn, FALSE, FALSE, 0);
    gtk_widget_add_events(ui->bar, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_POINTER_MOTION_MASK);
    g_signal_connect(ui->bar, "button-press-event", G_CALLBACK(on_bar_press), ui);
    g_signal_connect(ui->bar, "motion-notify-event", G_CALLBACK(on_bar_motion), ui);
    g_signal_connect(ui->bar, "button-release-event", G_CALLBACK(on_bar_release), ui);

    ui->cand = make_float_window("KeyKey Candidates");
    gtk_style_context_add_class(gtk_widget_get_style_context(ui->cand), "kk-cand");
    ui->cand_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_container_add(GTK_CONTAINER(ui->cand), ui->cand_box);
    ui->cand_header = gtk_label_new("");
    gtk_widget_set_halign(ui->cand_header, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(ui->cand_header), "kk-cand-header");
    ui->cand_items = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    GtkWidget *pager = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *prev = gtk_button_new_with_label("‹");
    GtkWidget *next = gtk_button_new_with_label("›");
    ui->cand_page = gtk_label_new("1 / 1");
    g_signal_connect(prev, "clicked", G_CALLBACK(on_page_prev), ui);
    g_signal_connect(next, "clicked", G_CALLBACK(on_page_next), ui);
    gtk_box_pack_start(GTK_BOX(pager), prev, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(pager), ui->cand_page, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(pager), next, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui->cand_box), ui->cand_header, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui->cand_box), ui->cand_items, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(ui->cand_box), pager, FALSE, FALSE, 0);

    ui->buffer = make_float_window("KeyKey Buffer");
    gtk_style_context_add_class(gtk_widget_get_style_context(ui->buffer), "kk-buffer");
    ui->buffer_label = gtk_label_new("");
    gtk_container_add(GTK_CONTAINER(ui->buffer), ui->buffer_label);

    ui->tooltip = make_float_window("KeyKey Tip");
    gtk_style_context_add_class(gtk_widget_get_style_context(ui->tooltip), "kk-tip");
    ui->tooltip_label = gtk_label_new("");
    gtk_container_add(GTK_CONTAINER(ui->tooltip), ui->tooltip_label);
    gtk_widget_add_events(ui->tooltip, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(ui->tooltip, "button-press-event", G_CALLBACK(on_tooltip_click), ui);

    ui->toast = make_float_window("KeyKey Toast");
    gtk_style_context_add_class(gtk_widget_get_style_context(ui->toast), "kk-toast");
    ui->toast_label = gtk_label_new("");
    gtk_container_add(GTK_CONTAINER(ui->toast), ui->toast_label);

    if (ui->appearance.floating_bar_pos_x >= 0 && ui->appearance.floating_bar_pos_y >= 0) {
        gtk_window_move(GTK_WINDOW(ui->bar), ui->appearance.floating_bar_pos_x, ui->appearance.floating_bar_pos_y);
    } else {
        GdkDisplay *display = gdk_display_get_default();
        GdkMonitor *mon = display ? gdk_display_get_primary_monitor(display) : NULL;
        int x = 80, y = 80;
        if (mon) {
            GdkRectangle geo;
            gdk_monitor_get_workarea(mon, &geo);
            x = geo.x + geo.width - 420;
            y = geo.y + geo.height - 72;
        }
        gtk_window_move(GTK_WINDOW(ui->bar), x, y);
    }
    refresh_bar_labels(ui);
    return ui;
}

void kk_ui_destroy(KkUiHost *ui) {
    if (!ui) {
        return;
    }
    if (ui->toast_id) {
        g_source_remove(ui->toast_id);
    }
    if (ui->tooltip_id) {
        g_source_remove(ui->tooltip_id);
    }
    kk_linux_symbol_categories_free(ui->cats, ui->cat_count);
    gtk_widget_destroy(ui->bar);
    gtk_widget_destroy(ui->cand);
    gtk_widget_destroy(ui->buffer);
    gtk_widget_destroy(ui->tooltip);
    gtk_widget_destroy(ui->toast);
    if (ui->symbols) gtk_widget_destroy(ui->symbols);
    if (ui->punct) gtk_widget_destroy(ui->punct);
    g_object_unref(ui->css);
    free(ui);
}

void kk_ui_refresh_appearance(KkUiHost *ui) {
    kk_linux_get_appearance(ui->sess, &ui->appearance);
    apply_css(ui);
    refresh_bar_labels(ui);
}

void kk_ui_set_caret(KkUiHost *ui, int x, int y, int w, int h) {
    ui->caret_x = x;
    ui->caret_y = y;
    ui->caret_w = w;
    ui->caret_h = h;
}

void kk_ui_set_focused(KkUiHost *ui, int focused) {
    ui->focused = focused;
    kk_ui_refresh_appearance(ui);
    if (ui->appearance.show_floating_bar) {
        gtk_widget_show_all(ui->bar);
        refresh_bar_labels(ui);
    } else {
        gtk_widget_hide(ui->bar);
    }
    if (!focused) {
        kk_ui_hide_transient(ui);
    }
}

void kk_ui_hide_transient(KkUiHost *ui) {
    gtk_widget_hide(ui->cand);
    gtk_widget_hide(ui->buffer);
    gtk_widget_hide(ui->tooltip);
}

void kk_ui_apply_snapshot(KkUiHost *ui, const KkSnapshot *snap) {
    refresh_bar_labels(ui);
    if (ui->focused && ui->appearance.show_floating_bar) {
        gtk_widget_show_all(ui->bar);
        refresh_bar_labels(ui);
    }
    if (snap->open_symbol_window) {
        kk_ui_toggle_symbols(ui);
    }
    if (snap->open_punctuation_keyboard) {
        kk_ui_toggle_punctuation(ui);
    }
    if (ui->appearance.use_floating_input_buffer && snap->composing_text && snap->composing_text[0]) {
        gtk_label_set_text(GTK_LABEL(ui->buffer_label), snap->composing_text);
        place_near_caret(ui, ui->buffer, 1);
        gtk_widget_show_all(ui->buffer);
    } else {
        gtk_widget_hide(ui->buffer);
    }
    if (snap->candidate_visible && snap->candidate_count > 0) {
        rebuild_candidates(ui, snap);
        place_near_caret(ui, ui->cand, 1);
        gtk_widget_show_all(ui->cand);
        if (!(snap->candidate_header && snap->candidate_header[0])) {
            gtk_widget_hide(ui->cand_header);
        }
    } else {
        gtk_widget_hide(ui->cand);
    }
    if (snap->tool_tip_text && snap->tool_tip_text[0]) {
        gtk_label_set_text(GTK_LABEL(ui->tooltip_label), snap->tool_tip_text);
        place_near_caret(ui, ui->tooltip, 0);
        gtk_widget_show_all(ui->tooltip);
        if (ui->tooltip_id) {
            g_source_remove(ui->tooltip_id);
        }
        ui->tooltip_id = g_timeout_add(10000, hide_tooltip, ui);
    } else if (snap->handled) {
        if (ui->tooltip_id) {
            g_source_remove(ui->tooltip_id);
            ui->tooltip_id = 0;
        }
        gtk_widget_hide(ui->tooltip);
    }
    if (snap->beep && ui->appearance.play_sound_on_typing_error) {
        gdk_display_beep(gdk_display_get_default());
    }
    if (snap->state_changed && ui->appearance.show_notify_window) {
        char *im = kk_linux_primary_im_localized(ui->sess);
        const char *msg = im && im[0] ? im : "KeyKey";
        if (snap->composing_text && !snap->composing_text[0] && !snap->candidate_visible) {
            msg = ui->sess->alphanumeric
                ? (ui->sess->full_width ? "英文（全形）" : "英文")
                : (ui->sess->full_width ? "中文（全形）" : "中文");
        }
        kk_ui_toast(ui, msg);
        free(im);
    }
}

void kk_ui_toggle_symbols(KkUiHost *ui) {
    reload_symbols(ui);
    if (gtk_widget_get_visible(ui->symbols)) {
        gtk_widget_hide(ui->symbols);
        return;
    }
    if (ui->appearance.keyboard_follow_cursor) {
        place_near_caret(ui, ui->symbols, 1);
    }
    gtk_widget_show_all(ui->symbols);
}

void kk_ui_toggle_punctuation(KkUiHost *ui) {
    ensure_punct(ui);
    if (gtk_widget_get_visible(ui->punct)) {
        gtk_widget_hide(ui->punct);
        return;
    }
    if (ui->appearance.keyboard_follow_cursor) {
        place_near_caret(ui, ui->punct, 1);
    }
    gtk_widget_show_all(ui->punct);
}

void kk_ui_toast(KkUiHost *ui, const char *text) {
    gtk_label_set_text(GTK_LABEL(ui->toast_label), text ? text : "");
    place_near_caret(ui, ui->toast, 1);
    gtk_widget_show_all(ui->toast);
    if (ui->toast_id) {
        g_source_remove(ui->toast_id);
    }
    ui->toast_id = g_timeout_add(750, hide_toast, ui);
}

int kk_ui_symbols_visible(KkUiHost *ui) {
    return ui->symbols && gtk_widget_get_visible(ui->symbols);
}

int kk_ui_punctuation_visible(KkUiHost *ui) {
    return ui->punct && gtk_widget_get_visible(ui->punct);
}

int kk_ui_handle_symbol_key(KkUiHost *ui, uint32_t keyval, uint32_t state) {
    if (!kk_ui_symbols_visible(ui) || ui->cat_count <= 0) return 0;
    int page = gtk_combo_box_get_active(GTK_COMBO_BOX(ui->symbol_combo));
    if (page < 0 || page >= ui->cat_count) page = 0;
    KkSymbolCategory *cat = &ui->cats[page];
    int total = (int)cat->count;
    int cols = cat->is_button_list ? 8 : 1;
    int shift = (state & GDK_SHIFT_MASK) ? 1 : 0;
    int alt = (state & GDK_MOD1_MASK) ? 1 : 0;
    int ctrl = (state & GDK_CONTROL_MASK) ? 1 : 0;
    if (ctrl) return 0;

    if (keyval == GDK_KEY_Escape) {
        gtk_widget_hide(ui->symbols);
        return 1;
    }
    if (keyval == GDK_KEY_F4 || (alt && keyval == GDK_KEY_Down)) {
        gtk_widget_grab_focus(ui->symbol_combo);
        gtk_combo_box_popup(GTK_COMBO_BOX(ui->symbol_combo));
        return 1;
    }
    if (keyval == GDK_KEY_Tab || keyval == GDK_KEY_ISO_Left_Tab) {
        int next = shift || keyval == GDK_KEY_ISO_Left_Tab
            ? (page == 0 ? ui->cat_count - 1 : page - 1)
            : (page + 1) % ui->cat_count;
        gtk_combo_box_set_active(GTK_COMBO_BOX(ui->symbol_combo), next);
        return 1;
    }
    if (total <= 0) return 1;
    if (keyval == GDK_KEY_Return || keyval == GDK_KEY_KP_Enter || keyval == GDK_KEY_space) {
        if (ui->symbol_sel >= 0 && ui->symbol_sel < total && ui->cb.commit_text) {
            ui->cb.commit_text(ui->cb.user, cat->items[ui->symbol_sel]);
        }
        return 1;
    }
    int cur = ui->symbol_sel;
    if (cur < 0) cur = 0;
    if (keyval == GDK_KEY_Left) cur = cur > 0 ? cur - 1 : total - 1;
    else if (keyval == GDK_KEY_Right) cur = (cur + 1) % total;
    else if (keyval == GDK_KEY_Up) cur = cur >= cols ? cur - cols : 0;
    else if (keyval == GDK_KEY_Down) cur = cur + cols < total ? cur + cols : total - 1;
    else if (keyval == GDK_KEY_Page_Up) cur = cur >= 32 ? cur - 32 : 0;
    else if (keyval == GDK_KEY_Page_Down) cur = cur + 32 < total ? cur + 32 : total - 1;
    else if (keyval == GDK_KEY_Home) cur = 0;
    else if (keyval == GDK_KEY_End) cur = total - 1;
    else return 0;
    ui->symbol_sel = cur;
    highlight_symbol_sel(ui);
    return 1;
}

const char *kk_ui_punctuation_for_key(KkUiHost *ui, uint32_t keyval) {
    char key = 0;
    if (keyval >= 'a' && keyval <= 'z') {
        key = (char)(keyval - 'a' + 'A');
    } else if (keyval >= 0x20 && keyval <= 0x7e) {
        key = (char)keyval;
    } else {
        return NULL;
    }
    for (int r = 0; r < 4; r++) {
        const PunctKey *row = punct_rows(ui, r);
        for (int c = 0; c < punct_row_len(ui, r); c++) {
            if (row[c].key && row[c].key[0] == key && row[c].key[1] == 0) {
                return row[c].glyph;
            }
        }
    }
    return NULL;
}
