/* KeyKey GTK chrome for the Ubuntu IME panels. */
#include "keykey_ui.h"

#include <cairo.h>
#include <gio/gio.h>
#include <gtk/gtk.h>
#include <math.h>
#include <pango/pangocairo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

typedef struct {
    const char *key;
    const char *glyph;
} PunctKey;

/* Shared KeyKey punctuation keyboard map. */
static const PunctKey KK_PUNCT_ROWS[][13] = {
    {{"`", "～"}, {"1", "！"}, {"2", "＠"}, {"3", "＃"}, {"4", "＄"}, {"5", "％"}, {"6", "︿"},
     {"7", "＆"}, {"8", "＊"}, {"9", "（"}, {"0", "）"}, {"-", "—"}, {"=", "＝"}},
    {{"Q", "『"}, {"W", "』"}, {"E", "「"}, {"R", "」"}, {"T", "【"}, {"Y", "】"}, {"U", "《"},
     {"I", "》"}, {"O", "〈"}, {"P", "〉"}, {"[", "〔"}, {"]", "〕"}, {"\\", "＼"}},
    {{"A", "。"}, {"S", "，"}, {"D", "、"}, {"F", "；"}, {"G", "："}, {"H", "？"}, {"J", "！"},
     {"K", "…"}, {"L", "‧"}, {";", "；"}, {"'", "「"}, {NULL, NULL}, {NULL, NULL}},
    {{"Z", "＂"}, {"X", "＇"}, {"C", "‘"}, {"V", "’"}, {"B", "“"}, {"N", "”"}, {"M", "～"},
     {",", "，"}, {".", "。"}, {"/", "／"}, {NULL, NULL}, {NULL, NULL}, {NULL, NULL}}
};
static const int KK_PUNCT_ROW_LEN[] = {13, 13, 11, 10};

typedef struct {
    double r, g, b, a;
} Rgba;

static Rgba gtk_theme_accent(Rgba fallback) {
    GtkWidget *probe = gtk_label_new("");
    GtkStyleContext *ctx = gtk_widget_get_style_context(probe);
    GdkRGBA color = {fallback.r, fallback.g, fallback.b, fallback.a};
    gtk_style_context_lookup_color(ctx, "theme_selected_bg_color", &color);
    gtk_widget_destroy(probe);
    if (color.alpha <= 0.01) return fallback;
    return (Rgba){color.red, color.green, color.blue, 1};
}

typedef struct {
    Rgba bg, border, fg, secondary, ann, header_bg, header_fg, hi, hi_fg, live, pill, pill_fg, accent;
} Palette;

typedef struct {
    int x, y, w, h;
} Rect;

#define KK_CAND_ANN_MAX 160

struct KkUiHost {
    KkLinuxSession *sess;
    KkUiCallbacks cb;
    KkAppearance appearance;
    GtkWidget *bar;
    GtkWidget *bar_area;
    GtkWidget *cand;
    GtkWidget *cand_area;
    GtkWidget *buffer;
    GtkWidget *buffer_area;
    GtkWidget *tooltip;
    GtkWidget *tooltip_area;
    GtkWidget *toast;
    GtkWidget *toast_area;
    GtkWidget *reading_cover;
    GtkWidget *reading_cover_area;
    char reading_cover_text[512];
    GtkWidget *symbols;
    GtkWidget *symbol_combo;
    GtkWidget *symbol_area;
    GtkWidget *punct;
    GtkWidget *punct_area;
    GtkWidget *gear_menu;
    int symbol_sel;
    GtkCssProvider *css;
    guint toast_id;
    guint tooltip_id;
    int caret_x, caret_y, caret_w, caret_h;
    int last_caret_x, last_caret_y, last_caret_w, last_caret_h;
    int have_last_caret;
    int composing;
    int have_preedit_origin;
    int preedit_origin_x, preedit_origin_y;
    int preedit_caret0_x;
    int preedit_len0;
    int focused;
    int im_active;
    int dragging;
    int drag_x, drag_y;
    int bar_moved;
    KkSymbolCategory *cats;
    int cat_count;
    char cand_header[256];
    char (*cand_text)[160];
    char (*cand_ann)[KK_CAND_ANN_MAX];
    char *cand_keys;
    int cand_count;
    int cand_cap;
    int cand_hi;
    int cand_locked;
    int cand_horizontal;
    int cand_page;
    int cand_pages;
    Rect *cand_rects;
    Rect cand_prev, cand_next;
    Rect bar_im, bar_alpha, bar_width, bar_simp, bar_sym, bar_kbd, bar_gear;
    char buffer_text[512];
    uint32_t buffer_cursor;
    char tip_text[512];
    char toast_text[256];
    Rect punct_rects[52];
    int punct_count;
    Rect *symbol_rects;
    int symbol_rect_cap;
    int symbol_visible;
    int root_filter_installed;
    int gear_menu_open;
    int tip_is_caps_lock;
    gulong keymap_handler_id;
};

int kk_ui_handle_symbol_key(KkUiHost *ui, uint32_t keyval, uint32_t state);
const char *kk_ui_punctuation_for_key(KkUiHost *ui, uint32_t keyval);
static void popup_gear_menu(KkUiHost *ui, int use_click, int click_x, int click_y);
static void refresh_bar(KkUiHost *ui);
static void layout_bar(KkUiHost *ui, int *out_w, int *out_h);

typedef struct {
    KkUiThemeChangedFn cb;
    void *user;
} KkThemeWatcher;

static int g_theme_mon_init = 0;
static int g_portal_color_scheme = -1; /* -1 unknown/no-pref, 0 light, 1 dark */
static int g_gnome_color_scheme = -1;  /* -1 unknown/default, 0 light, 1 dark */
static int g_initial_gtk_prefer_dark = 0;
static int g_syncing_gtk_prefer_dark = 0;
static char g_saved_base_gtk_theme[128] = {0};
static int g_overrode_gtk_theme_name = 0;
static GDBusConnection *g_theme_bus = NULL;
static guint g_portal_sub_id = 0;
static GSettings *g_gnome_settings = NULL;
static KkThemeWatcher *g_theme_watchers = NULL;
static int g_theme_watcher_count = 0;
static int g_theme_watcher_cap = 0;

static int str_contains_dark_ci(const char *s) {
    if (!s) return 0;
    for (const char *p = s; *p; p++) {
        if ((p[0] == 'd' || p[0] == 'D') &&
            (p[1] == 'a' || p[1] == 'A') &&
            (p[2] == 'r' || p[2] == 'R') &&
            (p[3] == 'k' || p[3] == 'K')) {
            return 1;
        }
    }
    return 0;
}

static void notify_system_theme_watchers(void) {
    for (int i = 0; i < g_theme_watcher_count; i++) {
        if (g_theme_watchers[i].cb) {
            g_theme_watchers[i].cb(g_theme_watchers[i].user);
        }
    }
}

static int parse_portal_color_scheme_variant(GVariant *val) {
    if (!val) return -1;
    GVariant *cur = g_variant_ref(val);
    while (cur && g_variant_is_of_type(cur, G_VARIANT_TYPE_VARIANT)) {
        GVariant *inner = g_variant_get_variant(cur);
        g_variant_unref(cur);
        cur = inner;
    }
    int out = -1;
    if (cur && g_variant_is_of_type(cur, G_VARIANT_TYPE_UINT32)) {
        guint32 scheme = g_variant_get_uint32(cur);
        if (scheme == 1) out = 1;
        else if (scheme == 2) out = 0;
    }
    if (cur) g_variant_unref(cur);
    return out;
}

static int query_portal_color_scheme_once(GDBusConnection *bus) {
    if (!bus) return -1;
    GVariant *res = g_dbus_connection_call_sync(
        bus,
        "org.freedesktop.portal.Desktop",
        "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.Settings",
        "ReadOne",
        g_variant_new("(ss)", "org.freedesktop.appearance", "color-scheme"),
        NULL,
        G_DBUS_CALL_FLAGS_NONE,
        200,
        NULL,
        NULL);
    if (!res) {
        res = g_dbus_connection_call_sync(
            bus,
            "org.freedesktop.portal.Desktop",
            "/org/freedesktop/portal/desktop",
            "org.freedesktop.portal.Settings",
            "Read",
            g_variant_new("(ss)", "org.freedesktop.appearance", "color-scheme"),
            NULL,
            G_DBUS_CALL_FLAGS_NONE,
            200,
            NULL,
            NULL);
    }
    if (!res) return -1;
    int out = -1;
    if (g_variant_is_of_type(res, G_VARIANT_TYPE_TUPLE) && g_variant_n_children(res) >= 1) {
        GVariant *child = g_variant_get_child_value(res, 0);
        out = parse_portal_color_scheme_variant(child);
        if (child) g_variant_unref(child);
    }
    g_variant_unref(res);
    return out;
}

static void on_portal_setting_changed(GDBusConnection *conn, const gchar *sender_name,
                                      const gchar *object_path, const gchar *interface_name,
                                      const gchar *signal_name, GVariant *parameters,
                                      gpointer user_data) {
    (void)conn; (void)sender_name; (void)object_path;
    (void)interface_name; (void)signal_name; (void)user_data;
    if (!parameters || !g_variant_is_of_type(parameters, G_VARIANT_TYPE("(ssv)"))) return;
    const gchar *ns = NULL;
    const gchar *key = NULL;
    GVariant *val = NULL;
    g_variant_get(parameters, "(&s&sv)", &ns, &key, &val);
    if (ns && key &&
        !strcmp(ns, "org.freedesktop.appearance") &&
        !strcmp(key, "color-scheme")) {
        int next = parse_portal_color_scheme_variant(val);
        if (next != g_portal_color_scheme) {
            g_portal_color_scheme = next;
            notify_system_theme_watchers();
        }
    }
    if (val) g_variant_unref(val);
}

static int read_gnome_color_scheme(GSettings *gs) {
    if (!gs) return -1;
    gchar *scheme = g_settings_get_string(gs, "color-scheme");
    int out = -1;
    if (scheme) {
        if (!strcmp(scheme, "prefer-dark")) out = 1;
        else if (!strcmp(scheme, "prefer-light")) out = 0;
        g_free(scheme);
    }
    return out;
}

static void on_gnome_color_scheme_changed(GSettings *gs, gchar *key, gpointer user_data) {
    (void)key; (void)user_data;
    g_gnome_color_scheme = read_gnome_color_scheme(gs);
    notify_system_theme_watchers();
}

static void on_gtk_theme_name_notify(GObject *obj, GParamSpec *pspec, gpointer user_data) {
    (void)pspec; (void)user_data;
    if (g_syncing_gtk_prefer_dark) return;
    if (obj) {
        gchar *cur = NULL;
        g_object_get(obj, "gtk-theme-name", &cur, NULL);
        if (cur && cur[0]) {
            snprintf(g_saved_base_gtk_theme, sizeof(g_saved_base_gtk_theme), "%s", cur);
            g_overrode_gtk_theme_name = 0;
        }
        g_free(cur);
    }
    notify_system_theme_watchers();
}

static void ensure_system_theme_monitor(void) {
    if (g_theme_mon_init) return;
    g_theme_mon_init = 1;

    GtkSettings *settings = gtk_settings_get_default();
    if (settings) {
        gboolean init_dark = FALSE;
        gchar *init_theme = NULL;
        g_object_get(settings, "gtk-application-prefer-dark-theme", &init_dark,
                     "gtk-theme-name", &init_theme, NULL);
        g_initial_gtk_prefer_dark = init_dark ? 1 : 0;
        if (init_theme && init_theme[0]) {
            snprintf(g_saved_base_gtk_theme, sizeof(g_saved_base_gtk_theme), "%s", init_theme);
        }
        g_free(init_theme);
        g_signal_connect(settings, "notify::gtk-theme-name", G_CALLBACK(on_gtk_theme_name_notify), NULL);
    }

    g_theme_bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (g_theme_bus) {
        g_portal_color_scheme = query_portal_color_scheme_once(g_theme_bus);
        g_portal_sub_id = g_dbus_connection_signal_subscribe(
            g_theme_bus,
            NULL,
            "org.freedesktop.portal.Settings",
            "SettingChanged",
            "/org/freedesktop/portal/desktop",
            "org.freedesktop.appearance",
            G_DBUS_SIGNAL_FLAGS_NONE,
            on_portal_setting_changed,
            NULL,
            NULL);
    }

    GSettingsSchemaSource *src = g_settings_schema_source_get_default();
    GSettingsSchema *schema = src ? g_settings_schema_source_lookup(src, "org.gnome.desktop.interface", TRUE) : NULL;
    if (schema) {
        if (g_settings_schema_has_key(schema, "color-scheme")) {
            g_gnome_settings = g_settings_new_full(schema, NULL, NULL);
            if (g_gnome_settings) {
                g_gnome_color_scheme = read_gnome_color_scheme(g_gnome_settings);
                g_signal_connect(g_gnome_settings, "changed::color-scheme",
                                 G_CALLBACK(on_gnome_color_scheme_changed), NULL);
                if (g_settings_schema_has_key(schema, "gtk-theme")) {
                    g_signal_connect(g_gnome_settings, "changed::gtk-theme",
                                     G_CALLBACK(on_gnome_color_scheme_changed), NULL);
                }
            }
        }
        g_settings_schema_unref(schema);
    }
}

int kk_ui_system_prefers_dark(void) {
    const char *override = getenv("KEYKEY_SYSTEM_COLOR_SCHEME");
    if (override && override[0]) {
        if (!strcasecmp(override, "prefer-dark") || !strcasecmp(override, "dark") || !strcmp(override, "1")) {
            return 1;
        }
        if (!strcasecmp(override, "prefer-light") || !strcasecmp(override, "light") || !strcmp(override, "0")) {
            return 0;
        }
    }
    ensure_system_theme_monitor();
    if (g_portal_color_scheme == 1) return 1;
    if (g_portal_color_scheme == 0) return 0;
    if (g_gnome_color_scheme == 1) return 1;
    if (g_gnome_color_scheme == 0) return 0;

    GtkSettings *settings = gtk_settings_get_default();
    gchar *name = NULL;
    if (g_overrode_gtk_theme_name && g_saved_base_gtk_theme[0]) {
        if (str_contains_dark_ci(g_saved_base_gtk_theme)) return 1;
    } else {
        if (settings) {
            g_object_get(settings, "gtk-theme-name", &name, NULL);
        }
        int name_dark = str_contains_dark_ci(name);
        g_free(name);
        if (name_dark) return 1;
    }
    return g_initial_gtk_prefer_dark ? 1 : 0;
}

int kk_ui_gtk_chrome_is_dark(void) {
    GdkScreen *screen = gdk_screen_get_default();
    if (!screen) return 0;
    GtkStyleContext *ctx = gtk_style_context_new();
    GtkWidgetPath *path = gtk_widget_path_new();
    gtk_widget_path_append_type(path, GTK_TYPE_WINDOW);
    gtk_style_context_set_screen(ctx, screen);
    gtk_style_context_set_path(ctx, path);
    gtk_style_context_add_class(ctx, "background");
    GdkRGBA bg = {1.0, 1.0, 1.0, 1.0};
    if (!gtk_style_context_lookup_color(ctx, "theme_bg_color", &bg)) {
        gtk_style_context_lookup_color(ctx, "theme_base_color", &bg);
    }
    gtk_widget_path_unref(path);
    g_object_unref(ctx);
    double lum = 0.2126 * bg.red + 0.7152 * bg.green + 0.0722 * bg.blue;
    return lum < 0.5;
}

static int find_sibling_dark_gtk3_theme(const char *base, char *out, size_t out_len) {
    if (!base || !base[0] || !out || out_len == 0) return 0;
    if (str_contains_dark_ci(base)) return 0;
    const char *home = g_get_home_dir();
    const char *suffixes[2] = {"-dark", "-Dark"};
    const char *roots[3] = {NULL, NULL, "/usr/share/themes"};
    char local_share[512] = {0};
    char dot_themes[512] = {0};
    if (home && home[0]) {
        snprintf(local_share, sizeof(local_share), "%s/.local/share/themes", home);
        snprintf(dot_themes, sizeof(dot_themes), "%s/.themes", home);
        roots[0] = local_share;
        roots[1] = dot_themes;
    }
    for (int s = 0; s < 2; s++) {
        char cand[160];
        snprintf(cand, sizeof(cand), "%s%s", base, suffixes[s]);
        for (int r = 0; r < 3; r++) {
            if (!roots[r] || !roots[r][0]) continue;
            char css_path[768];
            snprintf(css_path, sizeof(css_path), "%s/%s/gtk-3.0/gtk.css", roots[r], cand);
            if (g_file_test(css_path, G_FILE_TEST_IS_REGULAR)) {
                snprintf(out, out_len, "%s", cand);
                return 1;
            }
        }
    }
    return 0;
}

void kk_ui_sync_gtk_dark_theme(int prefer_dark) {
    ensure_system_theme_monitor();
    GtkSettings *settings = gtk_settings_get_default();
    if (!settings) return;
    gboolean want = prefer_dark ? TRUE : FALSE;
    g_syncing_gtk_prefer_dark = 1;
    if (want) {
        g_object_set(settings, "gtk-application-prefer-dark-theme", TRUE, NULL);
        if (!kk_ui_gtk_chrome_is_dark()) {
            char dark_theme[160] = {0};
            if (!find_sibling_dark_gtk3_theme(g_saved_base_gtk_theme, dark_theme, sizeof(dark_theme))) {
                snprintf(dark_theme, sizeof(dark_theme), "Adwaita");
            }
            g_object_set(settings,
                         "gtk-theme-name", dark_theme,
                         "gtk-application-prefer-dark-theme", TRUE,
                         NULL);
            g_overrode_gtk_theme_name = 1;
        }
    } else {
        if (g_overrode_gtk_theme_name && g_saved_base_gtk_theme[0]) {
            g_object_set(settings, "gtk-theme-name", g_saved_base_gtk_theme, NULL);
            g_overrode_gtk_theme_name = 0;
        }
        g_object_set(settings, "gtk-application-prefer-dark-theme", FALSE, NULL);
    }
    g_syncing_gtk_prefer_dark = 0;
}

void kk_ui_watch_system_theme(KkUiThemeChangedFn cb, void *user) {
    if (!cb) return;
    ensure_system_theme_monitor();
    for (int i = 0; i < g_theme_watcher_count; i++) {
        if (g_theme_watchers[i].cb == cb && g_theme_watchers[i].user == user) return;
    }
    if (g_theme_watcher_count >= g_theme_watcher_cap) {
        int next_cap = g_theme_watcher_cap ? g_theme_watcher_cap * 2 : 8;
        KkThemeWatcher *grown = (KkThemeWatcher *)realloc(g_theme_watchers, (size_t)next_cap * sizeof(KkThemeWatcher));
        if (!grown) return;
        g_theme_watchers = grown;
        g_theme_watcher_cap = next_cap;
    }
    g_theme_watchers[g_theme_watcher_count].cb = cb;
    g_theme_watchers[g_theme_watcher_count].user = user;
    g_theme_watcher_count++;
}

void kk_ui_unwatch_system_theme(KkUiThemeChangedFn cb, void *user) {
    for (int i = 0; i < g_theme_watcher_count; i++) {
        if (g_theme_watchers[i].cb == cb && g_theme_watchers[i].user == user) {
            for (int j = i + 1; j < g_theme_watcher_count; j++) {
                g_theme_watchers[j - 1] = g_theme_watchers[j];
            }
            g_theme_watcher_count--;
            return;
        }
    }
}

static int is_dark_theme(const KkAppearance *a) {
    if (!a) return kk_ui_system_prefers_dark();
    if (!strcasecmp(a->theme_mode, "Dark") || !strcasecmp(a->theme_mode, "Classic")) return 1;
    if (!strcasecmp(a->theme_mode, "Light")) return 0;
    return kk_ui_system_prefers_dark();
}

static int parse_candidate_color(const char *raw, Rgba *out) {
    unsigned r = 0, g = 0, b = 0;
    if (!kk_linux_parse_candidate_color(raw, &r, &g, &b)) return 0;
    out->r = r / 255.0;
    out->g = g / 255.0;
    out->b = b / 255.0;
    out->a = 0.97;
    return 1;
}

static double rgba_luma(Rgba c) {
    return 0.2126 * c.r + 0.7152 * c.g + 0.0722 * c.b;
}

static double srgb_to_linear(double v) {
    if (v <= 0.0) return 0.0;
    if (v >= 1.0) return 1.0;
    return v <= 0.04045 ? (v / 12.92) : pow((v + 0.055) / 1.055, 2.4);
}

static double rgba_rel_lum(Rgba c) {
    return 0.2126 * srgb_to_linear(c.r) + 0.7152 * srgb_to_linear(c.g) + 0.0722 * srgb_to_linear(c.b);
}

static double rgba_contrast_ratio(Rgba a, Rgba b) {
    double la = rgba_rel_lum(a);
    double lb = rgba_rel_lum(b);
    double hi = la > lb ? la : lb;
    double lo = la > lb ? lb : la;
    return (hi + 0.05) / (lo + 0.05);
}

static Rgba rgba_blend(Rgba base, Rgba overlay, double t, double out_a) {
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    return (Rgba){
        base.r * (1.0 - t) + overlay.r * t,
        base.g * (1.0 - t) + overlay.g * t,
        base.b * (1.0 - t) + overlay.b * t,
        out_a
    };
}

static Rgba contrast_fg_for(Rgba bg) {
    Rgba dark = (Rgba){0.08, 0.08, 0.10, 1};
    Rgba white = (Rgba){1, 1, 1, 1};
    return (rgba_contrast_ratio(bg, dark) > rgba_contrast_ratio(bg, white)) ? dark : white;
}

static Palette resolve_palette(const KkAppearance *a) {
    Palette p;
    int dark = is_dark_theme(a);
    int is_classic = !strcasecmp(a->theme_mode, "Classic");
    if (is_classic) {
        p.bg = (Rgba){0.17, 0.11, 0.28, 0.96};
        p.border = (Rgba){0.48, 0.34, 0.72, 0.90};
        p.fg = (Rgba){1, 1, 1, 1};
        p.secondary = (Rgba){0.82, 0.76, 0.94, 1};
        p.ann = (Rgba){0.90, 0.85, 0.99, 1};
        p.header_bg = (Rgba){0.25, 0.16, 0.40, 1};
        p.header_fg = (Rgba){1.0, 0.88, 0.42, 1};
        p.hi = (Rgba){0.56, 0.24, 0.82, 1};
        p.hi_fg = (Rgba){1, 1, 1, 1};
        p.live = (Rgba){0.34, 0.22, 0.52, 0.85};
        p.pill = (Rgba){0.30, 0.20, 0.48, 1};
        p.pill_fg = (Rgba){1, 1, 1, 1};
        p.accent = (Rgba){0.98, 0.78, 0.24, 1};
    } else if (dark) {
        Rgba accent = gtk_theme_accent((Rgba){0.24, 0.43, 0.95, 1});
        p.bg = (Rgba){0.14, 0.14, 0.16, 0.96};
        p.border = (Rgba){0.32, 0.32, 0.32, 0.85};
        p.fg = (Rgba){0.95, 0.95, 0.95, 1};
        p.secondary = (Rgba){0.65, 0.65, 0.65, 1};
        p.ann = (Rgba){0.82, 0.84, 0.88, 1};
        p.header_bg = (Rgba){0.19, 0.19, 0.22, 1};
        p.header_fg = (Rgba){0.52, 0.78, 1.0, 1};
        p.hi = accent;
        p.hi_fg = (Rgba){1, 1, 1, 1};
        p.live = p.bg;
        p.pill = (Rgba){0.24, 0.24, 0.24, 1};
        p.pill_fg = (Rgba){0.94, 0.94, 0.94, 1};
        p.accent = accent;
    } else {
        Rgba accent = gtk_theme_accent((Rgba){0.20, 0.45, 0.90, 1});
        p.bg = (Rgba){0.98, 0.98, 0.99, 0.97};
        p.border = (Rgba){0.78, 0.78, 0.78, 0.90};
        p.fg = (Rgba){0.10, 0.10, 0.10, 1};
        p.secondary = (Rgba){0.45, 0.45, 0.45, 1};
        p.ann = (Rgba){0.26, 0.28, 0.34, 1};
        p.header_bg = (Rgba){0.93, 0.94, 0.97, 1};
        p.header_fg = (Rgba){0.14, 0.36, 0.72, 1};
        p.hi = accent;
        p.hi_fg = (Rgba){1, 1, 1, 1};
        p.live = p.bg;
        p.pill = (Rgba){0.92, 0.92, 0.92, 1};
        p.pill_fg = (Rgba){0.14, 0.14, 0.14, 1};
        p.accent = accent;
    }
    int has_custom_bg = parse_candidate_color(a->background_color, &p.bg);
    int has_custom_fg = parse_candidate_color(a->text_color, &p.fg);
    if (has_custom_fg && rgba_contrast_ratio(p.pill, p.fg) >= 4.5) p.pill_fg = p.fg;
    int has_custom_hi = parse_candidate_color(a->highlight_color, &p.hi);
    if (has_custom_hi) p.accent = p.hi;

    p.hi_fg = contrast_fg_for(p.hi);
    if (is_classic && !has_custom_hi && !has_custom_bg) {
        p.live = (Rgba){0.34, 0.22, 0.52, 0.85};
    } else {
        int bg_dark = (rgba_luma(p.bg) < 0.35);
        double t = bg_dark ? 0.34 : 0.22;
        p.live = rgba_blend(p.bg, p.hi, t, 0.92);
        double diff = fabs(p.live.r - p.bg.r) + fabs(p.live.g - p.bg.g) + fabs(p.live.b - p.bg.b);
        if (diff < 0.08) {
            Rgba nudge = bg_dark ? (Rgba){1, 1, 1, 1} : (Rgba){0, 0, 0, 1};
            p.live = rgba_blend(p.bg, nudge, 0.14, 0.92);
        } else if (rgba_contrast_ratio(p.live, p.fg) < 4.5 && rgba_contrast_ratio(p.bg, p.fg) >= 4.5) {
            p.live = rgba_blend(p.bg, p.hi, 0.18, 0.92);
            if (rgba_contrast_ratio(p.live, p.fg) < 4.5) {
                p.live = rgba_blend(p.bg, p.hi, 0.12, 0.92);
            }
        }
    }
    if (has_custom_bg || has_custom_fg) {
        if (has_custom_fg) {
            p.ann = rgba_blend(p.bg, p.fg, 0.82, 1.0);
        }
        if (rgba_contrast_ratio(p.ann, p.bg) < 4.5) {
            Rgba dark_ann = (Rgba){0.18, 0.20, 0.26, 1};
            Rgba light_ann = (Rgba){0.86, 0.88, 0.92, 1};
            if (has_custom_fg && rgba_contrast_ratio(p.fg, p.bg) >= 4.5) {
                p.ann = p.fg;
            } else {
                p.ann = (rgba_contrast_ratio(dark_ann, p.bg) >= rgba_contrast_ratio(light_ann, p.bg))
                    ? dark_ann
                    : light_ann;
            }
        }
    }
    return p;
}

void kk_ui_highlight_rgb(const KkAppearance *appearance, unsigned *r, unsigned *g, unsigned *b) {
    kk_ui_palette_rgb(appearance, "highlight", r, g, b);
}

void kk_ui_palette_rgb(const KkAppearance *appearance, const char *role, unsigned *r, unsigned *g, unsigned *b) {
    KkAppearance fallback;
    const KkAppearance *a = appearance;
    Rgba color;
    if (!a) {
        memset(&fallback, 0, sizeof(fallback));
        snprintf(fallback.theme_mode, sizeof(fallback.theme_mode), "Auto");
        a = &fallback;
    }
    Palette p = resolve_palette(a);
    color = p.hi;
    if (role && !strcmp(role, "background")) color = p.bg;
    else if (role && !strcmp(role, "text")) color = p.fg;
    else if (role && !strcmp(role, "live")) color = p.live;
    else if (role && !strcmp(role, "annotation")) color = p.ann;
    else if (role && !strcmp(role, "highlight_fg")) color = p.hi_fg;
    if (r) *r = (unsigned)(color.r * 255.0 + 0.5);
    if (g) *g = (unsigned)(color.g * 255.0 + 0.5);
    if (b) *b = (unsigned)(color.b * 255.0 + 0.5);
}

static void set_rgba(cairo_t *cr, Rgba c) {
    cairo_set_source_rgba(cr, c.r, c.g, c.b, c.a);
}

static void rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r);
static void measure_text(const char *text, const char *font, int *w, int *h);
static void measure_text_wrap(const char *text, const char *font, int max_w, int *w, int *h);
static void draw_text(cairo_t *cr, const char *text, const char *font, Rgba color, double x, double y);
static void draw_text_wrap(cairo_t *cr, const char *text, const char *font, Rgba color, double x, double y, int max_w);

static int clamp_candidate_font(int font) {
    if (font < 11) return 11;
    if (font > 32) return 32;
    return font;
}

static int candidate_key_font(int font) {
    int key = font - 2;
    if (key < 10) key = 10;
    if (key > 28) key = 28;
    return key;
}

static int candidate_header_font(int font) {
    int header = font - 1;
    if (header < 11) header = 11;
    if (header > 28) header = 28;
    return header;
}

int kk_ui_candidate_annotation_font(int font) {
    int clamped = clamp_candidate_font(font);
    int ann = (int)lround((double)clamped * 0.80);
    if (ann < 11) ann = 11;
    if (ann > 26) ann = 26;
    return ann;
}

static void format_candidate_annotation_font_desc(int font, char *out, size_t out_len) {
    snprintf(out, out_len, "Sans Medium %d", kk_ui_candidate_annotation_font(font));
}

void kk_ui_format_candidate_annotation(const char *raw, int horizontal, char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    out[0] = 0;
    if (!raw || !raw[0]) return;
    if (!horizontal) {
        snprintf(out, out_len, "%s", raw);
        return;
    }
    /* Horizontal mode uses compact source tags ("倉", "粵", "譯", "譯·粵", "EN")
     * while preserving dynamic Cangjie remaining-radical hints
     * (e.g. "grmbc (+金) · 倉" -> "+金·倉"). */
    const char *sep = " \xC2\xB7 ";
    const size_t sep_len = strlen(sep);
    const char *last_sep = NULL;
    const char *p = raw;
    while ((p = strstr(p, sep)) != NULL) {
        last_sep = p;
        p += sep_len;
    }
    const char *tag = last_sep ? (last_sep + sep_len) : raw;
    const char *compact_tag = tag;
    if (!strcmp(tag, "英譯")) compact_tag = "譯";
    else if (!strcmp(tag, "英译")) compact_tag = "译";
    else if (!strcmp(tag, "英譯\xC2\xB7粵")) compact_tag = "譯\xC2\xB7粵";
    else if (!strcmp(tag, "英译\xC2\xB7粤")) compact_tag = "译\xC2\xB7粤";

    if (last_sep) {
        const char *hint_open = NULL;
        for (const char *q = raw; q + 2 < last_sep; q++) {
            if (q[0] == '(' && q[1] == '+') {
                hint_open = q;
            }
        }
        if (hint_open) {
            const char *hint_close = (const char *)memchr(hint_open + 2, ')', (size_t)(last_sep - (hint_open + 2)));
            if (hint_close && hint_close > hint_open + 2) {
                int rem_len = (int)(hint_close - (hint_open + 1)); /* "+金" */
                snprintf(out, out_len, "%.*s\xC2\xB7%s", rem_len, hint_open + 1, compact_tag);
                return;
            }
        }
    }
    snprintf(out, out_len, "%s", compact_tag);
}

static void format_candidate_annotation(const char *raw, int horizontal, char *out, size_t out_len) {
    kk_ui_format_candidate_annotation(raw, horizontal, out, out_len);
}

void kk_draw_appearance_preview(cairo_t *cr, const KkAppearance *appearance, int width, int height) {
    Palette pal = resolve_palette(appearance);
    int font = clamp_candidate_font(appearance->candidate_font_size);
    char font_desc[32], key_desc[32], header_desc[32];
    snprintf(font_desc, sizeof(font_desc), "Sans %d", font);
    snprintf(key_desc, sizeof(key_desc), "Monospace Semibold %d", candidate_key_font(font));
    snprintf(header_desc, sizeof(header_desc), "Sans Medium %d", candidate_header_font(font));
    rounded_rect(cr, 0.5, 0.5, width - 1, height - 1, 8);
    set_rgba(cr, pal.bg);
    cairo_fill_preserve(cr);
    set_rgba(cr, pal.border);
    cairo_set_line_width(cr, 1);
    cairo_stroke(cr);
    int header_w = 0, header_h = 0;
    measure_text("m goi sai", header_desc, &header_w, &header_h);
    /* KeyKey preview header sizes to the reading font plus 3 pt vertical padding. */
    int header_bar_h = header_h + 6;
    if (header_bar_h < 22) header_bar_h = 22;
    rounded_rect(cr, 8, 8, width - 16, header_bar_h, 6);
    set_rgba(cr, pal.header_bg);
    cairo_fill(cr);
    draw_text(cr, "m goi sai", header_desc, pal.header_fg, 16, 8 + 3);
    const char *cands[] = {"唔該晒", "唔該", "唔好意思"};
    int cand_top = 8 + header_bar_h + 8;
    if (appearance->horizontal_candidate_panel) {
        int x = 8;
        for (int i = 0; i < 3; i++) {
            char key[4];
            snprintf(key, sizeof(key), "%d", i + 1);
            int kw = 0, kh = 0, cw = 0, ch = 0;
            measure_text(key, key_desc, &kw, &kh);
            measure_text(cands[i], font_desc, &cw, &ch);
            int w = kw + cw + 20;
            if (i == 0) {
                rounded_rect(cr, x, cand_top, w, font + 10, 5);
                set_rgba(cr, pal.hi);
                cairo_fill(cr);
            }
            draw_text(cr, key, key_desc, i == 0 ? pal.hi_fg : pal.secondary, x + 6, cand_top + 2);
            draw_text(cr, cands[i], font_desc, i == 0 ? pal.hi_fg : pal.fg, x + 10 + kw, cand_top);
            x += w + 8;
        }
    } else {
        for (int i = 0; i < 3; i++) {
            char key[4];
            snprintf(key, sizeof(key), "%d", i + 1);
            int y = cand_top + i * (font + 12);
            if (i == 0) {
                int row_w = font * 75 / 10;
                if (row_w < 180) row_w = 180;
                if (row_w > width - 16) row_w = width - 16;
                rounded_rect(cr, 8, y, row_w, font + 8, 5);
                set_rgba(cr, pal.hi);
                cairo_fill(cr);
            }
            int kw = 0, kh = 0;
            measure_text(key, key_desc, &kw, &kh);
            draw_text(cr, key, key_desc, i == 0 ? pal.hi_fg : pal.secondary, 14, y + 2);
            draw_text(cr, cands[i], font_desc, i == 0 ? pal.hi_fg : pal.fg, 20 + kw, y + 1);
        }
    }
}

void kk_draw_keycap_emblem(cairo_t *cr, double x, double y, double size) {
    double pad = size * 0.045;
    if (pad < 0.5) pad = 0.5;
    double outer = size - pad * 2.0;
    double radius = size * 0.21;
    if (radius < 2.5) radius = 2.5;

    cairo_pattern_t *base = cairo_pattern_create_linear(0, y, 0, y + size);
    cairo_pattern_add_color_stop_rgb(base, 0.0, 118.0 / 255.0, 52.0 / 255.0, 178.0 / 255.0);
    cairo_pattern_add_color_stop_rgb(base, 1.0, 67.0 / 255.0, 26.0 / 255.0, 114.0 / 255.0);
    rounded_rect(cr, x + pad, y + pad, outer, outer, radius);
    cairo_set_source(cr, base);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 48.0 / 255.0, 18.0 / 255.0, 86.0 / 255.0, 220.0 / 255.0);
    cairo_set_line_width(cr, size * 0.022 < 0.75 ? 0.75 : size * 0.022);
    cairo_stroke(cr);
    cairo_pattern_destroy(base);

    double inset_x = size * 0.095;
    double inset_top = size * 0.075;
    double inset_bot = size * 0.145;
    if (inset_x < 1.5) inset_x = 1.5;
    if (inset_top < 1.2) inset_top = 1.2;
    if (inset_bot < 2.2) inset_bot = 2.2;
    double top_w = outer - inset_x * 2.0;
    double top_h = outer - inset_top - inset_bot;
    double top_r = size * 0.14;
    if (top_r < 1.8) top_r = 1.8;
    cairo_pattern_t *face = cairo_pattern_create_linear(0, y, 0, y + size);
    cairo_pattern_add_color_stop_rgb(face, 0.0, 1.0, 254.0 / 255.0, 1.0);
    cairo_pattern_add_color_stop_rgb(face, 1.0, 236.0 / 255.0, 232.0 / 255.0, 246.0 / 255.0);
    rounded_rect(cr, x + pad + inset_x, y + pad + inset_top, top_w, top_h, top_r);
    cairo_set_source(cr, face);
    cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 1, 1, 1, 190.0 / 255.0);
    cairo_set_line_width(cr, size * 0.018 < 0.6 ? 0.6 : size * 0.018);
    cairo_stroke(cr);
    cairo_pattern_destroy(face);

    int tw = 0, th = 0;
    char font[32];
    snprintf(font, sizeof(font), "Sans Bold %d", size <= 20.0 ? 11 : (int)(size * 0.42));
    measure_text("K", font, &tw, &th);
    cairo_pattern_t *glyph = cairo_pattern_create_linear(0, y, 0, y + size);
    cairo_pattern_add_color_stop_rgb(glyph, 0.0, 92.0 / 255.0, 33.0 / 255.0, 148.0 / 255.0);
    cairo_pattern_add_color_stop_rgb(glyph, 1.0, 52.0 / 255.0, 18.0 / 255.0, 92.0 / 255.0);
    cairo_set_source(cr, glyph);
    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *desc = pango_font_description_from_string(font);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_text(layout, "K", -1);
    cairo_move_to(cr, x + (size - tw) * 0.5, y + (size - th) * 0.5 - size * 0.02);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
    pango_font_description_free(desc);
    cairo_pattern_destroy(glyph);
}

static void rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r) {
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI_2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI_2);
    cairo_arc(cr, x + r, y + h - r, r, M_PI_2, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, 3 * M_PI_2);
    cairo_close_path(cr);
}

static void measure_text(const char *text, const char *font, int *w, int *h) {
    PangoFontDescription *desc = pango_font_description_from_string(font);
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 1, 1);
    cairo_t *cr = cairo_create(surf);
    PangoLayout *layout = pango_cairo_create_layout(cr);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_text(layout, text ? text : "", -1);
    pango_layout_get_pixel_size(layout, w, h);
    g_object_unref(layout);
    cairo_destroy(cr);
    cairo_surface_destroy(surf);
    pango_font_description_free(desc);
}

static void draw_text_ex(cairo_t *cr, const char *text, const char *font, Rgba color, double x, double y, int underline) {
    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *desc = pango_font_description_from_string(font);
    pango_layout_set_font_description(layout, desc);
    if (underline) {
        PangoAttrList *attrs = pango_attr_list_new();
        pango_attr_list_insert(attrs, pango_attr_underline_new(PANGO_UNDERLINE_SINGLE));
        pango_layout_set_attributes(layout, attrs);
        pango_attr_list_unref(attrs);
    }
    pango_layout_set_text(layout, text ? text : "", -1);
    set_rgba(cr, color);
    cairo_move_to(cr, x, y);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
    pango_font_description_free(desc);
}

static void draw_text(cairo_t *cr, const char *text, const char *font, Rgba color, double x, double y) {
    draw_text_ex(cr, text, font, color, x, y, 0);
}

static void measure_text_wrap(const char *text, const char *font, int max_w, int *w, int *h) {
    cairo_surface_t *surf = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 8, 8);
    cairo_t *cr = cairo_create(surf);
    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *desc = pango_font_description_from_string(font);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_width(layout, max_w * PANGO_SCALE);
    pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
    pango_layout_set_text(layout, text ? text : "", -1);
    pango_layout_get_pixel_size(layout, w, h);
    g_object_unref(layout);
    cairo_destroy(cr);
    cairo_surface_destroy(surf);
    pango_font_description_free(desc);
}

static void draw_text_wrap(cairo_t *cr, const char *text, const char *font, Rgba color, double x, double y, int max_w) {
    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *desc = pango_font_description_from_string(font);
    pango_layout_set_font_description(layout, desc);
    pango_layout_set_width(layout, max_w * PANGO_SCALE);
    pango_layout_set_wrap(layout, PANGO_WRAP_WORD_CHAR);
    pango_layout_set_text(layout, text ? text : "", -1);
    set_rgba(cr, color);
    cairo_move_to(cr, x, y);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
    pango_font_description_free(desc);
}

static int hit(Rect r, double x, double y) {
    return r.w > 0 && x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

static gboolean on_reading_cover_draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    int w = gtk_widget_get_allocated_width(widget);
    int h = gtk_widget_get_allocated_height(widget);
    GtkStyleContext *ctx = gtk_widget_get_style_context(widget);
    GdkRGBA bg = {1, 1, 1, 1};
    GdkRGBA fg = {0.1, 0.1, 0.1, 1};
    gtk_style_context_lookup_color(ctx, "theme_bg_color", &bg);
    gtk_style_context_lookup_color(ctx, "theme_fg_color", &fg);
    cairo_set_source_rgba(cr, bg.red, bg.green, bg.blue, 1);
    cairo_rectangle(cr, 0, 0, w, h);
    cairo_fill(cr);
    draw_text(cr, ui->reading_cover_text, "Sans 11", (Rgba){fg.red, fg.green, fg.blue, 1}, 0, 0);
    cairo_set_source_rgba(cr, fg.red, fg.green, fg.blue, 1);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, 0, h - 2);
    cairo_line_to(cr, w, h - 2);
    cairo_stroke(cr);
    return FALSE;
}

static void raise_popup(GtkWidget *win) {
    if (win && gtk_widget_get_realized(win)) {
        gdk_window_raise(gtk_widget_get_window(win));
    }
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
    gtk_widget_set_app_paintable(win, TRUE);
    GdkScreen *screen = gtk_widget_get_screen(win);
    GdkVisual *visual = gdk_screen_get_rgba_visual(screen);
    if (visual) gtk_widget_set_visual(win, visual);
    return win;
}

static void window_pixel_size(GtkWidget *win, int *ww, int *wh);

static void clamp_to_monitor(GtkWidget *win, int *x, int *y) {
    int ww = 280, wh = 180;
    window_pixel_size(win, &ww, &wh);
    GdkDisplay *display = gdk_display_get_default();
    GdkMonitor *mon = display ? gdk_display_get_monitor_at_point(display, *x, *y) : NULL;
    if (!mon && display) mon = gdk_display_get_primary_monitor(display);
    GdkRectangle geo = {0, 0, 1280, 800};
    if (mon) gdk_monitor_get_workarea(mon, &geo);
    if (*x < geo.x + 8) *x = geo.x + 8;
    if (*y < geo.y + 8) *y = geo.y + 8;
    if (*x + ww > geo.x + geo.width - 8) *x = geo.x + geo.width - ww - 8;
    if (*y + wh > geo.y + geo.height - 8) *y = geo.y + geo.height - wh - 8;
    if (*x < geo.x + 8) *x = geo.x + 8;
    if (*y < geo.y + 8) *y = geo.y + 8;
}

static void place_toast(KkUiHost *ui) {
    GdkDisplay *display = gdk_display_get_default();
    GdkMonitor *mon = display ? gdk_display_get_monitor_at_point(display, ui->caret_x, ui->caret_y) : NULL;
    if (!mon && display) mon = gdk_display_get_primary_monitor(display);
    GdkRectangle geo = {0, 0, 1280, 800};
    if (mon) gdk_monitor_get_workarea(mon, &geo);
    int w = 200, h = 36;
    gtk_window_get_size(GTK_WINDOW(ui->toast), &w, &h);
    int x = geo.x + (geo.width - w) / 2;
    int y = geo.y + geo.height - 110 - h;
    clamp_to_monitor(ui->toast, &x, &y);
    gtk_window_move(GTK_WINDOW(ui->toast), x, y);
}

static void window_pixel_size(GtkWidget *win, int *ww, int *wh) {
    *ww = 280;
    *wh = 180;
    GtkRequisition req;
    gtk_widget_get_preferred_size(win, NULL, &req);
    if (req.width > 1) *ww = req.width;
    if (req.height > 1) *wh = req.height;
    else if (gtk_widget_get_realized(win)) {
        gtk_window_get_size(GTK_WINDOW(win), ww, wh);
    }
}

static void bar_monitor_geo(KkUiHost *ui, int x, int y, GdkRectangle *geo);

static void place_near_caret(KkUiHost *ui, GtkWidget *win, int gap) {
    int ww = 280, wh = 180;
    window_pixel_size(win, &ww, &wh);
    int x = ui->caret_x;
    int y = ui->caret_y + ui->caret_h + gap;
    GdkDisplay *display = gdk_display_get_default();
    GdkMonitor *mon = display ? gdk_display_get_monitor_at_point(display, ui->caret_x, ui->caret_y) : NULL;
    if (!mon && display) mon = gdk_display_get_primary_monitor(display);
    GdkRectangle geo = {0, 0, 1280, 800};
    if (mon) gdk_monitor_get_workarea(mon, &geo);
    if (!ui->focused) {
        if (win == ui->tooltip && ui->bar && gtk_widget_get_visible(ui->bar)) {
            int bx = 0, by = 0, bw = 240, bh = 32;
            gtk_window_get_position(GTK_WINDOW(ui->bar), &bx, &by);
            bar_monitor_geo(ui, bx, by, &geo);
            window_pixel_size(ui->bar, &bw, &bh);
            x = bx;
            y = by - wh - gap;
            if (y < geo.y + 8) y = by + bh + gap;
        } else {
            x = 320;
            y = 260;
        }
        if (x + ww > geo.x + geo.width - 8) x = geo.x + geo.width - ww - 8;
        if (x < geo.x + 8) x = geo.x + 8;
        if (y + wh > geo.y + geo.height - 8) y = geo.y + geo.height - wh - 8;
        if (y < geo.y + 8) y = geo.y + 8;
    } else if (x == 0 && ui->caret_y == 0 && ui->caret_w <= 0 && ui->caret_h <= 0) {
        x = ui->have_last_caret ? ui->last_caret_x : 300;
        y = (ui->have_last_caret ? ui->last_caret_y : 400) + (ui->have_last_caret ? ui->last_caret_h : 18) + gap;
        if (x + ww > geo.x + geo.width - 8) x = geo.x + geo.width - ww - 8;
        if (x < geo.x + 8) x = geo.x + 8;
        if (y + wh > geo.y + geo.height - 8) y = geo.y + geo.height - wh - 8;
        if (y < geo.y + 8) y = geo.y + 8;
    } else {
        if (x + ww > geo.x + geo.width - 8) x = geo.x + geo.width - ww - 8;
        if (x < geo.x + 8) x = geo.x + 8;
        if (y + wh > geo.y + geo.height - 8) y = ui->caret_y - gap - wh;
        if (y < geo.y + 8) y = geo.y + 8;
        if (y + wh > geo.y + geo.height - 8) y = geo.y + geo.height - wh - 8;
    }
    clamp_to_monitor(win, &x, &y);
    gtk_window_move(GTK_WINDOW(win), x, y);
}

static void bar_monitor_geo(KkUiHost *ui, int x, int y, GdkRectangle *geo) {
    GdkDisplay *display = gdk_display_get_default();
    GdkMonitor *mon = display ? gdk_display_get_monitor_at_point(display, x, y) : NULL;
    if (!mon && display) mon = gdk_display_get_primary_monitor(display);
    geo->x = 0;
    geo->y = 0;
    geo->width = 1280;
    geo->height = 800;
    if (mon) gdk_monitor_get_workarea(mon, geo);
    (void)ui;
}

static int mac_bar_y_to_gtk(KkUiHost *ui, int x, int mac_y) {
    GdkRectangle geo;
    int bar_w = 280, bar_h = 32;
    bar_monitor_geo(ui, x, mac_y, &geo);
    layout_bar(ui, &bar_w, &bar_h);
    return geo.y + geo.height - mac_y - bar_h;
}

static int gtk_bar_y_to_mac(KkUiHost *ui, int x, int gtk_y) {
    GdkRectangle geo;
    int bar_w = 280, bar_h = 32;
    bar_monitor_geo(ui, x, gtk_y, &geo);
    layout_bar(ui, &bar_w, &bar_h);
    return geo.y + geo.height - gtk_y - bar_h;
}

static void persist_bar_pos(KkUiHost *ui) {
    int x = 0, y = 0;
    gtk_window_get_position(GTK_WINDOW(ui->bar), &x, &y);
    KkPlist *plist = kk_linux_plist_open(ui->sess, NULL);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", x);
    kk_linux_plist_set(plist, "FloatingBarPosX", buf);
    snprintf(buf, sizeof(buf), "%d", gtk_bar_y_to_mac(ui, x, y));
    kk_linux_plist_set(plist, "FloatingBarPosY", buf);
    if (!kk_linux_plist_write(plist)) {
        g_warning("KeyKey UI: failed to persist floating bar position to %s/com.keykeywin.KeyKey.plist",
                  ui->sess->user_dir);
    }
    kk_linux_plist_close(plist);
}

static int selection_key_at(const char *keys, int index, char *out, size_t out_len) {
    if (!keys || index < 0 || !out || out_len == 0) return 0;
    const char *p = keys;
    for (int i = 0; i < index; i++) {
        if (!*p) return 0;
        p = g_utf8_next_char(p);
    }
    if (!*p) return 0;
    const char *next = g_utf8_next_char(p);
    size_t n = (size_t)(next - p);
    if (n + 1 > out_len) n = out_len - 1;
    memcpy(out, p, n);
    out[n] = 0;
    return 1;
}

static void format_selection_key(const char *raw, char *out, size_t out_len) {
    if (!raw || !raw[0]) {
        if (out_len) out[0] = 0;
        return;
    }
    if (!raw[1]) {
        switch (raw[0]) {
            case '!': snprintf(out, out_len, "⇧1"); return;
            case '@': snprintf(out, out_len, "⇧2"); return;
            case '#': snprintf(out, out_len, "⇧3"); return;
            case '$': snprintf(out, out_len, "⇧4"); return;
            case '%': snprintf(out, out_len, "⇧5"); return;
            case '^': snprintf(out, out_len, "⇧6"); return;
            case '&': snprintf(out, out_len, "⇧7"); return;
            case '*': snprintf(out, out_len, "⇧8"); return;
            case '(': snprintf(out, out_len, "⇧9"); return;
            case ' ': snprintf(out, out_len, "␣"); return;
            default: break;
        }
    }
    snprintf(out, out_len, "%s", raw);
}

static void candidate_key_label(KkUiHost *ui, int index, char *out, size_t out_len) {
    char raw[8];
    if (ui->cand_keys && selection_key_at(ui->cand_keys, index, raw, sizeof(raw))) {
        format_selection_key(raw, out, out_len);
    } else {
        snprintf(out, out_len, "%d", index < 9 ? index + 1 : 0);
    }
}

static void on_cycle(KkUiHost *ui) {
    if (ui->cb.cycle_im) ui->cb.cycle_im(ui->cb.user);
}
static void on_alpha_host(KkUiHost *ui) {
    if (ui->cb.toggle_alpha) ui->cb.toggle_alpha(ui->cb.user);
}
static void on_width_host(KkUiHost *ui) {
    if (ui->cb.toggle_width) ui->cb.toggle_width(ui->cb.user);
}
static void on_simp_host(KkUiHost *ui) {
    if (ui->cb.toggle_simplified) ui->cb.toggle_simplified(ui->cb.user);
}
static void on_alpha(GtkMenuItem *item, gpointer data) {
    (void)item;
    kk_ui_dismiss_tooltip((KkUiHost *)data);
    on_alpha_host((KkUiHost *)data);
}
static void on_width(GtkMenuItem *item, gpointer data) {
    (void)item;
    kk_ui_dismiss_tooltip((KkUiHost *)data);
    on_width_host((KkUiHost *)data);
}
static void on_simp(GtkMenuItem *item, gpointer data) {
    (void)item;
    kk_ui_dismiss_tooltip((KkUiHost *)data);
    on_simp_host((KkUiHost *)data);
}
static void on_sym(GtkMenuItem *item, gpointer data) {
    (void)item;
    kk_ui_dismiss_tooltip((KkUiHost *)data);
    kk_ui_toggle_symbols((KkUiHost *)data);
}
static void on_kbd(GtkMenuItem *item, gpointer data) {
    (void)item;
    kk_ui_dismiss_tooltip((KkUiHost *)data);
    kk_ui_toggle_punctuation((KkUiHost *)data);
}

static void on_menu_prefs(GtkMenuItem *item, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    kk_ui_dismiss_tooltip(ui);
    if (g_object_get_data(G_OBJECT(item), "kk-updates")) {
        gchar *argv[] = {"keykey-preferences", "--tab", "update", NULL};
        (void)g_spawn_async(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
        return;
    }
    if (ui->cb.open_prefs) ui->cb.open_prefs(ui->cb.user);
}
static void on_menu_reverse(GtkMenuItem *item, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    const char *id = (const char *)g_object_get_data(G_OBJECT(item), "kk-rev");
    kk_ui_dismiss_tooltip(ui);
    kk_linux_set_reverse_lookup(ui->sess, id ? id : "");
    kk_linux_signal_config_reload(ui->sess->user_dir);
    if (ui->cb.state_changed) ui->cb.state_changed(ui->cb.user);
}
static void on_menu_float(GtkCheckMenuItem *item, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    int show = gtk_check_menu_item_get_active(item);
    KkPlist *plist = kk_linux_plist_open(ui->sess, NULL);
    kk_linux_plist_set_bool(plist, "ShouldShowFloatingBar", show);
    int wrote = kk_linux_plist_write(plist);
    kk_linux_plist_close(plist);
    if (!wrote) {
        g_warning("KeyKey UI: failed to persist ShouldShowFloatingBar in %s/com.keykeywin.KeyKey.plist",
                  ui->sess->user_dir);
        kk_ui_refresh_appearance(ui);
        if (ui->cb.state_changed) ui->cb.state_changed(ui->cb.user);
        return;
    }
    kk_linux_reload(ui->sess);
    kk_linux_signal_config_reload(ui->sess->user_dir);
    kk_ui_refresh_appearance(ui);
    kk_ui_set_focused(ui, ui->focused);
    if (ui->cb.state_changed) ui->cb.state_changed(ui->cb.user);
}
static void on_menu_im(GtkMenuItem *item, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    const char *id = (const char *)g_object_get_data(G_OBJECT(item), "kk-im");
    kk_ui_dismiss_tooltip(ui);
    if (!id) return;
    if (ui->cb.select_im) {
        ui->cb.select_im(ui->cb.user, id);
        return;
    }
    {
        KkSnapshot snap;
        kk_snapshot_init(&snap);
        kk_linux_select_im(ui->sess, id, &snap);
        kk_ui_apply_snapshot(ui, &snap);
        kk_snapshot_free(&snap);
    }
}

static const char *ui_t(KkUiHost *ui, const char *hk, const char *cn, const char *en) {
    const char *lang = ui && ui->appearance.ui_language[0] ? ui->appearance.ui_language : "zh-HK";
    return kk_linux_pick_ui_lang(lang, hk, cn, en);
}

static GtkWidget *gear_im_menu_item(const char *name, const char *identifier, int active) {
    GtkWidget *item = gtk_check_menu_item_new();
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    GtkWidget *lab = gtk_label_new(name ? name : "");
    gtk_widget_set_halign(lab, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(row), lab, TRUE, TRUE, 0);
    char badge[16];
    kk_linux_im_badge(identifier, name, badge, sizeof(badge));
    if (badge[0]) {
        GtkWidget *badge_lab = gtk_label_new(badge);
        gtk_widget_set_opacity(badge_lab, 0.55);
        gtk_widget_set_margin_start(badge_lab, 16);
        gtk_widget_set_margin_end(badge_lab, 8);
        gtk_box_pack_end(GTK_BOX(row), badge_lab, FALSE, FALSE, 0);
    }
    gtk_container_add(GTK_CONTAINER(item), row);
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(item), active);
    gtk_widget_show_all(row);
    return item;
}

static void append_gear_im_items(KkUiHost *ui, GtkWidget *menu) {
    KkImInfo *ims = NULL;
    int n = kk_linux_list_ims_all(ui->sess, 0, &ims);
    char *primary = kk_bytes_to_cstr(kk_runtime_primary_im(ui->sess->runtime));
    for (int i = 0; i < n; i++) {
        /* KeyKey gear-menu titles are localized names and also show the method badge. */
        GtkWidget *item = gear_im_menu_item(ims[i].localized_name, ims[i].identifier,
                                            primary && !strcmp(ims[i].identifier, primary));
        g_object_set_data_full(G_OBJECT(item), "kk-im", g_strdup(ims[i].identifier), g_free);
        g_signal_connect(item, "activate", G_CALLBACK(on_menu_im), ui);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
    }
    kk_linux_ims_free(ims);
    free(primary);
}

static void append_gear_tail_items(KkUiHost *ui, GtkWidget *menu) {
    GtkWidget *float_item = gtk_check_menu_item_new_with_label(ui_t(ui, "顯示浮動狀態列", "显示浮动状态栏", "Show Floating Status Bar"));
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(float_item), ui->appearance.show_floating_bar);
    g_signal_connect(float_item, "activate", G_CALLBACK(on_menu_float), ui);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), float_item);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
    GtkWidget *updates = gtk_menu_item_new_with_label(ui_t(ui, "檢查更新...", "检查更新...", "Check for Updates..."));
    g_object_set_data(G_OBJECT(updates), "kk-updates", GINT_TO_POINTER(1));
    g_signal_connect(updates, "activate", G_CALLBACK(on_menu_prefs), ui);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), updates);
    GtkWidget *prefs = gtk_menu_item_new_with_label(ui_t(ui, "偏好設定...", "偏好设置...", "Preferences..."));
    g_signal_connect(prefs, "activate", G_CALLBACK(on_menu_prefs), ui);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), prefs);
}

static void on_gear_menu_done(GtkMenuShell *menu, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    if (ui) {
        ui->gear_menu_open = 0;
        ui->gear_menu = NULL;
        if (ui->cb.hold_preedit) {
            ui->cb.hold_preedit(ui->cb.user, 0);
        }
    }
    if (menu) gtk_widget_destroy(GTK_WIDGET(menu));
}

int kk_ui_gear_menu_open(KkUiHost *ui) {
    return ui && ui->gear_menu_open;
}

static void popup_gear_menu_on_bar(KkUiHost *ui, GtkWidget *menu, int use_click, int click_x, int click_y) {
    GdkRectangle rect;
    int bx = 0, by = 0;
    gtk_window_get_position(GTK_WINDOW(ui->bar), &bx, &by);
    if (use_click) {
        rect.x = bx + click_x;
        rect.y = by + click_y;
        rect.width = 1;
        rect.height = 1;
    } else {
        rect.x = bx + ui->bar_gear.x;
        rect.y = by + ui->bar_gear.y + ui->bar_gear.h + 4;
        rect.width = ui->bar_gear.w > 0 ? ui->bar_gear.w : 1;
        rect.height = 1;
    }
    gtk_widget_show_all(menu);
    GtkRequisition req = {0, 0};
    gtk_widget_get_preferred_size(menu, NULL, &req);
    GdkDisplay *display = gdk_display_get_default();
    GdkMonitor *mon = display ? gdk_display_get_monitor_at_point(display, rect.x, rect.y) : NULL;
    if (!mon && display) mon = gdk_display_get_primary_monitor(display);
    GdkRectangle geo = {0, 0, 1280, 800};
    if (mon) gdk_monitor_get_workarea(mon, &geo);
    /* Keep gear-menu badges fully on screen when the bar sits at the right edge. */
    GdkGravity rect_gravity = GDK_GRAVITY_SOUTH_WEST;
    GdkGravity menu_gravity = GDK_GRAVITY_NORTH_WEST;
    if (rect.x + req.width > geo.x + geo.width - 8) {
        rect_gravity = GDK_GRAVITY_SOUTH_EAST;
        menu_gravity = GDK_GRAVITY_NORTH_EAST;
        if (!use_click) {
            rect.x = bx + ui->bar_gear.x + (ui->bar_gear.w > 0 ? ui->bar_gear.w : 1);
        }
    }
    gtk_menu_popup_at_rect(GTK_MENU(menu), gtk_widget_get_window(ui->bar), &rect,
                           rect_gravity, menu_gravity, NULL);
}

static void popup_gear_menu(KkUiHost *ui, int use_click, int click_x, int click_y) {
    /* The gear menu keeps the live composition while it is open.
     * Switch the client preedit to CLEAR first so the GtkMenu grab cannot commit it. */
    GtkWidget *menu = gtk_menu_new();
    ui->gear_menu_open = 1;
    ui->gear_menu = menu;
    if (ui->cb.hold_preedit) {
        ui->cb.hold_preedit(ui->cb.user, 1);
    }
    g_signal_connect(menu, "selection-done", G_CALLBACK(on_gear_menu_done), ui);
    GtkWidget *simp = gtk_check_menu_item_new_with_label(ui_t(ui, "簡體中文輸出", "简体中文输出", "Simplified Chinese Output"));
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(simp), kk_linux_is_sc(ui->sess));
    g_signal_connect(simp, "activate", G_CALLBACK(on_simp), ui);
    append_gear_im_items(ui, menu);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
    if (!ui->focused) {
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), simp);
        append_gear_tail_items(ui, menu);
        popup_gear_menu_on_bar(ui, menu, use_click, click_x, click_y);
        return;
    }
    if (!ui->appearance.caps_lock_alphanumeric) {
        const char *base = ui->sess->alphanumeric
            ? ui_t(ui, "切換至中文模式", "切换至中文模式", "Switch to Chinese Mode")
            : ui_t(ui, "切換至英數模式", "切换至英数模式", "Switch to English Mode");
        char alpha_label[80];
        if (ui->appearance.ignore_shift_toggle || ui->appearance.caps_lock_alphanumeric) {
            snprintf(alpha_label, sizeof(alpha_label), "%s", base);
        } else {
            snprintf(alpha_label, sizeof(alpha_label), "%s (Shift)", base);
        }
        GtkWidget *alpha = gtk_menu_item_new_with_label(alpha_label);
        g_signal_connect(alpha, "activate", G_CALLBACK(on_alpha), ui);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), alpha);
    }
    const char *width_base = ui->sess->full_width
        ? ui_t(ui, "切換至半形模式", "切换至半角模式", "Switch to Half-Width")
        : ui_t(ui, "切換至全形模式", "切换至全角模式", "Switch to Full-Width");
    char width_label[96];
    if (ui->appearance.toggle_full_width_with_shift_space) {
        snprintf(width_label, sizeof(width_label), "%s (Shift+Space)", width_base);
    } else {
        snprintf(width_label, sizeof(width_label), "%s", width_base);
    }
    GtkWidget *width = gtk_menu_item_new_with_label(width_label);
    GtkWidget *sym = gtk_menu_item_new_with_label(ui_t(ui, "符號與罐頭訊息表 (Ctrl+Alt+.)", "符号与罐头讯息表 (Ctrl+Alt+.)", "Symbols & Snippets (Ctrl+Alt+.)"));
    GtkWidget *kbd = gtk_menu_item_new_with_label(ui_t(ui, "標點符號鍵盤 (Ctrl+Alt+,)", "标点符号键盘 (Ctrl+Alt+,)", "Punctuation Keyboard (Ctrl+Alt+,)"));
    g_signal_connect(width, "activate", G_CALLBACK(on_width), ui);
    g_signal_connect(sym, "activate", G_CALLBACK(on_sym), ui);
    g_signal_connect(kbd, "activate", G_CALLBACK(on_kbd), ui);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), width);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), simp);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), sym);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), kbd);
    GtkWidget *rev_parent = gtk_menu_item_new_with_label(ui_t(ui, "反查編碼", "反查编码", "Reverse Lookup"));
    GtkWidget *rev_menu = gtk_menu_new();
    char *active_rev = kk_linux_active_reverse_lookup(ui->sess);
    KkReverseLookupOption *rev_opts = NULL;
    int rev_n = kk_linux_list_reverse_lookups(ui->sess, ui->appearance.ui_language, &rev_opts);
    for (int i = 0; i < rev_n; i++) {
        GtkWidget *ri = gtk_check_menu_item_new_with_label(rev_opts[i].menu_label);
        gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(ri),
                                       kk_linux_reverse_lookup_matches(active_rev, rev_opts[i].key));
        g_object_set_data_full(G_OBJECT(ri), "kk-rev", g_strdup(rev_opts[i].key), g_free);
        g_signal_connect(ri, "activate", G_CALLBACK(on_menu_reverse), ui);
        gtk_menu_shell_append(GTK_MENU_SHELL(rev_menu), ri);
    }
    kk_linux_reverse_lookups_free(rev_opts);
    free(active_rev);
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(rev_parent), rev_menu);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), rev_parent);
    append_gear_tail_items(ui, menu);
    popup_gear_menu_on_bar(ui, menu, use_click, click_x, click_y);
}

static void layout_bar(KkUiHost *ui, int *out_w, int *out_h) {
    char *im = kk_linux_primary_im_localized(ui->sess);
    char *im_id = kk_bytes_to_cstr(kk_runtime_primary_im(ui->sess->runtime));
    const char *label = im && im[0] ? im : "KeyKey";
    char mini[16] = {0};
    if (ui->appearance.floating_bar_mini_mode) {
        kk_linux_im_badge(im_id, label, mini, sizeof(mini));
        label = mini;
    }
    int tw = 0, th = 0;
    measure_text(label, "Sans Semibold 12", &tw, &th);
    int x = 8 + 22 + 6;
    int pill_h = 22, pill_y = 5;
    int im_w = tw + 14;
    int min_pill = ui->appearance.floating_bar_mini_mode ? 26 : 36;
    if (im_w < min_pill) im_w = min_pill;
    ui->bar_im = (Rect){x, pill_y, im_w, pill_h};
    x += im_w + 4;
    ui->bar_alpha = (Rect){0, 0, 0, 0};
    if (!ui->appearance.caps_lock_alphanumeric) {
        ui->bar_alpha = (Rect){x, pill_y, 26, pill_h};
        x += 30;
    }
    ui->bar_width = (Rect){x, pill_y, 26, pill_h};
    x += 30;
    ui->bar_simp = ui->bar_sym = ui->bar_kbd = (Rect){0, 0, 0, 0};
    if (!ui->appearance.floating_bar_mini_mode) {
        ui->bar_simp = (Rect){x, pill_y, 26, pill_h}; x += 30;
        ui->bar_sym = (Rect){x, pill_y, 26, pill_h}; x += 30;
        ui->bar_kbd = (Rect){x, pill_y, 26, pill_h}; x += 30;
    }
    ui->bar_gear = (Rect){x, pill_y, 26, pill_h};
    x += 26 + 8;
    *out_w = x;
    *out_h = 32;
    free(im);
    free(im_id);
}

static void draw_pill(cairo_t *cr, Rect r, const char *text, int active, Palette pal) {
    if (r.w <= 0) return;
    rounded_rect(cr, r.x, r.y, r.w, r.h, 5);
    set_rgba(cr, active ? pal.hi : pal.pill);
    cairo_fill(cr);
    int tw = 0, th = 0;
    measure_text(text, "Sans Semibold 11.5", &tw, &th);
    draw_text(cr, text, "Sans Semibold 11.5", active ? pal.hi_fg : pal.pill_fg,
              r.x + (r.w - tw) * 0.5, r.y + (r.h - th) * 0.5);
}

static gboolean on_bar_draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    Palette pal = resolve_palette(&ui->appearance);
    GtkAllocation alloc;
    gtk_widget_get_allocation(ui->bar_area, &alloc);
    rounded_rect(cr, 0.5, 0.5, alloc.width - 1, alloc.height - 1, 9);
    if (ui->appearance.transparent_status_bar) pal.bg.a = 0.80;
    else pal.bg.a = 0.96;
    set_rgba(cr, pal.bg);
    cairo_fill_preserve(cr);
    set_rgba(cr, pal.border);
    cairo_set_line_width(cr, 1);
    cairo_stroke(cr);
    kk_draw_keycap_emblem(cr, 8, 6, 20);
    char *im = kk_linux_primary_im_localized(ui->sess);
    char *im_id = kk_bytes_to_cstr(kk_runtime_primary_im(ui->sess->runtime));
    const char *label = im && im[0] ? im : "KeyKey";
    char mini[16] = {0};
    if (ui->appearance.floating_bar_mini_mode) {
        kk_linux_im_badge(im_id, label, mini, sizeof(mini));
        label = mini;
    }
    {
        if (ui->bar_im.w > 0) {
            rounded_rect(cr, ui->bar_im.x, ui->bar_im.y, ui->bar_im.w, ui->bar_im.h, 5);
            set_rgba(cr, pal.pill);
            cairo_fill(cr);
            int tw = 0, th = 0;
            measure_text(label, "Sans Semibold 11.5", &tw, &th);
            draw_text(cr, label, "Sans Semibold 11.5", pal.pill_fg,
                      ui->bar_im.x + (ui->bar_im.w - tw) * 0.5, ui->bar_im.y + (ui->bar_im.h - th) * 0.5);
        }
    }
    free(im);
    free(im_id);
    int caps_upper = kk_linux_is_caps_lock_upper(ui->sess, &ui->appearance);
    if (ui->bar_alpha.w) {
        draw_pill(cr, ui->bar_alpha,
                  ui->sess->alphanumeric ? "英" : (caps_upper ? "A" : "中"),
                  !ui->sess->alphanumeric && !caps_upper, pal);
    }
    const char *width = !strncasecmp(ui->appearance.ui_language, "en", 2)
        ? (ui->sess->full_width ? "F" : "H")
        : (ui->sess->full_width ? "全" : "半");
    draw_pill(cr, ui->bar_width, width, ui->sess->full_width, pal);
    if (ui->bar_simp.w) draw_pill(cr, ui->bar_simp, kk_linux_is_sc(ui->sess) ? "簡" : "繁", kk_linux_is_sc(ui->sess), pal);
    if (ui->bar_sym.w) draw_pill(cr, ui->bar_sym, "☺", 0, pal);
    if (ui->bar_kbd.w) draw_pill(cr, ui->bar_kbd, "⌨", 0, pal);
    draw_pill(cr, ui->bar_gear, "⚙", 0, pal);
    return FALSE;
}

static void refresh_bar(KkUiHost *ui) {
    int w = 240, h = 32;
    int x = 0, y = 0;
    layout_bar(ui, &w, &h);
    gtk_widget_set_size_request(ui->bar_area, w, h);
    gtk_window_resize(GTK_WINDOW(ui->bar), w, h);
    if (ui->bar && gtk_widget_get_realized(ui->bar)) {
        gtk_window_get_position(GTK_WINDOW(ui->bar), &x, &y);
        clamp_to_monitor(ui->bar, &x, &y);
        gtk_window_move(GTK_WINDOW(ui->bar), x, y);
    }
    gtk_widget_queue_draw(ui->bar_area);
}

static int ui_can_insert(KkUiHost *ui) {
    return ui && ui->focused && ui->cb.commit_text;
}

static int event_on_widget(GdkEvent *event, GtkWidget *widget) {
    if (!event || !widget || !gtk_widget_get_realized(widget)) return 0;
    GdkWindow *win = NULL;
    if (event->type == GDK_BUTTON_PRESS) win = event->button.window;
    GdkWindow *target = gtk_widget_get_window(widget);
    while (win && target) {
        if (win == target) return 1;
        win = gdk_window_get_parent(win);
    }
    return 0;
}

static GdkFilterReturn on_root_button(GdkXEvent *xevent, GdkEvent *event, gpointer data) {
    (void)xevent;
    KkUiHost *ui = (KkUiHost *)data;
    if (event && event->type == GDK_BUTTON_PRESS) {
        /* KeyKey keeps the reverse-lookup tooltip for clicks on KeyKey chrome
         * such as the floating bar. The tooltip bubble still dismisses on click.
         * Clicks in the client or other apps dismiss it. */
        if (!event_on_widget(event, ui->cand) && !event_on_widget(event, ui->bar) &&
            !event_on_widget(event, ui->symbols) && !event_on_widget(event, ui->punct) &&
            !event_on_widget(event, ui->toast) && !event_on_widget(event, ui->buffer) &&
            !event_on_widget(event, ui->reading_cover) &&
            !event_on_widget(event, ui->gear_menu)) {
            kk_ui_dismiss_tooltip(ui);
        }
        if (!event_on_widget(event, ui->cand) && !event_on_widget(event, ui->bar) &&
            !event_on_widget(event, ui->symbols) && !event_on_widget(event, ui->punct) &&
            !event_on_widget(event, ui->tooltip) && !event_on_widget(event, ui->toast) &&
            !event_on_widget(event, ui->buffer) &&
            !event_on_widget(event, ui->gear_menu)) {
            /* KeyKey global click cancels a pending Shift tap and dismisses
             * associated phrases only when not composing. Residue stays until
             * focus loss or an explicit commit. */
            KkSnapshot snap;
            kk_snapshot_init(&snap);
            if (ui->focused) kk_linux_on_global_click(ui->sess, &snap);
            if (snap.state_changed) {
                gtk_widget_hide(ui->cand);
            }
            kk_snapshot_free(&snap);
        }
    }
    return GDK_FILTER_CONTINUE;
}

static gboolean on_bar_tooltip(GtkWidget *widget, gint x, gint y, gboolean keyboard, GtkTooltip *tooltip, gpointer data) {
    (void)widget;
    (void)keyboard;
    KkUiHost *ui = (KkUiHost *)data;
    if (!ui || !ui->sess) return FALSE;
    if (ui->bar_alpha.w > 0 && hit(ui->bar_alpha, x, y) &&
        kk_linux_is_caps_lock_upper(ui->sess, &ui->appearance)) {
        gtk_tooltip_set_text(tooltip, ui_t(ui,
            "大寫鎖定 (Caps Lock)",
            "大写锁定 (Caps Lock)",
            "Caps Lock (Uppercase)"));
        return TRUE;
    }
    return FALSE;
}

static gboolean on_bar_press(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    if (event->button == 3) {
        popup_gear_menu(ui, 1, (int)event->x, (int)event->y);
        return TRUE;
    }
    if (event->button == 1) {
        ui->dragging = 1;
        ui->bar_moved = 0;
        ui->drag_x = (int)event->x_root;
        ui->drag_y = (int)event->y_root;
    }
    return TRUE;
}

static gboolean on_bar_motion(GtkWidget *widget, GdkEventMotion *event, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    if (!ui->dragging) return FALSE;
    int dx = (int)event->x_root - ui->drag_x;
    int dy = (int)event->y_root - ui->drag_y;
    if (dx * dx + dy * dy < 9) return TRUE;
    ui->bar_moved = 1;
    int x = 0, y = 0;
    gtk_window_get_position(GTK_WINDOW(ui->bar), &x, &y);
    gtk_window_move(GTK_WINDOW(ui->bar), x + dx, y + dy);
    ui->drag_x = (int)event->x_root;
    ui->drag_y = (int)event->y_root;
    return TRUE;
}

static gboolean on_bar_release(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    if (ui->dragging) {
        ui->dragging = 0;
        if (ui->bar_moved) {
            persist_bar_pos(ui);
            return TRUE;
        }
    }
    if (event->button != 1) return TRUE;
    if (hit(ui->bar_im, event->x, event->y)) on_cycle(ui);
    else if (hit(ui->bar_alpha, event->x, event->y)) on_alpha_host(ui);
    else if (hit(ui->bar_width, event->x, event->y)) on_width_host(ui);
    else if (hit(ui->bar_simp, event->x, event->y)) on_simp_host(ui);
    else if (hit(ui->bar_sym, event->x, event->y)) kk_ui_toggle_symbols(ui);
    else if (hit(ui->bar_kbd, event->x, event->y)) kk_ui_toggle_punctuation(ui);
    else if (hit(ui->bar_gear, event->x, event->y)) popup_gear_menu(ui, 0, 0, 0);
    return TRUE;
}

static void layout_candidates(KkUiHost *ui, int *out_w, int *out_h) {
    int font = clamp_candidate_font(ui->appearance.candidate_font_size);
    char font_desc[32], key_desc[32], header_desc[32], ann_desc[32];
    snprintf(font_desc, sizeof(font_desc), "Sans %d", font);
    snprintf(key_desc, sizeof(key_desc), "Monospace Semibold %d", candidate_key_font(font));
    snprintf(header_desc, sizeof(header_desc), "Sans Medium %d", candidate_header_font(font));
    format_candidate_annotation_font_desc(font, ann_desc, sizeof(ann_desc));
    int pad = 8;
    int line_h = font + 10;
    {
        int mw = 0, mh = 0;
        measure_text("唔", font_desc, &mw, &mh);
        if (mh > 0) line_h = mh + 10;
    }
    int y = pad;
    int header_w = 0;
    if (ui->cand_header[0]) {
        int hw = 0, hh = 0;
        measure_text(ui->cand_header, header_desc, &hw, &hh);
        header_w = hw + pad * 2 + 8;
        y += hh + 10;
    }
    int horizontal = ui->cand_horizontal || ui->appearance.horizontal_candidate_panel;
    if (horizontal) {
        int x = pad;
        for (int i = 0; i < ui->cand_count; i++) {
            char key[16], ann[KK_CAND_ANN_MAX];
            candidate_key_label(ui, i, key, sizeof(key));
            format_candidate_annotation(ui->cand_ann ? ui->cand_ann[i] : "", 1, ann, sizeof(ann));
            int kw = 0, kh = 0, cw = 0, ch = 0, aw = 0, ah = 0;
            measure_text(key, key_desc, &kw, &kh);
            measure_text(ui->cand_text[i], font_desc, &cw, &ch);
            if (ann[0]) measure_text(ann, ann_desc, &aw, &ah);
            int w = kw + cw + (ann[0] ? (aw + 6) : 0) + 20;
            ui->cand_rects[i] = (Rect){x, y, w, line_h};
            x += w + 4;
        }
        int total_w = header_w > x + pad ? header_w : x + pad;
        ui->cand_prev = ui->cand_next = (Rect){0, 0, 0, 0};
        if (ui->cand_pages > 1) {
            ui->cand_prev = (Rect){total_w, y + 2, 20, line_h - 4};
            ui->cand_next = (Rect){total_w + 50, y + 2, 20, line_h - 4};
            total_w += 74 + pad;
        }
        *out_w = total_w < 120 ? 120 : total_w;
        *out_h = y + line_h + pad;
    } else {
        int max_w = header_w > 140 ? header_w : 140;
        for (int i = 0; i < ui->cand_count; i++) {
            char key[16], ann[KK_CAND_ANN_MAX];
            candidate_key_label(ui, i, key, sizeof(key));
            format_candidate_annotation(ui->cand_ann ? ui->cand_ann[i] : "", 0, ann, sizeof(ann));
            int kw = 0, kh = 0, cw = 0, ch = 0, aw = 0, ah = 0;
            measure_text(key, key_desc, &kw, &kh);
            measure_text(ui->cand_text[i], font_desc, &cw, &ch);
            if (ann[0]) measure_text(ann, ann_desc, &aw, &ah);
            int row = kw + cw + (ann[0] ? (aw + 14) : 0) + 34 + pad * 2;
            if (row > max_w) max_w = row;
        }
        for (int i = 0; i < ui->cand_count; i++) {
            ui->cand_rects[i] = (Rect){pad, y, max_w - pad * 2, line_h};
            y += line_h + 2;
        }
        ui->cand_prev = ui->cand_next = (Rect){0, 0, 0, 0};
        if (ui->cand_pages > 1) {
            ui->cand_prev = (Rect){pad, y + 2, 24, 22};
            ui->cand_next = (Rect){max_w - pad - 24, y + 2, 24, 22};
            y += 28;
        }
        *out_w = max_w;
        *out_h = y + pad;
    }
}

static gboolean on_cand_draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    Palette pal = resolve_palette(&ui->appearance);
    GtkAllocation alloc;
    gtk_widget_get_allocation(ui->cand_area, &alloc);
    rounded_rect(cr, 0.5, 0.5, alloc.width - 1, alloc.height - 1, 9);
    set_rgba(cr, pal.bg);
    cairo_fill_preserve(cr);
    set_rgba(cr, pal.border);
    cairo_set_line_width(cr, 1);
    cairo_stroke(cr);
    int font = clamp_candidate_font(ui->appearance.candidate_font_size);
    int horizontal = ui->cand_horizontal || ui->appearance.horizontal_candidate_panel;
    char font_desc[32], key_desc[32], header_desc[32], ann_desc[32];
    snprintf(font_desc, sizeof(font_desc), "Sans %d", font);
    snprintf(key_desc, sizeof(key_desc), "Monospace Semibold %d", candidate_key_font(font));
    snprintf(header_desc, sizeof(header_desc), "Sans Medium %d", candidate_header_font(font));
    format_candidate_annotation_font_desc(font, ann_desc, sizeof(ann_desc));
    if (ui->cand_header[0]) {
        int hh = 0, hw = 0;
        measure_text(ui->cand_header, header_desc, &hw, &hh);
        /* KeyKey candidate header bar is the header font height plus 8 pt. */
        rounded_rect(cr, 1, 1, alloc.width - 2, hh + 8, 8);
        set_rgba(cr, pal.header_bg);
        cairo_fill(cr);
        draw_text(cr, ui->cand_header, header_desc, pal.header_fg, 12, 5);
    }
    for (int i = 0; i < ui->cand_count; i++) {
        Rect r = ui->cand_rects[i];
        int highlighted = i == ui->cand_hi;
        if (highlighted) {
            rounded_rect(cr, r.x, r.y, r.w, r.h, 6);
            set_rgba(cr, ui->cand_locked ? pal.hi : pal.live);
            cairo_fill(cr);
        }
        char key[16], ann[KK_CAND_ANN_MAX];
        candidate_key_label(ui, i, key, sizeof(key));
        format_candidate_annotation(ui->cand_ann ? ui->cand_ann[i] : "", horizontal, ann, sizeof(ann));
        int kw = 0, kh = 0, cw = 0, ch = 0;
        measure_text(key, key_desc, &kw, &kh);
        measure_text(ui->cand_text[i], font_desc, &cw, &ch);
        Rgba text = (highlighted && ui->cand_locked) ? pal.hi_fg : pal.fg;
        Rgba keyc = (highlighted && ui->cand_locked) ? pal.hi_fg : pal.secondary;
        Rgba annc = (highlighted && ui->cand_locked) ? pal.hi_fg : pal.ann;
        if (highlighted && ui->cand_locked) {
            keyc.a = 0.85;
            annc.a = 0.92;
        } else if (highlighted) {
            Rgba live_eff = rgba_blend(pal.bg, pal.live, pal.live.a, 1.0);
            if (rgba_contrast_ratio(live_eff, text) < 4.5) {
                text = contrast_fg_for(live_eff);
            }
            if (rgba_contrast_ratio(live_eff, annc) < 4.5) {
                annc = (rgba_contrast_ratio(live_eff, text) >= 4.5) ? text : contrast_fg_for(live_eff);
                annc.a = 0.92;
            }
            if (rgba_contrast_ratio(live_eff, keyc) < 3.5) {
                keyc = text;
                keyc.a = 0.85;
            }
        }
        if (!(highlighted && ui->cand_locked) && !strcmp(key, "·")) {
            keyc.a = 0.6;
        }
        double cand_x = r.x + 8 + kw + 6;
        draw_text(cr, key, key_desc, keyc, r.x + 8, r.y + (r.h - kh) * 0.5);
        draw_text(cr, ui->cand_text[i], font_desc, text, cand_x, r.y + (r.h - ch) * 0.5);
        if (ann[0]) {
            int aw = 0, ah = 0;
            measure_text(ann, ann_desc, &aw, &ah);
            double ann_x = horizontal
                ? (cand_x + cw + 5)
                : ((r.x + r.w - 8 - aw) > (cand_x + cw + 8) ? (r.x + r.w - 8 - aw) : (cand_x + cw + 8));
            draw_text(cr, ann, ann_desc, annc, ann_x, r.y + (r.h - ah) * 0.5);
        }
    }
    if (ui->cand_pages > 1) {
        char page[32];
        snprintf(page, sizeof(page), "%d/%d", ui->cand_page + 1, ui->cand_pages);
        draw_text(cr, "◀", "Monospace Medium 11", pal.secondary, ui->cand_prev.x + 4, ui->cand_prev.y + 3);
        draw_text(cr, "▶", "Monospace Medium 11", pal.secondary, ui->cand_next.x + 4, ui->cand_next.y + 3);
        int pw = 0, ph = 0;
        measure_text(page, "Monospace Medium 11", &pw, &ph);
        double mid = (ui->cand_prev.x + ui->cand_prev.w + ui->cand_next.x - pw) * 0.5;
        draw_text(cr, page, "Monospace Medium 11", pal.secondary, mid, ui->cand_prev.y + 3);
    }
    return FALSE;
}

static gboolean on_cand_press(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    if (hit(ui->cand_prev, event->x, event->y)) {
        if (ui->cb.change_page) ui->cb.change_page(ui->cb.user, 0);
        return TRUE;
    }
    if (hit(ui->cand_next, event->x, event->y)) {
        if (ui->cb.change_page) ui->cb.change_page(ui->cb.user, 1);
        return TRUE;
    }
    for (int i = 0; i < ui->cand_count; i++) {
        if (hit(ui->cand_rects[i], event->x, event->y)) {
            if (ui->cb.select_candidate) ui->cb.select_candidate(ui->cb.user, (uint32_t)i);
            return TRUE;
        }
    }
    return TRUE;
}

static int ensure_candidate_cap(KkUiHost *ui, int need) {
    if (need <= ui->cand_cap) return 1;
    int next = ui->cand_cap ? ui->cand_cap * 2 : 16;
    while (next < need) next *= 2;
    char (*text)[160] = (char (*)[160])realloc(ui->cand_text, (size_t)next * sizeof(*text));
    char (*ann)[KK_CAND_ANN_MAX] = (char (*)[KK_CAND_ANN_MAX])realloc(ui->cand_ann, (size_t)next * sizeof(*ann));
    Rect *rects = (Rect *)realloc(ui->cand_rects, (size_t)next * sizeof(Rect));
    if (!text || !ann || !rects) {
        if (text) ui->cand_text = text;
        if (ann) ui->cand_ann = ann;
        if (rects) ui->cand_rects = rects;
        return 0;
    }
    ui->cand_text = text;
    ui->cand_ann = ann;
    ui->cand_rects = rects;
    ui->cand_cap = next;
    return 1;
}

static void store_candidates(KkUiHost *ui, const KkSnapshot *snap) {
    const char *keys = snap->selection_keys && snap->selection_keys[0] ? snap->selection_keys : "1234567890";
    size_t key_len = strlen(keys);
    char *grown_keys = (char *)realloc(ui->cand_keys, key_len + 1);
    snprintf(ui->cand_header, sizeof(ui->cand_header), "%s",
             snap->candidate_header ? snap->candidate_header : "");
    if (grown_keys) {
        ui->cand_keys = grown_keys;
        memcpy(ui->cand_keys, keys, key_len + 1);
    }
    ui->cand_count = (int)snap->candidate_count;
    if (!ensure_candidate_cap(ui, ui->cand_count > 0 ? ui->cand_count : 1)) {
        ui->cand_count = ui->cand_cap;
    }
    ui->cand_hi = (int)snap->highlighted_candidate_index;
    ui->cand_locked = snap->candidate_in_control;
    ui->cand_horizontal = snap->candidate_horizontal;
    ui->cand_page = (int)snap->current_page;
    ui->cand_pages = snap->page_count ? (int)snap->page_count : 1;
    for (int i = 0; i < ui->cand_count; i++) {
        snprintf(ui->cand_text[i], sizeof(ui->cand_text[i]), "%s",
                 snap->candidates && snap->candidates[i] ? snap->candidates[i] : "");
        const char *a = (snap->candidate_annotations && (uint32_t)i < snap->candidate_annotation_count &&
                         snap->candidate_annotations[i])
            ? snap->candidate_annotations[i]
            : "";
        snprintf(ui->cand_ann[i], sizeof(ui->cand_ann[i]), "%s", a);
    }
    int w = 120, h = 40;
    layout_candidates(ui, &w, &h);
    gtk_widget_set_size_request(ui->cand_area, w, h);
    gtk_window_resize(GTK_WINDOW(ui->cand), w, h);
    gtk_widget_queue_draw(ui->cand_area);
}

static gboolean on_buffer_draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    Palette pal = resolve_palette(&ui->appearance);
    GtkAllocation alloc;
    gtk_widget_get_allocation(ui->buffer_area, &alloc);
    rounded_rect(cr, 0.5, 0.5, alloc.width - 1, alloc.height - 1, 7);
    set_rgba(cr, pal.bg);
    cairo_fill_preserve(cr);
    set_rgba(cr, pal.border);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
    int font = ui->appearance.candidate_font_size;
    if (font < 13) font = 13;
    if (font > 32) font = 32;
    char font_desc[32];
    snprintf(font_desc, sizeof(font_desc), "Sans Medium %d", font);
    draw_text_ex(cr, ui->buffer_text, font_desc, pal.fg, 10, 6, 1);
    const char *p = ui->buffer_text;
    uint32_t left = ui->buffer_cursor;
    while (*p && left > 0) {
        p = g_utf8_next_char(p);
        left--;
    }
    char prefix[512];
    size_t n = (size_t)(p - ui->buffer_text);
    if (n >= sizeof(prefix)) n = sizeof(prefix) - 1;
    memcpy(prefix, ui->buffer_text, n);
    prefix[n] = 0;
    int pw = 0, ph = 0;
    measure_text(prefix, font_desc, &pw, &ph);
    set_rgba(cr, pal.accent);
    cairo_rectangle(cr, 10 + pw, 5, 1.5, alloc.height - 10);
    cairo_fill(cr);
    (void)ph;
    return FALSE;
}

static void refresh_buffer(KkUiHost *ui) {
    int tw = 0, th = 0;
    int font = ui->appearance.candidate_font_size;
    if (font < 13) font = 13;
    if (font > 32) font = 32;
    char font_desc[32];
    snprintf(font_desc, sizeof(font_desc), "Sans Medium %d", font);
    measure_text(ui->buffer_text, font_desc, &tw, &th);
    int w = tw + 24;
    int h = th + 12;
    if (w < 60) w = 60;
    if (h < 30) h = 30;
    gtk_widget_set_size_request(ui->buffer_area, w, h);
    gtk_window_resize(GTK_WINDOW(ui->buffer), w, h);
    gtk_widget_queue_draw(ui->buffer_area);
}

static int tooltip_font_size(KkUiHost *ui) {
    int font = ui->appearance.candidate_font_size - 1;
    if (font < 12) font = 12;
    if (font > 22) font = 22;
    return font;
}

static gboolean on_bubble_draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    Palette pal = resolve_palette(&ui->appearance);
    GtkAllocation alloc;
    gtk_widget_get_allocation(widget, &alloc);
    rounded_rect(cr, 0.5, 0.5, alloc.width - 1, alloc.height - 1, 8);
    set_rgba(cr, pal.bg);
    cairo_fill_preserve(cr);
    set_rgba(cr, pal.border);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
    int tooltip = widget == ui->tooltip_area;
    const char *text = tooltip ? ui->tip_text : ui->toast_text;
    char font[24];
    snprintf(font, sizeof(font), "Sans Medium %d", tooltip ? tooltip_font_size(ui) : 14);
    draw_text_wrap(cr, text, font, pal.fg, 12, 7, tooltip ? 420 : 280);
    return FALSE;
}

static void size_bubble_ex(KkUiHost *ui, GtkWidget *win, GtkWidget *area, const char *text, int tooltip) {
    int tw = 0, th = 0;
    char font[24];
    snprintf(font, sizeof(font), "Sans Medium %d", tooltip ? tooltip_font_size(ui) : 14);
    measure_text_wrap(text, font, tooltip ? 420 : 280, &tw, &th);
    int w = tw + 26, h = th + 16;
    if (h < 30) h = 30;
    gtk_widget_set_size_request(area, w, h);
    gtk_window_resize(GTK_WINDOW(win), w, h);
    gtk_widget_queue_draw(area);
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
    ui->tip_is_caps_lock = 0;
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
    ui->tip_is_caps_lock = 0;
    gtk_widget_hide(ui->tooltip);
    return TRUE;
}

static gboolean on_toast_click(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    (void)widget;
    (void)event;
    KkUiHost *ui = (KkUiHost *)data;
    if (ui->toast_id) {
        g_source_remove(ui->toast_id);
        ui->toast_id = 0;
    }
    gtk_widget_hide(ui->toast);
    return TRUE;
}

static const PunctKey *punct_rows(int row) {
    return KK_PUNCT_ROWS[row];
}
static int punct_row_len(int row) {
    return KK_PUNCT_ROW_LEN[row];
}

static void layout_punct(KkUiHost *ui, int *out_w, int *out_h) {
    int btn_w = 39, btn_h = 36, gap = 3;
    ui->punct_count = 0;
    for (int r = 0; r < 4; r++) {
        int x = 8 + r * 14;
        int y = 10 + r * (btn_h + 6);
        for (int c = 0; c < punct_row_len(r); c++) {
            ui->punct_rects[ui->punct_count++] = (Rect){x, y, btn_w, btn_h};
            x += btn_w + gap;
        }
    }
    *out_w = 576;
    *out_h = 184;
}

static gboolean on_punct_draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    Palette pal = resolve_palette(&ui->appearance);
    GtkAllocation alloc;
    gtk_widget_get_allocation(ui->punct_area, &alloc);
    set_rgba(cr, pal.bg);
    cairo_paint(cr);
    int idx = 0;
    for (int r = 0; r < 4; r++) {
        const PunctKey *row = punct_rows(r);
        for (int c = 0; c < punct_row_len(r); c++, idx++) {
            Rect rc = ui->punct_rects[idx];
            rounded_rect(cr, rc.x, rc.y, rc.w, rc.h, 5);
            set_rgba(cr, pal.pill);
            cairo_fill_preserve(cr);
            set_rgba(cr, pal.border);
            cairo_stroke(cr);
            int tw = 0, th = 0;
            measure_text(row[c].glyph, "Sans Medium 15", &tw, &th);
            draw_text(cr, row[c].glyph, "Sans Medium 15", pal.fg, rc.x + (rc.w - tw) * 0.5, rc.y + (rc.h - th) * 0.5);
        }
    }
    (void)alloc;
    return FALSE;
}

static gboolean on_punct_tooltip(GtkWidget *widget, gint x, gint y, gboolean keyboard, GtkTooltip *tooltip, gpointer data) {
    (void)widget;
    (void)keyboard;
    KkUiHost *ui = (KkUiHost *)data;
    int idx = 0;
    for (int r = 0; r < 4; r++) {
        const PunctKey *row = punct_rows(r);
        for (int c = 0; c < punct_row_len(r); c++, idx++) {
            if (hit(ui->punct_rects[idx], x, y)) {
                char tip[32];
                snprintf(tip, sizeof(tip), "%s -> %s", row[c].key, row[c].glyph);
                gtk_tooltip_set_text(tooltip, tip);
                return TRUE;
            }
        }
    }
    return FALSE;
}

static gboolean on_punct_press(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    int idx = 0;
    for (int r = 0; r < 4; r++) {
        const PunctKey *row = punct_rows(r);
        for (int c = 0; c < punct_row_len(r); c++, idx++) {
            if (hit(ui->punct_rects[idx], event->x, event->y) && ui_can_insert(ui)) {
                ui->cb.commit_text(ui->cb.user, row[c].glyph);
                return TRUE;
            }
        }
    }
    return TRUE;
}

static gboolean on_punct_key(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    if (event->type != GDK_KEY_PRESS) return FALSE;
    (void)ui;
    (void)event;
    return FALSE;
}

static void on_punct_destroyed(GtkWidget *widget, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    if (!ui || ui->punct != widget) return;
    ui->punct = NULL;
    ui->punct_area = NULL;
}

static void ensure_punct(KkUiHost *ui) {
    if (ui->punct) return;
    ui->punct = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(ui->punct), ui_t(ui, "標點符號鍵盤", "标点符号键盘", "Punctuation Keyboard"));
    gtk_window_set_keep_above(GTK_WINDOW(ui->punct), TRUE);
    gtk_window_set_accept_focus(GTK_WINDOW(ui->punct), FALSE);
    gtk_window_set_skip_taskbar_hint(GTK_WINDOW(ui->punct), TRUE);
    gtk_window_set_skip_pager_hint(GTK_WINDOW(ui->punct), TRUE);
    gtk_window_set_type_hint(GTK_WINDOW(ui->punct), GDK_WINDOW_TYPE_HINT_UTILITY);
    gtk_window_set_default_size(GTK_WINDOW(ui->punct), 576, 184);
    gtk_window_set_resizable(GTK_WINDOW(ui->punct), FALSE);
    gtk_window_move(GTK_WINDOW(ui->punct), 200, 200);
    g_signal_connect(ui->punct, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(ui->punct, "destroy", G_CALLBACK(on_punct_destroyed), ui);
    g_signal_connect(ui->punct, "key-press-event", G_CALLBACK(on_punct_key), ui);
    ui->punct_area = gtk_drawing_area_new();
    gtk_widget_add_events(ui->punct_area, GDK_BUTTON_PRESS_MASK | GDK_POINTER_MOTION_MASK);
    gtk_widget_set_has_tooltip(ui->punct_area, TRUE);
    g_signal_connect(ui->punct_area, "draw", G_CALLBACK(on_punct_draw), ui);
    g_signal_connect(ui->punct_area, "button-press-event", G_CALLBACK(on_punct_press), ui);
    g_signal_connect(ui->punct_area, "query-tooltip", G_CALLBACK(on_punct_tooltip), ui);
    gtk_container_add(GTK_CONTAINER(ui->punct), ui->punct_area);
    int w = 0, h = 0;
    layout_punct(ui, &w, &h);
    gtk_widget_set_size_request(ui->punct_area, w, h);
}

static int current_symbol_page(KkUiHost *ui) {
    int page = ui->symbol_combo ? gtk_combo_box_get_active(GTK_COMBO_BOX(ui->symbol_combo)) : 0;
    if (page < 0 || page >= ui->cat_count) page = 0;
    return page;
}

static void layout_symbols(KkUiHost *ui) {
    ui->symbol_visible = 0;
    if (ui->cat_count <= 0) return;
    KkSymbolCategory *cat = &ui->cats[current_symbol_page(ui)];
    int cols = cat->is_button_list ? 8 : 1;
    int cell_w = cat->is_button_list ? 38 : 328;
    int cell_h = cat->is_button_list ? 32 : 26;
    int gap = cat->is_button_list ? 4 : 4;
    int max_items = (int)cat->count;
    if (max_items > ui->symbol_rect_cap) {
        Rect *grown = (Rect *)realloc(ui->symbol_rects, (size_t)max_items * sizeof(Rect));
        if (!grown) return;
        ui->symbol_rects = grown;
        ui->symbol_rect_cap = max_items;
    }
    for (int i = 0; i < max_items; i++) {
        int col = cat->is_button_list ? i % cols : 0;
        int row = cat->is_button_list ? i / cols : i;
        ui->symbol_rects[ui->symbol_visible++] = (Rect){
            6 + col * (cell_w + gap),
            6 + row * (cell_h + gap),
            cell_w, cell_h
        };
    }
    int rows = cat->is_button_list ? (max_items + 7) / 8 : max_items;
    int w = 360;
    int h = 12 + rows * (cell_h + gap);
    if (h < 210) h = 210;
    if (ui->symbol_area) {
        gtk_widget_set_size_request(ui->symbol_area, w, h);
        gtk_widget_queue_draw(ui->symbol_area);
    }
}

static gboolean on_symbol_draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    Palette pal = resolve_palette(&ui->appearance);
    set_rgba(cr, pal.bg);
    cairo_paint(cr);
    if (ui->cat_count <= 0) return FALSE;
    KkSymbolCategory *cat = &ui->cats[current_symbol_page(ui)];
    for (int i = 0; i < ui->symbol_visible; i++) {
        int idx = i;
        if (idx >= (int)cat->count) break;
        Rect r = ui->symbol_rects[i];
        rounded_rect(cr, r.x, r.y, r.w, r.h, 4);
        set_rgba(cr, pal.pill);
        cairo_fill(cr);
        const char *label = cat->labels[idx] && cat->labels[idx][0] ? cat->labels[idx] : cat->items[idx];
        int tw = 0, th = 0;
        const char *font = cat->is_button_list ? "Sans 14" : "Sans 13";
        measure_text(label, font, &tw, &th);
        double tx = cat->is_button_list ? r.x + (r.w - tw) * 0.5 : r.x + 8;
        draw_text(cr, label, font, pal.fg, tx, r.y + (r.h - th) * 0.5);
    }
    return FALSE;
}

static gboolean on_symbol_press(GtkWidget *widget, GdkEventButton *event, gpointer data) {
    (void)widget;
    KkUiHost *ui = (KkUiHost *)data;
    if (ui->cat_count <= 0) return TRUE;
    KkSymbolCategory *cat = &ui->cats[current_symbol_page(ui)];
    for (int i = 0; i < ui->symbol_visible; i++) {
        if (hit(ui->symbol_rects[i], event->x, event->y)) {
            int idx = i;
            if (idx < (int)cat->count && ui_can_insert(ui)) {
                ui->cb.commit_text(ui->cb.user, cat->items[idx]);
            }
            return TRUE;
        }
    }
    return TRUE;
}

static void on_symbol_cat(GtkComboBox *combo, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    int page = gtk_combo_box_get_active(combo);
    ui->symbol_sel = 0;
    layout_symbols(ui);
    KkPlist *plist = kk_linux_plist_open(ui->sess, NULL);
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", page);
    kk_linux_plist_set(plist, "LastSymbolTablePage", buf);
    if (!kk_linux_plist_write(plist)) {
        g_warning("KeyKey UI: failed to persist LastSymbolTablePage in %s/com.keykeywin.KeyKey.plist",
                  ui->sess->user_dir);
        kk_linux_plist_close(plist);
        ui->appearance.last_symbol_table_page = page;
        return;
    }
    kk_linux_plist_close(plist);
    kk_linux_signal_config_reload(ui->sess->user_dir);
    kk_linux_check_config_reload(ui->sess, 1);
    ui->appearance.last_symbol_table_page = page;
}

static gboolean on_symbols_key(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    (void)widget;
    (void)event;
    (void)data;
    return FALSE;
}

static void on_symbols_destroyed(GtkWidget *widget, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    if (!ui || ui->symbols != widget) return;
    ui->symbols = NULL;
    ui->symbol_combo = NULL;
    ui->symbol_area = NULL;
}

static void ensure_symbols(KkUiHost *ui) {
    if (ui->symbols) return;
    ui->symbols = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    /* KeyKey SymbolPanel.show() sets the visible title from the UI language. */
    gtk_window_set_title(GTK_WINDOW(ui->symbols), ui_t(ui, "符號與罐頭訊息表", "符号与罐头讯息表", "Symbols & Snippets"));
    gtk_window_set_default_size(GTK_WINDOW(ui->symbols), 380, 270);
    gtk_window_set_resizable(GTK_WINDOW(ui->symbols), FALSE);
    gtk_window_set_keep_above(GTK_WINDOW(ui->symbols), TRUE);
    gtk_window_set_accept_focus(GTK_WINDOW(ui->symbols), FALSE);
    gtk_window_set_skip_taskbar_hint(GTK_WINDOW(ui->symbols), TRUE);
    gtk_window_set_skip_pager_hint(GTK_WINDOW(ui->symbols), TRUE);
    gtk_window_set_type_hint(GTK_WINDOW(ui->symbols), GDK_WINDOW_TYPE_HINT_UTILITY);
    g_signal_connect(ui->symbols, "delete-event", G_CALLBACK(gtk_widget_hide_on_delete), NULL);
    g_signal_connect(ui->symbols, "destroy", G_CALLBACK(on_symbols_destroyed), ui);
    g_signal_connect(ui->symbols, "key-press-event", G_CALLBACK(on_symbols_key), ui);
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(root), 8);
    gtk_container_add(GTK_CONTAINER(ui->symbols), root);
    ui->symbol_combo = gtk_combo_box_text_new();
    g_signal_connect(ui->symbol_combo, "changed", G_CALLBACK(on_symbol_cat), ui);
    gtk_box_pack_start(GTK_BOX(root), ui->symbol_combo, FALSE, FALSE, 0);
    ui->symbol_area = gtk_drawing_area_new();
    gtk_widget_add_events(ui->symbol_area, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(ui->symbol_area, "draw", G_CALLBACK(on_symbol_draw), ui);
    g_signal_connect(ui->symbol_area, "button-press-event", G_CALLBACK(on_symbol_press), ui);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(scroll), GTK_SHADOW_IN);
    gtk_widget_set_size_request(scroll, 360, 216);
    gtk_container_add(GTK_CONTAINER(scroll), ui->symbol_area);
    gtk_box_pack_start(GTK_BOX(root), scroll, TRUE, TRUE, 0);
}

static void reload_symbols(KkUiHost *ui) {
    ensure_symbols(ui);
    kk_linux_check_config_reload(ui->sess, 1);
    kk_linux_get_appearance(ui->sess, &ui->appearance);
    kk_linux_symbol_categories_free(ui->cats, ui->cat_count);
    ui->cats = NULL;
    ui->cat_count = 0;
    kk_linux_symbol_categories(ui->sess, &ui->cats, &ui->cat_count);
    if (!ui->symbol_combo || !ui->symbol_area) return;
    g_signal_handlers_block_by_func(ui->symbol_combo, G_CALLBACK(on_symbol_cat), ui);
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(ui->symbol_combo));
    for (int i = 0; i < ui->cat_count; i++) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(ui->symbol_combo), ui->cats[i].name);
    }
    int page = ui->appearance.last_symbol_table_page;
    {
        KkPlist *plist = kk_linux_plist_open(ui->sess, NULL);
        char *saved = kk_linux_plist_get(plist, "LastSymbolTablePage", NULL);
        if (saved && saved[0]) page = atoi(saved);
        free(saved);
        kk_linux_plist_close(plist);
    }
    if (page < 0 || page >= ui->cat_count) page = 0;
    gtk_combo_box_set_active(GTK_COMBO_BOX(ui->symbol_combo), page);
    g_signal_handlers_unblock_by_func(ui->symbol_combo, G_CALLBACK(on_symbol_cat), ui);
    ui->appearance.last_symbol_table_page = page;
    ui->symbol_sel = 0;
    layout_symbols(ui);
}

int kk_ui_hw_caps_lock_on(void) {
    GdkDisplay *display = gdk_display_get_default();
    if (!display) return 0;
    GdkKeymap *km = gdk_keymap_get_for_display(display);
    return km && gdk_keymap_get_caps_lock_state(km) ? 1 : 0;
}

static void on_keymap_state_changed(GdkKeymap *km, gpointer data) {
    KkUiHost *ui = (KkUiHost *)data;
    if (!ui || !ui->sess) return;
    int now_caps = km && gdk_keymap_get_caps_lock_state(km) ? 1 : 0;
    int alpha_changed = 0;
    if (ui->appearance.caps_lock_alphanumeric) {
        int idle = !ui->sess->session ||
                   (!kk_session_is_composing(ui->sess->session) &&
                    !kk_session_is_candidate_visible(ui->sess->session));
        if (idle && ui->sess->alphanumeric != now_caps) {
            ui->sess->alphanumeric = now_caps;
            kk_linux_share_input_mode(ui->sess);
            alpha_changed = 1;
        }
    }
    if (now_caps == ui->sess->caps_lock_on && !alpha_changed) return;
    ui->sess->caps_lock_on = now_caps;
    if (!now_caps && ui->tip_is_caps_lock) {
        kk_ui_dismiss_tooltip(ui);
    }
    refresh_bar(ui);
    if (ui->cb.state_changed) {
        ui->cb.state_changed(ui->cb.user);
    }
}

static void on_ui_host_system_theme_changed(void *user) {
    KkUiHost *ui = (KkUiHost *)user;
    if (!ui) return;
    kk_ui_sync_gtk_dark_theme(is_dark_theme(&ui->appearance));
    refresh_bar(ui);
    if (ui->cand_area) gtk_widget_queue_draw(ui->cand_area);
    if (ui->buffer_area) gtk_widget_queue_draw(ui->buffer_area);
    if (ui->tooltip_area) gtk_widget_queue_draw(ui->tooltip_area);
    if (ui->toast_area) gtk_widget_queue_draw(ui->toast_area);
    if (ui->reading_cover_area) gtk_widget_queue_draw(ui->reading_cover_area);
    if (ui->symbol_area) gtk_widget_queue_draw(ui->symbol_area);
    if (ui->punct_area) gtk_widget_queue_draw(ui->punct_area);
}

KkUiHost *kk_ui_create(KkLinuxSession *sess, const KkUiCallbacks *cb) {
    KkUiHost *ui = (KkUiHost *)calloc(1, sizeof(KkUiHost));
    ui->sess = sess;
    if (cb) ui->cb = *cb;
    kk_linux_get_appearance(sess, &ui->appearance);
    kk_ui_sync_gtk_dark_theme(is_dark_theme(&ui->appearance));
    kk_ui_watch_system_theme(on_ui_host_system_theme_changed, ui);
    if (sess) sess->caps_lock_on = kk_ui_hw_caps_lock_on();
    ui->css = gtk_css_provider_new();

    ui->bar = make_float_window("KeyKey");
    ui->bar_area = gtk_drawing_area_new();
    gtk_widget_add_events(ui->bar_area, GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK | GDK_POINTER_MOTION_MASK);
    gtk_widget_set_has_tooltip(ui->bar_area, TRUE);
    g_signal_connect(ui->bar_area, "draw", G_CALLBACK(on_bar_draw), ui);
    g_signal_connect(ui->bar_area, "button-press-event", G_CALLBACK(on_bar_press), ui);
    g_signal_connect(ui->bar_area, "motion-notify-event", G_CALLBACK(on_bar_motion), ui);
    g_signal_connect(ui->bar_area, "button-release-event", G_CALLBACK(on_bar_release), ui);
    g_signal_connect(ui->bar_area, "query-tooltip", G_CALLBACK(on_bar_tooltip), ui);
    gtk_container_add(GTK_CONTAINER(ui->bar), ui->bar_area);

    ui->cand = make_float_window("KeyKey Candidates");
    ui->cand_area = gtk_drawing_area_new();
    gtk_widget_add_events(ui->cand_area, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(ui->cand_area, "draw", G_CALLBACK(on_cand_draw), ui);
    g_signal_connect(ui->cand_area, "button-press-event", G_CALLBACK(on_cand_press), ui);
    gtk_container_add(GTK_CONTAINER(ui->cand), ui->cand_area);

    ui->buffer = make_float_window("KeyKey Buffer");
    ui->buffer_area = gtk_drawing_area_new();
    g_signal_connect(ui->buffer_area, "draw", G_CALLBACK(on_buffer_draw), ui);
    gtk_container_add(GTK_CONTAINER(ui->buffer), ui->buffer_area);

    ui->tooltip = make_float_window("KeyKey Tip");
    ui->tooltip_area = gtk_drawing_area_new();
    gtk_widget_add_events(ui->tooltip_area, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(ui->tooltip_area, "draw", G_CALLBACK(on_bubble_draw), ui);
    g_signal_connect(ui->tooltip_area, "button-press-event", G_CALLBACK(on_tooltip_click), ui);
    gtk_container_add(GTK_CONTAINER(ui->tooltip), ui->tooltip_area);

    ui->toast = make_float_window("KeyKey Toast");
    ui->toast_area = gtk_drawing_area_new();
    gtk_widget_add_events(ui->toast_area, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(ui->toast_area, "draw", G_CALLBACK(on_bubble_draw), ui);
    g_signal_connect(ui->toast_area, "button-press-event", G_CALLBACK(on_toast_click), ui);
    gtk_container_add(GTK_CONTAINER(ui->toast), ui->toast_area);

    ui->reading_cover = make_float_window("KeyKey Reading");
    ui->reading_cover_area = gtk_drawing_area_new();
    g_signal_connect(ui->reading_cover_area, "draw", G_CALLBACK(on_reading_cover_draw), ui);
    gtk_container_add(GTK_CONTAINER(ui->reading_cover), ui->reading_cover_area);

    GdkWindow *root = gdk_get_default_root_window();
    if (root) {
        gdk_window_add_filter(root, on_root_button, ui);
        ui->root_filter_installed = 1;
    }
    {
        GdkDisplay *display = gdk_display_get_default();
        GdkKeymap *km = display ? gdk_keymap_get_for_display(display) : NULL;
        if (km) {
            ui->keymap_handler_id = g_signal_connect(km, "state-changed", G_CALLBACK(on_keymap_state_changed), ui);
        }
    }
    if (ui->appearance.floating_bar_pos_x >= 0 && ui->appearance.floating_bar_pos_y >= 0) {
        int x = ui->appearance.floating_bar_pos_x;
        int y = mac_bar_y_to_gtk(ui, x, ui->appearance.floating_bar_pos_y);
        clamp_to_monitor(ui->bar, &x, &y);
        gtk_window_move(GTK_WINDOW(ui->bar), x, y);
    } else {
        GdkDisplay *display = gdk_display_get_default();
        GdkMonitor *mon = display ? gdk_display_get_primary_monitor(display) : NULL;
        int x = 80, y = 80;
        if (mon) {
            GdkRectangle geo;
            gdk_monitor_get_workarea(mon, &geo);
            int bar_w = 280, bar_h = 32;
            layout_bar(ui, &bar_w, &bar_h);
            x = geo.x + geo.width - bar_w - 24;
            y = geo.y + geo.height - 48 - bar_h;
        }
        gtk_window_move(GTK_WINDOW(ui->bar), x, y);
    }
    refresh_bar(ui);
    return ui;
}

void kk_ui_destroy(KkUiHost *ui) {
    if (!ui) return;
    kk_ui_unwatch_system_theme(on_ui_host_system_theme_changed, ui);
    if (ui->keymap_handler_id) {
        GdkDisplay *display = gdk_display_get_default();
        GdkKeymap *km = display ? gdk_keymap_get_for_display(display) : NULL;
        if (km) g_signal_handler_disconnect(km, ui->keymap_handler_id);
        ui->keymap_handler_id = 0;
    }
    if (ui->root_filter_installed) {
        GdkWindow *root = gdk_get_default_root_window();
        if (root) gdk_window_remove_filter(root, on_root_button, ui);
        ui->root_filter_installed = 0;
    }
    if (ui->toast_id) g_source_remove(ui->toast_id);
    if (ui->tooltip_id) g_source_remove(ui->tooltip_id);
    kk_linux_symbol_categories_free(ui->cats, ui->cat_count);
    free(ui->symbol_rects);
    free(ui->cand_text);
    free(ui->cand_ann);
    free(ui->cand_rects);
    free(ui->cand_keys);
    gtk_widget_destroy(ui->bar);
    gtk_widget_destroy(ui->cand);
    gtk_widget_destroy(ui->buffer);
    gtk_widget_destroy(ui->tooltip);
    gtk_widget_destroy(ui->toast);
    if (ui->reading_cover) gtk_widget_destroy(ui->reading_cover);
    if (ui->symbols) gtk_widget_destroy(ui->symbols);
    if (ui->punct) gtk_widget_destroy(ui->punct);
    g_object_unref(ui->css);
    free(ui);
}

void kk_ui_refresh_appearance(KkUiHost *ui) {
    kk_linux_get_appearance(ui->sess, &ui->appearance);
    kk_ui_sync_gtk_dark_theme(is_dark_theme(&ui->appearance));
    if (ui->sess) {
        ui->sess->caps_lock_on = kk_ui_hw_caps_lock_on();
        if (ui->appearance.caps_lock_alphanumeric) {
            int idle = !ui->sess->session ||
                       (!kk_session_is_composing(ui->sess->session) &&
                        !kk_session_is_candidate_visible(ui->sess->session));
            if (idle && ui->sess->alphanumeric != ui->sess->caps_lock_on) {
                ui->sess->alphanumeric = ui->sess->caps_lock_on;
                kk_linux_share_input_mode(ui->sess);
            }
        }
    }
    refresh_bar(ui);
    gtk_widget_queue_draw(ui->cand_area);
    gtk_widget_queue_draw(ui->buffer_area);
    /* KeyKey retitles the symbol table and punctuation keyboard from the UI language. */
    if (ui->symbols) {
        gtk_window_set_title(GTK_WINDOW(ui->symbols),
                             ui_t(ui, "符號與罐頭訊息表", "符号与罐头讯息表", "Symbols & Snippets"));
    }
    if (ui->punct) {
        gtk_window_set_title(GTK_WINDOW(ui->punct),
                             ui_t(ui, "標點符號鍵盤", "标点符号键盘", "Punctuation Keyboard"));
    }
}

int kk_ui_is_focused(const KkUiHost *ui) {
    return ui ? ui->focused : 0;
}

void kk_ui_set_caret(KkUiHost *ui, int x, int y, int w, int h) {
    if (!ui) return;
    ui->caret_x = x;
    ui->caret_y = y;
    ui->caret_w = w;
    ui->caret_h = h;
    int has_rect = (x != 0 || y != 0 || w > 0 || h > 0);
    if (has_rect) {
        ui->last_caret_x = x;
        ui->last_caret_y = y;
        ui->last_caret_w = w;
        ui->last_caret_h = h;
        ui->have_last_caret = 1;
    }
    if (ui->focused && has_rect) {
        int saved_x = ui->caret_x, saved_y = ui->caret_y;
        int saved_w = ui->caret_w, saved_h = ui->caret_h;
        if (ui->buffer && gtk_widget_get_visible(ui->buffer)) {
            place_near_caret(ui, ui->buffer, 4);
            gtk_window_get_position(GTK_WINDOW(ui->buffer), &ui->caret_x, &ui->caret_y);
            gtk_window_get_size(GTK_WINDOW(ui->buffer), &ui->caret_w, &ui->caret_h);
        }
        if (ui->cand && gtk_widget_get_visible(ui->cand)) {
            place_near_caret(ui, ui->cand, 6);
        }
        ui->caret_x = saved_x;
        ui->caret_y = saved_y;
        ui->caret_w = saved_w;
        ui->caret_h = saved_h;
    }
}

void kk_ui_set_bar_visible(KkUiHost *ui, int visible) {
    if (!ui || !ui->bar) return;
    if (visible && ui->appearance.show_floating_bar) {
        gtk_widget_show_all(ui->bar);
        refresh_bar(ui);
    } else {
        gtk_widget_hide(ui->bar);
    }
}

void kk_ui_set_focused(KkUiHost *ui, int focused) {
    ui->focused = focused;
    kk_ui_refresh_appearance(ui);
    kk_ui_set_bar_visible(ui, (focused || ui->im_active) && ui->appearance.show_floating_bar);
    if (!focused) kk_ui_hide_transient(ui);
}

void kk_ui_set_im_active(KkUiHost *ui, int active) {
    if (!ui) return;
    ui->im_active = active;
    kk_ui_refresh_appearance(ui);
    kk_ui_set_bar_visible(ui, active && ui->appearance.show_floating_bar);
    if (!active) kk_ui_hide_all(ui);
}

void kk_ui_hide_reading_cover(KkUiHost *ui) {
    if (!ui || !ui->reading_cover) return;
    gtk_widget_hide(ui->reading_cover);
    ui->reading_cover_text[0] = 0;
}

void kk_ui_show_reading_cover(KkUiHost *ui, const char *reading) {
    int tw = 0, th = 0;
    int w, h;
    if (!ui || !ui->reading_cover || !reading || !reading[0] ||
        ui->appearance.use_floating_input_buffer) {
        kk_ui_hide_reading_cover(ui);
        return;
    }
    snprintf(ui->reading_cover_text, sizeof(ui->reading_cover_text), "%s", reading);
    measure_text(ui->reading_cover_text, "Sans 11", &tw, &th);
    w = tw + 4;
    h = ui->caret_h > 0 ? ui->caret_h : th + 2;
    /* Cover the live reading at the composition origin, not the moving caret. */
    {
        int x = ui->have_preedit_origin ? ui->preedit_origin_x : ui->caret_x - tw;
        int y = ui->have_preedit_origin ? ui->preedit_origin_y : ui->caret_y;
        if (x < 0) x = 0;
        gtk_window_move(GTK_WINDOW(ui->reading_cover), x, y);
    }
    gtk_window_resize(GTK_WINDOW(ui->reading_cover), w, h);
    gtk_widget_set_size_request(ui->reading_cover_area, w, h);
    gtk_widget_show_all(ui->reading_cover);
    raise_popup(ui->reading_cover);
    gtk_widget_queue_draw(ui->reading_cover_area);
}

void kk_ui_hide_transient(KkUiHost *ui) {
    gtk_widget_hide(ui->cand);
    gtk_widget_hide(ui->buffer);
    kk_ui_hide_reading_cover(ui);
    kk_ui_dismiss_tooltip(ui);
}

void kk_ui_hide_all(KkUiHost *ui) {
    if (!ui) return;
    kk_ui_hide_transient(ui);
    if (ui->bar) gtk_widget_hide(ui->bar);
    if (ui->symbols) gtk_widget_hide(ui->symbols);
    if (ui->punct) gtk_widget_hide(ui->punct);
}

void kk_ui_apply_snapshot(KkUiHost *ui, const KkSnapshot *snap) {
    int now_composing = snap && snap->composing_text && snap->composing_text[0];
    if (!now_composing) {
        ui->have_preedit_origin = 0;
        ui->preedit_len0 = 0;
        kk_ui_hide_reading_cover(ui);
    } else {
        int len = (int)g_utf8_strlen(snap->composing_text, -1);
        if (!ui->composing || !ui->have_preedit_origin) {
            int tw = 0, th = 0;
            measure_text(snap->composing_text, "Sans 11", &tw, &th);
            ui->preedit_caret0_x = ui->caret_x;
            ui->preedit_len0 = len > 0 ? len : 1;
            ui->preedit_origin_x = ui->caret_x > tw ? ui->caret_x - tw : 0;
            ui->preedit_origin_y = ui->caret_y;
            ui->have_preedit_origin = 1;
        } else if (len > ui->preedit_len0 && ui->caret_x > ui->preedit_caret0_x) {
            int steps = len - ui->preedit_len0;
            int dx = ui->caret_x - ui->preedit_caret0_x;
            int unit = steps > 0 ? dx / steps : 0;
            if (unit > 0) {
                int origin = ui->preedit_caret0_x - unit * ui->preedit_len0;
                ui->preedit_origin_x = origin > 0 ? origin : 0;
            }
        }
    }
    ui->composing = now_composing;
    refresh_bar(ui);
    if ((ui->focused || ui->im_active) && ui->appearance.show_floating_bar) {
        gtk_widget_show_all(ui->bar);
        refresh_bar(ui);
    }
    if (snap->open_symbol_window) kk_ui_toggle_symbols(ui);
    if (snap->open_punctuation_keyboard) kk_ui_toggle_punctuation(ui);
    int saved_x = ui->caret_x, saved_y = ui->caret_y, saved_w = ui->caret_w, saved_h = ui->caret_h;
    if (ui->appearance.use_floating_input_buffer && snap->composing_text && snap->composing_text[0]) {
        snprintf(ui->buffer_text, sizeof(ui->buffer_text), "%s", snap->composing_text);
        ui->buffer_cursor = kk_linux_utf16_to_chars(snap->composing_text, snap->cursor_index_utf16);
        refresh_buffer(ui);
        place_near_caret(ui, ui->buffer, 4);
        gtk_widget_show_all(ui->buffer);
        raise_popup(ui->buffer);
        gtk_window_get_position(GTK_WINDOW(ui->buffer), &ui->caret_x, &ui->caret_y);
        gtk_window_get_size(GTK_WINDOW(ui->buffer), &ui->caret_w, &ui->caret_h);
    } else {
        gtk_widget_hide(ui->buffer);
    }
    if (snap->candidate_visible && snap->candidate_count > 0) {
        store_candidates(ui, snap);
        place_near_caret(ui, ui->cand, 6);
        gtk_widget_show_all(ui->cand);
        raise_popup(ui->cand);
    } else {
        gtk_widget_hide(ui->cand);
    }
    {
        const char *tip = snap->tool_tip_text ? snap->tool_tip_text : "";
        while (*tip == ' ' || *tip == '\t' || *tip == '\n' || *tip == '\r') tip++;
        if (*tip) {
            snprintf(ui->tip_text, sizeof(ui->tip_text), "%s", tip);
            size_t n = strlen(ui->tip_text);
            while (n > 0 && (ui->tip_text[n - 1] == ' ' || ui->tip_text[n - 1] == '\t' ||
                             ui->tip_text[n - 1] == '\n' || ui->tip_text[n - 1] == '\r')) {
                ui->tip_text[--n] = 0;
            }
            if (ui->tip_text[0]) {
                ui->tip_is_caps_lock = (strstr(ui->tip_text, "Caps Lock") != NULL);
                size_bubble_ex(ui, ui->tooltip, ui->tooltip_area, ui->tip_text, 1);
                place_near_caret(ui, ui->tooltip, 10);
                gtk_widget_show_all(ui->tooltip);
                raise_popup(ui->tooltip);
                if (ui->tooltip_id) g_source_remove(ui->tooltip_id);
                ui->tooltip_id = g_timeout_add(10000, hide_tooltip, ui);
            }
        }
    }
    ui->caret_x = saved_x;
    ui->caret_y = saved_y;
    ui->caret_w = saved_w;
    ui->caret_h = saved_h;
    if (snap->beep && ui->appearance.play_sound_on_typing_error) {
        gdk_display_beep(gdk_display_get_default());
    }
    if (snap->status_toast && snap->status_toast[0]) {
        kk_ui_toast(ui, snap->status_toast);
    }
}

static void dismiss_associated_for_panel(KkUiHost *ui) {
    if (!ui || !ui->sess) return;
    int composing = ui->sess->session && kk_session_is_composing(ui->sess->session);
    int candidates = ui->sess->session && kk_session_is_candidate_visible(ui->sess->session);
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    int dismissed = kk_linux_dismiss_associated(ui->sess, &snap);
    if (dismissed || (!composing && candidates)) {
        gtk_widget_hide(ui->cand);
    }
    kk_snapshot_free(&snap);
}

void kk_ui_toggle_symbols(KkUiHost *ui) {
    kk_ui_dismiss_tooltip(ui);
    dismiss_associated_for_panel(ui);
    reload_symbols(ui);
    if (gtk_widget_get_visible(ui->symbols)) {
        gtk_widget_hide(ui->symbols);
        return;
    }
    gtk_window_set_title(GTK_WINDOW(ui->symbols), ui_t(ui, "符號與罐頭訊息表", "符号与罐头讯息表", "Symbols & Snippets"));
    place_near_caret(ui, ui->symbols, 10);
    gtk_widget_show_all(ui->symbols);
}

void kk_ui_toggle_punctuation(KkUiHost *ui) {
    kk_ui_dismiss_tooltip(ui);
    dismiss_associated_for_panel(ui);
    ensure_punct(ui);
    if (gtk_widget_get_visible(ui->punct)) {
        gtk_widget_hide(ui->punct);
        return;
    }
    gtk_window_set_title(GTK_WINDOW(ui->punct), ui_t(ui, "標點符號鍵盤", "标点符号键盘", "Punctuation Keyboard"));
    if (ui->appearance.keyboard_follow_cursor) place_near_caret(ui, ui->punct, 10);
    gtk_widget_show_all(ui->punct);
}

void kk_ui_dismiss_tooltip(KkUiHost *ui) {
    if (!ui) return;
    if (ui->tooltip_id) {
        g_source_remove(ui->tooltip_id);
        ui->tooltip_id = 0;
    }
    ui->tip_is_caps_lock = 0;
    if (ui->tooltip) gtk_widget_hide(ui->tooltip);
}

void kk_ui_toast(KkUiHost *ui, const char *text) {
    if (!ui || !ui->appearance.show_notify_window) return;
    /* KeyKey shows mode toasts from the focused input controller only. */
    if (!ui->focused) return;
    const char *src = text ? text : "";
    while (*src == ' ' || *src == '\t' || *src == '\n' || *src == '\r') src++;
    snprintf(ui->toast_text, sizeof(ui->toast_text), "%s", src);
    size_t n = strlen(ui->toast_text);
    while (n > 0 && (ui->toast_text[n - 1] == ' ' || ui->toast_text[n - 1] == '\t' ||
                     ui->toast_text[n - 1] == '\n' || ui->toast_text[n - 1] == '\r')) {
        ui->toast_text[--n] = 0;
    }
    if (!ui->toast_text[0]) return;
    size_bubble_ex(ui, ui->toast, ui->toast_area, ui->toast_text, 0);
    place_toast(ui);
    gtk_widget_show_all(ui->toast);
    raise_popup(ui->toast);
    if (ui->toast_id) g_source_remove(ui->toast_id);
    ui->toast_id = g_timeout_add(750, hide_toast, ui);
}

int kk_ui_symbols_visible(KkUiHost *ui) {
    return ui && ui->symbols && gtk_widget_get_visible(ui->symbols);
}

int kk_ui_dismiss_symbols_on_escape(KkUiHost *ui, uint32_t keyval) {
    /* KeyKey leaves the symbol table open and routes Escape to the engine. */
    (void)ui;
    (void)keyval;
    return 0;
}

int kk_ui_punctuation_visible(KkUiHost *ui) {
    return ui && ui->punct && gtk_widget_get_visible(ui->punct);
}

int kk_ui_handle_symbol_key(KkUiHost *ui, uint32_t keyval, uint32_t state) {
    if (!kk_ui_symbols_visible(ui) || ui->cat_count <= 0) return 0;
    int page = current_symbol_page(ui);
    KkSymbolCategory *cat = &ui->cats[page];
    int total = (int)cat->count;
    int cols = cat->is_button_list ? 8 : 1;
    int shift = (state & GDK_SHIFT_MASK) ? 1 : 0;
    int alt = (state & GDK_MOD1_MASK) ? 1 : 0;
    int ctrl = (state & GDK_CONTROL_MASK) ? 1 : 0;
    if (ctrl) return 0;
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
        if (ui->symbol_sel >= 0 && ui->symbol_sel < total && ui_can_insert(ui)) {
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
    else if (keyval == GDK_KEY_Page_Up) cur = cur >= cols * 4 ? cur - cols * 4 : 0;
    else if (keyval == GDK_KEY_Page_Down) cur = cur + cols * 4 < total ? cur + cols * 4 : total - 1;
    else if (keyval == GDK_KEY_Home) cur = 0;
    else if (keyval == GDK_KEY_End) cur = total - 1;
    else return 0;
    ui->symbol_sel = cur;
    layout_symbols(ui);
    return 1;
}

const char *kk_ui_punctuation_for_key(KkUiHost *ui, uint32_t keyval) {
    (void)ui;
    char key = 0;
    if (keyval >= 'a' && keyval <= 'z') key = (char)(keyval - 'a' + 'A');
    else if (keyval >= 0x20 && keyval <= 0x7e) key = (char)keyval;
    else return NULL;
    for (int r = 0; r < 4; r++) {
        const PunctKey *row = punct_rows(r);
        for (int c = 0; c < punct_row_len(r); c++) {
            if (row[c].key && row[c].key[0] == key && row[c].key[1] == 0) return row[c].glyph;
        }
    }
    return NULL;
}
