/* KeyKey Preferences: eight tabs for the native Linux IME. */
#include "keykey_linux.h"
#include "keykey_ui.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <gtk/gtk.h>
#include <cairo.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>

#define KEYKEY_APP_VERSION "1.2.2"
#define PREFS_TAB_COUNT 8

enum {
    PREFS_TAB_GENERAL = 0,
    PREFS_TAB_CANTONESE = 1,
    PREFS_TAB_TABLES = 2,
    PREFS_TAB_PHONETIC = 3,
    PREFS_TAB_PHRASES = 4,
    PREFS_TAB_SNIPPETS = 5,
    PREFS_TAB_APPEARANCE = 6,
    PREFS_TAB_ABOUT = 7
};

typedef enum {
    TABLE_KIND_BLENDED = 0,
    TABLE_KIND_CANTO_CIN = 1,
    TABLE_KIND_CANGJIE = 2,
    TABLE_KIND_QUICK = 3,
    TABLE_KIND_STROKE5 = 4,
    TABLE_KIND_CUSTOM = 5
} TableModuleKind;

typedef struct {
    char name[128];
    int is_button_list;
    int is_builtin;
    char **items;
    int count;
    int cap;
} SnipCat;

typedef struct {
    KkLinuxSession sess;
    GtkWidget *window;
    GtkWidget *notebook;
    GtkWidget *status;
    GtkWidget *error;
    GtkWidget *error_banner;
    GtkWidget *apply_btn;
    GtkWidget *update_status;
    GtkWidget *update_spinner;
    GtkWidget *about_title;
    int dirty;
    int suppress;

    KkImInfo *mods;
    int mod_count;
    GtkWidget **mod_checks;
    GtkWidget *mods_box;
    GtkWidget *primary;
    GtkWidget *initial_mode;
    GtkWidget *initial_mode_caps_hint;
    GtkWidget *ui_lang;
    char ui_lang_code[16];
    GtkWidget *ok_btn;
    GtkWidget *cancel_btn;
    GtkWidget *simplified;
    GtkWidget *assoc;
    GtkWidget *assoc_mode;
    GtkWidget *assoc_space_pages;
    GtkWidget *enable_english;
    GtkWidget *en_imp;
    GtkWidget *en_rst;
    GtkWidget *en_status;
    GtkWidget *en_error;
    GtkWidget *blended_cj_gen;
    GtkWidget *blended_space;
    GtkWidget *bm_summary_label;
    GtkWidget *reverse;
    GtkWidget *alpha_toggle;
    GtkWidget *commit_raw_ascii;
    GtkWidget *shift_space_full_width;
    GtkWidget *ctrl_backslash;
    GtkWidget *simp_key;
    GtkWidget *repeat_key;
    GtkWidget *shortcut_collision_hint;
    GtkWidget *one_key;

    GtkWidget *canto_scheme;
    GtkWidget *canto_fuzzy;
    GtkWidget *canto_init_abbr;
    GtkWidget *canto_mixed_abbr;
    GtkWidget *canto_tones;
    GtkWidget *canto_tone_hint;
    GtkWidget *canto_space;
    GtkWidget *canto_sel;
    GtkWidget *canto_buf;
    GtkWidget *canto_buf_lab;
    GtkWidget *canto_punct;
    GtkWidget *canto_dyn;
    GtkWidget *canto_show_pron;
    GtkWidget *canto_esc;
    GtkWidget *canto_shift;
    GtkWidget *canto_cursor;

    GtkWidget *phonetic_seg[3];
    GtkWidget *py_pane;
    GtkWidget *sm_pane;
    GtkWidget *tm_pane;
    int phonetic_subtab;
    GtkWidget *pinyin_space;
    GtkWidget *pinyin_sel;
    GtkWidget *pinyin_punct;
    GtkWidget *pinyin_charset;
    GtkWidget *pinyin_tones;
    GtkWidget *pinyin_dyn;
    GtkWidget *pinyin_esc;
    GtkWidget *pinyin_shift;
    GtkWidget *smart_layout;
    GtkWidget *trad_layout;
    GtkWidget *smart_sel;
    GtkWidget *trad_sel;
    GtkWidget *smart_buf;
    GtkWidget *smart_buf_lab;
    GtkWidget *smart_space;
    GtkWidget *smart_esc;
    GtkWidget *smart_shift;
    GtkWidget *smart_cursor;
    GtkWidget *bpmf_corr;
    GtkWidget *trad_unicode;

    GtkWidget *horiz_v;
    GtkWidget *horiz_h;
    GtkWidget *notes_btn;
    char release_url[512];
    GtkWidget *phrase_status;
    GtkWidget *phrase_empty_banner;
    GtkWidget *tab_bar;
    GtkWidget *tab_btns[PREFS_TAB_COUNT];
    GtkWidget *tab_labels[PREFS_TAB_COUNT];
    int tab_syncing;

    char (*generic_ids)[128];
    char (*generic_names)[128];
    int *generic_builtin;
    int generic_count;
    int generic_cap;
    int generic_sel;
    GtkWidget *generic_list;
    GtkWidget *generic_rm;
    GtkWidget *tables_builtin_note;
    GtkWidget *generic_error;
    GtkWidget *gen_title;
    GtkWidget *bm_pane;
    GtkWidget *cin_pane;
    GtkWidget *gen_max_row;
    GtkWidget *gen_max;
    GtkWidget *gen_max_lab;
    GtkWidget *gen_punct;
    GtkWidget *gen_charset_row;
    GtkWidget *gen_charset;
    GtkWidget *gen_compose_live;
    GtkWidget *gen_compose_space;
    GtkWidget *gen_commit;
    GtkWidget *gen_dyn;
    GtkWidget *gen_clear;
    GtkWidget *gen_space;
    GtkWidget *gen_shift;
    GtkWidget *gen_cj_wild;
    GtkWidget *gen_wild_frame;
    GtkWidget *gen_one;
    GtkWidget *gen_more;
    GtkWidget *gen_uiojkl;
    GtkWidget *gen_numpad;
    GtkWidget *stroke_box;
    GtkWidget *stroke_frame;
    GtkWidget *stroke_note;

    GtkWidget *horiz;
    GtkWidget *theme;
    GtkWidget *font_size;
    GtkWidget *font_size_lab;
    GtkWidget *hi_preset;
    GtkWidget *bg_preset;
    GtkWidget *fg_preset;
    GtkWidget *hi_color;
    GtkWidget *bg_color;
    GtkWidget *fg_color;
    GtkWidget *show_bar;
    GtkWidget *trans_bar;
    GtkWidget *float_buf;
    GtkWidget *follow_cursor;
    GtkWidget *notify;
    GtkWidget *sound;
    GtkWidget *preview;
    GtkWidget *preview_area;

    GtkWidget *phrase_list;
    GtkWidget *phrase_filter;
    GtkWidget *phrase_text;
    GtkWidget *phrase_reading;
    GtkWidget *phrase_mode;
    GtkWidget *phrase_add;
    GtkWidget *phrase_edit;
    GtkWidget *phrase_del;
    GtkWidget *phrase_count;
    GtkWidget *excl_btn;
    GtkWidget *excl_list;
    GtkWidget *hi_btn;
    GtkWidget *bg_btn;
    GtkWidget *fg_btn;
    GtkWidget *sandbox;
    GtkWidget *sandbox_toggle;
    GtkWidget *sandbox_drawer;
    GtkWidget *setup_wizard_btn;
    GtkWidget *open_pad_btn;
    int sandbox_open;
    char sandbox_keep[256];
    GtkWidget *sandbox_apply_bar;
    GtkWidget *sandbox_apply_icon;
    GtkWidget *sandbox_apply_note;
    GtkWidget *sandbox_apply_btn;
    GtkWidget *restore_defaults_btn;
    GtkWidget *applied_label;
    guint applied_timer_id;
    GtkWidget *gen_subtitle;
    GtkWidget *assoc_status;
    GtkWidget *assoc_imp;
    GtkWidget *assoc_rst;
    GtkWidget *assoc_error;
    GtkWidget *download_btn;
    GtkWidget *update_btn;
    GtkWidget *cancel_update_btn;
    GPid update_pid;
    int update_busy;
    int update_kind;
    char update_detail[320];
    char latest_ver[64];
    char pkg_url[512];
    char sums_url[512];
    char asset_name[128];

    SnipCat *snips;
    int snip_count;
    int snip_cap;
    int snip_sel;
    GtkWidget *snip_list;
    GtkWidget *snip_items;
    GtkWidget *snip_name;
    GtkWidget *snip_item;
    GtkWidget *snip_grid;
    GtkWidget *snip_title;
    GtkWidget *snip_del_cat;
    GtkWidget *snip_add_item;
    GtkWidget *snip_del_item;
    GtkWidget *snip_up;
    GtkWidget *snip_down;
    GtkWidget *snip_edit_row;
    GtkWidget *snip_readonly_banner;
    GtkWidget *snip_missing_lexicon_banner;
    int snip_builtin_count;
    char *custom_assoc_text;
    int custom_assoc_heads;
    int custom_assoc_tails;
    int custom_assoc_dirty;
    int custom_assoc_has_file;
    char *custom_en_text;
    int custom_en_words;
    int custom_en_cands;
    int custom_en_dirty;
    int custom_en_has_file;
    int active_tab;
    int ignore_watch;
    char loaded_primary[128];
    char snip_load_err[320];
    int snip_load_failed;
    int snips_dirty;
    GFileMonitor *plist_monitor;
    guint plist_poll_id;
    time_t plist_mtime;
    long plist_mtime_nsec;
    off_t plist_size;
} PrefsApp;

typedef struct {
    int valid;
    char id[128];
    int max_len;
    char punct[64];
    char charset[64];
    int commit_at_max;
    int dyn;
    int clear_on_error;
    int auto_compose;
    int space_first;
    int shift_upper;
    int cj_wild;
    int cj_wild_touched;
    char one[32];
    char more[32];
    int uiojkl;
    int numpad;
} GenericDraft;

static GenericDraft *g_generic_drafts;
static int g_generic_draft_count;
static int g_generic_draft_cap;

static const char *prefs_t(PrefsApp *app, const char *hk, const char *cn, const char *en);
static const char *combo_id(GtkWidget *combo);
static void refresh_preview(PrefsApp *app);

static void refresh_sandbox_apply_bar(PrefsApp *app);
static void on_sandbox_changed(GtkEditable *editable, gpointer data);
static void on_sandbox_preedit(GtkEntry *entry, gchar *preedit, gpointer data);

static TableModuleKind table_module_kind(const char *id) {
    if (!id || !id[0]) return TABLE_KIND_CUSTOM;
    if (!strcmp(id, "BlendedMixed")) return TABLE_KIND_BLENDED;
    if (!strcmp(id, "Generic-NewYale-cin") || !strcmp(id, "Generic-Relaxhk-cin")) return TABLE_KIND_CANTO_CIN;
    if (!strcmp(id, "Generic-cj-cin") || !strcmp(id, "Generic-cj5-hk-cin")) return TABLE_KIND_CANGJIE;
    if (!strcmp(id, "Generic-simplex-cin") || !strcmp(id, "Generic-simplex5-hk-cin")) return TABLE_KIND_QUICK;
    if (!strcmp(id, "Generic-stroke5-cin")) return TABLE_KIND_STROKE5;
    return TABLE_KIND_CUSTOM;
}

static void mark_dirty(PrefsApp *app) {
    if (!app->suppress) {
        app->dirty = 1;
        if (app->apply_btn) {
            gtk_widget_set_sensitive(app->apply_btn, TRUE);
        }
        refresh_sandbox_apply_bar(app);
    }
}

static void normalize_ui_language(const char *in, char *out, size_t out_len) {
    kk_linux_normalize_ui_lang(in, out, out_len);
}

static const char *prefs_t(PrefsApp *app, const char *hk, const char *cn, const char *en) {
    return kk_linux_pick_ui_lang(app && app->ui_lang_code[0] ? app->ui_lang_code : "zh-HK", hk, cn, en);
}

static void clear_cin_drafts(void) {
    free(g_generic_drafts);
    g_generic_drafts = NULL;
    g_generic_draft_count = 0;
    g_generic_draft_cap = 0;
}

static GenericDraft *generic_draft_for(const char *id, int create) {
    if (!id || !id[0]) return NULL;
    for (int i = 0; i < g_generic_draft_count; i++) {
        if (!strcmp(g_generic_drafts[i].id, id)) return &g_generic_drafts[i];
    }
    if (!create) return NULL;
    if (g_generic_draft_count >= g_generic_draft_cap) {
        int next = g_generic_draft_cap ? g_generic_draft_cap * 2 : 16;
        GenericDraft *grown = (GenericDraft *)realloc(g_generic_drafts, (size_t)next * sizeof(GenericDraft));
        if (!grown) return NULL;
        g_generic_drafts = grown;
        g_generic_draft_cap = next;
    }
    GenericDraft *d = &g_generic_drafts[g_generic_draft_count++];
    memset(d, 0, sizeof(*d));
    snprintf(d->id, sizeof(d->id), "%s", id);
    return d;
}

static void commit_generic_pane(PrefsApp *app) {
    if (!app || app->generic_sel < 0 || app->generic_sel >= app->generic_count) return;
    const char *id = app->generic_ids[app->generic_sel];
    TableModuleKind kind = table_module_kind(id);
    if (kind == TABLE_KIND_BLENDED || !app->gen_punct) return;
    GenericDraft *d = generic_draft_for(id, 1);
    if (!d) return;
    d->valid = 1;
    if (app->gen_max) d->max_len = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->gen_max));
    snprintf(d->punct, sizeof(d->punct), "%s", combo_id(app->gen_punct));
    if (app->gen_charset) snprintf(d->charset, sizeof(d->charset), "%s", combo_id(app->gen_charset));
    d->commit_at_max = app->gen_commit && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_commit));
    d->dyn = app->gen_dyn && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_dyn));
    d->clear_on_error = app->gen_clear && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_clear));
    d->auto_compose = app->gen_compose_live && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_compose_live));
    d->space_first = app->gen_space && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_space));
    d->shift_upper = app->gen_shift && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_shift));
    d->cj_wild = app->gen_cj_wild && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_cj_wild));
    if (app->gen_one) snprintf(d->one, sizeof(d->one), "%s", gtk_entry_get_text(GTK_ENTRY(app->gen_one)));
    if (app->gen_more) snprintf(d->more, sizeof(d->more), "%s", gtk_entry_get_text(GTK_ENTRY(app->gen_more)));
    d->uiojkl = app->gen_uiojkl && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_uiojkl));
    d->numpad = app->gen_numpad && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_numpad));
}

static int write_generic_draft(PrefsApp *app, const GenericDraft *d, char *failed_out, size_t failed_len) {
    if (!d || !d->valid) return 1;
    TableModuleKind kind = table_module_kind(d->id);
    if (kind == TABLE_KIND_BLENDED) return 1;
    KkPlist *gp = kk_linux_plist_open(&app->sess, d->id);
    if (!gp) {
        if (failed_out && failed_len && !failed_out[0]) snprintf(failed_out, failed_len, "%s", d->id);
        return 0;
    }
    /* Lossless per-TableModuleKind save: only write keys owned by this table kind. */
    kk_linux_plist_set(gp, "UseOverrideTable", d->punct);
    kk_linux_plist_set_bool(gp, "UseDynamicFrequency", d->dyn);
    kk_linux_plist_set_bool(gp, "ClearReadingBufferAtCompositionError", d->clear_on_error);
    kk_linux_plist_set_bool(gp, "ComposeWhileTyping", d->auto_compose);
    kk_linux_plist_set_bool(gp, "ShiftKeyAlwaysCommitUppercaseCharacters", d->shift_upper);
    if (kind == TABLE_KIND_CANGJIE || kind == TABLE_KIND_QUICK) {
        kk_linux_plist_set(gp, "UseCharactersSupportedByEncoding", d->charset);
    }
    if (kind == TABLE_KIND_CANGJIE || kind == TABLE_KIND_CUSTOM) {
        kk_linux_plist_set_bool(gp, "ShouldCommitAtMaximumRadicalLength", d->commit_at_max);
    }
    if (kind == TABLE_KIND_CANGJIE) {
        if (d->cj_wild_touched) {
            kk_linux_plist_set(gp, "MatchOneChar", d->cj_wild ? "?" : "");
            kk_linux_plist_set(gp, "MatchZeroOrMoreChar", d->cj_wild ? "*" : "");
        }
    } else if (kind == TABLE_KIND_CUSTOM) {
        char num[16];
        snprintf(num, sizeof(num), "%d", d->max_len > 0 ? d->max_len : 20);
        kk_linux_plist_set(gp, "MaximumRadicalLength", num);
        kk_linux_plist_set(gp, "MatchOneChar", d->one);
        kk_linux_plist_set(gp, "MatchZeroOrMoreChar", d->more);
    }
    if (kind != TABLE_KIND_CANGJIE) {
        kk_linux_plist_set_bool(gp, "UseSpaceAsFirstCandidateSelectionKey", d->space_first);
    }
    if (kind == TABLE_KIND_STROKE5) {
        kk_linux_plist_set_bool(gp, "UseUiojklStrokeKeys", d->uiojkl);
        kk_linux_plist_set_bool(gp, "UseNumpadStrokeKeys", d->numpad);
    }
    int ok = kk_linux_plist_write(gp);
    kk_linux_plist_close(gp);
    if (!ok && failed_out && failed_len && !failed_out[0]) {
        snprintf(failed_out, failed_len, "%s", d->id);
    }
    return ok ? 1 : 0;
}

static void refresh_stepper_labels(PrefsApp *app);

static void on_stepper_changed(GtkWidget *w, gpointer data) {
    (void)w;
    PrefsApp *app = (PrefsApp *)data;
    refresh_stepper_labels(app);
    mark_dirty(app);
}

static void on_any_changed(GtkWidget *w, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    (void)w;
    if (!app || app->suppress) return;
    if (app->preview_area) refresh_preview(app);
    mark_dirty(app);
}

static GtkWidget *labeled_row(GtkWidget *grid, int row, const char *label, GtkWidget *ctrl) {
    GtkWidget *lab = gtk_label_new(label);
    gtk_widget_set_halign(lab, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), lab, 0, row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), ctrl, 1, row, 1, 1);
    return ctrl;
}

static GtkWidget *labeled_row_lab(GtkWidget *grid, int row, const char *label, GtkWidget *ctrl, GtkWidget **out_lab) {
    GtkWidget *lab = gtk_label_new(label);
    gtk_widget_set_halign(lab, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), lab, 0, row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), ctrl, 1, row, 1, 1);
    if (out_lab) *out_lab = lab;
    return ctrl;
}

static void set_prefs_error(PrefsApp *app, const char *text) {
    if (!app) return;
    if (app->error) gtk_label_set_text(GTK_LABEL(app->error), text ? text : "");
    if (app->error_banner) {
        if (text && text[0]) gtk_widget_show_all(app->error_banner);
        else gtk_widget_hide(app->error_banner);
    }
}

static int compare_semver(const char *a, const char *b) {
    int pa[4] = {0}, pb[4] = {0};
    if (a) {
        while (*a == 'v' || *a == 'V' || *a == ' ') a++;
        sscanf(a, "%d.%d.%d.%d", &pa[0], &pa[1], &pa[2], &pa[3]);
    }
    if (b) {
        while (*b == 'v' || *b == 'V' || *b == ' ') b++;
        sscanf(b, "%d.%d.%d.%d", &pb[0], &pb[1], &pb[2], &pb[3]);
    }
    for (int i = 0; i < 4; i++) {
        if (pa[i] < pb[i]) return -1;
        if (pa[i] > pb[i]) return 1;
    }
    return 0;
}

static void refresh_stepper_labels(PrefsApp *app) {
    char text[96];
    if (app->canto_buf_lab && app->canto_buf) {
        snprintf(text, sizeof(text), "%s %d",
                 prefs_t(app, "組字緩衝區長度：", "组字缓冲区长度：", "Composing Buffer Size:"),
                 gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->canto_buf)));
        gtk_label_set_text(GTK_LABEL(app->canto_buf_lab), text);
    }
    if (app->smart_buf_lab && app->smart_buf) {
        snprintf(text, sizeof(text), "%s %d",
                 prefs_t(app, "組字緩衝區長度：", "组字缓冲区长度：", "Composing Buffer Size:"),
                 gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->smart_buf)));
        gtk_label_set_text(GTK_LABEL(app->smart_buf_lab), text);
    }
    if (app->gen_max_lab && app->gen_max) {
        snprintf(text, sizeof(text), "%s %d",
                 prefs_t(app, "最大字根長度：", "最大字根长度：", "Maximum Radical Length:"),
                 gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->gen_max)));
        gtk_label_set_text(GTK_LABEL(app->gen_max_lab), text);
    }
    if (app->font_size_lab && app->font_size) {
        snprintf(text, sizeof(text), "%s %d pt",
                 prefs_t(app, "候選字體大小：", "候选字体大小：", "Candidate Font Size:"),
                 gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->font_size)));
        gtk_label_set_text(GTK_LABEL(app->font_size_lab), text);
    }
}

static void mac_stepper(GtkWidget *spin) {
    gtk_widget_set_no_show_all(spin, TRUE);
    gtk_widget_hide(spin);
}

static void on_stepper_minus(GtkButton *button, gpointer data) {
    (void)button;
    gtk_spin_button_spin(GTK_SPIN_BUTTON(data), GTK_SPIN_STEP_BACKWARD, 1);
}

static void on_stepper_plus(GtkButton *button, gpointer data) {
    (void)button;
    gtk_spin_button_spin(GTK_SPIN_BUTTON(data), GTK_SPIN_STEP_FORWARD, 1);
}

static GtkWidget *stepper_box(GtkWidget *spin) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    GtkWidget *minus = gtk_button_new_with_label("−");
    GtkWidget *plus = gtk_button_new_with_label("+");
    gtk_widget_set_halign(box, GTK_ALIGN_START);
    gtk_widget_set_size_request(minus, 32, -1);
    gtk_widget_set_size_request(plus, 32, -1);
    g_signal_connect(minus, "clicked", G_CALLBACK(on_stepper_minus), spin);
    g_signal_connect(plus, "clicked", G_CALLBACK(on_stepper_plus), spin);
    gtk_box_pack_start(GTK_BOX(box), spin, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), minus, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), plus, FALSE, FALSE, 0);
    return box;
}

static GtkWidget *check(const char *label, gpointer app) {
    GtkWidget *w = gtk_check_button_new_with_label(label);
    g_signal_connect(w, "toggled", G_CALLBACK(on_any_changed), app);
    return w;
}

static GtkWidget *entry(gpointer app) {
    GtkWidget *w = gtk_entry_new();
    g_signal_connect(w, "changed", G_CALLBACK(on_any_changed), app);
    return w;
}

/* Shared KeyKey layout keeps these fields at a fixed width.
 * GtkEntry ignores a pixel size request when width-chars is 1, so an empty
 * hex field collapses to a sliver. Size the entry in characters that fit
 * the locked frame, and keep the pixel lock on both the entry and its box. */
static void lock_field_width(GtkWidget *w, int width) {
    char name[32];
    if (!w) return;
    snprintf(name, sizeof(name), "kk-w%d", width);
    gtk_widget_set_name(w, name);
    gtk_widget_set_size_request(w, width, -1);
    gtk_widget_set_hexpand(w, FALSE);
    gtk_widget_set_halign(w, GTK_ALIGN_FILL);
    if (GTK_IS_ENTRY(w)) {
        int chars = 2;
        if (width >= 340) chars = 28;
        else if (width >= 240) chars = 20;
        else if (width >= 160) chars = 12;
        else if (width >= 96) chars = 8;
        gtk_entry_set_width_chars(GTK_ENTRY(w), chars);
        gtk_entry_set_max_width_chars(GTK_ENTRY(w), -1);
        gtk_widget_set_size_request(w, width, -1);
    }
}

static GtkWidget *lock_field_box(GtkWidget *child, int width) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    char name[32];
    snprintf(name, sizeof(name), "kk-w%d", width);
    gtk_widget_set_name(box, name);
    gtk_widget_set_size_request(box, width, -1);
    gtk_widget_set_hexpand(box, FALSE);
    gtk_widget_set_halign(box, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(box), child, TRUE, TRUE, 0);
    return box;
}

/* KeyKey selected-table and snippet titles use .font(.headline). */
static void prefs_headline(GtkWidget *lab) {
    PangoAttrList *attrs;
    if (!lab) return;
    attrs = pango_attr_list_new();
    pango_attr_list_insert(attrs, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    gtk_label_set_attributes(GTK_LABEL(lab), attrs);
    pango_attr_list_unref(attrs);
}

/* Preferences tabs use 16 pt icons. */
static void tab_icon_set_color(GtkWidget *widget, cairo_t *cr) {
    GtkWidget *host = widget;
    while (host && !GTK_IS_BUTTON(host)) {
        host = gtk_widget_get_parent(host);
    }
    /* KeyKey selected tabs keep primary label color; WhiteSur paints checked buttons white. */
    GtkStyleContext *ctx = gtk_widget_get_style_context(host ? host : widget);
    GdkRGBA color;
    GtkStateFlags flags = gtk_widget_get_state_flags(host ? host : widget);
    flags &= ~(GTK_STATE_FLAG_CHECKED | GTK_STATE_FLAG_ACTIVE | GTK_STATE_FLAG_SELECTED);
    gtk_style_context_get_color(ctx, flags, &color);
    cairo_set_source_rgba(cr, color.red, color.green, color.blue, color.alpha);
}

static void tab_icon_glyph(cairo_t *cr, const char *text, double cx, double cy, const char *font_desc) {
    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *font = pango_font_description_from_string(font_desc);
    int tw = 0, th = 0;
    pango_layout_set_font_description(layout, font);
    pango_layout_set_text(layout, text, -1);
    pango_layout_get_pixel_size(layout, &tw, &th);
    cairo_move_to(cr, cx - tw * 0.5, cy - th * 0.5);
    pango_cairo_show_layout(cr, layout);
    pango_font_description_free(font);
    g_object_unref(layout);
}

static void tab_icon_round_rect(cairo_t *cr, double x, double y, double w, double h, double r) {
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -1.5708, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, 1.5708);
    cairo_arc(cr, x + r, y + h - r, r, 1.5708, 3.1416);
    cairo_arc(cr, x + r, y + r, r, 3.1416, 4.7124);
    cairo_close_path(cr);
}

static gboolean on_tab_icon_draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
    int kind = GPOINTER_TO_INT(data);
    GtkAllocation alloc;
    double cx, cy;
    gtk_widget_get_allocation(widget, &alloc);
    cx = alloc.width * 0.5;
    cy = alloc.height * 0.5;
    tab_icon_set_color(widget, cr);
    cairo_set_line_width(cr, 1.55);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    switch (kind) {
    case 0: /* gearshape */
        cairo_arc(cr, cx, cy, 2.7, 0, 6.2832);
        cairo_stroke(cr);
        for (int i = 0; i < 8; i++) {
            double a = i * 0.785398;
            double c = cos(a), s = sin(a);
            cairo_move_to(cr, cx + 4.0 * c, cy + 4.0 * s);
            cairo_line_to(cr, cx + 6.6 * c, cy + 6.6 * s);
        }
        cairo_set_line_width(cr, 2.1);
        cairo_stroke(cr);
        cairo_set_line_width(cr, 1.55);
        cairo_arc(cr, cx, cy, 5.0, 0, 6.2832);
        cairo_stroke(cr);
        break;
    case 1: /* character.bubble */
        tab_icon_round_rect(cr, cx - 6.6, cy - 6.2, 13.2, 9.8, 2.6);
        cairo_stroke(cr);
        cairo_move_to(cr, cx - 2.4, cy + 3.6);
        cairo_line_to(cr, cx - 4.6, cy + 6.6);
        cairo_line_to(cr, cx + 0.6, cy + 3.6);
        cairo_stroke(cr);
        tab_icon_glyph(cr, "文", cx, cy - 1.5, "Sans 8");
        break;
    case 2: /* square.grid.2x2 (Mixed & Tables) */
        tab_icon_round_rect(cr, cx - 6.4, cy - 6.4, 5.4, 5.4, 1.2);
        cairo_stroke(cr);
        tab_icon_round_rect(cr, cx + 1.0, cy - 6.4, 5.4, 5.4, 1.2);
        cairo_stroke(cr);
        tab_icon_round_rect(cr, cx - 6.4, cy + 1.0, 5.4, 5.4, 1.2);
        cairo_stroke(cr);
        tab_icon_round_rect(cr, cx + 1.0, cy + 1.0, 5.4, 5.4, 1.2);
        cairo_stroke(cr);
        break;
    case 3: /* character.phonetic (Pinyin / Phonetic) */
        tab_icon_glyph(cr, "ㄅ", cx, cy, "Sans 13");
        break;
    case 4: /* book (Phrases) */
        cairo_move_to(cr, cx, cy - 5.6);
        cairo_line_to(cr, cx - 6.2, cy - 3.8);
        cairo_line_to(cr, cx - 6.2, cy + 5.6);
        cairo_line_to(cr, cx, cy + 3.8);
        cairo_line_to(cr, cx + 6.2, cy + 5.6);
        cairo_line_to(cr, cx + 6.2, cy - 3.8);
        cairo_close_path(cr);
        cairo_stroke(cr);
        cairo_move_to(cr, cx, cy - 5.6);
        cairo_line_to(cr, cx, cy + 3.8);
        cairo_stroke(cr);
        break;
    case 5: /* face.smiling (Snippets) */
        cairo_arc(cr, cx, cy, 6.4, 0, 6.2832);
        cairo_stroke(cr);
        cairo_arc(cr, cx - 2.3, cy - 1.5, 0.85, 0, 6.2832);
        cairo_fill(cr);
        cairo_arc(cr, cx + 2.3, cy - 1.5, 0.85, 0, 6.2832);
        cairo_fill(cr);
        cairo_arc(cr, cx, cy + 0.5, 3.2, 0.35, 2.79);
        cairo_stroke(cr);
        break;
    case 6: /* paintbrush (Appearance) */
        cairo_move_to(cr, cx - 5.6, cy + 6.0);
        cairo_line_to(cr, cx - 1.4, cy + 1.8);
        cairo_stroke(cr);
        cairo_move_to(cr, cx - 2.2, cy + 2.6);
        cairo_line_to(cr, cx + 3.4, cy - 3.0);
        cairo_set_line_width(cr, 2.0);
        cairo_stroke(cr);
        cairo_set_line_width(cr, 1.55);
        cairo_move_to(cr, cx + 2.0, cy - 6.0);
        cairo_line_to(cr, cx + 6.2, cy - 1.8);
        cairo_line_to(cr, cx + 3.8, cy + 0.6);
        cairo_line_to(cr, cx - 0.4, cy - 3.6);
        cairo_close_path(cr);
        cairo_stroke(cr);
        break;
    case 7: /* info.circle (About) */
        cairo_arc(cr, cx, cy, 6.4, 0, 6.2832);
        cairo_stroke(cr);
        cairo_arc(cr, cx, cy - 2.7, 0.85, 0, 6.2832);
        cairo_fill(cr);
        cairo_move_to(cr, cx, cy - 0.5);
        cairo_line_to(cr, cx, cy + 3.6);
        cairo_stroke(cr);
        break;
    default: {
        const int unreachable = kind;
        (void)unreachable;
        break;
    }
    }
    return FALSE;
}

static GtkWidget *tab_icon(int kind) {
    GtkWidget *area = gtk_drawing_area_new();
    gtk_widget_set_size_request(area, 18, 18);
    gtk_widget_set_halign(area, GTK_ALIGN_CENTER);
    g_signal_connect(area, "draw", G_CALLBACK(on_tab_icon_draw), GINT_TO_POINTER(kind));
    return area;
}

static gboolean on_prefs_scroll_passthrough(GtkWidget *widget, GdkEventScroll *event, gpointer data) {
    (void)data;
    GtkWidget *scroll = gtk_widget_get_ancestor(widget, GTK_TYPE_SCROLLED_WINDOW);
    if (scroll) {
        GtkAdjustment *adj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(scroll));
        if (adj) {
            gdouble step = gtk_adjustment_get_step_increment(adj);
            gdouble value = gtk_adjustment_get_value(adj);
            if (step < 1.0) step = 32.0;
            if (event->direction == GDK_SCROLL_UP) value -= step;
            else if (event->direction == GDK_SCROLL_DOWN) value += step;
            else if (event->direction == GDK_SCROLL_SMOOTH) value += event->delta_y * step;
            gtk_adjustment_set_value(adj, value);
        }
    }
    /* KeyKey pickers keep their value while the Preferences page scrolls. */
    return TRUE;
}

static void prefs_scroll_keeps_value(GtkWidget *widget) {
    gtk_widget_add_events(widget, GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK);
    g_signal_connect(widget, "scroll-event", G_CALLBACK(on_prefs_scroll_passthrough), NULL);
}

static void combo_show_full_label(GtkWidget *combo) {
    GList *cells = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(combo));
    for (GList *it = cells; it; it = it->next) {
        if (GTK_IS_CELL_RENDERER_TEXT(it->data)) {
            /* KeyKey Pickers keep the full option label visible. */
            g_object_set(it->data, "ellipsize", PANGO_ELLIPSIZE_NONE, NULL);
        }
    }
    g_list_free(cells);
}

static GtkWidget *combo(gpointer app) {
    GtkWidget *w = gtk_combo_box_text_new();
    g_signal_connect(w, "changed", G_CALLBACK(on_any_changed), app);
    prefs_scroll_keeps_value(w);
    /* KeyKey Pickers in the Preferences VStack size to their labels. */
    gtk_widget_set_halign(w, GTK_ALIGN_START);
    gtk_widget_set_hexpand(w, FALSE);
    combo_show_full_label(w);
    return w;
}

static void combo_set(GtkWidget *combo, const char *id) {
    if (!gtk_combo_box_set_active_id(GTK_COMBO_BOX(combo), id)) {
        gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0);
    }
}

static const char *combo_id(GtkWidget *combo) {
    const char *id = gtk_combo_box_get_active_id(GTK_COMBO_BOX(combo));
    return id ? id : "";
}

static int is_builtin_generic(const char *id);
static void sort_custom_im_list(const char *user_dir, KkImInfo *ims, int n);

static int refresh_mod_list(PrefsApp *app) {
    KkImInfo *ims = NULL;
    int n = kk_linux_list_ims_all(&app->sess, 1, &ims);
    free(app->mods);
    app->mods = ims;
    app->mod_count = n;
    /* KeyKey Preferences lists custom .cin tables in case-insensitive filename order. */
    sort_custom_im_list(app->sess.user_dir, app->mods, app->mod_count);
    return n;
}

static int reload_mods(PrefsApp *app) {
    int n = refresh_mod_list(app);
    GtkWidget **checks = (GtkWidget **)realloc(app->mod_checks, (size_t)(n > 0 ? n : 1) * sizeof(GtkWidget *));
    if (checks) {
        app->mod_checks = checks;
        for (int i = 0; i < n; i++) app->mod_checks[i] = NULL;
    }
    return n;
}

static int ensure_generic_cap(PrefsApp *app, int need) {
    if (need <= app->generic_cap) return 1;
    int next = app->generic_cap ? app->generic_cap * 2 : 16;
    while (next < need) next *= 2;
    char (*ids)[128] = (char (*)[128])realloc(app->generic_ids, (size_t)next * sizeof(*ids));
    char (*names)[128] = (char (*)[128])realloc(app->generic_names, (size_t)next * sizeof(*names));
    int *builtin = (int *)realloc(app->generic_builtin, (size_t)next * sizeof(int));
    if (!ids || !names || !builtin) {
        if (ids) app->generic_ids = ids;
        if (names) app->generic_names = names;
        if (builtin) app->generic_builtin = builtin;
        return 0;
    }
    app->generic_ids = ids;
    app->generic_names = names;
    app->generic_builtin = builtin;
    app->generic_cap = next;
    return 1;
}

static void prefs_localize_mod_names(PrefsApp *app) {
    for (int i = 0; i < app->mod_count; i++) {
        kk_linux_prefs_im_name(&app->sess, app->mods[i].identifier, app->mods[i].localized_name,
                               app->ui_lang_code,
                               app->mods[i].localized_name, sizeof(app->mods[i].localized_name));
        if (app->mod_checks[i]) {
            gtk_button_set_label(GTK_BUTTON(app->mod_checks[i]), app->mods[i].localized_name);
        }
    }
}

static void refresh_primary_combo(PrefsApp *app);
static void on_mod_toggled(GtkToggleButton *btn, gpointer data);

static void enable_general_module(PrefsApp *app, const char *identifier) {
    if (!app || !identifier || !identifier[0]) return;
    for (int i = 0; i < app->mod_count; i++) {
        if (!strcasecmp(app->mods[i].identifier, identifier) && app->mod_checks[i]) {
            int saved = app->suppress;
            app->suppress = 1;
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->mod_checks[i]), TRUE);
            app->suppress = saved;
            refresh_primary_combo(app);
            return;
        }
    }
}

static void refresh_general_modules(PrefsApp *app) {
    char (*prev_ids)[128] = NULL;
    int *prev_on = NULL;
    int prev_n = 0;
    int saved;
    if (!app || !app->mods_box) return;
    prev_n = app->mod_count;
    if (prev_n > 0) {
        prev_ids = (char (*)[128])calloc((size_t)prev_n, 128);
        prev_on = (int *)calloc((size_t)prev_n, sizeof(int));
        if (prev_ids && prev_on) {
            for (int i = 0; i < prev_n; i++) {
                snprintf(prev_ids[i], 128, "%s", app->mods[i].identifier);
                prev_on[i] = app->mod_checks && app->mod_checks[i] &&
                             gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->mod_checks[i]));
            }
        }
    }
    saved = app->suppress;
    app->suppress = 1;
    gtk_container_foreach(GTK_CONTAINER(app->mods_box), (GtkCallback)gtk_widget_destroy, NULL);
    reload_mods(app);
    prefs_localize_mod_names(app);
    for (int i = 0; i < app->mod_count; i++) {
        int enabled = 1;
        int found = 0;
        if (prev_ids && prev_on) {
            for (int j = 0; j < prev_n; j++) {
                if (!strcasecmp(prev_ids[j], app->mods[i].identifier)) {
                    enabled = prev_on[j];
                    found = 1;
                    break;
                }
            }
        }
        if (!found) enabled = !app->mods[i].suppressed;
        app->mod_checks[i] = gtk_check_button_new_with_label(app->mods[i].localized_name);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->mod_checks[i]), enabled);
        g_signal_connect(app->mod_checks[i], "toggled", G_CALLBACK(on_mod_toggled), app);
        gtk_box_pack_start(GTK_BOX(app->mods_box), app->mod_checks[i], FALSE, FALSE, 0);
        gtk_widget_show(app->mod_checks[i]);
    }
    refresh_primary_combo(app);
    app->suppress = saved;
    free(prev_ids);
    free(prev_on);
}

static void refresh_primary_combo(PrefsApp *app) {
    if (!app->primary) return;
    char keep[128];
    int saved = app->suppress;
    snprintf(keep, sizeof(keep), "%s", combo_id(app->primary));
    app->suppress = 1;
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(app->primary));
    const char *first = NULL;
    int keep_ok = 0;
    for (int i = 0; i < app->mod_count; i++) {
        if (app->mod_checks[i] && !gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->mod_checks[i]))) continue;
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->primary), app->mods[i].identifier, app->mods[i].localized_name);
        if (!first) first = app->mods[i].identifier;
        if (keep[0] && !strcmp(keep, app->mods[i].identifier)) keep_ok = 1;
    }
    if (keep_ok) combo_set(app->primary, keep);
    else if (first) combo_set(app->primary, first);
    app->suppress = saved;
}

static void refresh_phrase_mode_label(PrefsApp *app) {
    if (!app->phrase_mode) return;
    char keep[32];
    int saved = app->suppress;
    snprintf(keep, sizeof(keep), "%s", combo_id(app->phrase_mode));
    char canto_label[80];
    const char *scheme = app->canto_scheme ? combo_id(app->canto_scheme) : "NewYale";
    snprintf(canto_label, sizeof(canto_label), prefs_t(app, "粵語 (%s)", "粤语 (%s)", "Cantonese (%s)"),
             scheme && scheme[0] ? scheme : "NewYale");
    app->suppress = 1;
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(app->phrase_mode));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->phrase_mode), "Cantonese", canto_label);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->phrase_mode), "Pinyin", prefs_t(app, "漢語拼音", "汉语拼音", "Hanyu Pinyin"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->phrase_mode), "Phonetic", prefs_t(app, "注音", "注音", "Phonetic"));
    combo_set(app->phrase_mode, keep[0] ? keep : "Cantonese");
    app->suppress = saved;
}

static void apply_default_phrase_mode(PrefsApp *app) {
    if (!app->phrase_mode || !app->primary) return;
    const char *primary = combo_id(app->primary);
    const char *mode = !strcmp(primary, "HanyuPinyin") ? "Pinyin"
        : (!strcmp(primary, "SmartMandarin") || !strcmp(primary, "TraditionalMandarin"))
        ? "Phonetic" : "Cantonese";
    int saved = app->suppress;
    app->suppress = 1;
    combo_set(app->phrase_mode, mode);
    app->suppress = saved;
}

static void on_mod_toggled(GtkToggleButton *btn, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    if (app->suppress) return;
    int enabled_n = 0;
    for (int i = 0; i < app->mod_count; i++) {
        if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->mod_checks[i]))) enabled_n++;
    }
    if (enabled_n < 1) {
        app->suppress = 1;
        gtk_toggle_button_set_active(btn, TRUE);
        app->suppress = 0;
        return;
    }
    {
        char before[128];
        snprintf(before, sizeof(before), "%s", combo_id(app->primary));
        refresh_primary_combo(app);
        if (strcmp(before, combo_id(app->primary))) {
            const char *phrase = app->phrase_text ? gtk_entry_get_text(GTK_ENTRY(app->phrase_text)) : "";
            const char *reading = app->phrase_reading ? gtk_entry_get_text(GTK_ENTRY(app->phrase_reading)) : "";
            if ((!phrase || !phrase[0]) && (!reading || !reading[0])) {
                apply_default_phrase_mode(app);
            }
        }
    }
    mark_dirty(app);
}

static void on_primary_changed(GtkComboBox *box, gpointer data) {
    (void)box;
    PrefsApp *app = (PrefsApp *)data;
    if (app->suppress) return;
    const char *phrase = app->phrase_text ? gtk_entry_get_text(GTK_ENTRY(app->phrase_text)) : "";
    const char *reading = app->phrase_reading ? gtk_entry_get_text(GTK_ENTRY(app->phrase_reading)) : "";
    if ((!phrase || !phrase[0]) && (!reading || !reading[0])) {
        apply_default_phrase_mode(app);
    }
    mark_dirty(app);
}

static void autofill_phrase_reading(PrefsApp *app);

static void on_canto_scheme_changed(GtkComboBox *box, gpointer data) {
    (void)box;
    PrefsApp *app = (PrefsApp *)data;
    if (app->suppress) return;
    refresh_phrase_mode_label(app);
    if (app->phrase_text) autofill_phrase_reading(app);
    mark_dirty(app);
}

static GtkWidget *build_general(PrefsApp *app);
static GtkWidget *build_cantonese(PrefsApp *app);
static GtkWidget *build_tables(PrefsApp *app);
static GtkWidget *build_phonetic(PrefsApp *app);
static GtkWidget *build_appearance(PrefsApp *app);
static GtkWidget *build_phrases(PrefsApp *app);
static GtkWidget *build_snippets(PrefsApp *app);
static GtkWidget *build_about(PrefsApp *app);
static void load_all(PrefsApp *app);
static void refresh_snips(PrefsApp *app);
static void refresh_assoc_status(PrefsApp *app);
static void load_custom_assoc_from_disk(PrefsApp *app);
static int save_custom_assoc_if_dirty(PrefsApp *app);
static void select_generic_from_cin_path(PrefsApp *app, const char *path);
static void set_update_status(PrefsApp *app, const char *text, const char *color);
static void set_update_idle_controls(PrefsApp *app);
static void set_update_busy_controls(PrefsApp *app, int downloading);
static void refresh_update_status_text(PrefsApp *app);
static void on_alpha_toggle_changed(GtkComboBox *box, gpointer data);
static void refresh_alpha_toggle_state(PrefsApp *app);
static void refresh_shortcut_collision_hint(PrefsApp *app);
static void refresh_canto_tone_hint(PrefsApp *app);
static void refresh_blended_summary(PrefsApp *app);
static void on_show_bar_toggled(GtkToggleButton *btn, gpointer data);
static void refresh_trans_bar_sensitivity(PrefsApp *app);
static void select_phonetic_subtab(PrefsApp *app, int idx);
static void on_phonetic_seg_toggled(GtkToggleButton *btn, gpointer data);
static void on_apply(GtkButton *b, gpointer data);
static void show_applied_pulse(PrefsApp *app);
static void apply_factory_defaults_in_memory(PrefsApp *app);
static void on_restore_defaults(GtkButton *b, gpointer data);
static void on_sandbox_drawer_toggle(GtkToggleButton *btn, gpointer data);
static gboolean on_about_emblem(GtkWidget *widget, cairo_t *cr, gpointer data);
static void on_tab_clicked(GtkButton *btn, gpointer data);
static void on_notebook_switch(GtkNotebook *nb, GtkWidget *page, guint index, gpointer data);
static GtkWidget *build_tab_bar(PrefsApp *app);
static void on_excl_restore(GtkButton *b, gpointer data);
static void on_excl_manage(GtkButton *b, gpointer data);
static void on_phrase_row(GtkTreeView *tv, GtkTreePath *path, GtkTreeViewColumn *col, gpointer data);
static GtkWidget *scrolled(GtkWidget *child);
static GtkWidget *bordered_list(GtkWidget *child);
static gboolean reveal_pref_lists(gpointer data);
static void on_assoc_mode_changed(GtkComboBox *box, gpointer data);
static void refresh_english_status(PrefsApp *app);
static void set_assoc_error(PrefsApp *app, const char *text);
static void set_english_error(PrefsApp *app, const char *text);
static void show_child_recursive_cb(GtkWidget *child, gpointer data) {
    (void)data;
    gtk_widget_show_all(child);
}

static void show_no_show_all_pane(GtkWidget *pane) {
    if (!pane) return;
    if (GTK_IS_CONTAINER(pane)) {
        gtk_container_foreach(GTK_CONTAINER(pane), show_child_recursive_cb, NULL);
    }
    gtk_widget_show(pane);
}

static void sync_generic_stroke_visibility(PrefsApp *app);
static void set_phrase_status(PrefsApp *app, const char *text);
static void ensure_combo_id(PrefsApp *app, GtkWidget *combo, const char *id, const char *kind);
static void fill_reverse_combo(PrefsApp *app);
static void load_color(PrefsApp *app, GtkWidget *preset, GtkWidget *entry, const char *value);
static void sync_color_preset(PrefsApp *app, GtkWidget *preset, const char *value);
static void fill_preview_appearance(PrefsApp *app, KkAppearance *out);
static void apply_color_button(PrefsApp *app, GtkWidget *btn, const char *value);
static void refresh_generic_list(PrefsApp *app);
static void load_generic_pane(PrefsApp *app);
static void refresh_phrases(PrefsApp *app);
static void refresh_primary_combo(PrefsApp *app);
static void prefs_localize_mod_names(PrefsApp *app);
static void refresh_phrase_mode_label(PrefsApp *app);
static int selected_snip_item(PrefsApp *app);

typedef struct {
    int dirty;
    int generic_sel;
    int phonetic_subtab;
    int sandbox_open;
    int *mod_on;
    char primary[128];
    char initial_mode[32];
    int simplified, assoc, assoc_space_pages, enable_english, bpmf, commit_raw_ascii, shift_space_full_width, ctrl_backslash;
    char alpha_toggle[16];
    char assoc_mode[32], blended_cj_gen[8], blended_space[8], reverse[160], simp_key[8], repeat_key[8], one_key[8];
    char canto_scheme[32], canto_space[8], canto_sel[64], canto_punct[64];
    int canto_fuzzy, canto_init, canto_mixed, canto_tones, canto_buf, canto_dyn, canto_show_pron, canto_esc, canto_shift, canto_cursor;
    char pinyin_space[8], pinyin_sel[64], pinyin_punct[64], pinyin_charset[64];
    int pinyin_tones, pinyin_dyn, pinyin_esc, pinyin_shift;
    char smart_layout[32], trad_layout[32], smart_sel[64], trad_sel[64];
    int smart_buf, smart_space, smart_esc, smart_shift, smart_cursor, trad_unicode;
    char horiz[16], theme[32], hi[32], bg[32], fg[32];
    int font_size, show_bar, trans_bar, float_buf, follow_cursor, notify, sound;
    char phrase_mode[32], phrase_filter[160], phrase_text[160], phrase_reading[160];
    char sandbox[256], update_status[512];
    char snip_name[160], snip_item[256];
    int snip_sel, snip_item_sel;
    int update_busy, download_ready, notes_ready;
    char update_color[16];
} LivePrefs;

static void restore_update_controls(PrefsApp *app, const LivePrefs *live);

static void stash_live_prefs(PrefsApp *app, LivePrefs *live) {
    memset(live, 0, sizeof(*live));
    live->dirty = app->dirty;
    live->generic_sel = app->generic_sel;
    live->phonetic_subtab = app->phonetic_subtab;
    live->sandbox_open = app->sandbox_open;
    live->mod_on = (int *)calloc((size_t)(app->mod_count > 0 ? app->mod_count : 1), sizeof(int));
    for (int i = 0; i < app->mod_count; i++) {
        if (live->mod_on && app->mod_checks && app->mod_checks[i]) {
            live->mod_on[i] = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->mod_checks[i]));
        }
    }
    snprintf(live->primary, sizeof(live->primary), "%s", combo_id(app->primary));
    snprintf(live->initial_mode, sizeof(live->initial_mode), "%s", combo_id(app->initial_mode));
    live->simplified = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->simplified));
    live->assoc = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->assoc));
    live->assoc_space_pages = app->assoc_space_pages && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->assoc_space_pages));
    live->enable_english = app->enable_english && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->enable_english));
    live->bpmf = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->bpmf_corr));
    snprintf(live->alpha_toggle, sizeof(live->alpha_toggle), "%s", app->alpha_toggle ? combo_id(app->alpha_toggle) : "");
    live->commit_raw_ascii = app->commit_raw_ascii && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->commit_raw_ascii));
    live->shift_space_full_width = app->shift_space_full_width && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->shift_space_full_width));
    live->ctrl_backslash = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->ctrl_backslash));
    snprintf(live->assoc_mode, sizeof(live->assoc_mode), "%s", combo_id(app->assoc_mode));
    snprintf(live->blended_cj_gen, sizeof(live->blended_cj_gen), "%s",
             app->blended_cj_gen ? combo_id(app->blended_cj_gen) : "3");
    snprintf(live->blended_space, sizeof(live->blended_space), "%s",
             app->blended_space ? combo_id(app->blended_space) : "0");
    snprintf(live->reverse, sizeof(live->reverse), "%s", combo_id(app->reverse));
    snprintf(live->simp_key, sizeof(live->simp_key), "%s", combo_id(app->simp_key));
    snprintf(live->repeat_key, sizeof(live->repeat_key), "%s", combo_id(app->repeat_key));
    snprintf(live->one_key, sizeof(live->one_key), "%s", combo_id(app->one_key));
    snprintf(live->canto_scheme, sizeof(live->canto_scheme), "%s", combo_id(app->canto_scheme));
    snprintf(live->canto_space, sizeof(live->canto_space), "%s", combo_id(app->canto_space));
    snprintf(live->canto_sel, sizeof(live->canto_sel), "%s", gtk_entry_get_text(GTK_ENTRY(app->canto_sel)));
    snprintf(live->canto_punct, sizeof(live->canto_punct), "%s", combo_id(app->canto_punct));
    live->canto_fuzzy = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_fuzzy));
    live->canto_init = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_init_abbr));
    live->canto_mixed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_mixed_abbr));
    live->canto_tones = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_tones));
    live->canto_buf = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->canto_buf));
    live->canto_dyn = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_dyn));
    live->canto_show_pron = app->canto_show_pron && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_show_pron));
    live->canto_esc = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_esc));
    live->canto_shift = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_shift));
    live->canto_cursor = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_cursor));
    snprintf(live->pinyin_space, sizeof(live->pinyin_space), "%s", app->pinyin_space ? combo_id(app->pinyin_space) : "0");
    snprintf(live->pinyin_sel, sizeof(live->pinyin_sel), "%s", gtk_entry_get_text(GTK_ENTRY(app->pinyin_sel)));
    snprintf(live->pinyin_punct, sizeof(live->pinyin_punct), "%s", combo_id(app->pinyin_punct));
    snprintf(live->pinyin_charset, sizeof(live->pinyin_charset), "%s", combo_id(app->pinyin_charset));
    live->pinyin_tones = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->pinyin_tones));
    live->pinyin_dyn = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->pinyin_dyn));
    live->pinyin_esc = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->pinyin_esc));
    live->pinyin_shift = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->pinyin_shift));
    snprintf(live->smart_layout, sizeof(live->smart_layout), "%s", combo_id(app->smart_layout));
    snprintf(live->trad_layout, sizeof(live->trad_layout), "%s", combo_id(app->trad_layout));
    snprintf(live->smart_sel, sizeof(live->smart_sel), "%s", gtk_entry_get_text(GTK_ENTRY(app->smart_sel)));
    snprintf(live->trad_sel, sizeof(live->trad_sel), "%s", app->trad_sel ? gtk_entry_get_text(GTK_ENTRY(app->trad_sel)) : "123456789");
    live->smart_buf = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->smart_buf));
    live->smart_space = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->smart_space));
    live->smart_esc = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->smart_esc));
    live->smart_shift = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->smart_shift));
    live->smart_cursor = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->smart_cursor));
    live->trad_unicode = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->trad_unicode));
    snprintf(live->horiz, sizeof(live->horiz), "%s", combo_id(app->horiz));
    snprintf(live->theme, sizeof(live->theme), "%s", combo_id(app->theme));
    snprintf(live->hi, sizeof(live->hi), "%s", gtk_entry_get_text(GTK_ENTRY(app->hi_color)));
    snprintf(live->bg, sizeof(live->bg), "%s", gtk_entry_get_text(GTK_ENTRY(app->bg_color)));
    snprintf(live->fg, sizeof(live->fg), "%s", gtk_entry_get_text(GTK_ENTRY(app->fg_color)));
    live->font_size = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->font_size));
    live->show_bar = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->show_bar));
    live->trans_bar = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->trans_bar));
    live->float_buf = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->float_buf));
    live->follow_cursor = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->follow_cursor));
    live->notify = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->notify));
    live->sound = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->sound));
    if (app->phrase_mode) snprintf(live->phrase_mode, sizeof(live->phrase_mode), "%s", combo_id(app->phrase_mode));
    if (app->phrase_filter) snprintf(live->phrase_filter, sizeof(live->phrase_filter), "%s", gtk_entry_get_text(GTK_ENTRY(app->phrase_filter)));
    if (app->phrase_text) snprintf(live->phrase_text, sizeof(live->phrase_text), "%s", gtk_entry_get_text(GTK_ENTRY(app->phrase_text)));
    if (app->phrase_reading) snprintf(live->phrase_reading, sizeof(live->phrase_reading), "%s", gtk_entry_get_text(GTK_ENTRY(app->phrase_reading)));
    if (app->sandbox) {
        const char *typed = gtk_entry_get_text(GTK_ENTRY(app->sandbox));
        snprintf(live->sandbox, sizeof(live->sandbox), "%s", typed && typed[0] ? typed : app->sandbox_keep);
    }
    if (app->update_status) snprintf(live->update_status, sizeof(live->update_status), "%s", gtk_label_get_text(GTK_LABEL(app->update_status)));
    if (app->snip_name) snprintf(live->snip_name, sizeof(live->snip_name), "%s", gtk_entry_get_text(GTK_ENTRY(app->snip_name)));
    if (app->snip_item) snprintf(live->snip_item, sizeof(live->snip_item), "%s", gtk_entry_get_text(GTK_ENTRY(app->snip_item)));
    live->snip_sel = app->snip_sel;
    live->snip_item_sel = selected_snip_item(app);
    live->update_busy = app->update_busy;
    live->download_ready = app->download_btn && gtk_widget_get_visible(app->download_btn);
    live->notes_ready = app->notes_btn && gtk_widget_get_visible(app->notes_btn);
    if (live->update_status[0]) {
        if (strstr(live->update_status, "失敗") || strstr(live->update_status, "失败") || strstr(live->update_status, "failed")) {
            snprintf(live->update_color, sizeof(live->update_color), "#c0392b");
        } else if (strstr(live->update_status, "發現新版本") || strstr(live->update_status, "发现新版本") || strstr(live->update_status, "New version")) {
            snprintf(live->update_color, sizeof(live->update_color), "#6c3483");
        } else if (strstr(live->update_status, "最新") || strstr(live->update_status, "up to date") || strstr(live->update_status, "SHA-256 OK")) {
            snprintf(live->update_color, sizeof(live->update_color), "#1e8449");
        }
    }
    commit_generic_pane(app);
}

static void restore_live_prefs(PrefsApp *app, const LivePrefs *live) {
    int saved_suppress = app->suppress;
    app->suppress = 1;
    prefs_localize_mod_names(app);
    for (int i = 0; i < app->mod_count; i++) {
        if (app->mod_checks[i] && live->mod_on) {
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->mod_checks[i]), live->mod_on[i]);
        }
    }
    refresh_primary_combo(app);
    combo_set(app->primary, live->primary);
    combo_set(app->initial_mode, live->initial_mode);
    combo_set(app->ui_lang, app->ui_lang_code);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->simplified), live->simplified);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->assoc), live->assoc);
    if (app->assoc_space_pages) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->assoc_space_pages), live->assoc_space_pages);
    if (app->enable_english) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->enable_english), live->enable_english);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->bpmf_corr), live->bpmf);
    if (app->alpha_toggle) combo_set(app->alpha_toggle, live->alpha_toggle);
    if (app->commit_raw_ascii) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->commit_raw_ascii), live->commit_raw_ascii);
    if (app->shift_space_full_width) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->shift_space_full_width), live->shift_space_full_width);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->ctrl_backslash), live->ctrl_backslash);
    combo_set(app->assoc_mode, live->assoc_mode);
    if (app->blended_cj_gen) combo_set(app->blended_cj_gen, !strcmp(live->blended_cj_gen, "5") ? "5" : "3");
    if (app->blended_space) combo_set(app->blended_space, !strcmp(live->blended_space, "1") ? "1" : "0");
    refresh_generic_list(app);
    fill_reverse_combo(app);
    combo_set(app->reverse, live->reverse);
    combo_set(app->simp_key, live->simp_key);
    combo_set(app->repeat_key, live->repeat_key);
    combo_set(app->one_key, live->one_key);
    combo_set(app->canto_scheme, live->canto_scheme);
    combo_set(app->canto_space, live->canto_space);
    gtk_entry_set_text(GTK_ENTRY(app->canto_sel), live->canto_sel);
    ensure_combo_id(app, app->canto_punct, live->canto_punct, "punct");
    combo_set(app->canto_punct, live->canto_punct);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_fuzzy), live->canto_fuzzy);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_init_abbr), live->canto_init);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_mixed_abbr), live->canto_mixed);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_tones), live->canto_tones);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->canto_buf), live->canto_buf);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_dyn), live->canto_dyn);
    if (app->canto_show_pron) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_show_pron), live->canto_show_pron);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_esc), live->canto_esc);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_shift), live->canto_shift);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_cursor), live->canto_cursor);
    if (app->pinyin_space) combo_set(app->pinyin_space, !strcmp(live->pinyin_space, "1") ? "1" : "0");
    gtk_entry_set_text(GTK_ENTRY(app->pinyin_sel), live->pinyin_sel);
    ensure_combo_id(app, app->pinyin_punct, live->pinyin_punct, "punct");
    combo_set(app->pinyin_punct, live->pinyin_punct);
    ensure_combo_id(app, app->pinyin_charset, live->pinyin_charset, "charset");
    combo_set(app->pinyin_charset, live->pinyin_charset);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->pinyin_tones), live->pinyin_tones);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->pinyin_dyn), live->pinyin_dyn);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->pinyin_esc), live->pinyin_esc);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->pinyin_shift), live->pinyin_shift);
    combo_set(app->smart_layout, live->smart_layout);
    combo_set(app->trad_layout, live->trad_layout);
    gtk_entry_set_text(GTK_ENTRY(app->smart_sel), live->smart_sel);
    if (app->trad_sel) gtk_entry_set_text(GTK_ENTRY(app->trad_sel), live->trad_sel);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->smart_buf), live->smart_buf);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->smart_space), live->smart_space);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->smart_esc), live->smart_esc);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->smart_shift), live->smart_shift);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->smart_cursor), live->smart_cursor);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->trad_unicode), live->trad_unicode);
    select_phonetic_subtab(app, live->phonetic_subtab);
    app->generic_sel = live->generic_sel;
    refresh_generic_list(app);
    load_generic_pane(app);
    combo_set(app->horiz, live->horiz);
    if (app->horiz_v && app->horiz_h) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(!strcmp(live->horiz, "horizontal") ? app->horiz_h : app->horiz_v), TRUE);
    }
    combo_set(app->theme, live->theme);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->font_size), live->font_size);
    load_color(app, app->hi_preset, app->hi_color, live->hi);
    load_color(app, app->bg_preset, app->bg_color, live->bg);
    load_color(app, app->fg_preset, app->fg_color, live->fg);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->show_bar), live->show_bar);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->trans_bar), live->trans_bar);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->float_buf), live->float_buf);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->follow_cursor), live->follow_cursor);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->notify), live->notify);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->sound), live->sound);
    if (app->phrase_mode && live->phrase_mode[0]) combo_set(app->phrase_mode, live->phrase_mode);
    if (app->phrase_filter) gtk_entry_set_text(GTK_ENTRY(app->phrase_filter), live->phrase_filter);
    if (app->phrase_text) gtk_entry_set_text(GTK_ENTRY(app->phrase_text), live->phrase_text);
    if (app->phrase_reading) gtk_entry_set_text(GTK_ENTRY(app->phrase_reading), live->phrase_reading);
    app->sandbox_open = live->sandbox_open;
    if (app->sandbox_toggle) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->sandbox_toggle), app->sandbox_open);
    }
    if (app->sandbox_drawer) {
        if (app->sandbox_open) {
            show_no_show_all_pane(app->sandbox_drawer);
        } else {
            gtk_widget_hide(app->sandbox_drawer);
        }
    }
    if (app->sandbox) {
        gtk_entry_set_text(GTK_ENTRY(app->sandbox), live->sandbox);
        snprintf(app->sandbox_keep, sizeof(app->sandbox_keep), "%s", live->sandbox);
    }
    refresh_phrases(app);
    refresh_snips(app);
    refresh_preview(app);
    refresh_stepper_labels(app);
    refresh_assoc_status(app);
    refresh_english_status(app);
    refresh_blended_summary(app);
    refresh_phrase_mode_label(app);
    refresh_alpha_toggle_state(app);
    refresh_shortcut_collision_hint(app);
    refresh_canto_tone_hint(app);
    refresh_trans_bar_sensitivity(app);
    refresh_update_status_text(app);
    restore_update_controls(app, live);
    if (live->snip_sel >= 0) app->snip_sel = live->snip_sel;
    refresh_snips(app);
    if (app->snip_name) gtk_entry_set_text(GTK_ENTRY(app->snip_name), live->snip_name);
    if (app->snip_item) gtk_entry_set_text(GTK_ENTRY(app->snip_item), live->snip_item);
    if (app->snip_items && live->snip_item_sel >= 0) {
        GtkTreePath *path = gtk_tree_path_new_from_indices(live->snip_item_sel, -1);
        gtk_tree_selection_select_path(gtk_tree_view_get_selection(GTK_TREE_VIEW(app->snip_items)), path);
        gtk_tree_path_free(path);
    }
    app->dirty = live->dirty;
    if (app->apply_btn) gtk_widget_set_sensitive(app->apply_btn, live->dirty);
    app->suppress = saved_suppress;
}

static guint g_ui_lang_rebuild_id;

static gboolean rebuild_ui_language(gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    g_ui_lang_rebuild_id = 0;
    if (!app || !app->window) return G_SOURCE_REMOVE;
    LivePrefs live;
    stash_live_prefs(app, &live);
    gtk_window_set_title(GTK_WINDOW(app->window), prefs_t(app, "KeyKey — 偏好設定", "KeyKey — 偏好设置", "KeyKey — Preferences"));
    const char *tabs[PREFS_TAB_COUNT][3] = {
        {"一般", "常规", "General"},
        {"智慧粵語", "智慧粤语", "Smart Cantonese"},
        {"混合與碼表", "混合与码表", "Mixed & Tables"},
        {"拼音／注音", "拼音／注音", "Pinyin / Phonetic"},
        {"個人詞庫", "个人词库", "Phrases"},
        {"符號常用", "符号常用", "Snippets"},
        {"外觀與提示", "外观与提示", "Appearance"},
        {"關於", "关于", "About"}
    };
    for (int i = 0; i < PREFS_TAB_COUNT; i++) {
        GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), i);
        gtk_notebook_set_tab_label(GTK_NOTEBOOK(app->notebook), page,
                                   gtk_label_new(prefs_t(app, tabs[i][0], tabs[i][1], tabs[i][2])));
        if (app->tab_labels[i]) {
            gtk_label_set_text(GTK_LABEL(app->tab_labels[i]), prefs_t(app, tabs[i][0], tabs[i][1], tabs[i][2]));
        }
    }
    if (app->ok_btn) gtk_button_set_label(GTK_BUTTON(app->ok_btn), prefs_t(app, "確定", "确定", "OK"));
    if (app->cancel_btn) gtk_button_set_label(GTK_BUTTON(app->cancel_btn), prefs_t(app, "取消", "取消", "Cancel"));
    if (app->apply_btn) gtk_button_set_label(GTK_BUTTON(app->apply_btn), prefs_t(app, "套用", "应用", "Apply"));
    if (app->restore_defaults_btn) {
        gtk_button_set_label(GTK_BUTTON(app->restore_defaults_btn),
                             prefs_t(app, "還原預設值...", "还原默认值...", "Restore Defaults..."));
    }
    if (app->sandbox_toggle) {
        gtk_button_set_label(GTK_BUTTON(app->sandbox_toggle),
                             app->sandbox_open
                             ? prefs_t(app, "試打區 ▴", "试打区 ▴", "Sandbox ▴")
                             : prefs_t(app, "試打區 ▾", "试打区 ▾", "Sandbox ▾"));
    }
    if (app->setup_wizard_btn) {
        gtk_button_set_label(GTK_BUTTON(app->setup_wizard_btn),
                             prefs_t(app, "設定精靈...", "设置向导...", "Setup Wizard..."));
    }
    if (app->open_pad_btn) {
        gtk_button_set_label(GTK_BUTTON(app->open_pad_btn),
                             prefs_t(app, "獨立試打視窗...", "独立试打窗口...", "Typing Pad..."));
    }
    if (app->sandbox) {
        gtk_entry_set_placeholder_text(GTK_ENTRY(app->sandbox),
                                       prefs_t(app, "在此處直接切換 KeyKey 測試輸入...",
                                               "在此处直接切换 KeyKey 测试输入...",
                                               "Type here with KeyKey to test..."));
    }
    if (app->notebook) {
        int cur = gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook));
        app->suppress = 1;
        while (gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook)) > 0) {
            gtk_notebook_remove_page(GTK_NOTEBOOK(app->notebook), 0);
        }
        if (app->excl_list) {
            g_object_unref(app->excl_list);
            app->excl_list = NULL;
        }
        app->preview_area = NULL;
        app->font_size = NULL;
        gtk_notebook_append_page(GTK_NOTEBOOK(app->notebook), build_general(app), gtk_label_new(prefs_t(app, "一般", "常规", "General")));
        gtk_notebook_append_page(GTK_NOTEBOOK(app->notebook), build_cantonese(app), gtk_label_new(prefs_t(app, "智慧粵語", "智慧粤语", "Smart Cantonese")));
        gtk_notebook_append_page(GTK_NOTEBOOK(app->notebook), build_tables(app), gtk_label_new(prefs_t(app, "混合與碼表", "混合与码表", "Mixed & Tables")));
        gtk_notebook_append_page(GTK_NOTEBOOK(app->notebook), build_phonetic(app), gtk_label_new(prefs_t(app, "拼音／注音", "拼音／注音", "Pinyin / Phonetic")));
        gtk_notebook_append_page(GTK_NOTEBOOK(app->notebook), build_phrases(app), gtk_label_new(prefs_t(app, "個人詞庫", "个人词库", "Phrases")));
        gtk_notebook_append_page(GTK_NOTEBOOK(app->notebook), build_snippets(app), gtk_label_new(prefs_t(app, "符號常用", "符号常用", "Snippets")));
        gtk_notebook_append_page(GTK_NOTEBOOK(app->notebook), build_appearance(app), gtk_label_new(prefs_t(app, "外觀與提示", "外观与提示", "Appearance")));
        gtk_notebook_append_page(GTK_NOTEBOOK(app->notebook), build_about(app), gtk_label_new(prefs_t(app, "關於", "关于", "About")));
        restore_live_prefs(app, &live);
        free(live.mod_on);
        live.mod_on = NULL;
        app->suppress = 1;
        combo_set(app->ui_lang, app->ui_lang_code);
        gtk_notebook_set_current_page(GTK_NOTEBOOK(app->notebook), cur);
        gtk_widget_show_all(app->notebook);
        refresh_snips(app);
        refresh_assoc_status(app);
        refresh_english_status(app);
        refresh_blended_summary(app);
        sync_generic_stroke_visibility(app);
        load_generic_pane(app);
        select_phonetic_subtab(app, app->phonetic_subtab);
        refresh_alpha_toggle_state(app);
        refresh_shortcut_collision_hint(app);
        refresh_canto_tone_hint(app);
        refresh_trans_bar_sensitivity(app);
        refresh_sandbox_apply_bar(app);
        app->suppress = 0;
        app->dirty = live.dirty;
        if (app->apply_btn) gtk_widget_set_sensitive(app->apply_btn, live.dirty);
    }
    mark_dirty(app);
    return G_SOURCE_REMOVE;
}

static void on_ui_lang_changed(GtkComboBox *box, gpointer data) {
    (void)box;
    PrefsApp *app = (PrefsApp *)data;
    if (!app || app->suppress) return;
    normalize_ui_language(combo_id(app->ui_lang), app->ui_lang_code, sizeof(app->ui_lang_code));
    if (!g_ui_lang_rebuild_id) {
        g_ui_lang_rebuild_id = g_idle_add(rebuild_ui_language, app);
    }
}

static void fill_shortcut_combo(PrefsApp *app, GtkWidget *combo) {
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "", prefs_t(app, "停用（預設）", "停用（默认）", "Disabled (Default)"));
    for (char c = 'A'; c <= 'Z'; c++) {
        char id[2] = {c, 0};
        char label[24];
        snprintf(label, sizeof(label), "Ctrl+Alt+%c", c);
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), id, label);
    }
}

static void fill_reverse_combo(PrefsApp *app) {
    if (!app->reverse) return;
    const char *keep = combo_id(app->reverse);
    char keep_copy[128];
    snprintf(keep_copy, sizeof(keep_copy), "%s", keep);
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(app->reverse));
    KkReverseLookupOption *opts = NULL;
    int opt_n = kk_linux_list_reverse_lookups(&app->sess, app->ui_lang_code, &opts);
    for (int i = 0; i < opt_n; i++) {
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->reverse), opts[i].key, opts[i].prefs_label);
    }
    kk_linux_reverse_lookups_free(opts);
    if (keep_copy[0] && !gtk_combo_box_set_active_id(GTK_COMBO_BOX(app->reverse), keep_copy)) {
        char custom[220];
        snprintf(custom, sizeof(custom), "%s: %s", prefs_t(app, "自訂", "自定义", "Custom"), keep_copy);
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->reverse), keep_copy, custom);
    }
    combo_set(app->reverse, keep_copy);
}

static void fill_punct_combo(PrefsApp *app, GtkWidget *combo) {
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "", prefs_t(app, "全形中文標點（預設）", "全角中文标点（默认）", "Full-Width Chinese Punctuation (Default)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "Punctuations-cj-mixedwidth-cin", prefs_t(app, "混合標點（常用中文 + 半形符號）", "混合标点（常用中文 + 半角符号）", "Mixed-Width Punctuation"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "Punctuations-cj-halfwidth-cin", prefs_t(app, "半形英文標點", "半角英文标点", "Half-Width ASCII Punctuation"));
}

static void fill_color_combo(PrefsApp *app, GtkWidget *combo) {
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "", prefs_t(app, "跟隨主題預設", "跟随主题默认", "Theme Default"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "Purple", prefs_t(app, "紫色 (Purple)", "紫色 (Purple)", "Purple"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "Blue", prefs_t(app, "藍色 (Blue)", "蓝色 (Blue)", "Blue"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "Green", prefs_t(app, "綠色 (Green)", "绿色 (Green)", "Green"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "Red", prefs_t(app, "紅色 (Red)", "红色 (Red)", "Red"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "Orange", prefs_t(app, "橙色 (Orange)", "橙色 (Orange)", "Orange"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "Yellow", prefs_t(app, "黃色 (Yellow)", "黄色 (Yellow)", "Yellow"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "Black", prefs_t(app, "黑色 (Black)", "黑色 (Black)", "Black"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "DarkGray", prefs_t(app, "深灰 (DarkGray)", "深灰 (DarkGray)", "Dark Gray"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "LightGray", prefs_t(app, "淺灰 (LightGray)", "浅灰 (LightGray)", "Light Gray"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "White", prefs_t(app, "白色 (White)", "白色 (White)", "White"));
}

static void on_color_preset(GtkComboBox *box, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    if (app->suppress) return;
    GtkWidget *entry = (GtkWidget *)g_object_get_data(G_OBJECT(box), "kk-entry");
    const char *id = gtk_combo_box_get_active_id(box);
    if (entry) gtk_entry_set_text(GTK_ENTRY(entry), id ? id : "");
    GtkWidget *btn = (GtkWidget *)g_object_get_data(G_OBJECT(box), "kk-color");
    apply_color_button(app, btn, id ? id : "");
    mark_dirty(app);
    refresh_preview(app);
}

static void on_color_button(GtkColorButton *btn, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    if (app->suppress) return;
    GtkWidget *entry = (GtkWidget *)g_object_get_data(G_OBJECT(btn), "kk-entry");
    GdkRGBA rgba;
    gtk_color_chooser_get_rgba(GTK_COLOR_CHOOSER(btn), &rgba);
    char hex[16];
    snprintf(hex, sizeof(hex), "#%02X%02X%02X",
             (int)(rgba.red * 255.0 + 0.5),
             (int)(rgba.green * 255.0 + 0.5),
             (int)(rgba.blue * 255.0 + 0.5));
    if (entry) gtk_entry_set_text(GTK_ENTRY(entry), hex);
    GtkWidget *preset = entry ? (GtkWidget *)g_object_get_data(G_OBJECT(entry), "kk-preset") : NULL;
    int saved = app->suppress;
    app->suppress = 1;
    sync_color_preset(app, preset, hex);
    app->suppress = saved;
    mark_dirty(app);
    refresh_preview(app);
}

static void refill_color_combo(PrefsApp *app, GtkWidget *combo) {
    if (!combo) return;
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(combo));
    fill_color_combo(app, combo);
}

static void sync_color_preset(PrefsApp *app, GtkWidget *preset, const char *value) {
    if (!app || !preset) return;
    char norm[16];
    kk_linux_normalize_candidate_color(value, norm, sizeof(norm));
    refill_color_combo(app, preset);
    if (norm[0] && !gtk_combo_box_set_active_id(GTK_COMBO_BOX(preset), norm)) {
        ensure_combo_id(app, preset, norm, "color");
        gtk_combo_box_set_active_id(GTK_COMBO_BOX(preset), norm);
    }
    if (!norm[0] || !gtk_combo_box_get_active_id(GTK_COMBO_BOX(preset)) ||
        strcmp(gtk_combo_box_get_active_id(GTK_COMBO_BOX(preset)), norm)) {
        if (!norm[0]) gtk_combo_box_set_active(GTK_COMBO_BOX(preset), 0);
    }
}

static void apply_color_button(PrefsApp *app, GtkWidget *btn, const char *value) {
    if (!btn) return;
    GdkRGBA rgba = {0.5, 0.5, 0.5, 1.0};
    unsigned r = 0, g = 0, b = 0;
    if (value && value[0] && kk_linux_parse_candidate_color(value, &r, &g, &b)) {
        rgba.red = r / 255.0;
        rgba.green = g / 255.0;
        rgba.blue = b / 255.0;
        rgba.alpha = 1.0;
    } else if (value && value[0] && gdk_rgba_parse(&rgba, value)) {
        /* keep parsed rgba */
    } else if (app) {
        KkAppearance appearance;
        const char *role = "highlight";
        fill_preview_appearance(app, &appearance);
        if (btn == app->bg_btn) {
            role = "background";
            appearance.background_color[0] = 0;
        } else if (btn == app->fg_btn) {
            role = "text";
            appearance.text_color[0] = 0;
        } else {
            appearance.highlight_color[0] = 0;
        }
        kk_ui_palette_rgb(&appearance, role, &r, &g, &b);
        rgba.red = r / 255.0;
        rgba.green = g / 255.0;
        rgba.blue = b / 255.0;
        rgba.alpha = 1.0;
    }
    gtk_color_chooser_set_rgba(GTK_COLOR_CHOOSER(btn), &rgba);
}

static void refresh_default_color_swatches(PrefsApp *app) {
    if (!app) return;
    if (app->hi_btn && app->hi_color && !gtk_entry_get_text(GTK_ENTRY(app->hi_color))[0]) {
        apply_color_button(app, app->hi_btn, "");
    }
    if (app->bg_btn && app->bg_color && !gtk_entry_get_text(GTK_ENTRY(app->bg_color))[0]) {
        apply_color_button(app, app->bg_btn, "");
    }
    if (app->fg_btn && app->fg_color && !gtk_entry_get_text(GTK_ENTRY(app->fg_color))[0]) {
        apply_color_button(app, app->fg_btn, "");
    }
}

static void on_theme_changed(GtkWidget *w, gpointer data) {
    (void)w;
    PrefsApp *app = (PrefsApp *)data;
    if (!app || app->suppress) return;
    refresh_default_color_swatches(app);
    refresh_preview(app);
    mark_dirty(app);
}

static void on_cj_wild_toggled(GtkToggleButton *btn, gpointer data) {
    (void)btn;
    PrefsApp *app = (PrefsApp *)data;
    if (!app || app->suppress) return;
    if (app->generic_sel < 0 || app->generic_sel >= app->generic_count) return;
    const char *id = app->generic_ids[app->generic_sel];
    if (table_module_kind(id) != TABLE_KIND_CANGJIE) return;
    commit_generic_pane(app);
    GenericDraft *d = generic_draft_for(id, 1);
    if (d) d->cj_wild_touched = 1;
}

static void on_color_entry_changed(GtkEditable *editable, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    if (!app || app->suppress) return;
    GtkWidget *preset = (GtkWidget *)g_object_get_data(G_OBJECT(editable), "kk-preset");
    const char *text = gtk_entry_get_text(GTK_ENTRY(editable));
    int saved = app->suppress;
    app->suppress = 1;
    sync_color_preset(app, preset, text);
    if (preset) apply_color_button(app, (GtkWidget *)g_object_get_data(G_OBJECT(preset), "kk-color"), text);
    app->suppress = saved;
    mark_dirty(app);
    refresh_preview(app);
}

static void load_color(PrefsApp *app, GtkWidget *preset, GtkWidget *entry, const char *value) {
    char norm[16];
    kk_linux_normalize_candidate_color(value, norm, sizeof(norm));
    gtk_entry_set_text(GTK_ENTRY(entry), norm);
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), prefs_t(app, "預設", "默认", "Auto"));
    sync_color_preset(app, preset, norm);
    apply_color_button(app, (GtkWidget *)g_object_get_data(G_OBJECT(preset), "kk-color"), norm);
}

static void fill_charset_combo_ex(PrefsApp *app, GtkWidget *combo, const char *default_key) {
    int unicode_default = default_key && !default_key[0];
    int big5_default = default_key && !strcmp(default_key, "BIG-5");
    const char *hkscs = (!unicode_default && !big5_default)
        ? prefs_t(app, "常用字集（Big5 + 香港 HKSCS，隱藏生僻字，預設）", "常用字符集（Big5 + 香港 HKSCS，隐藏生僻字，默认）", "Big5 + Hong Kong HKSCS (Hide Rare Ext-A/B+, Default)")
        : prefs_t(app, "常用字集（Big5 + 香港 HKSCS，隱藏生僻字）", "常用字符集（Big5 + 香港 HKSCS，隐藏生僻字）", "Big5 + Hong Kong HKSCS (Hide Rare Ext-A/B+)");
    const char *all = unicode_default
        ? prefs_t(app, "全部 Unicode 字元（預設）", "全部 Unicode 字符（默认）", "All Unicode Characters (Default)")
        : prefs_t(app, "全部 Unicode 字元", "全部 Unicode 字符", "All Unicode Characters");
    const char *big5 = big5_default
        ? prefs_t(app, "僅傳統 Big5 字集（預設）", "仅传统 Big5 字符集（默认）", "Traditional Big5 Only (Default)")
        : prefs_t(app, "僅傳統 Big5 字集", "仅传统 Big5 字符集", "Traditional Big5 Only");
    if (unicode_default) {
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "", all);
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "BIG5-HKSCS", hkscs);
    } else {
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "BIG5-HKSCS", hkscs);
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "", all);
    }
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "BIG-5", big5);
}

static void fill_charset_combo(PrefsApp *app, GtkWidget *combo) {
    fill_charset_combo_ex(app, combo, "BIG5-HKSCS");
}

static int array_contains(char **vals, int n, const char *want) {
    for (int i = 0; i < n; i++) {
        if (vals[i] && !strcmp(vals[i], want)) return 1;
    }
    return 0;
}

static void snip_free_cat(SnipCat *cat) {
    if (!cat) return;
    for (int i = 0; i < cat->count; i++) free(cat->items[i]);
    free(cat->items);
    cat->items = NULL;
    cat->count = 0;
    cat->cap = 0;
}

static void snip_clear_all(PrefsApp *app) {
    if (!app) return;
    for (int i = 0; i < app->snip_count; i++) snip_free_cat(&app->snips[i]);
    free(app->snips);
    app->snips = NULL;
    app->snip_count = 0;
    app->snip_cap = 0;
}

static SnipCat *snip_append_cat(PrefsApp *app) {
    if (app->snip_count >= app->snip_cap) {
        int next = app->snip_cap ? app->snip_cap * 2 : 16;
        SnipCat *grown = (SnipCat *)realloc(app->snips, (size_t)next * sizeof(SnipCat));
        if (!grown) return NULL;
        app->snips = grown;
        app->snip_cap = next;
    }
    SnipCat *cur = &app->snips[app->snip_count++];
    memset(cur, 0, sizeof(*cur));
    return cur;
}

static int snip_append_item(SnipCat *cat, const char *text) {
    if (!cat) return 0;
    if (cat->count >= cat->cap) {
        int next = cat->cap ? cat->cap * 2 : 16;
        char **grown = (char **)realloc(cat->items, (size_t)next * sizeof(char *));
        if (!grown) return 0;
        cat->items = grown;
        cat->cap = next;
    }
    cat->items[cat->count] = strdup(text ? text : "");
    if (!cat->items[cat->count]) return 0;
    cat->count++;
    return 1;
}

typedef enum {
    SNIP_CTX_ROOT = 0,
    SNIP_CTX_PLIST,
    SNIP_CTX_TOP_DICT,
    SNIP_CTX_CATS_ARRAY,
    SNIP_CTX_CAT_DICT,
    SNIP_CTX_MSGS_ARRAY,
    SNIP_CTX_IGNORED
} SnipXmlCtx;

typedef struct {
    PrefsApp *app;
    SnipXmlCtx *stack;
    int depth;
    int cap;
    char top_key[64];
    char cat_key[64];
    int collecting_text;
    GString *text_buf;
    int has_pending;
    SnipCat pending;
} SnipXmlState;

static SnipXmlCtx snip_xml_top(const SnipXmlState *st) {
    return (st->stack && st->depth > 0) ? st->stack[st->depth - 1] : SNIP_CTX_ROOT;
}

static int snip_xml_push(SnipXmlState *st, SnipXmlCtx ctx, GError **error) {
    enum { SNIP_XML_MAX_DEPTH = 4096 };
    if (st->depth >= SNIP_XML_MAX_DEPTH) {
        g_set_error_literal(error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT,
                            "Plist nesting exceeds maximum depth");
        return 0;
    }
    if (st->depth >= st->cap) {
        int next_cap = st->cap > 0 ? st->cap * 2 : 32;
        if (next_cap > SNIP_XML_MAX_DEPTH) next_cap = SNIP_XML_MAX_DEPTH;
        SnipXmlCtx *grown = (SnipXmlCtx *)realloc(st->stack, (size_t)next_cap * sizeof(SnipXmlCtx));
        if (!grown) {
            g_set_error_literal(error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT,
                                "Out of memory parsing plist");
            return 0;
        }
        st->stack = grown;
        st->cap = next_cap;
    }
    st->stack[st->depth++] = ctx;
    return 1;
}

static void snip_xml_start(GMarkupParseContext *ctx, const gchar *elem,
                           const gchar **attr_names, const gchar **attr_values,
                           gpointer user_data, GError **error) {
    (void)ctx;
    (void)attr_names;
    (void)attr_values;
    SnipXmlState *st = (SnipXmlState *)user_data;
    SnipXmlCtx cur = snip_xml_top(st);
    st->collecting_text = 0;
    g_string_truncate(st->text_buf, 0);

    if (cur == SNIP_CTX_ROOT && !strcmp(elem, "plist")) {
        snip_xml_push(st, SNIP_CTX_PLIST, error);
        return;
    }
    if (cur == SNIP_CTX_PLIST && !strcmp(elem, "dict")) {
        st->top_key[0] = '\0';
        snip_xml_push(st, SNIP_CTX_TOP_DICT, error);
        return;
    }
    if (cur == SNIP_CTX_TOP_DICT) {
        if (!strcmp(elem, "key")) {
            st->collecting_text = 1;
            snip_xml_push(st, SNIP_CTX_IGNORED, error);
            return;
        }
        if (!strcmp(elem, "array") && !strcmp(st->top_key, "CannedMessages")) {
            snip_xml_push(st, SNIP_CTX_CATS_ARRAY, error);
            return;
        }
        snip_xml_push(st, SNIP_CTX_IGNORED, error);
        return;
    }
    if (cur == SNIP_CTX_CATS_ARRAY && !strcmp(elem, "dict")) {
        snip_free_cat(&st->pending);
        memset(&st->pending, 0, sizeof(st->pending));
        st->has_pending = 1;
        st->cat_key[0] = '\0';
        snip_xml_push(st, SNIP_CTX_CAT_DICT, error);
        return;
    }
    if (cur == SNIP_CTX_CAT_DICT) {
        if (!strcmp(elem, "key") || !strcmp(elem, "string")) {
            st->collecting_text = 1;
            snip_xml_push(st, SNIP_CTX_IGNORED, error);
            return;
        }
        if ((!strcmp(elem, "true") || !strcmp(elem, "false")) &&
            (!strcmp(st->cat_key, "IsSymbolButtonList") || !strcmp(st->cat_key, "IsButtonList"))) {
            st->pending.is_button_list = !strcmp(elem, "true") ? 1 : 0;
            st->cat_key[0] = '\0';
            snip_xml_push(st, SNIP_CTX_IGNORED, error);
            return;
        }
        if (!strcmp(elem, "array") &&
            (!strcmp(st->cat_key, "Messages") || !strcmp(st->cat_key, "Buttons"))) {
            snip_xml_push(st, SNIP_CTX_MSGS_ARRAY, error);
            return;
        }
        snip_xml_push(st, SNIP_CTX_IGNORED, error);
        return;
    }
    if (cur == SNIP_CTX_MSGS_ARRAY && !strcmp(elem, "string")) {
        st->collecting_text = 1;
        snip_xml_push(st, SNIP_CTX_IGNORED, error);
        return;
    }
    snip_xml_push(st, SNIP_CTX_IGNORED, error);
}

static void snip_xml_text(GMarkupParseContext *ctx, const gchar *text, gsize text_len,
                          gpointer user_data, GError **error) {
    (void)ctx;
    (void)error;
    SnipXmlState *st = (SnipXmlState *)user_data;
    if (st->collecting_text && text && text_len > 0) {
        g_string_append_len(st->text_buf, text, (gssize)text_len);
    }
}

static void snip_xml_end(GMarkupParseContext *ctx, const gchar *elem,
                         gpointer user_data, GError **error) {
    (void)ctx;
    (void)error;
    SnipXmlState *st = (SnipXmlState *)user_data;
    if (st->depth <= 0) return;
    SnipXmlCtx popped = st->stack[--st->depth];
    SnipXmlCtx parent = snip_xml_top(st);

    if (parent == SNIP_CTX_TOP_DICT && !strcmp(elem, "key")) {
        snprintf(st->top_key, sizeof(st->top_key), "%s", st->text_buf->str);
    } else if (parent == SNIP_CTX_CAT_DICT && !strcmp(elem, "key")) {
        snprintf(st->cat_key, sizeof(st->cat_key), "%s", st->text_buf->str);
    } else if (parent == SNIP_CTX_CAT_DICT && !strcmp(elem, "string") && st->has_pending) {
        if (!strcmp(st->cat_key, "Name")) {
            snprintf(st->pending.name, sizeof(st->pending.name), "%s", st->text_buf->str);
        } else if (!strcmp(st->cat_key, "IsSymbolButtonList") || !strcmp(st->cat_key, "IsButtonList")) {
            st->pending.is_button_list = (!strcasecmp(st->text_buf->str, "true") ||
                                          !strcmp(st->text_buf->str, "1")) ? 1 : 0;
        }
        st->cat_key[0] = '\0';
    } else if (parent == SNIP_CTX_MSGS_ARRAY && !strcmp(elem, "string") && st->has_pending) {
        snip_append_item(&st->pending, st->text_buf->str);
    } else if (popped == SNIP_CTX_MSGS_ARRAY && parent == SNIP_CTX_CAT_DICT) {
        st->cat_key[0] = '\0';
    } else if (popped == SNIP_CTX_CAT_DICT && st->has_pending) {
        if (st->pending.name[0]) {
            SnipCat *dst = snip_append_cat(st->app);
            if (dst) {
                *dst = st->pending;
                dst->is_builtin = 0;
                memset(&st->pending, 0, sizeof(st->pending));
            } else {
                snip_free_cat(&st->pending);
            }
        } else {
            snip_free_cat(&st->pending);
        }
        st->has_pending = 0;
    }
    st->collecting_text = 0;
    g_string_truncate(st->text_buf, 0);
}

static int parse_user_snips_xml(PrefsApp *app, const char *raw, gsize len, char *err_out, size_t err_len) {
    if (err_out && err_len) err_out[0] = '\0';
    if (!app || !raw) return 0;
    if (len >= 3 && (unsigned char)raw[0] == 0xEF && (unsigned char)raw[1] == 0xBB && (unsigned char)raw[2] == 0xBF) {
        raw += 3;
        len -= 3;
    }
    int base_count = app->snip_count;
    SnipXmlState st;
    memset(&st, 0, sizeof(st));
    st.app = app;
    st.text_buf = g_string_sized_new(128);
    static const GMarkupParser parser = {
        snip_xml_start,
        snip_xml_end,
        snip_xml_text,
        NULL,
        NULL
    };
    GMarkupParseContext *ctx = g_markup_parse_context_new(&parser, G_MARKUP_TREAT_CDATA_AS_TEXT, &st, NULL);
    GError *gerr = NULL;
    gboolean ok = g_markup_parse_context_parse(ctx, raw, (gssize)len, &gerr) &&
                  g_markup_parse_context_end_parse(ctx, &gerr);
    if (!ok) {
        while (app->snip_count > base_count) {
            app->snip_count--;
            snip_free_cat(&app->snips[app->snip_count]);
            memset(&app->snips[app->snip_count], 0, sizeof(SnipCat));
        }
        if (err_out && err_len) {
            snprintf(err_out, err_len, "%s", (gerr && gerr->message) ? gerr->message : "Invalid XML");
        }
        if (gerr) g_error_free(gerr);
    }
    g_markup_parse_context_free(ctx);
    free(st.stack);
    snip_free_cat(&st.pending);
    g_string_free(st.text_buf, TRUE);
    return ok ? 0 : -1;
}

static void load_snips(PrefsApp *app) {
    snip_clear_all(app);
    app->snip_load_err[0] = '\0';
    app->snip_load_failed = 0;
    app->snips_dirty = 0;
    char path[4200];
    snprintf(path, sizeof(path), "%s/UserCannedMessages.plist", app->sess.user_dir);
    if (access(path, F_OK) == 0) {
        gchar *raw = NULL;
        gsize len = 0;
        GError *gerr = NULL;
        if (!g_file_get_contents(path, &raw, &len, &gerr)) {
            app->snip_load_failed = 1;
            snprintf(app->snip_load_err, sizeof(app->snip_load_err),
                     prefs_t(app,
                             "讀取自訂符號與罐頭訊息（UserCannedMessages.plist）失敗：%s",
                             "读取自定义符号与罐头讯息（UserCannedMessages.plist）失败：%s",
                             "Failed to read custom snippets (UserCannedMessages.plist): %s"),
                     (gerr && gerr->message) ? gerr->message : "I/O error");
            fprintf(stderr, "KeyKey Preferences: %s\n", app->snip_load_err);
            set_prefs_error(app, app->snip_load_err);
            if (gerr) g_error_free(gerr);
        } else {
            char parse_err[256] = {0};
            if (parse_user_snips_xml(app, raw, len, parse_err, sizeof(parse_err)) != 0) {
                app->snip_load_failed = 1;
                snprintf(app->snip_load_err, sizeof(app->snip_load_err),
                         prefs_t(app,
                                 "解析自訂符號與罐頭訊息（UserCannedMessages.plist）失敗：%s",
                                 "解析自定义符号与罐头讯息（UserCannedMessages.plist）失败：%s",
                                 "Failed to parse custom snippets (UserCannedMessages.plist): %s"),
                         parse_err[0] ? parse_err : "Invalid XML");
                fprintf(stderr, "KeyKey Preferences: %s\n", app->snip_load_err);
                set_prefs_error(app, app->snip_load_err);
            }
            g_free(raw);
        }
    }

    int custom_count = app->snip_count;
    KkSymbolCategory *cats = NULL;
    int cat_n = 0;
    app->snip_builtin_count = 0;
    kk_linux_symbol_categories(&app->sess, &cats, &cat_n);
    for (int i = 0; i < cat_n; i++) {
        int dup_custom = 0;
        for (int k = 0; k < custom_count; k++) {
            if (!strcmp(app->snips[k].name, cats[i].name)) {
                dup_custom = 1;
                break;
            }
        }
        if (dup_custom) continue;
        SnipCat *cur = snip_append_cat(app);
        if (!cur) break;
        snprintf(cur->name, sizeof(cur->name), "%s", cats[i].name);
        cur->is_button_list = cats[i].is_button_list;
        cur->is_builtin = 1;
        app->snip_builtin_count++;
        for (uint32_t j = 0; j < cats[i].count; j++) {
            snip_append_item(cur, cats[i].items[j] ? cats[i].items[j] : "");
        }
    }
    kk_linux_symbol_categories_free(cats, cat_n);
}

static int save_snips(PrefsApp *app) {
    if (app->snip_load_failed) {
        return -1;
    }
    char path[4200];
    snprintf(path, sizeof(path), "%s/UserCannedMessages.plist", app->sess.user_dir);
    GString *xml = g_string_sized_new(1024);
    g_string_append(xml, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<plist version=\"1.0\">\n<dict>\n  <key>CannedMessages</key>\n  <array>\n");
    for (int i = 0; i < app->snip_count; i++) {
        if (app->snips[i].is_builtin) continue;
        gchar *name = g_markup_escape_text(app->snips[i].name, -1);
        g_string_append_printf(xml, "    <dict>\n      <key>Name</key><string>%s</string>\n", name ? name : "");
        g_free(name);
        g_string_append_printf(xml, "      <key>IsSymbolButtonList</key><string>%s</string>\n",
                               app->snips[i].is_button_list ? "true" : "false");
        g_string_append(xml, "      <key>Messages</key>\n      <array>\n");
        for (int j = 0; j < app->snips[i].count; j++) {
            const char *raw = app->snips[i].items[j] ? app->snips[i].items[j] : "";
            gchar *item = g_markup_escape_text(raw, -1);
            if (!item) {
                g_string_free(xml, TRUE);
                return -1;
            }
            g_string_append_printf(xml, "        <string>%s</string>\n", item);
            g_free(item);
        }
        g_string_append(xml, "      </array>\n    </dict>\n");
    }
    g_string_append(xml, "  </array>\n</dict>\n</plist>\n");
    int ok = kk_linux_write_atomic(path, xml->str, xml->len, 1);
    g_string_free(xml, TRUE);
    if (ok == 0) {
        app->snips_dirty = 0;
        return 0;
    }
    return -1;
}

static void on_ui_lang_changed(GtkComboBox *box, gpointer data);
static GtkWidget *build_general(PrefsApp *app);
static GtkWidget *build_cantonese(PrefsApp *app);
static GtkWidget *build_tables(PrefsApp *app);
static GtkWidget *build_phonetic(PrefsApp *app);
static GtkWidget *build_appearance(PrefsApp *app);
static GtkWidget *build_phrases(PrefsApp *app);
static GtkWidget *build_snippets(PrefsApp *app);
static GtkWidget *build_about(PrefsApp *app);
static void remember_plist_mtime(PrefsApp *app);
static void refresh_generic_list(PrefsApp *app);
static void load_generic_pane(PrefsApp *app);
static void sync_generic_stroke_visibility(PrefsApp *app);
static void refresh_phrases(PrefsApp *app);
static void refresh_phrase_actions(PrefsApp *app);
static void refresh_snips(PrefsApp *app);
static void refresh_assoc_status(PrefsApp *app);
static void refresh_assoc_controls(PrefsApp *app);
static void load_custom_english_from_disk(PrefsApp *app);
static int  save_custom_english_if_dirty(PrefsApp *app);
static void refresh_english_status(PrefsApp *app);
static void on_general_english(GtkToggleButton *btn, gpointer data);
static void autofill_phrase_reading(PrefsApp *app);
static void refresh_snip_item_actions(PrefsApp *app);
static int selected_snip_item(PrefsApp *app);
static void on_snip_sel(GtkTreeSelection *sel, gpointer data);
static void on_snip_item_sel(GtkTreeSelection *sel, gpointer data);
static void refresh_preview(PrefsApp *app);

static void load_all(PrefsApp *app) {
    app->suppress = 1;
    clear_cin_drafts();
    kk_linux_reload(&app->sess);
    KkPlist *g = kk_linux_plist_open(&app->sess, NULL);
    KkPlist *c = kk_linux_plist_open(&app->sess, "SmartCantonese");
    KkPlist *bm = kk_linux_plist_open(&app->sess, "BlendedMixed");
    KkPlist *sm = kk_linux_plist_open(&app->sess, "SmartMandarin");
    KkPlist *tm = kk_linux_plist_open(&app->sess, "TraditionalMandarin");
    KkPlist *py = kk_linux_plist_open(&app->sess, "HanyuPinyin");

    refresh_mod_list(app);
    prefs_localize_mod_names(app);
    for (int i = 0; i < app->mod_count; i++) {
        /* SSOT: Rust EngineRuntime computes absent-key Generic-NewYale-cin suppression
         * (preserving PrimaryInputMethod == Generic-NewYale-cin and explicit empty <array/>). */
        int enabled = !app->mods[i].suppressed;
        if (app->mod_checks && app->mod_checks[i]) {
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->mod_checks[i]), enabled);
        }
    }

    char *primary = kk_linux_plist_get(g, "PrimaryInputMethod", "SmartCantonese");
    refresh_primary_combo(app);
    combo_set(app->primary, primary);
    snprintf(app->loaded_primary, sizeof(app->loaded_primary), "%s",
             primary && primary[0] ? primary : "SmartCantonese");
    free(primary);
    apply_default_phrase_mode(app);
    char *mode = kk_linux_plist_get(g, "InitialInputMode", "Chinese");
    combo_set(app->initial_mode, mode);
    free(mode);
    char *lang = kk_linux_plist_get(g, "UiLanguage", "zh-HK");
    normalize_ui_language(lang, app->ui_lang_code, sizeof(app->ui_lang_code));
    combo_set(app->ui_lang, app->ui_lang_code);
    free(lang);

    char **filters = NULL;
    int filter_n = 0;
    kk_linux_plist_get_array(g, "ActivatedOutputFilters", &filters, &filter_n);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->simplified),
                                 array_contains(filters, filter_n, "ChineseCharacterConvertor-TC2SC"));
    kk_linux_string_list_free(filters, filter_n);

    char **around = NULL;
    int around_n = 0;
    kk_linux_plist_get_array(g, "ActivatedAroundFilters", &around, &around_n);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->assoc), array_contains(around, around_n, "AssociatedPhrase"));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->bpmf_corr), array_contains(around, around_n, "BopomofoCorrection"));
    char rev[160] = {0};
    for (int i = 0; i < around_n; i++) {
        if (around[i] && !strncmp(around[i], "ReverseLookup-", 14)) {
            snprintf(rev, sizeof(rev), "%s", around[i]);
        }
    }
    combo_set(app->reverse, rev);
    kk_linux_string_list_free(around, around_n);

    char *assoc_mode = kk_linux_plist_get(g, "AssociatedPhraseMode", "Cantonese");
    const char *assoc_id = assoc_mode && !strcasecmp(assoc_mode, "Written") ? "Written" : "Cantonese";
    combo_set(app->assoc_mode, assoc_id);
    free(assoc_mode);
    {
        int assoc_space = kk_linux_plist_get_bool(g, "AssociatedPhraseSpacePages", 0);
        if (app->assoc_space_pages) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->assoc_space_pages), assoc_space);
    }
    {
        int en_on = kk_linux_plist_get_bool(g, "EnableEnglishTranslation", 0);
        if (app->enable_english) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->enable_english), en_on);
        char *bm_gen = kk_linux_plist_get(bm, "CangjieGeneration", "3");
        const char *bm_id = (bm_gen && !strcmp(bm_gen, "5")) ? "5" : "3";
        if (app->blended_cj_gen) combo_set(app->blended_cj_gen, bm_id);
        free(bm_gen);
        if (app->blended_space) {
            combo_set(app->blended_space, kk_linux_plist_get_bool(bm, "UseSpaceAsFirstCandidateSelectionKey", 0) ? "1" : "0");
        }
    }
    {
        int caps = kk_linux_plist_get_bool(g, "EnablesCapsLockAsAlphanumericModeToggle", 0);
        int ignore_shift = kk_linux_plist_get_bool(g, "IgnoreShiftAsAlphanumericModeToggleKey", 1);
        int shift_on = !ignore_shift && !caps;
        const char *toggle_id = caps ? "CapsLock" : (shift_on ? "Shift" : "");
        if (app->alpha_toggle) combo_set(app->alpha_toggle, toggle_id);
        if (app->commit_raw_ascii) {
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->commit_raw_ascii),
                                         shift_on && kk_linux_plist_get_bool(g, "CommitRawAsciiOnShiftToggle", 0));
        }
    }
    if (app->shift_space_full_width) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->shift_space_full_width),
                                     kk_linux_plist_get_bool(g, "ToggleFullWidthWithShiftSpace", 0));
    }
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->ctrl_backslash),
                                 kk_linux_plist_get_bool(g, "ToggleInputMethodWithControlBackslash", 1));
    char *sk = kk_linux_plist_get(g, "ChineseConverterToggleKey", "");
    combo_set(app->simp_key, sk);
    free(sk);
    char *rk = kk_linux_plist_get(g, "RepeatLastCommitTextKey", "");
    combo_set(app->repeat_key, rk);
    free(rk);
    char *ok = kk_linux_plist_get(g, "OneKeyTriggerKey", "");
    combo_set(app->one_key, ok && !strcmp(ok, "`") ? "`" : "");
    free(ok);

    char *scheme = kk_linux_plist_get(c, "RomanizationScheme", "NewYale");
    combo_set(app->canto_scheme, scheme);
    free(scheme);
    refresh_phrase_mode_label(app);
    /* v1.2.1 Cantonese-first defaults (seed-missing-only; explicit saved false is preserved). */
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_fuzzy), kk_linux_plist_get_bool(c, "FuzzyLazySounds", 1));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_init_abbr), kk_linux_plist_get_bool(c, "EnablePhonologicalAbbreviations", 1));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_mixed_abbr), kk_linux_plist_get_bool(c, "EnableMixedPhonologicalAbbreviations", 1));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_tones), kk_linux_plist_get_bool(c, "AllowNumericToneInput", 0));
    combo_set(app->canto_space, kk_linux_plist_get_bool(c, "UseSpaceAsFirstCandidateSelectionKey", 0) ? "1" : "0");
    char *csel = kk_linux_plist_get(c, "CandidateSelectionKeys", "1234567890");
    gtk_entry_set_text(GTK_ENTRY(app->canto_sel), csel);
    free(csel);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->canto_buf), kk_linux_plist_get_int(c, "ComposingTextBufferSize", 15));
    char *cp = kk_linux_plist_get(c, "UseOverrideTable", "");
    ensure_combo_id(app, app->canto_punct, cp, "punct");
    combo_set(app->canto_punct, cp);
    free(cp);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_dyn), kk_linux_plist_get_bool(c, "UseDynamicFrequency", 1));
    if (app->canto_show_pron) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_show_pron),
                                     kk_linux_plist_get_bool(c, "ShowCantonesePronunciation", 0));
    }
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_esc), kk_linux_plist_get_bool(c, "ClearComposingTextWithEsc", 1));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_shift), kk_linux_plist_get_bool(c, "ShiftKeyAlwaysCommitUppercaseCharacters", 1));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_cursor), kk_linux_plist_get_bool(c, "MoveCursorAfterSelection", 1));

    if (app->pinyin_space) {
        combo_set(app->pinyin_space, kk_linux_plist_get_bool(py, "UseSpaceAsFirstCandidateSelectionKey", 0) ? "1" : "0");
    }
    char *pysel = kk_linux_plist_get(py, "CandidateSelectionKeys", "123456789");
    gtk_entry_set_text(GTK_ENTRY(app->pinyin_sel), pysel);
    free(pysel);
    char *pypunct = kk_linux_plist_get_keep_empty(py, "UseOverrideTable", "");
    ensure_combo_id(app, app->pinyin_punct, pypunct, "punct");
    combo_set(app->pinyin_punct, pypunct);
    free(pypunct);
    char *pychar = kk_linux_plist_get_keep_empty(py, "UseCharactersSupportedByEncoding", "");
    ensure_combo_id(app, app->pinyin_charset, pychar, "charset");
    combo_set(app->pinyin_charset, pychar);
    free(pychar);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->pinyin_tones), kk_linux_plist_get_bool(py, "AllowNumericToneInput", 0));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->pinyin_dyn), kk_linux_plist_get_bool(py, "UseDynamicFrequency", 1));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->pinyin_esc), kk_linux_plist_get_bool(py, "ClearComposingTextWithEsc", 1));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->pinyin_shift), kk_linux_plist_get_bool(py, "ShiftKeyAlwaysCommitUppercaseCharacters", 1));

    char *sl = kk_linux_plist_get(sm, "KeyboardLayout", "Standard");
    combo_set(app->smart_layout, sl);
    free(sl);
    char *tl = kk_linux_plist_get(tm, "KeyboardLayout", "Standard");
    combo_set(app->trad_layout, tl);
    free(tl);
    char *ssel = kk_linux_plist_get(sm, "CandidateSelectionKeys", "123456789");
    gtk_entry_set_text(GTK_ENTRY(app->smart_sel), ssel);
    free(ssel);
    if (app->trad_sel) {
        char *tsel = kk_linux_plist_get(tm, "CandidateSelectionKeys", "123456789");
        gtk_entry_set_text(GTK_ENTRY(app->trad_sel), tsel);
        free(tsel);
    }
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->smart_buf), kk_linux_plist_get_int(sm, "ComposingTextBufferSize", 15));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->smart_space), kk_linux_plist_get_bool(sm, "ShowCandidateListWithSpace", 1));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->smart_esc), kk_linux_plist_get_bool(sm, "ClearComposingTextWithEsc", 1));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->smart_shift), kk_linux_plist_get_bool(sm, "ShiftKeyAlwaysCommitUppercaseCharacters", 1));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->smart_cursor), kk_linux_plist_get_bool(sm, "MoveCursorAfterSelection", 1));
    char *enc = kk_linux_plist_get(tm, "UseCharactersSupportedByEncoding", "");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->trad_unicode), enc[0] == 0);
    free(enc);

    char *style = kk_linux_plist_get(g, "OneDimensionalCandidatePanelStyle", "vertical");
    combo_set(app->horiz, !strcmp(style, "horizontal") ? "horizontal" : "vertical");
    if (app->horiz_v && app->horiz_h) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(!strcmp(style, "horizontal") ? app->horiz_h : app->horiz_v), TRUE);
    }
    free(style);
    char *theme = kk_linux_plist_get(g, "Win11ThemeMode", "Auto");
    combo_set(app->theme, theme);
    free(theme);
    {
        int font = kk_linux_plist_get_int(g, "CandidateListFontSize", 14);
        if (font < 11) font = 11;
        if (font > 32) font = 32;
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->font_size), font);
    }
    char *hi = kk_linux_plist_get(g, "HighlightColor", "");
    load_color(app, app->hi_preset, app->hi_color, hi);
    free(hi);
    char *bg = kk_linux_plist_get(g, "CandidateWindowBackgroundColor", "");
    if (!bg[0]) {
        free(bg);
        bg = kk_linux_plist_get(g, "BackgroundColor", "");
    }
    load_color(app, app->bg_preset, app->bg_color, bg);
    free(bg);
    char *fg = kk_linux_plist_get(g, "CandidateWindowTextColor", "");
    if (!fg[0]) {
        free(fg);
        fg = kk_linux_plist_get(g, "TextColor", "");
    }
    load_color(app, app->fg_preset, app->fg_color, fg);
    free(fg);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->show_bar), kk_linux_plist_get_bool(g, "ShouldShowFloatingBar", 1));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->trans_bar), kk_linux_plist_get_bool(g, "ShouldUseTransparentStatusBar", 0));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->float_buf), kk_linux_plist_get_bool(g, "ShouldUseFloatingInputBuffer", 0));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->follow_cursor), kk_linux_plist_keyboard_follow_cursor(g));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->notify), kk_linux_plist_get_bool(g, "ShouldUseNotifyWindow", 0));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->sound), kk_linux_plist_get_bool(g, "ShouldPlaySoundOnTypingError", 1));

    kk_linux_plist_close(g);
    kk_linux_plist_close(c);
    kk_linux_plist_close(bm);
    kk_linux_plist_close(sm);
    kk_linux_plist_close(tm);
    kk_linux_plist_close(py);

    refresh_generic_list(app);
    fill_reverse_combo(app);
    if (rev[0] && !gtk_combo_box_set_active_id(GTK_COMBO_BOX(app->reverse), rev)) {
        char custom[220];
        snprintf(custom, sizeof(custom), "%s: %s", prefs_t(app, "自訂", "自定义", "Custom"), rev);
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->reverse), rev, custom);
    }
    combo_set(app->reverse, rev);
    load_generic_pane(app);
    load_custom_assoc_from_disk(app);
    load_custom_english_from_disk(app);
    refresh_phrases(app);
    load_snips(app);
    refresh_snips(app);
    refresh_preview(app);
    refresh_alpha_toggle_state(app);
    refresh_shortcut_collision_hint(app);
    refresh_canto_tone_hint(app);
    refresh_trans_bar_sensitivity(app);
    refresh_blended_summary(app);
    for (int i = 0; i < g_generic_draft_count; i++) {
        g_generic_drafts[i].cj_wild_touched = 0;
    }
    app->dirty = 0;
    app->suppress = 0;
    if (app->apply_btn) {
        gtk_widget_set_sensitive(app->apply_btn, FALSE);
    }
    refresh_sandbox_apply_bar(app);
    set_prefs_error(app, app->snip_load_err[0] ? app->snip_load_err : "");
    set_assoc_error(app, "");
    set_english_error(app, "");
    refresh_stepper_labels(app);
    refresh_assoc_status(app);
    refresh_english_status(app);
}

static int save_all(PrefsApp *app) {
    int ok;
    app->ignore_watch = 1;
    KkPlist *g = kk_linux_plist_open(&app->sess, NULL);
    KkPlist *c = kk_linux_plist_open(&app->sess, "SmartCantonese");
    KkPlist *bm = kk_linux_plist_open(&app->sess, "BlendedMixed");
    KkPlist *sm = kk_linux_plist_open(&app->sess, "SmartMandarin");
    KkPlist *tm = kk_linux_plist_open(&app->sess, "TraditionalMandarin");
    KkPlist *py = kk_linux_plist_open(&app->sess, "HanyuPinyin");

    {
        char keep_primary[128];
        const char *ui_primary = combo_id(app->primary);
        char *disk_primary = kk_linux_plist_get(g, "PrimaryInputMethod", "SmartCantonese");
        snprintf(keep_primary, sizeof(keep_primary), "%s",
                 ui_primary && ui_primary[0] ? ui_primary : "SmartCantonese");
        /* Keep a live IME cycle if Preferences still shows the method it loaded. */
        if (app->loaded_primary[0] && !strcmp(keep_primary, app->loaded_primary) &&
            disk_primary && disk_primary[0] && strcmp(disk_primary, app->loaded_primary)) {
            snprintf(keep_primary, sizeof(keep_primary), "%s", disk_primary);
        }
        free(disk_primary);
        kk_linux_plist_set(g, "PrimaryInputMethod", keep_primary);
        snprintf(app->loaded_primary, sizeof(app->loaded_primary), "%s", keep_primary);
    }
    kk_linux_plist_set(g, "InitialInputMode", combo_id(app->initial_mode));
    {
        char lang[16];
        normalize_ui_language(combo_id(app->ui_lang), lang, sizeof(lang));
        kk_linux_plist_set(g, "UiLanguage", lang);
    }
    {
        const char *toggle = app->alpha_toggle ? combo_id(app->alpha_toggle) : "";
        int caps = !strcmp(toggle, "CapsLock");
        int shift_on = !strcmp(toggle, "Shift");
        int raw_on = shift_on && app->commit_raw_ascii &&
                     gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->commit_raw_ascii));
        kk_linux_plist_set_bool(g, "IgnoreShiftAsAlphanumericModeToggleKey", !shift_on);
        kk_linux_plist_set_bool(g, "CommitRawAsciiOnShiftToggle", raw_on);
        kk_linux_plist_set_bool(g, "EnablesCapsLockAsAlphanumericModeToggle", caps);
    }
    kk_linux_plist_set_bool(g, "ToggleFullWidthWithShiftSpace",
                            app->shift_space_full_width && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->shift_space_full_width)));
    kk_linux_plist_set_bool(g, "ToggleInputMethodWithControlBackslash", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->ctrl_backslash)));
    kk_linux_plist_set(g, "OneKeyTriggerKey", combo_id(app->one_key));
    kk_linux_plist_set(g, "ChineseConverterToggleKey", combo_id(app->simp_key));
    kk_linux_plist_set(g, "RepeatLastCommitTextKey", combo_id(app->repeat_key));
    kk_linux_plist_set(g, "AssociatedPhraseMode", combo_id(app->assoc_mode));
    kk_linux_plist_set_bool(g, "AssociatedPhraseSpacePages",
                            app->assoc_space_pages && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->assoc_space_pages)));
    kk_linux_plist_set_bool(g, "EnableEnglishTranslation",
                            app->enable_english && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->enable_english)));
    {
        const char *bm_gen = app->blended_cj_gen ? combo_id(app->blended_cj_gen) : "3";
        kk_linux_plist_set(bm, "CangjieGeneration", !strcmp(bm_gen, "5") ? "5" : "3");
        kk_linux_plist_set_bool(bm, "UseSpaceAsFirstCandidateSelectionKey",
                                app->blended_space && !strcmp(combo_id(app->blended_space), "1"));
    }

    char **sup_store = (char **)calloc((size_t)(app->mod_count > 0 ? app->mod_count : 1), sizeof(char *));
    int sup_n = 0;
    int enabled_n = 0;
    for (int i = 0; i < app->mod_count; i++) {
        if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->mod_checks[i]))) enabled_n++;
        else sup_store[sup_n++] = app->mods[i].identifier;
    }
    if (enabled_n < 1) {
        free(sup_store);
        kk_linux_plist_close(g); kk_linux_plist_close(c); kk_linux_plist_close(bm); kk_linux_plist_close(sm); kk_linux_plist_close(tm); kk_linux_plist_close(py);
        app->ignore_watch = 0;
        return 0;
    }
    kk_linux_plist_set_array(g, "ModulesSuppressedFromUI", sup_store, sup_n);
    free(sup_store);

    char *filters[8];
    int fn = 0;
    char **oldf = NULL;
    int oldn = 0;
    kk_linux_plist_get_array(g, "ActivatedOutputFilters", &oldf, &oldn);
    for (int i = 0; i < oldn; i++) {
        if (oldf[i] && strcmp(oldf[i], "ChineseCharacterConvertor-TC2SC")) filters[fn++] = oldf[i];
    }
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->simplified))) {
        filters[fn++] = "ChineseCharacterConvertor-TC2SC";
    }
    kk_linux_plist_set_array(g, "ActivatedOutputFilters", filters, fn);
    kk_linux_string_list_free(oldf, oldn);

    char *around_keep[32];
    int an = 0;
    char **olda = NULL;
    int oldan = 0;
    kk_linux_plist_get_array(g, "ActivatedAroundFilters", &olda, &oldan);
    for (int i = 0; i < oldan && an < 28; i++) {
        if (!olda[i]) continue;
        if (!strcmp(olda[i], "AssociatedPhrase") || !strcmp(olda[i], "BopomofoCorrection") ||
            !strncmp(olda[i], "ReverseLookup-", 14)) continue;
        around_keep[an++] = olda[i];
    }
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->assoc))) around_keep[an++] = "AssociatedPhrase";
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->bpmf_corr))) around_keep[an++] = "BopomofoCorrection";
    if (combo_id(app->reverse)[0]) around_keep[an++] = (char *)combo_id(app->reverse);
    kk_linux_plist_set_array(g, "ActivatedAroundFilters", around_keep, an);
    kk_linux_string_list_free(olda, oldan);

    kk_linux_plist_set(g, "OneDimensionalCandidatePanelStyle", combo_id(app->horiz));
    kk_linux_plist_set(g, "Win11ThemeMode", combo_id(app->theme));
    char num[16];
    snprintf(num, sizeof(num), "%d", gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->font_size)));
    kk_linux_plist_set(g, "CandidateListFontSize", num);
    char hi_norm[16], bg_norm[16], fg_norm[16];
    kk_linux_normalize_candidate_color(gtk_entry_get_text(GTK_ENTRY(app->hi_color)), hi_norm, sizeof(hi_norm));
    kk_linux_normalize_candidate_color(gtk_entry_get_text(GTK_ENTRY(app->bg_color)), bg_norm, sizeof(bg_norm));
    kk_linux_normalize_candidate_color(gtk_entry_get_text(GTK_ENTRY(app->fg_color)), fg_norm, sizeof(fg_norm));
    kk_linux_plist_set(g, "HighlightColor", hi_norm);
    kk_linux_plist_set(g, "CandidateWindowBackgroundColor", bg_norm);
    kk_linux_plist_set(g, "CandidateWindowTextColor", fg_norm);
    kk_linux_plist_remove(g, "BackgroundColor");
    kk_linux_plist_remove(g, "TextColor");
    kk_linux_plist_set_bool(g, "ShouldShowFloatingBar", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->show_bar)));
    kk_linux_plist_set_bool(g, "ShouldUseTransparentStatusBar", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->trans_bar)));
    kk_linux_plist_set_bool(g, "ShouldUseFloatingInputBuffer", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->float_buf)));
    kk_linux_plist_set_bool(g, "KeyboardFormShouldFollowCursor", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->follow_cursor)));
    kk_linux_plist_remove(g, "ShouldKeyboardFollowCursor");
    kk_linux_plist_set_bool(g, "ShouldUseNotifyWindow", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->notify)));
    kk_linux_plist_set_bool(g, "ShouldPlaySoundOnTypingError", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->sound)));

    kk_linux_plist_set(c, "RomanizationScheme", combo_id(app->canto_scheme));
    kk_linux_plist_set_bool(c, "FuzzyLazySounds", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_fuzzy)));
    kk_linux_plist_set_bool(c, "EnablePhonologicalAbbreviations", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_init_abbr)));
    kk_linux_plist_set_bool(c, "EnableMixedPhonologicalAbbreviations", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_mixed_abbr)));
    kk_linux_plist_set(c, "CandidateSelectionKeys", gtk_entry_get_text(GTK_ENTRY(app->canto_sel)));
    kk_linux_plist_set_bool(c, "UseSpaceAsFirstCandidateSelectionKey", !strcmp(combo_id(app->canto_space), "1"));
    snprintf(num, sizeof(num), "%d", gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->canto_buf)));
    kk_linux_plist_set(c, "ComposingTextBufferSize", num);
    kk_linux_plist_set(c, "UseOverrideTable", combo_id(app->canto_punct));
    kk_linux_plist_set_bool(c, "UseDynamicFrequency", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_dyn)));
    kk_linux_plist_set_bool(c, "AllowNumericToneInput", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_tones)));
    kk_linux_plist_set_bool(c, "ShowCantonesePronunciation",
                            app->canto_show_pron && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_show_pron)));
    kk_linux_plist_set_bool(c, "ClearComposingTextWithEsc", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_esc)));
    kk_linux_plist_set_bool(c, "ShiftKeyAlwaysCommitUppercaseCharacters", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_shift)));
    kk_linux_plist_set_bool(c, "MoveCursorAfterSelection", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_cursor)));

    kk_linux_plist_set_bool(py, "UseSpaceAsFirstCandidateSelectionKey",
                            app->pinyin_space && !strcmp(combo_id(app->pinyin_space), "1"));
    {
        const char *raw = gtk_entry_get_text(GTK_ENTRY(app->pinyin_sel));
        char trimmed[64];
        snprintf(trimmed, sizeof(trimmed), "%s", raw ? raw : "");
        g_strstrip(trimmed);
        const char *sel = (strlen(trimmed) >= 4) ? trimmed : "123456789";
        kk_linux_plist_set(py, "CandidateSelectionKeys", sel);
        if (strcmp(gtk_entry_get_text(GTK_ENTRY(app->pinyin_sel)), sel) != 0) {
            int saved = app->suppress;
            app->suppress = 1;
            gtk_entry_set_text(GTK_ENTRY(app->pinyin_sel), sel);
            app->suppress = saved;
        }
    }
    kk_linux_plist_set(py, "UseOverrideTable", combo_id(app->pinyin_punct));
    kk_linux_plist_set(py, "UseCharactersSupportedByEncoding", combo_id(app->pinyin_charset));
    kk_linux_plist_set_bool(py, "AllowNumericToneInput", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->pinyin_tones)));
    kk_linux_plist_set_bool(py, "UseDynamicFrequency", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->pinyin_dyn)));
    kk_linux_plist_set_bool(py, "ClearComposingTextWithEsc", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->pinyin_esc)));
    kk_linux_plist_set_bool(py, "ShiftKeyAlwaysCommitUppercaseCharacters", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->pinyin_shift)));

    kk_linux_plist_set(sm, "KeyboardLayout", combo_id(app->smart_layout));
    kk_linux_plist_set(sm, "CandidateSelectionKeys", gtk_entry_get_text(GTK_ENTRY(app->smart_sel)));
    snprintf(num, sizeof(num), "%d", gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->smart_buf)));
    kk_linux_plist_set(sm, "ComposingTextBufferSize", num);
    kk_linux_plist_set_bool(sm, "ShowCandidateListWithSpace", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->smart_space)));
    kk_linux_plist_set_bool(sm, "ClearComposingTextWithEsc", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->smart_esc)));
    kk_linux_plist_set_bool(sm, "ShiftKeyAlwaysCommitUppercaseCharacters", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->smart_shift)));
    kk_linux_plist_set_bool(sm, "MoveCursorAfterSelection", gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->smart_cursor)));
    kk_linux_plist_set(tm, "KeyboardLayout", combo_id(app->trad_layout));
    if (app->trad_sel) {
        const char *raw = gtk_entry_get_text(GTK_ENTRY(app->trad_sel));
        char trimmed[64];
        snprintf(trimmed, sizeof(trimmed), "%s", raw ? raw : "");
        g_strstrip(trimmed);
        const char *sel = (strlen(trimmed) >= 4) ? trimmed : "123456789";
        kk_linux_plist_set(tm, "CandidateSelectionKeys", sel);
        if (strcmp(gtk_entry_get_text(GTK_ENTRY(app->trad_sel)), sel) != 0) {
            int saved = app->suppress;
            app->suppress = 1;
            gtk_entry_set_text(GTK_ENTRY(app->trad_sel), sel);
            app->suppress = saved;
        }
    }
    kk_linux_plist_set(tm, "UseCharactersSupportedByEncoding",
                       gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->trad_unicode)) ? "" : "BIG-5");

    char failed_target[160] = {0};
    int extra_ok = 1;
    commit_generic_pane(app);
    for (int i = 0; i < g_generic_draft_count; i++) {
        if (!write_generic_draft(app, &g_generic_drafts[i], failed_target, sizeof(failed_target))) extra_ok = 0;
    }
    for (int i = 0; i < app->generic_count; i++) {
        if (strncmp(app->generic_ids[i], "Generic-", 8) != 0) continue;
        if (!kk_linux_seed_generic_plist(&app->sess, app->generic_ids[i], 1)) {
            if (!failed_target[0]) snprintf(failed_target, sizeof(failed_target), "%s", app->generic_ids[i]);
            extra_ok = 0;
        }
        if (!strcmp(app->generic_ids[i], "Generic-stroke5-cin")) continue;
        KkPlist *gp = kk_linux_plist_open(&app->sess, app->generic_ids[i]);
        if (gp && (kk_linux_plist_has(gp, "UseUiojklStrokeKeys") || kk_linux_plist_has(gp, "UseNumpadStrokeKeys"))) {
            kk_linux_plist_remove(gp, "UseUiojklStrokeKeys");
            kk_linux_plist_remove(gp, "UseNumpadStrokeKeys");
            if (!kk_linux_plist_write(gp)) {
                if (!failed_target[0]) snprintf(failed_target, sizeof(failed_target), "%s", app->generic_ids[i]);
                extra_ok = 0;
            }
        }
        kk_linux_plist_close(gp);
    }

    ok = extra_ok;
    if (!kk_linux_plist_write(g)) { ok = 0; if (!failed_target[0]) snprintf(failed_target, sizeof(failed_target), "com.keykeywin.KeyKey.plist"); }
    if (!kk_linux_plist_write(c)) { ok = 0; if (!failed_target[0]) snprintf(failed_target, sizeof(failed_target), "SmartCantonese"); }
    if (!kk_linux_plist_write(bm)) { ok = 0; if (!failed_target[0]) snprintf(failed_target, sizeof(failed_target), "BlendedMixed"); }
    if (!kk_linux_plist_write(sm)) { ok = 0; if (!failed_target[0]) snprintf(failed_target, sizeof(failed_target), "SmartMandarin"); }
    if (!kk_linux_plist_write(tm)) { ok = 0; if (!failed_target[0]) snprintf(failed_target, sizeof(failed_target), "TraditionalMandarin"); }
    if (!kk_linux_plist_write(py)) { ok = 0; if (!failed_target[0]) snprintf(failed_target, sizeof(failed_target), "HanyuPinyin"); }
    if (!(app->snip_load_failed && !app->snips_dirty)) {
        if (save_snips(app) != 0) { ok = 0; if (!failed_target[0]) snprintf(failed_target, sizeof(failed_target), "UserCannedMessages.plist"); }
    }
    if (!save_custom_assoc_if_dirty(app)) { ok = 0; if (!failed_target[0]) snprintf(failed_target, sizeof(failed_target), "CustomAssociatedPhrases.txt"); }
    if (!save_custom_english_if_dirty(app)) { ok = 0; if (!failed_target[0]) snprintf(failed_target, sizeof(failed_target), "CustomEnglishTranslation.txt"); }
    kk_linux_plist_close(g); kk_linux_plist_close(c); kk_linux_plist_close(bm); kk_linux_plist_close(sm); kk_linux_plist_close(tm); kk_linux_plist_close(py);
    if (!ok) {
        char msg[512];
        snprintf(msg, sizeof(msg),
                 prefs_t(app,
                         "無法儲存設定（%s）：請檢查 %s 的寫入權限與可用磁碟空間。",
                         "无法保存设置（%s）：请检查 %s 的写入权限与可用磁盘空间。",
                         "Failed to save preferences (%s): check write permissions and free disk space in %s."),
                 failed_target[0] ? failed_target : "plist",
                 app->sess.user_dir[0] ? app->sess.user_dir : "~/.local/share/KeyKey");
        set_prefs_error(app, msg);
        app->ignore_watch = 0;
        return 0;
    }
    kk_linux_reload(&app->sess);
    kk_linux_signal_config_reload(app->sess.user_dir);
    {
        int saved = app->suppress;
        app->suppress = 1;
        refresh_primary_combo(app);
        combo_set(app->primary, app->loaded_primary);
        app->suppress = saved;
    }
    {
        int saved = app->suppress;
        app->suppress = 1;
        if (app->hi_color) load_color(app, app->hi_preset, app->hi_color, hi_norm);
        if (app->bg_color) load_color(app, app->bg_preset, app->bg_color, bg_norm);
        if (app->fg_color) load_color(app, app->fg_preset, app->fg_color, fg_norm);
        app->suppress = saved;
        refresh_preview(app);
    }
    for (int i = 0; i < g_generic_draft_count; i++) {
        g_generic_drafts[i].cj_wild_touched = 0;
    }
    app->dirty = 0;
    if (app->apply_btn) {
        gtk_widget_set_sensitive(app->apply_btn, FALSE);
    }
    refresh_sandbox_apply_bar(app);
    set_prefs_error(app, app->snip_load_err[0] ? app->snip_load_err : "");
    remember_plist_mtime(app);
    app->ignore_watch = 0;
    return 1;
}

static void on_horiz_radio(GtkToggleButton *btn, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    if (app->suppress || !gtk_toggle_button_get_active(btn)) return;
    const char *id = (const char *)g_object_get_data(G_OBJECT(btn), "kk-horiz");
    combo_set(app->horiz, id);
}

static void on_general_assoc(GtkToggleButton *btn, gpointer data) {
    (void)btn;
    PrefsApp *app = (PrefsApp *)data;
    if (app->suppress) return;
    refresh_assoc_controls(app);
    refresh_blended_summary(app);
}

static void on_general_english(GtkToggleButton *btn, gpointer data) {
    (void)btn;
    PrefsApp *app = (PrefsApp *)data;
    if (app->suppress) return;
    refresh_english_status(app);
    refresh_blended_summary(app);
}

static void on_assoc_mode_changed(GtkComboBox *box, gpointer data) {
    (void)box;
    PrefsApp *app = (PrefsApp *)data;
    if (app->suppress) return;
    refresh_blended_summary(app);
    mark_dirty(app);
}

static void set_phrase_status(PrefsApp *app, const char *text) {
    if (app->phrase_status) gtk_label_set_text(GTK_LABEL(app->phrase_status), text ? text : "");
}

static int is_builtin_generic(const char *id) {
    return kk_linux_is_builtin_generic_module(id);
}

static void cin_filename_for_user_dir(const char *user_dir, const char *id, char *out, size_t out_len) {
    snprintf(out, out_len, "%s", id && id[0] ? id : "");
    if (!user_dir || !id || strncmp(id, "Generic-", 8) != 0) return;
    char dir[4200];
    snprintf(dir, sizeof(dir), "%s/DataTables/Generic", user_dir);
    DIR *d = opendir(dir);
    if (d) {
        struct dirent *ent;
        while ((ent = readdir(d)) != NULL) {
            const char *name = ent->d_name;
            size_t len = strlen(name);
            if (len < 5 || strcasecmp(name + len - 4, ".cin") != 0) continue;
            char mid[160];
            snprintf(mid, sizeof(mid), "Generic-");
            size_t used = strlen(mid);
            for (const char *p = name; *p && used + 1 < sizeof(mid); p++) {
                mid[used++] = (*p == '.') ? '-' : *p;
            }
            mid[used] = 0;
            if (!strcasecmp(mid, id)) {
                snprintf(out, out_len, "%s", name);
                closedir(d);
                return;
            }
        }
        closedir(d);
    }
    snprintf(out, out_len, "%s.cin", id + 8);
}

static int cin_filename_casecmp_for_user_dir(const char *user_dir, const char *id_a, const char *id_b) {
    char fa[256], fb[256];
    cin_filename_for_user_dir(user_dir, id_a, fa, sizeof(fa));
    cin_filename_for_user_dir(user_dir, id_b, fb, sizeof(fb));
    gchar *ca = g_utf8_casefold(fa, -1);
    gchar *cb = g_utf8_casefold(fb, -1);
    int cmp = g_utf8_collate(ca ? ca : fa, cb ? cb : fb);
    g_free(ca);
    g_free(cb);
    return cmp;
}

static void sort_custom_im_list(const char *user_dir, KkImInfo *ims, int n) {
    int start = 0;
    if (!ims || n <= 1) return;
    while (start < n) {
        const char *id = ims[start].identifier;
        if (strncmp(id, "Generic-", 8) == 0 && !is_builtin_generic(id)) break;
        start++;
    }
    for (int i = start; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if (cin_filename_casecmp_for_user_dir(user_dir, ims[j].identifier, ims[i].identifier) < 0) {
                KkImInfo tmp = ims[i];
                ims[i] = ims[j];
                ims[j] = tmp;
            }
        }
    }
}

static int generic_filename_casecmp(PrefsApp *app, const char *id_a, const char *id_b) {
    return cin_filename_casecmp_for_user_dir(app ? app->sess.user_dir : NULL, id_a, id_b);
}

static void swap_generic_rows(PrefsApp *app, int a, int b) {
    char id[128], name[128];
    int builtin = app->generic_builtin[a];
    snprintf(id, sizeof(id), "%s", app->generic_ids[a]);
    snprintf(name, sizeof(name), "%s", app->generic_names[a]);
    snprintf(app->generic_ids[a], 128, "%s", app->generic_ids[b]);
    snprintf(app->generic_names[a], 128, "%s", app->generic_names[b]);
    app->generic_builtin[a] = app->generic_builtin[b];
    snprintf(app->generic_ids[b], 128, "%s", id);
    snprintf(app->generic_names[b], 128, "%s", name);
    app->generic_builtin[b] = builtin;
}

static void sort_custom_generic_modules(PrefsApp *app) {
    int start = 0;
    while (start < app->generic_count && app->generic_builtin[start]) start++;
    for (int i = start; i < app->generic_count; i++) {
        for (int j = i + 1; j < app->generic_count; j++) {
            if (generic_filename_casecmp(app, app->generic_ids[j], app->generic_ids[i]) < 0) {
                swap_generic_rows(app, i, j);
            }
        }
    }
}

static void refresh_generic_list(PrefsApp *app) {
    char keep_id[128] = {0};
    if (app->generic_ids && app->generic_sel >= 0 && app->generic_sel < app->generic_count) {
        snprintf(keep_id, sizeof(keep_id), "%s", app->generic_ids[app->generic_sel]);
    }
    app->generic_count = 0;
    KkImInfo *ims = NULL;
    int n = kk_linux_list_ims_all(&app->sess, 1, &ims);
    for (int i = 0; i < n; i++) {
        int is_bm = !strcmp(ims[i].identifier, "BlendedMixed");
        if (!is_bm && strncmp(ims[i].identifier, "Generic-", 8) != 0) continue;
        if (!ensure_generic_cap(app, app->generic_count + 1)) break;
        snprintf(app->generic_ids[app->generic_count], 128, "%s", ims[i].identifier);
        kk_linux_prefs_im_name(&app->sess, ims[i].identifier, ims[i].localized_name,
                               app->ui_lang_code,
                               app->generic_names[app->generic_count],
                               sizeof(app->generic_names[app->generic_count]));
        app->generic_builtin[app->generic_count] = is_bm ? 1 : is_builtin_generic(ims[i].identifier);
        app->generic_count++;
    }
    kk_linux_ims_free(ims);
    sort_custom_generic_modules(app);
    if (keep_id[0]) {
        int found = -1;
        for (int i = 0; i < app->generic_count; i++) {
            if (!strcasecmp(app->generic_ids[i], keep_id)) {
                found = i;
                break;
            }
        }
        app->generic_sel = found >= 0 ? found : 0;
    }
    gtk_list_store_clear(GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(app->generic_list))));
    GtkListStore *store = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(app->generic_list)));
    for (int i = 0; i < app->generic_count; i++) {
        GtkTreeIter iter;
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter, 0, app->generic_names[i], 1,
                           app->generic_builtin[i] ? "" : prefs_t(app, "自訂", "自定义", "Custom"), -1);
    }
    if (app->generic_sel >= app->generic_count) app->generic_sel = 0;
    if (app->generic_sel < 0) app->generic_sel = 0;
    if (app->generic_list && app->generic_count > 0) {
        GtkTreePath *path = gtk_tree_path_new_from_indices(app->generic_sel, -1);
        gtk_tree_selection_select_path(gtk_tree_view_get_selection(GTK_TREE_VIEW(app->generic_list)), path);
        gtk_tree_path_free(path);
    }
    if (app->generic_rm) {
        gtk_widget_set_sensitive(app->generic_rm,
                                 app->generic_sel >= 0 && app->generic_sel < app->generic_count &&
                                 !app->generic_builtin[app->generic_sel]);
    }
}

static void refresh_blended_summary(PrefsApp *app) {
    if (!app || !app->bm_summary_label) return;
    int assoc_on = app->assoc && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->assoc));
    int en_on = app->enable_english && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->enable_english));
    char text[320];
    snprintf(text, sizeof(text),
             prefs_t(app,
                     "全域輔助狀態：聯想詞（%s）· 英譯中／粵（%s）。如需調整請前往「一般」分頁。",
                     "全局辅助状态：联想词（%s）· 英译中／粤（%s）。如需调整请前往“常规”分页。",
                     "Global helpers: Associated Phrases (%s) · English Translation (%s). Adjust in General."),
             assoc_on ? prefs_t(app, "已啟用", "已启用", "On") : prefs_t(app, "已停用", "已停用", "Off"),
             en_on ? prefs_t(app, "已啟用", "已启用", "On") : prefs_t(app, "已停用", "已停用", "Off"));
    gtk_label_set_text(GTK_LABEL(app->bm_summary_label), text);
}

static void load_generic_pane(PrefsApp *app) {
    if (app->generic_sel < 0 || app->generic_sel >= app->generic_count) return;
    int saved = app->suppress;
    app->suppress = 1;
    const char *id = app->generic_ids[app->generic_sel];
    TableModuleKind kind = table_module_kind(id);
    int is_builtin = app->generic_builtin[app->generic_sel];
    if (app->tables_builtin_note) {
        gtk_widget_set_visible(app->tables_builtin_note, is_builtin);
    }
    {
        PangoAttrList *bold = pango_attr_list_new();
        pango_attr_list_insert(bold, pango_attr_weight_new(PANGO_WEIGHT_BOLD));
        gtk_label_set_text(GTK_LABEL(app->gen_title), app->generic_names[app->generic_sel]);
        gtk_label_set_attributes(GTK_LABEL(app->gen_title), bold);
        pango_attr_list_unref(bold);
    }
    if (app->gen_subtitle) {
        const char *sub = "";
        if (kind == TABLE_KIND_BLENDED) {
            sub = prefs_t(app,
                          "同時提供倉頡三／五代、粵語拼音（跟隨智慧粵語方案）與英譯候選；按 Enter 直接輸出英文原文。",
                          "同时提供仓颉三／五代、粤语拼音（跟随智慧粤语方案）与英译候选；按 Enter 直接输出英文原文。",
                          "Combines Cangjie 3/5, Cantonese (following Smart Cantonese), and English translation simultaneously; press Enter to commit raw ASCII.");
        } else if (!strcmp(id, "Generic-Relaxhk-cin")) {
            sub = prefs_t(app,
                          "Keith Li 基於耶魯個人修訂的 .cin 碼表，提供寬鬆拼法容錯，接受多種常見廣東話懶音變體。",
                          "Keith Li 基于耶鲁个人修订的 .cin 码表，提供宽松拼法容错，接受多种常见广东话懒音变体。",
                          "Keith Li's personal Yale-derived Cantonese .cin table with relaxed spelling tolerance accepting common lazy-sound (懶音) variants.");
        } else if (!strcmp(id, "Generic-NewYale-cin")) {
            sub = prefs_t(app,
                          "多習慣香港粵語單字 .cin 碼表，融合耶魯、劉錫祥、港式英文拼法、教院及廣東拼音（LSHK 粵拼置於末位）。",
                          "多习惯香港粤语单字 .cin 码表，融合耶鲁、刘锡祥、港式英文拼法、教院及广东拼音（LSHK 粤拼置于末位）。",
                          "Multi-habit Hong Kong Cantonese single-character .cin table uniting Yale, Sidney Lau, HK English spellings, EduHK, and Guangdong (LSHK Jyutping last).");
        } else if (kind == TABLE_KIND_CANGJIE) {
            sub = prefs_t(app,
                          "經典倉頡單字碼表（單頁候選按空白鍵直接送出第 1 候選字，保留傳統倉頡手感）。",
                          "经典仓颉单字码表（单页候选按空格键直接送出第 1 候选字，保留传统仓颉手感）。",
                          "Classic Cangjie single-character table (single-page Space commits candidate #1).");
        } else if (kind == TABLE_KIND_QUICK) {
            sub = prefs_t(app,
                          "經典速成兩碼輸入法（支援 Big5 + 香港 HKSCS 常用字集篩選）。",
                          "经典速成两码输入法（支持 Big5 + 香港 HKSCS 常用字符集筛选）。",
                          "Classic 2-key Quick input method with Big5 + Hong Kong HKSCS filtering.");
        }
        gtk_label_set_text(GTK_LABEL(app->gen_subtitle), sub);
        gtk_widget_set_visible(app->gen_subtitle, sub[0] != 0);
        gtk_widget_set_opacity(app->gen_subtitle, 0.55);
    }

    if (kind == TABLE_KIND_BLENDED) {
        show_no_show_all_pane(app->bm_pane);
        if (app->cin_pane) gtk_widget_hide(app->cin_pane);
        refresh_blended_summary(app);
        app->suppress = saved;
        return;
    }

    if (app->bm_pane) gtk_widget_hide(app->bm_pane);
    show_no_show_all_pane(app->cin_pane);

    GenericDraft *draft = generic_draft_for(id, 0);
    KkPlist *gp = kk_linux_plist_open(&app->sess, id);
    kk_linux_seed_generic_doc(&app->sess, gp, id);
    int auto_compose = 0;
    if (draft && draft->valid) {
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->gen_max), draft->max_len > 0 ? draft->max_len : 20);
        ensure_combo_id(app, app->gen_punct, draft->punct, "punct");
        combo_set(app->gen_punct, draft->punct);
        if (app->gen_charset) {
            ensure_combo_id(app, app->gen_charset, draft->charset, "charset");
            combo_set(app->gen_charset, draft->charset);
        }
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_commit), draft->commit_at_max);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_dyn), draft->dyn);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_clear), draft->clear_on_error);
        auto_compose = draft->auto_compose;
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_space), draft->space_first);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_shift), draft->shift_upper);
        if (app->gen_cj_wild) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_cj_wild), draft->cj_wild);
        gtk_entry_set_text(GTK_ENTRY(app->gen_one), draft->one);
        gtk_entry_set_text(GTK_ENTRY(app->gen_more), draft->more);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_uiojkl), draft->uiojkl);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_numpad), draft->numpad);
    } else {
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->gen_max), kk_linux_plist_get_int(gp, "MaximumRadicalLength", 20));
        char *p = kk_linux_plist_get_keep_empty(gp, "UseOverrideTable", "");
        ensure_combo_id(app, app->gen_punct, p, "punct");
        combo_set(app->gen_punct, p);
        free(p);
        if (app->gen_charset) {
            char *cs = kk_linux_plist_get(gp, "UseCharactersSupportedByEncoding", "BIG5-HKSCS");
            ensure_combo_id(app, app->gen_charset, cs, "charset");
            combo_set(app->gen_charset, cs);
            free(cs);
        }
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_commit), kk_linux_plist_get_bool(gp, "ShouldCommitAtMaximumRadicalLength", 0));
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_dyn), kk_linux_plist_get_bool(gp, "UseDynamicFrequency", 1));
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_clear), kk_linux_plist_get_bool(gp, "ClearReadingBufferAtCompositionError", 0));
        auto_compose = kk_linux_plist_get_bool(gp, "ComposeWhileTyping", 0);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_space), kk_linux_plist_get_bool(gp, "UseSpaceAsFirstCandidateSelectionKey", 0));
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_shift), kk_linux_plist_get_bool(gp, "ShiftKeyAlwaysCommitUppercaseCharacters", 0));
        char *one = kk_linux_plist_get_keep_empty(gp, "MatchOneChar", "?");
        gtk_entry_set_text(GTK_ENTRY(app->gen_one), one);
        char *more = kk_linux_plist_get_keep_empty(gp, "MatchZeroOrMoreChar", "*");
        gtk_entry_set_text(GTK_ENTRY(app->gen_more), more);
        if (app->gen_cj_wild) {
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_cj_wild),
                                         (one[0] != 0 || more[0] != 0));
        }
        free(one);
        free(more);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_uiojkl), kk_linux_plist_get_bool(gp, "UseUiojklStrokeKeys", 0));
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_numpad), kk_linux_plist_get_bool(gp, "UseNumpadStrokeKeys", 0));
    }
    if (app->gen_compose_live && app->gen_compose_space) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(auto_compose ? app->gen_compose_live : app->gen_compose_space), TRUE);
    }
    kk_linux_plist_close(gp);
    sync_generic_stroke_visibility(app);
    refresh_stepper_labels(app);
    app->suppress = saved;
}

static void sync_generic_stroke_visibility(PrefsApp *app) {
    if (!app || app->generic_count <= 0 || app->generic_sel < 0 || app->generic_sel >= app->generic_count) return;
    TableModuleKind kind = table_module_kind(app->generic_ids[app->generic_sel]);
    if (kind == TABLE_KIND_BLENDED) {
        show_no_show_all_pane(app->bm_pane);
        if (app->cin_pane) gtk_widget_hide(app->cin_pane);
        return;
    }
    int stroke = (kind == TABLE_KIND_STROKE5);
    int show_charset = (kind == TABLE_KIND_CANGJIE || kind == TABLE_KIND_QUICK);
    int show_max = (kind == TABLE_KIND_CUSTOM);
    int show_commit = (kind == TABLE_KIND_CANGJIE || kind == TABLE_KIND_CUSTOM);
    int show_space = (kind != TABLE_KIND_CANGJIE);
    int show_cj_wild = (kind == TABLE_KIND_CANGJIE);
    int show_custom_wild = (kind == TABLE_KIND_CUSTOM);
    if (app->stroke_box) gtk_widget_set_visible(app->stroke_box, stroke);
    if (app->stroke_frame) {
        gtk_widget_set_visible(app->stroke_frame, stroke);
        if (stroke) gtk_widget_show_all(app->stroke_frame);
    }
    if (app->stroke_note) gtk_widget_set_visible(app->stroke_note, stroke);
    if (app->gen_max_row) gtk_widget_set_visible(app->gen_max_row, show_max);
    if (app->gen_charset_row) gtk_widget_set_visible(app->gen_charset_row, show_charset);
    if (app->gen_commit) gtk_widget_set_visible(app->gen_commit, show_commit);
    if (app->gen_space) gtk_widget_set_visible(app->gen_space, show_space);
    if (app->gen_cj_wild) gtk_widget_set_visible(app->gen_cj_wild, show_cj_wild);
    if (app->gen_wild_frame) gtk_widget_set_visible(app->gen_wild_frame, show_custom_wild);
}

static void on_generic_sel(GtkTreeSelection *sel, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    GtkTreeModel *model;
    GtkTreeIter iter;
    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) return;
    GtkTreePath *path = gtk_tree_model_get_path(model, &iter);
    int next = gtk_tree_path_get_indices(path)[0];
    gtk_tree_path_free(path);
    if (!app->suppress && next != app->generic_sel) {
        commit_generic_pane(app);
    }
    app->generic_sel = next;
    if (app->generic_rm) {
        gtk_widget_set_sensitive(app->generic_rm,
                                 app->generic_sel >= 0 && app->generic_sel < app->generic_count &&
                                 !app->generic_builtin[app->generic_sel]);
    }
    load_generic_pane(app);
}

static void on_import_cin(GtkButton *button, gpointer data) {
    (void)button;
    PrefsApp *app = (PrefsApp *)data;
    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        prefs_t(app, "匯入 .cin...", "导入 .cin...", "Import .cin..."),
        GTK_WINDOW(app->window), GTK_FILE_CHOOSER_ACTION_OPEN,
        prefs_t(app, "取消", "取消", "Cancel"), GTK_RESPONSE_CANCEL,
        prefs_t(app, "匯入", "导入", "Import"), GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_extra_widget(GTK_FILE_CHOOSER(dialog),
        gtk_label_new(prefs_t(app, "選擇 OpenVanilla .cin 輸入法表格", "选择 OpenVanilla .cin 输入法表格", "Choose an OpenVanilla .cin table")));
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        char err[256] = {0};
        if (kk_linux_import_cin(&app->sess, path, err, sizeof(err)) == 0) {
            refresh_generic_list(app);
            fill_reverse_combo(app);
            refresh_general_modules(app);
            select_generic_from_cin_path(app, path);
            if (app->generic_sel >= 0 && app->generic_sel < app->generic_count) {
                enable_general_module(app, app->generic_ids[app->generic_sel]);
            }
            if (app->generic_error) gtk_label_set_text(GTK_LABEL(app->generic_error), "");
        } else if (app->generic_error) {
            gtk_label_set_text(GTK_LABEL(app->generic_error), err);
        } else {
            set_prefs_error(app, err);
        }
        g_free(path);
    }
    gtk_widget_destroy(dialog);
}

static void on_remove_cin(GtkButton *button, gpointer data) {
    (void)button;
    PrefsApp *app = (PrefsApp *)data;
    if (app->generic_sel < 0 || app->generic_builtin[app->generic_sel]) return;
    char err[256] = {0};
    if (kk_linux_remove_cin(&app->sess, app->generic_ids[app->generic_sel], err, sizeof(err)) == 0) {
        refresh_generic_list(app);
        fill_reverse_combo(app);
        refresh_general_modules(app);
        load_generic_pane(app);
        if (app->generic_error) gtk_label_set_text(GTK_LABEL(app->generic_error), "");
    } else if (app->generic_error) {
        if (!strcmp(err, "內建碼表不能移除") || !strcmp(err, "内置码表不能移除") || !strcmp(err, "Built-in tables cannot be removed")) {
            gtk_label_set_text(GTK_LABEL(app->generic_error), prefs_t(app, "內建碼表不能移除", "内置码表不能移除", "Built-in tables cannot be removed"));
        } else if (!strcmp(err, "只能移除自訂 .cin 碼表") || !strcmp(err, "只能移除自定义 .cin 码表") || !strcmp(err, "Only custom .cin tables can be removed")) {
            gtk_label_set_text(GTK_LABEL(app->generic_error), prefs_t(app, "只能移除自訂 .cin 碼表", "只能移除自定义 .cin 码表", "Only custom .cin tables can be removed"));
        } else {
            gtk_label_set_text(GTK_LABEL(app->generic_error), err);
        }
    } else {
        set_prefs_error(app, err);
    }
}

static void fill_preview_appearance(PrefsApp *app, KkAppearance *out) {
    memset(out, 0, sizeof(*out));
    kk_linux_get_appearance(&app->sess, out);
    if (app->horiz) out->horizontal_candidate_panel = !strcmp(combo_id(app->horiz), "horizontal");
    if (app->theme) snprintf(out->theme_mode, sizeof(out->theme_mode), "%s", combo_id(app->theme));
    if (app->font_size) out->candidate_font_size = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->font_size));
    if (app->hi_color) kk_linux_normalize_candidate_color(gtk_entry_get_text(GTK_ENTRY(app->hi_color)), out->highlight_color, sizeof(out->highlight_color));
    if (app->bg_color) kk_linux_normalize_candidate_color(gtk_entry_get_text(GTK_ENTRY(app->bg_color)), out->background_color, sizeof(out->background_color));
    if (app->fg_color) kk_linux_normalize_candidate_color(gtk_entry_get_text(GTK_ENTRY(app->fg_color)), out->text_color, sizeof(out->text_color));
}

static gboolean on_preview_draw(GtkWidget *widget, cairo_t *cr, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    GtkAllocation alloc;
    gtk_widget_get_allocation(widget, &alloc);
    KkAppearance appearance;
    fill_preview_appearance(app, &appearance);
    kk_draw_appearance_preview(cr, &appearance, alloc.width, alloc.height);
    return FALSE;
}

static void refresh_preview(PrefsApp *app) {
    if (!app || !app->preview_area || !GTK_IS_WIDGET(app->preview_area)) return;
    int font = 14;
    if (app->font_size) font = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(app->font_size));
    if (font < 11) font = 11;
    if (font > 32) font = 32;
    int row_w = font * 75 / 10;
    if (row_w < 180) row_w = 180;
    int header_font = font - 1;
    if (header_font < 11) header_font = 11;
    if (header_font > 28) header_font = 28;
    int header_bar_h = header_font + 10;
    if (header_bar_h < 22) header_bar_h = 22;
    int height = 8 + header_bar_h + 8 + 3 * (font + 12) + 16;
    if (height < 120) height = 120;
    /* Live Preview card fills the Appearance group; candidate rows keep the locked width. */
    gtk_widget_set_size_request(app->preview_area, row_w + 24, height);
    gtk_widget_set_hexpand(app->preview_area, TRUE);
    gtk_widget_set_halign(app->preview_area, GTK_ALIGN_FILL);
    gtk_widget_queue_draw(app->preview_area);
}

static void on_preview_changed(GtkWidget *w, gpointer data) {
    (void)w;
    PrefsApp *app = (PrefsApp *)data;
    refresh_preview(app);
    refresh_stepper_labels(app);
    mark_dirty(app);
}

static void refresh_phrases(PrefsApp *app) {
    gtk_list_store_clear(GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(app->phrase_list))));
    GtkListStore *store = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(app->phrase_list)));
    const char *raw_filter = gtk_entry_get_text(GTK_ENTRY(app->phrase_filter));
    while (*raw_filter == ' ' || *raw_filter == '\t') raw_filter++;
    char *filter = g_utf8_strdown(raw_filter, -1);
    int n = kk_linux_phrase_count(&app->sess);
    for (int i = 0; i < n; i++) {
        char *phrase = NULL, *reading = NULL;
        if (kk_linux_phrase_row(&app->sess, i, &phrase, &reading) != 0) continue;
        char *phrase_l = g_utf8_strdown(phrase, -1);
        char *reading_l = g_utf8_strdown(reading, -1);
        if (!filter[0] || strstr(phrase_l, filter) || strstr(reading_l, filter)) {
            GtkTreeIter iter;
            gtk_list_store_append(store, &iter);
            gtk_list_store_set(store, &iter, 0, phrase, 1, reading, 2, i, -1);
        }
        g_free(phrase_l);
        g_free(reading_l);
        free(phrase);
        free(reading);
    }
    g_free(filter);
    int en = kk_linux_exclusion_count(&app->sess);
    if (app->excl_list) {
        GList *children = gtk_container_get_children(GTK_CONTAINER(app->excl_list));
        for (GList *it = children; it; it = it->next) gtk_widget_destroy(GTK_WIDGET(it->data));
        g_list_free(children);
        for (int i = 0; i < en; i++) {
            char *phrase = NULL, *reading = NULL;
            if (kk_linux_exclusion_row(&app->sess, i, &phrase, &reading) != 0) continue;
            GtkWidget *row = gtk_list_box_row_new();
            GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
            gtk_container_set_border_width(GTK_CONTAINER(box), 6);
            GtkWidget *phrase_lab = gtk_label_new(phrase ? phrase : "");
            gtk_widget_set_halign(phrase_lab, GTK_ALIGN_START);
            PangoAttrList *attrs = pango_attr_list_new();
            pango_attr_list_insert(attrs, pango_attr_weight_new(PANGO_WEIGHT_MEDIUM));
            gtk_label_set_attributes(GTK_LABEL(phrase_lab), attrs);
            pango_attr_list_unref(attrs);
            GtkWidget *reading_lab = gtk_label_new(reading ? reading : "");
            gtk_widget_set_halign(reading_lab, GTK_ALIGN_START);
            gtk_widget_set_opacity(reading_lab, 0.7);
            GtkWidget *restore = gtk_button_new_with_label(prefs_t(app, "恢復", "恢复", "Restore"));
            g_object_set_data_full(G_OBJECT(restore), "kk-phrase", g_strdup(phrase ? phrase : ""), g_free);
            g_object_set_data_full(G_OBJECT(restore), "kk-reading", g_strdup(reading ? reading : ""), g_free);
            g_object_set_data(G_OBJECT(restore), "kk-app", app);
            g_signal_connect(restore, "clicked", G_CALLBACK(on_excl_restore), app);
            gtk_box_pack_start(GTK_BOX(box), phrase_lab, FALSE, FALSE, 0);
            gtk_box_pack_start(GTK_BOX(box), reading_lab, TRUE, TRUE, 0);
            gtk_box_pack_end(GTK_BOX(box), restore, FALSE, FALSE, 0);
            gtk_container_add(GTK_CONTAINER(row), box);
            gtk_list_box_insert(GTK_LIST_BOX(app->excl_list), row, -1);
            free(phrase);
            free(reading);
        }
        gtk_widget_show_all(app->excl_list);
    }
    int shown = gtk_tree_model_iter_n_children(GTK_TREE_MODEL(store), NULL);
    if (app->phrase_empty_banner) {
        if (shown == 0) {
            const char *msg = (n == 0)
                ? prefs_t(app,
                          "尚未建立個人詞彙。可在下方輸入常用詞組，或匯入個人詞庫檔案。",
                          "尚未建立个人词汇。可在下方输入常用词组，或导入个人词库文件。",
                          "No custom phrases yet. Add a phrase below or import a user phrase file.")
                : prefs_t(app,
                          "沒有符合目前搜尋條件的詞彙。",
                          "没有符合当前搜索条件的词汇。",
                          "No phrases match the current filter.");
            gtk_label_set_text(GTK_LABEL(app->phrase_empty_banner), msg);
            gtk_widget_show(app->phrase_empty_banner);
        } else {
            gtk_widget_hide(app->phrase_empty_banner);
        }
    }
    if (app->phrase_count) {
        char count[64];
        snprintf(count, sizeof(count), "%s %d", prefs_t(app, "共", "共", "Total"), shown);
        gtk_label_set_text(GTK_LABEL(app->phrase_count), count);
    }
    if (app->excl_btn) {
        char label[80];
        snprintf(label, sizeof(label), prefs_t(app, "管理已排除詞彙 (%d)", "管理已排除词汇 (%d)", "Exclusions (%d)"), en);
        gtk_button_set_label(GTK_BUTTON(app->excl_btn), label);
    }
    refresh_phrase_actions(app);
}

static void on_phrase_filter(GtkEditable *e, gpointer data) {
    (void)e;
    refresh_phrases((PrefsApp *)data);
}

static void autofill_phrase_reading(PrefsApp *app) {
    const char *phrase = gtk_entry_get_text(GTK_ENTRY(app->phrase_text));
    while (*phrase == ' ' || *phrase == '\t') phrase++;
    if (!phrase[0]) {
        gtk_entry_set_text(GTK_ENTRY(app->phrase_reading), "");
        return;
    }
    const char *mode = app->phrase_mode ? combo_id(app->phrase_mode) : "Cantonese";
    const char *scheme = app->canto_scheme ? combo_id(app->canto_scheme) : "NewYale";
    GString *joined = g_string_new("");
    const char *p = phrase;
    while (*p) {
        const char *next = g_utf8_next_char(p);
        char ch[8] = {0};
        memcpy(ch, p, (size_t)(next - p));
        char query[64];
        if (!strcmp(mode, "Cantonese")) {
            snprintf(query, sizeof(query), "@CANTO_SCHEME:%s:%s", scheme, ch);
        } else if (!strcmp(mode, "Pinyin")) {
            snprintf(query, sizeof(query), "@PINYIN:%s", ch);
        } else {
            snprintf(query, sizeof(query), "%s", ch);
        }
        char *readings = kk_linux_phrase_reading_for_char(&app->sess, query);
        if ((!readings || !readings[0]) && !strcmp(mode, "Cantonese")) {
            free(readings);
            snprintf(query, sizeof(query), "@CANTO:%s", ch);
            readings = kk_linux_phrase_reading_for_char(&app->sess, query);
        }
        if (readings && readings[0]) {
            char *bar = strchr(readings, '|');
            if (bar) *bar = 0;
            if (joined->len) g_string_append_c(joined, ' ');
            g_string_append(joined, readings);
        }
        free(readings);
        p = next;
    }
    gtk_entry_set_text(GTK_ENTRY(app->phrase_reading), joined->str);
    g_string_free(joined, TRUE);
}

static void refresh_phrase_actions(PrefsApp *app) {
    if (app->phrase_add) {
        const char *phrase = gtk_entry_get_text(GTK_ENTRY(app->phrase_text));
        while (*phrase == ' ' || *phrase == '\t') phrase++;
        gtk_widget_set_sensitive(app->phrase_add, phrase[0] != 0);
    }
    GtkTreeSelection *sel = app->phrase_list ? gtk_tree_view_get_selection(GTK_TREE_VIEW(app->phrase_list)) : NULL;
    int has_sel = sel && gtk_tree_selection_get_selected(sel, NULL, NULL);
    if (app->phrase_edit) gtk_widget_set_sensitive(app->phrase_edit, has_sel);
    if (app->phrase_del) gtk_widget_set_sensitive(app->phrase_del, has_sel);
}

static void on_phrase_text_changed(GtkEditable *e, gpointer data) {
    (void)e;
    PrefsApp *app = (PrefsApp *)data;
    autofill_phrase_reading(app);
    refresh_phrase_actions(app);
}

static void on_phrase_sel(GtkTreeSelection *sel, gpointer data) {
    (void)sel;
    refresh_phrase_actions((PrefsApp *)data);
}

static void on_phrase_mode_changed(GtkComboBox *box, gpointer data) {
    (void)box;
    PrefsApp *app = (PrefsApp *)data;
    if (app->suppress) return;
    gtk_entry_set_text(GTK_ENTRY(app->phrase_reading), "");
    autofill_phrase_reading(app);
}

static void normalize_phrase_reading(PrefsApp *app, const char *raw, char *out, size_t out_len) {
    const char *mode = app->phrase_mode ? combo_id(app->phrase_mode) : "Cantonese";
    const char *scheme = app->canto_scheme ? combo_id(app->canto_scheme) : "newyale";
    kk_linux_normalize_phrase_add(mode, scheme, raw, out, out_len);
}

static void on_phrase_add(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    const char *phrase = gtk_entry_get_text(GTK_ENTRY(app->phrase_text));
    const char *reading = gtk_entry_get_text(GTK_ENTRY(app->phrase_reading));
    if (!phrase[0] || !reading[0]) {
        return;
    }
    if (!strncmp(reading, "粵簡:", strlen("粵簡:")) || !g_ascii_strncasecmp(reading, "ca:", 3)) {
        set_phrase_status(app, prefs_t(app, "無法新增詞彙，請檢查讀音格式。", "无法新增词汇，请检查读音格式。", "Failed to add phrase. Check reading format."));
        return;
    }
    char final_reading[512];
    normalize_phrase_reading(app, reading, final_reading, sizeof(final_reading));
    if (!kk_linux_phrase_add(&app->sess, phrase, final_reading)) {
        set_phrase_status(app, prefs_t(app, "無法新增詞彙，請檢查讀音格式。", "无法新增词汇，请检查读音格式。", "Failed to add phrase. Check reading format."));
        return;
    }
    char added_msg[256];
    snprintf(added_msg, sizeof(added_msg), prefs_t(app, "已新增詞彙：%s", "已新增词汇：%s", "Added phrase: %s"), phrase);
    set_phrase_status(app, added_msg);
    gtk_entry_set_text(GTK_ENTRY(app->phrase_text), "");
    gtk_entry_set_text(GTK_ENTRY(app->phrase_reading), "");
    refresh_phrases(app);
    kk_linux_signal_config_reload(app->sess.user_dir);
}

static void phrase_reading_flags(PrefsApp *app, const char *phrase, const char *reading, const char *candidate,
                                int *count, int *has_old, int *has_new) {
    int n = kk_linux_phrase_count(&app->sess);
    *count = 0;
    *has_old = 0;
    *has_new = 0;
    for (int i = 0; i < n; i++) {
        char *row_phrase = NULL, *row_reading = NULL;
        if (kk_linux_phrase_row(&app->sess, i, &row_phrase, &row_reading) != 0) continue;
        if (row_phrase && phrase && !strcmp(row_phrase, phrase)) {
            (*count)++;
            if (reading && row_reading && !strcmp(row_reading, reading)) *has_old = 1;
            if (candidate && row_reading && !strcmp(row_reading, candidate)) *has_new = 1;
        }
        free(row_phrase);
        free(row_reading);
    }
}

static void on_phrase_edit(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(app->phrase_list));
    GtkTreeModel *model;
    GtkTreeIter iter;
    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) return;
    char *phrase = NULL, *reading = NULL;
    gtk_tree_model_get(model, &iter, 0, &phrase, 1, &reading, -1);
    char title[256];
    snprintf(title, sizeof(title), "%s %s",
             prefs_t(app, "編輯詞彙讀音：", "编辑词汇读音：", "Edit Phrase Reading:"),
             phrase ? phrase : "");
    GtkWidget *dialog = gtk_dialog_new_with_buttons("",
                                                    GTK_WINDOW(app->window), GTK_DIALOG_MODAL,
                                                    prefs_t(app, "取消", "取消", "Cancel"), GTK_RESPONSE_CANCEL,
                                                    prefs_t(app, "儲存", "保存", "Save"), GTK_RESPONSE_ACCEPT, NULL);
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_container_set_border_width(GTK_CONTAINER(content), 18);
    gtk_box_set_spacing(GTK_BOX(content), 12);
    GtkWidget *headline = gtk_label_new(title);
    gtk_widget_set_halign(headline, GTK_ALIGN_START);
    prefs_headline(headline);
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(entry), reading ? reading : "");
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry), prefs_t(app,
        "讀音（保留 粵: / 粵調: / 粵耶: / 拼: 或注音）",
        "读音（保留 粵: / 粵调: / 粵耶: / 拼: 或注音）",
        "Reading (e.g. 粵: / 粵調: / 粵耶: / 拼: or Bopomofo)"));
    lock_field_width(entry, 340);
    gtk_dialog_set_default_response(GTK_DIALOG(dialog), GTK_RESPONSE_ACCEPT);
    gtk_entry_set_activates_default(GTK_ENTRY(entry), TRUE);
    gtk_box_pack_start(GTK_BOX(content), headline, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(content), lock_field_box(entry, 340), FALSE, FALSE, 0);
    gtk_widget_show_all(dialog);
    gtk_widget_grab_focus(entry);
    while (phrase) {
        gint resp = gtk_dialog_run(GTK_DIALOG(dialog));
        if (resp != GTK_RESPONSE_ACCEPT) break;
        const char *next = gtk_entry_get_text(GTK_ENTRY(entry));
        while (*next == ' ' || *next == '\t') next++;
        if (!next[0]) {
            set_phrase_status(app, prefs_t(app, "讀音不可為空。", "读音不可为空。", "Reading cannot be empty."));
            continue;
        }
        if (!strncmp(next, "粵簡:", strlen("粵簡:")) || !g_ascii_strncasecmp(next, "ca:", 3)) {
            set_phrase_status(app, prefs_t(app, "無法更新讀音，請檢查格式。", "无法更新读音，请检查格式。", "Failed to update phrase reading. Check format."));
            continue;
        }
        char candidate[256];
        char scheme[32];
        snprintf(scheme, sizeof(scheme), "%s", app->canto_scheme ? combo_id(app->canto_scheme) : "newyale");
        kk_linux_normalize_phrase_update(reading, scheme, next, candidate, sizeof(candidate));
        int before_count = 0, unused_old = 0, unused_new = 0;
        phrase_reading_flags(app, phrase, reading, candidate, &before_count, &unused_old, &unused_new);
        if (!kk_linux_phrase_add(&app->sess, phrase, candidate)) {
            set_phrase_status(app, prefs_t(app, "無法更新讀音，請檢查格式。", "无法更新读音，请检查格式。", "Failed to update phrase reading. Check format."));
            continue;
        }
        {
            int after_count = 0, has_old = 0, has_new = 0;
            phrase_reading_flags(app, phrase, reading, candidate, &after_count, &has_old, &has_new);
            if (reading && strcmp(reading, candidate) &&
                (after_count > before_count || (has_old && has_new))) {
                if (!kk_linux_phrase_delete_phrase(&app->sess, phrase, reading)) {
                    set_phrase_status(app, prefs_t(app,
                        "已新增新讀音，但無法移除舊讀音（請檢查詞庫資料庫權限）。",
                        "已添加新读音，但无法移除旧读音（请检查词库数据库权限）。",
                        "Added new reading, but failed to remove the old reading (check phrase DB permissions)."));
                    refresh_phrases(app);
                    break;
                }
            }
        }
        char updated[256];
        snprintf(updated, sizeof(updated), prefs_t(app, "已更新詞彙：%s", "已更新词汇：%s", "Updated phrase: %s"), phrase);
        set_phrase_status(app, updated);
        refresh_phrases(app);
        kk_linux_signal_config_reload(app->sess.user_dir);
        break;
    }
    gtk_widget_destroy(dialog);
    g_free(phrase);
    g_free(reading);
}

static void on_phrase_del(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(app->phrase_list));
    GtkTreeModel *model;
    GtkTreeIter iter;
    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) return;
    int idx = 0;
    gtk_tree_model_get(model, &iter, 2, &idx, -1);
    if (!kk_linux_phrase_delete(&app->sess, idx)) {
        const char *msg = prefs_t(app,
            "刪除詞彙失敗：無法更新詞庫資料庫。",
            "删除词汇失败：无法更新词库数据库。",
            "Failed to delete phrase: could not update the user phrase database.");
        set_phrase_status(app, msg);
        set_prefs_error(app, msg);
        refresh_phrases(app);
        return;
    }
    set_prefs_error(app, "");
    set_phrase_status(app, prefs_t(app, "已刪除選取詞彙。", "已删除选中词汇。", "Deleted selected phrase."));
    refresh_phrases(app);
    kk_linux_signal_config_reload(app->sess.user_dir);
}

static void on_excl_manage(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        "",
        GTK_WINDOW(app->window), GTK_DIALOG_MODAL,
        prefs_t(app, "關閉", "关闭", "Close"), GTK_RESPONSE_CLOSE, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dialog), 440, 280);
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_container_set_border_width(GTK_CONTAINER(content), 16);
    gtk_box_set_spacing(GTK_BOX(content), 10);
    GtkWidget *headline = gtk_label_new(prefs_t(app, "已排除的候選詞彙", "已排除的候选词汇", "Excluded Phrases"));
    gtk_widget_set_halign(headline, GTK_ALIGN_START);
    prefs_headline(headline);
    gtk_box_pack_start(GTK_BOX(content), headline, FALSE, FALSE, 0);
    GtkWidget *excl_scroll = bordered_list(app->excl_list);
    gtk_widget_set_size_request(excl_scroll, 440, 240);
    gtk_box_pack_start(GTK_BOX(content), excl_scroll, TRUE, TRUE, 0);
    gtk_widget_show_all(dialog);
    gtk_dialog_run(GTK_DIALOG(dialog));
    GtkWidget *parent = gtk_widget_get_parent(app->excl_list);
    if (parent) gtk_container_remove(GTK_CONTAINER(parent), app->excl_list);
    gtk_widget_destroy(dialog);
}

static void on_phrase_row(GtkTreeView *tv, GtkTreePath *path, GtkTreeViewColumn *col, gpointer data) {
    (void)tv;
    (void)path;
    (void)col;
    on_phrase_edit(NULL, data);
}

static void on_excl_restore(GtkButton *b, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    const char *phrase = (const char *)g_object_get_data(G_OBJECT(b), "kk-phrase");
    const char *reading = (const char *)g_object_get_data(G_OBJECT(b), "kk-reading");
    if (phrase && phrase[0]) {
        if (!kk_linux_exclusion_remove(&app->sess, phrase, reading ? reading : "")) {
            const char *msg = prefs_t(app,
                "恢復排除詞彙失敗：無法更新詞庫資料庫。",
                "恢复排除词汇失败：无法更新词库数据库。",
                "Failed to restore excluded phrase: could not update the user phrase database.");
            set_phrase_status(app, msg);
            set_prefs_error(app, msg);
            GtkWidget *parent_win = gtk_widget_get_toplevel(GTK_WIDGET(b));
            GtkWidget *err_dlg = gtk_message_dialog_new(
                GTK_IS_WINDOW(parent_win) ? GTK_WINDOW(parent_win) : GTK_WINDOW(app->window),
                GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE, "%s", msg);
            gtk_dialog_run(GTK_DIALOG(err_dlg));
            gtk_widget_destroy(err_dlg);
            refresh_phrases(app);
            return;
        }
        set_prefs_error(app, "");
        kk_linux_signal_config_reload(app->sess.user_dir);
    }
    refresh_phrases(app);
}

static void on_phrase_import(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    GtkWidget *dialog = gtk_file_chooser_dialog_new(prefs_t(app, "匯入詞庫...", "导入词库...", "Import..."), GTK_WINDOW(app->window),
                                                    GTK_FILE_CHOOSER_ACTION_OPEN,
                                                    prefs_t(app, "取消", "取消", "Cancel"), GTK_RESPONSE_CANCEL,
                                                    prefs_t(app, "匯入", "导入", "Import"), GTK_RESPONSE_ACCEPT, NULL);
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        int before = kk_linux_phrase_count(&app->sess);
        int ok = path ? kk_linux_phrase_import(&app->sess, path) : 0;
        g_free(path);
        if (!ok) {
            const char *msg = prefs_t(app,
                "匯入詞庫失敗：檔案無法讀取或格式無效。",
                "导入词库失败：文件无法读取或格式无效。",
                "Failed to import phrases: file is unreadable or has an invalid format.");
            set_phrase_status(app, msg);
            set_prefs_error(app, msg);
        } else {
            int after = kk_linux_phrase_count(&app->sess);
            int delta = after - before;
            char msg[192];
            if (delta > 0) {
                snprintf(msg, sizeof(msg),
                         prefs_t(app,
                                 "已匯入詞庫（新增 %d 筆，共 %d 筆詞彙）",
                                 "已导入词库（新增 %d 条，共 %d 条词汇）",
                                 "Imported phrases (%d added, %d total)"),
                         delta, after);
            } else {
                snprintf(msg, sizeof(msg),
                         prefs_t(app,
                                 "已匯入詞庫（目前共 %d 筆詞彙）",
                                 "已导入词库（当前共 %d 条词汇）",
                                 "Imported user phrase file (%d total phrases)"),
                         after);
            }
            set_prefs_error(app, "");
            set_phrase_status(app, msg);
            refresh_phrases(app);
            kk_linux_reload(&app->sess);
            kk_linux_signal_config_reload(app->sess.user_dir);
        }
    }
    gtk_widget_destroy(dialog);
}

static void on_phrase_export(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    GtkWidget *dialog = gtk_file_chooser_dialog_new(prefs_t(app, "匯出詞庫...", "导出词库...", "Export..."), GTK_WINDOW(app->window),
                                                    GTK_FILE_CHOOSER_ACTION_SAVE,
                                                    prefs_t(app, "取消", "取消", "Cancel"), GTK_RESPONSE_CANCEL,
                                                    prefs_t(app, "匯出", "导出", "Export"), GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog), "KeyKeyUserPhrases.txt");
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        int ok = path ? kk_linux_phrase_export(&app->sess, path) : 0;
        g_free(path);
        if (!ok) {
            const char *msg = prefs_t(app,
                "匯出詞庫失敗：無法寫入目標檔案。",
                "导出词库失败：无法写入目标文件。",
                "Failed to export phrases: could not write destination file.");
            set_phrase_status(app, msg);
            set_prefs_error(app, msg);
        } else {
            int total = kk_linux_phrase_count(&app->sess);
            char msg[160];
            snprintf(msg, sizeof(msg), prefs_t(app, "已匯出 %d 筆詞彙", "已导出 %d 条词汇", "Exported %d phrases"), total);
            set_prefs_error(app, "");
            set_phrase_status(app, msg);
        }
    }
    gtk_widget_destroy(dialog);
}

static int custom_assoc_can_reset(PrefsApp *app) {
    return (app->custom_assoc_heads > 0 && app->custom_assoc_text && app->custom_assoc_text[0]) ||
           app->custom_assoc_has_file;
}

static void localize_assoc_error(PrefsApp *app, const char *err, char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    if (!err || !err[0]) {
        snprintf(out, out_len, "%s", prefs_t(app, "無法匯入自訂聯想詞表。", "无法导入自定义联想词表。", "Could not import custom associated-phrase table."));
        return;
    }
    int line_no = 0;
    if (!strcmp(err, "The custom associated-phrase file is empty.")) {
        snprintf(out, out_len, "%s", prefs_t(app, "自訂聯想詞檔案是空的。", "自定义联想词文件是空的。", err));
    } else if (strstr(err, "4 MiB normalized UTF-8 size limit")) {
        snprintf(out, out_len, "%s", prefs_t(app, "轉換為 UTF-8 後超過 4 MiB 上限。", "转换为 UTF-8 后超过 4 MiB 上限。", err));
    } else if (strstr(err, "4 MiB size limit")) {
        snprintf(out, out_len, "%s", prefs_t(app, "檔案超過 4 MiB 上限。", "文件超过 4 MiB 上限。", err));
    } else if (strstr(err, "Binary NUL")) {
        snprintf(out, out_len, "%s", prefs_t(app, "檔案包含無效的二進位 NUL 字元。", "文件包含无效的二进制 NUL 字符。", err));
    } else if (strstr(err, "No valid associated-phrase entries")) {
        snprintf(out, out_len, "%s", prefs_t(app, "檔案內沒有有效的聯想詞條目。", "文件内没有有效的联想词条目。", err));
    } else if (sscanf(err, "Line %d has no continuation tails after the delimiter.", &line_no) == 1 &&
               strstr(err, "has no continuation tails after the delimiter.")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行分隔符號後缺少接續詞尾。", "第 %d 行分隔符后缺少接续词尾。", "Line %d has no continuation tails after the delimiter."), line_no);
    } else if (sscanf(err, "Line %d has no valid continuation tails.", &line_no) == 1 &&
               strstr(err, "has no valid continuation tails.")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行沒有有效的接續詞尾。", "第 %d 行没有有效的接续词尾。", "Line %d has no valid continuation tails."), line_no);
    } else if (sscanf(err, "Line %d contains an invalid control character.", &line_no) == 1 &&
               strstr(err, "invalid control character")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行包含無效的控制字元。", "第 %d 行包含无效的控制字符。", "Line %d contains an invalid control character."), line_no);
    } else if (sscanf(err, "Line %d is incomplete", &line_no) == 1 && strstr(err, "is incomplete")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行格式不完整（需為 2 字以上詞組或「字頭<TAB>詞尾1,詞尾2」）。", "第 %d 行格式不完整（需为 2 字以上词组或“字头<TAB>词尾1,词尾2”）。", "Line %d is incomplete (expected a 2+ character phrase or 'head<TAB>tail1,tail2')."), line_no);
    } else if (sscanf(err, "Line %d contains an invalid or overly long tail", &line_no) == 1 && strstr(err, "overly long tail")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行詞尾格式無效或超過 16 字上限。", "第 %d 行词尾格式无效或超过 16 字上限。", "Line %d contains an invalid or overly long tail (>16 characters)."), line_no);
    } else if (sscanf(err, "Line %d contains an invalid or overly long phrase", &line_no) == 1 && strstr(err, "overly long phrase")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行詞組格式無效或超過 17 字上限。", "第 %d 行词组格式无效或超过 17 字上限。", "Line %d contains an invalid or overly long phrase (>17 characters)."), line_no);
    } else if (sscanf(err, "Line %d contains unexpected whitespace", &line_no) == 1 && strstr(err, "unexpected whitespace")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行詞組內含未預期的空白或分隔符號。", "第 %d 行词组内含未预期的空白或分隔符。", "Line %d contains unexpected whitespace or delimiter inside a phrase."), line_no);
    } else {
        snprintf(out, out_len, "%s", err);
    }
}

static void localize_english_error(PrefsApp *app, const char *err, char *out, size_t out_len) {
    if (!out || out_len == 0) return;
    if (!err || !err[0]) {
        snprintf(out, out_len, "%s", prefs_t(app, "檔案格式無效。", "文件格式无效。", "Invalid file."));
        return;
    }
    int line_no = 0;
    if (!strcmp(err, "The custom English translation file is empty.")) {
        snprintf(out, out_len, "%s", prefs_t(app, "自訂英譯詞表檔案是空的。", "自定义英译词表文件是空的。", err));
    } else if (strstr(err, "4 MiB normalized UTF-8 size limit")) {
        snprintf(out, out_len, "%s", prefs_t(app, "轉換為 UTF-8 後超過 4 MiB 上限。", "转换为 UTF-8 后超过 4 MiB 上限。", err));
    } else if (strstr(err, "4 MiB size limit")) {
        snprintf(out, out_len, "%s", prefs_t(app, "檔案超過 4 MiB 上限。", "文件超过 4 MiB 上限。", err));
    } else if (strstr(err, "Binary NUL")) {
        snprintf(out, out_len, "%s", prefs_t(app, "檔案包含無效的二進位 NUL 字元。", "文件包含无效的二进制 NUL 字符。", err));
    } else if (strstr(err, "No valid English translation entries")) {
        snprintf(out, out_len, "%s", prefs_t(app, "檔案內沒有有效的英譯詞條目。", "文件内没有有效的英译词条目。", err));
    } else if (sscanf(err, "Line %d English key must contain only ASCII letters A-Z.", &line_no) == 1 &&
               strstr(err, "only ASCII letters A-Z.")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行英文鍵值只可包含英文字母 A-Z。", "第 %d 行英文键值只可包含英文字母 A-Z。", "Line %d English key must contain only ASCII letters A-Z."), line_no);
    } else if (sscanf(err, "Line %d must start with a 1-24 letter English word", &line_no) == 1 &&
               strstr(err, "1-24 letter English word")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行必須以 1–24 個英文字母開頭，並接 Tab、「=」或空白。", "第 %d 行必须以 1–24 个英文字母开头，并接 Tab、“=”或空格。", "Line %d must start with a 1-24 letter English word followed by TAB, '=', or space."), line_no);
    } else if (sscanf(err, "Line %d has no translations after the English word.", &line_no) == 1 &&
               strstr(err, "has no translations")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行英文單字後缺少譯詞。", "第 %d 行英文单词后缺少译词。", "Line %d has no translations after the English word."), line_no);
    } else if (sscanf(err, "Line %d has no valid translation candidates.", &line_no) == 1 &&
               strstr(err, "no valid translation candidates")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行沒有有效的譯詞候選。", "第 %d 行没有有效的译词候选。", "Line %d has no valid translation candidates."), line_no);
    } else if (sscanf(err, "Line %d translation candidate cannot start with", &line_no) == 1 &&
               strstr(err, "cannot start with")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行譯詞不可由「=」、「:」或「：」開頭。", "第 %d 行译词不可由“=”、“:”或“：”开头。", "Line %d translation candidate cannot start with '=', ':', or '：'."), line_no);
    } else if (sscanf(err, "Line %d contains an invalid or overly long translation", &line_no) == 1 &&
               strstr(err, "overly long translation")) {
        snprintf(out, out_len, prefs_t(app, "第 %d 行譯詞格式無效或超過 24 字上限。", "第 %d 行译词格式无效或超过 24 字上限。", "Line %d contains an invalid or overly long translation (>24 characters)."), line_no);
    } else {
        snprintf(out, out_len, "%s", err);
    }
}

static void load_custom_assoc_from_disk(PrefsApp *app) {
    free(app->custom_assoc_text);
    app->custom_assoc_text = NULL;
    app->custom_assoc_heads = 0;
    app->custom_assoc_tails = 0;
    app->custom_assoc_dirty = 0;
    app->custom_assoc_has_file = 0;
    char path[4200];
    snprintf(path, sizeof(path), "%s/CustomAssociatedPhrases.txt", app->sess.user_dir);
    FILE *f = fopen(path, "rb");
    if (!f) return;
    app->custom_assoc_has_file = 1;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return; }
    long n = ftell(f);
    if (n < 0 || fseek(f, 0, SEEK_SET) != 0) { fclose(f); return; }
    unsigned char *buf = (unsigned char *)malloc(n > 0 ? (size_t)n : 1);
    size_t got = (buf && n > 0) ? fread(buf, 1, (size_t)n, f) : 0;
    fclose(f);
    char err[256] = {0};
    if (buf && kk_linux_parse_custom_assoc(buf, got, &app->custom_assoc_text, &app->custom_assoc_heads,
                                           &app->custom_assoc_tails, err, sizeof(err)) != 0) {
        app->custom_assoc_heads = 0;
        app->custom_assoc_tails = 0;
    }
    free(buf);
}

static int save_custom_assoc_if_dirty(PrefsApp *app) {
    if (!app->custom_assoc_dirty) return 1;
    char dest[4200];
    snprintf(dest, sizeof(dest), "%s/CustomAssociatedPhrases.txt", app->sess.user_dir);
    if (!app->custom_assoc_text || !app->custom_assoc_text[0]) {
        if (unlink(dest) != 0 && errno != ENOENT) return 0;
        (void)kk_linux_sync_parent_dir(dest);
        app->custom_assoc_has_file = 0;
        app->custom_assoc_dirty = 0;
        return 1;
    }
    if (kk_linux_write_atomic(dest, app->custom_assoc_text, strlen(app->custom_assoc_text), 1) != 0) {
        return 0;
    }
    app->custom_assoc_has_file = 1;
    app->custom_assoc_dirty = 0;
    return 1;
}

static void select_generic_from_cin_path(PrefsApp *app, const char *path) {
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    char id[160];
    snprintf(id, sizeof(id), "Generic-");
    size_t used = strlen(id);
    for (const char *p = base; *p && used + 1 < sizeof(id); p++) {
        id[used++] = (*p == '.') ? '-' : *p;
    }
    id[used] = 0;
    for (int i = 0; i < app->generic_count; i++) {
        if (!strcasecmp(app->generic_ids[i], id)) {
            app->generic_sel = i;
            refresh_generic_list(app);
            load_generic_pane(app);
            sync_generic_stroke_visibility(app);
            return;
        }
    }
}

static void refresh_assoc_controls(PrefsApp *app) {
    int on = app->assoc && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->assoc));
    int can_reset = custom_assoc_can_reset(app);
    if (app->assoc_mode) gtk_widget_set_sensitive(app->assoc_mode, on);
    if (app->assoc_space_pages) gtk_widget_set_sensitive(app->assoc_space_pages, on);
    if (app->assoc_imp) gtk_widget_set_sensitive(app->assoc_imp, on);
    if (app->assoc_rst) gtk_widget_set_sensitive(app->assoc_rst, on && can_reset);
}

static void set_assoc_error_label(GtkWidget *label, const char *text) {
    if (!label) return;
    if (!text || !text[0]) {
        gtk_label_set_text(GTK_LABEL(label), "");
        return;
    }
    gchar *esc = g_markup_escape_text(text, -1);
    char markup[768];
    snprintf(markup, sizeof(markup), "<span foreground=\"#c0392b\" size=\"small\">%s</span>", esc ? esc : "");
    g_free(esc);
    gtk_label_set_markup(GTK_LABEL(label), markup);
}

static void set_assoc_error(PrefsApp *app, const char *text) {
    set_assoc_error_label(app->assoc_error, text);
}

static void refresh_assoc_status(PrefsApp *app) {
    const char *text = NULL;
    char msg[160];
    if (app->custom_assoc_heads > 0 && app->custom_assoc_text && app->custom_assoc_text[0]) {
        snprintf(msg, sizeof(msg), prefs_t(app, "已載入 %d 個字頭（%d 組詞尾，優先套用）", "已加载 %d 个字头（%d 组词尾，优先套用）", "%d heads (%d tails, top priority)"),
                 app->custom_assoc_heads, app->custom_assoc_tails);
        text = msg;
    } else if (app->custom_assoc_has_file) {
        text = prefs_t(app, "偵測到格式無效的自訂檔（可重設）", "检测到格式无效的自定义文件（可重置）", "Invalid custom file on disk (can reset)");
    } else {
        text = prefs_t(app, "未設定（使用內建詞庫）", "未设置（使用内置词库）", "None (built-in lexicon)");
    }
    if (app->assoc_status) gtk_label_set_text(GTK_LABEL(app->assoc_status), text);
    refresh_assoc_controls(app);
}

static void on_assoc_import(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    GtkWidget *dialog = gtk_file_chooser_dialog_new(prefs_t(app, "匯入詞表...", "导入词表...", "Import..."), GTK_WINDOW(app->window),
                                                    GTK_FILE_CHOOSER_ACTION_OPEN,
                                                    prefs_t(app, "取消", "取消", "Cancel"), GTK_RESPONSE_CANCEL,
                                                    prefs_t(app, "匯入", "导入", "Import"), GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_extra_widget(GTK_FILE_CHOOSER(dialog),
        gtk_label_new(prefs_t(app, "匯入自訂聯想詞表（支援 .txt / .tsv / .csv，UTF-8 / UTF-16 / Big5）", "导入自定义联想词表（支持 .txt / .tsv / .csv，UTF-8 / UTF-16 / Big5）", "Import Custom Associated Phrases Table (.txt / .tsv / .csv, UTF-8 / UTF-16 / Big5)")));
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        FILE *in = fopen(path, "rb");
        if (!in) {
            set_assoc_error(app, prefs_t(app, "找不到指定的自訂聯想詞檔案。", "找不到指定的自定义联想词文件。", "Selected custom associated-phrase file was not found."));
        } else {
            if (fseek(in, 0, SEEK_END) != 0) {
                set_assoc_error(app, prefs_t(app, "無法讀取指定的自訂聯想詞檔案。", "无法读取指定的自定义联想词文件。", "Could not read the selected custom associated-phrase file."));
                fclose(in);
                g_free(path);
                refresh_assoc_status(app);
                gtk_widget_destroy(dialog);
                return;
            }
            long n = ftell(in);
            if (n < 0 || fseek(in, 0, SEEK_SET) != 0) {
                set_assoc_error(app, prefs_t(app, "無法讀取指定的自訂聯想詞檔案。", "无法读取指定的自定义联想词文件。", "Could not read the selected custom associated-phrase file."));
            } else if (n > 4 * 1024 * 1024) {
                char msg[320];
                snprintf(msg, sizeof(msg), "%s%s",
                         prefs_t(app, "無法匯入自訂聯想詞表：", "无法导入自定义联想词表：", "Could not import custom associated-phrase table: "),
                         prefs_t(app, "檔案超過 4 MiB 上限。", "文件超过 4 MiB 上限。", "File exceeds the 4 MiB size limit."));
                set_assoc_error(app, msg);
            } else {
                unsigned char *buf = (unsigned char *)malloc(n > 0 ? (size_t)n : 1);
                size_t got = (buf && n > 0) ? fread(buf, 1, (size_t)n, in) : 0;
                char *normalized = NULL;
                int heads = 0, tails = 0;
                char err[256] = {0};
                if (buf && kk_linux_parse_custom_assoc(buf, got, &normalized, &heads, &tails, err, sizeof(err)) == 0) {
                    free(app->custom_assoc_text);
                    app->custom_assoc_text = normalized;
                    app->custom_assoc_heads = heads;
                    app->custom_assoc_tails = tails;
                    app->custom_assoc_dirty = 1;
                    set_assoc_error(app, "");
                    mark_dirty(app);
                    normalized = NULL;
                } else {
                    char localized[256];
                    char msg[320];
                    localize_assoc_error(app, err, localized, sizeof(localized));
                    snprintf(msg, sizeof(msg), "%s%s",
                             prefs_t(app, "無法匯入自訂聯想詞表：", "无法导入自定义联想词表：", "Could not import custom associated-phrase table: "),
                             localized);
                    set_assoc_error(app, msg);
                }
                free(normalized);
                free(buf);
            }
            fclose(in);
        }
        g_free(path);
        refresh_assoc_status(app);
    }
    gtk_widget_destroy(dialog);
}

static void on_assoc_reset(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    if (!custom_assoc_can_reset(app)) return;
    free(app->custom_assoc_text);
    app->custom_assoc_text = NULL;
    app->custom_assoc_heads = 0;
    app->custom_assoc_tails = 0;
    app->custom_assoc_has_file = 0;
    app->custom_assoc_dirty = 1;
    set_assoc_error(app, "");
    refresh_assoc_status(app);
    mark_dirty(app);
}

static int custom_english_can_reset(PrefsApp *app) {
    return (app->custom_en_words > 0 && app->custom_en_text && app->custom_en_text[0]) ||
           app->custom_en_has_file;
}

static void load_custom_english_from_disk(PrefsApp *app) {
    free(app->custom_en_text);
    app->custom_en_text = NULL;
    app->custom_en_words = 0;
    app->custom_en_cands = 0;
    app->custom_en_dirty = 0;
    app->custom_en_has_file = 0;
    char path[4200];
    snprintf(path, sizeof(path), "%s/CustomEnglishTranslation.txt", app->sess.user_dir);
    FILE *f = fopen(path, "rb");
    if (!f) return;
    app->custom_en_has_file = 1;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return; }
    long n = ftell(f);
    if (n < 0 || fseek(f, 0, SEEK_SET) != 0) { fclose(f); return; }
    unsigned char *buf = (unsigned char *)malloc(n > 0 ? (size_t)n : 1);
    size_t got = (buf && n > 0) ? fread(buf, 1, (size_t)n, f) : 0;
    fclose(f);
    char err[256] = {0};
    if (buf && kk_linux_parse_custom_english(buf, got, &app->custom_en_text, &app->custom_en_words,
                                             &app->custom_en_cands, err, sizeof(err)) != 0) {
        app->custom_en_words = 0;
        app->custom_en_cands = 0;
    }
    free(buf);
}

static int save_custom_english_if_dirty(PrefsApp *app) {
    if (!app->custom_en_dirty) return 1;
    char dest[4200];
    snprintf(dest, sizeof(dest), "%s/CustomEnglishTranslation.txt", app->sess.user_dir);
    if (!app->custom_en_text || !app->custom_en_text[0]) {
        if (unlink(dest) != 0 && errno != ENOENT) return 0;
        (void)kk_linux_sync_parent_dir(dest);
        app->custom_en_has_file = 0;
        app->custom_en_dirty = 0;
        return 1;
    }
    if (kk_linux_write_atomic(dest, app->custom_en_text, strlen(app->custom_en_text), 1) != 0) {
        return 0;
    }
    app->custom_en_has_file = 1;
    app->custom_en_dirty = 0;
    return 1;
}

static void set_english_error(PrefsApp *app, const char *text) {
    if (!app || !app->en_error) return;
    if (!text || !text[0]) {
        gtk_label_set_text(GTK_LABEL(app->en_error), "");
        return;
    }
    gchar *esc = g_markup_escape_text(text, -1);
    char markup[768];
    snprintf(markup, sizeof(markup), "<span foreground=\"#c0392b\" size=\"small\">%s</span>", esc ? esc : "");
    g_free(esc);
    gtk_label_set_markup(GTK_LABEL(app->en_error), markup);
}

static void refresh_english_status(PrefsApp *app) {
    const char *text = NULL;
    char msg[160];
    if (app->custom_en_words > 0 && app->custom_en_text && app->custom_en_text[0]) {
        snprintf(msg, sizeof(msg),
                 prefs_t(app, "已載入 %d 個英文詞（%d 組譯詞，優先套用）",
                         "已加载 %d 个英文词（%d 组译词，优先套用）",
                         "%d words (%d entries, top priority)"),
                 app->custom_en_words, app->custom_en_cands);
        text = msg;
    } else if (app->custom_en_has_file) {
        text = prefs_t(app, "偵測到格式無效的自訂檔（可重設）",
                       "检测到格式无效的自定义文件（可重置）",
                       "Invalid custom file on disk (can reset)");
    } else {
        text = prefs_t(app, "未設定（使用內建英譯詞庫）",
                       "未设置（使用内置英译词库）",
                       "None (built-in English lexicon)");
    }
    int en_on = app->enable_english && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->enable_english));
    if (app->en_status) gtk_label_set_text(GTK_LABEL(app->en_status), text);
    if (app->en_imp) gtk_widget_set_sensitive(app->en_imp, en_on);
    if (app->en_rst) gtk_widget_set_sensitive(app->en_rst, en_on && custom_english_can_reset(app));
}

static void on_english_import(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    GtkWidget *dialog = gtk_file_chooser_dialog_new(prefs_t(app, "匯入詞表...", "导入词表...", "Import..."), GTK_WINDOW(app->window),
                                                    GTK_FILE_CHOOSER_ACTION_OPEN,
                                                    prefs_t(app, "取消", "取消", "Cancel"), GTK_RESPONSE_CANCEL,
                                                    prefs_t(app, "匯入", "导入", "Import"), GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_extra_widget(GTK_FILE_CHOOSER(dialog),
        gtk_label_new(prefs_t(app,
            "匯入自訂英譯詞表（每行：英文單字 + Tab/= + 逗號分隔譯詞；支援 UTF-8 / UTF-16 / Big5）",
            "导入自定义英译词表（每行：英文单词 + Tab/= + 逗号分隔译词；支持 UTF-8 / UTF-16 / Big5）",
            "Import Custom English Translation Table (word<Tab or =>cand1,cand2; UTF-8 / UTF-16 / Big5)")));
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        FILE *in = fopen(path, "rb");
        if (!in) {
            set_english_error(app, prefs_t(app, "找不到指定的自訂英譯詞表檔案。", "找不到指定的自定义英译词表文件。", "Selected custom English translation file was not found."));
        } else {
            if (fseek(in, 0, SEEK_END) != 0) {
                set_english_error(app, prefs_t(app, "無法讀取指定的自訂英譯詞表檔案。", "无法读取指定的自定义英译词表文件。", "Could not read the selected custom English translation file."));
                fclose(in);
                g_free(path);
                refresh_english_status(app);
                gtk_widget_destroy(dialog);
                return;
            }
            long n = ftell(in);
            if (n < 0 || fseek(in, 0, SEEK_SET) != 0) {
                set_english_error(app, prefs_t(app, "無法讀取指定的自訂英譯詞表檔案。", "无法读取指定的自定义英译词表文件。", "Could not read the selected custom English translation file."));
            } else if (n > 4 * 1024 * 1024) {
                char msg[320];
                snprintf(msg, sizeof(msg), "%s%s",
                         prefs_t(app, "無法匯入自訂英譯詞表：", "无法导入自定义英译词表：", "Could not import custom English translation table: "),
                         prefs_t(app, "檔案超過 4 MiB 上限。", "文件超过 4 MiB 上限。", "File exceeds the 4 MiB size limit."));
                set_english_error(app, msg);
            } else {
                unsigned char *buf = (unsigned char *)malloc(n > 0 ? (size_t)n : 1);
                size_t got = (buf && n > 0) ? fread(buf, 1, (size_t)n, in) : 0;
                char *normalized = NULL;
                int words = 0, cands = 0;
                char err[256] = {0};
                if (buf && kk_linux_parse_custom_english(buf, got, &normalized, &words, &cands, err, sizeof(err)) == 0) {
                    free(app->custom_en_text);
                    app->custom_en_text = normalized;
                    app->custom_en_words = words;
                    app->custom_en_cands = cands;
                    app->custom_en_dirty = 1;
                    set_english_error(app, "");
                    mark_dirty(app);
                    normalized = NULL;
                } else {
                    char localized[256];
                    char msg[360];
                    localize_english_error(app, err, localized, sizeof(localized));
                    snprintf(msg, sizeof(msg), "%s%s",
                             prefs_t(app, "無法匯入自訂英譯詞表：", "无法导入自定义英译词表：", "Could not import custom English translation table: "),
                             localized);
                    set_english_error(app, msg);
                }
                free(normalized);
                free(buf);
            }
            fclose(in);
        }
        g_free(path);
        refresh_english_status(app);
    }
    gtk_widget_destroy(dialog);
}

static void on_english_reset(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    if (!custom_english_can_reset(app)) return;
    free(app->custom_en_text);
    app->custom_en_text = NULL;
    app->custom_en_words = 0;
    app->custom_en_cands = 0;
    app->custom_en_has_file = 0;
    app->custom_en_dirty = 1;
    set_english_error(app, "");
    refresh_english_status(app);
    mark_dirty(app);
}

static void clear_snip_item_rows(PrefsApp *app) {
    if (!app->snip_items) return;
    gtk_list_store_clear(GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(app->snip_items))));
}

static void refresh_snip_items(PrefsApp *app) {
    GtkListStore *store;
    clear_snip_item_rows(app);
    if (app->snip_sel < 0 || app->snip_sel >= app->snip_count) {
        if (app->snip_title) gtk_label_set_text(GTK_LABEL(app->snip_title), "");
        if (app->snip_edit_row) gtk_widget_hide(app->snip_edit_row);
        refresh_snip_item_actions(app);
        return;
    }
    store = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(app->snip_items)));
    for (int i = 0; i < app->snips[app->snip_sel].count; i++) {
        GtkTreeIter iter;
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter, 0, app->snips[app->snip_sel].items[i], -1);
    }
    app->suppress = 1;
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->snip_grid), app->snips[app->snip_sel].is_button_list);
    gtk_widget_set_sensitive(app->snip_grid, !app->snips[app->snip_sel].is_builtin);
    if (app->snip_title) gtk_label_set_text(GTK_LABEL(app->snip_title), app->snips[app->snip_sel].name);
    int custom = !app->snips[app->snip_sel].is_builtin;
    if (app->snip_readonly_banner) {
        gtk_widget_set_visible(app->snip_readonly_banner, !custom);
    }
    if (app->snip_missing_lexicon_banner) {
        gtk_widget_set_visible(app->snip_missing_lexicon_banner, app->snip_builtin_count == 0);
    }
    if (app->snip_edit_row) {
        if (custom) gtk_widget_show_all(app->snip_edit_row);
        else gtk_widget_hide(app->snip_edit_row);
    }
    app->suppress = 0;
    refresh_snip_item_actions(app);
}

static void refresh_snip_item_actions(PrefsApp *app) {
    int custom = app->snip_sel >= 0 && app->snip_sel < app->snip_count && !app->snips[app->snip_sel].is_builtin;
    int idx = selected_snip_item(app);
    int count = custom ? app->snips[app->snip_sel].count : 0;
    if (app->snip_del_cat) {
        gtk_widget_set_sensitive(app->snip_del_cat, custom);
    }
    if (app->snip_add_item) gtk_widget_set_sensitive(app->snip_add_item, custom);
    if (app->snip_del_item) gtk_widget_set_sensitive(app->snip_del_item, custom && idx >= 0);
    if (app->snip_up) gtk_widget_set_sensitive(app->snip_up, custom && idx > 0);
    if (app->snip_down) gtk_widget_set_sensitive(app->snip_down, custom && idx >= 0 && idx + 1 < count);
}

static void refresh_snips(PrefsApp *app) {
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(app->snip_list));
    g_signal_handlers_block_by_func(sel, G_CALLBACK(on_snip_sel), app);
    gtk_list_store_clear(GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(app->snip_list))));
    GtkListStore *store = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(app->snip_list)));
    for (int i = 0; i < app->snip_count; i++) {
        GtkTreeIter iter;
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter, 0, app->snips[i].name, 1,
                           app->snips[i].is_builtin ? prefs_t(app, "內建", "内置", "Built-in") : "", -1);
    }
    if (app->snip_sel < 0 || app->snip_sel >= app->snip_count) {
        app->snip_sel = app->snip_count ? 0 : -1;
    }
    if (app->snip_sel >= 0) {
        GtkTreePath *path = gtk_tree_path_new_from_indices(app->snip_sel, -1);
        gtk_tree_selection_select_path(sel, path);
        gtk_tree_path_free(path);
    }
    g_signal_handlers_unblock_by_func(sel, G_CALLBACK(on_snip_sel), app);
    refresh_snip_items(app);
}

static void on_snip_sel(GtkTreeSelection *sel, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    GtkTreeModel *model;
    GtkTreeIter iter;
    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) return;
    GtkTreePath *path = gtk_tree_model_get_path(model, &iter);
    if (!path) return;
    app->snip_sel = gtk_tree_path_get_indices(path)[0];
    gtk_tree_path_free(path);
    refresh_snip_items(app);
}

static void on_snip_item_sel(GtkTreeSelection *sel, gpointer data) {
    (void)sel;
    refresh_snip_item_actions((PrefsApp *)data);
}

static void on_snip_add_cat(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    const char *name = gtk_entry_get_text(GTK_ENTRY(app->snip_name));
    if (!name[0]) return;
    if (!snip_append_cat(app)) return;
    int insert = app->snip_count - 1;
    for (int i = 0; i < app->snip_count - 1; i++) {
        if (app->snips[i].is_builtin) {
            insert = i;
            break;
        }
    }
    for (int i = app->snip_count - 1; i > insert; i--) {
        app->snips[i] = app->snips[i - 1];
    }
    memset(&app->snips[insert], 0, sizeof(SnipCat));
    snprintf(app->snips[insert].name, 128, "%s", name);
    app->snip_sel = insert;
    gtk_entry_set_text(GTK_ENTRY(app->snip_name), "");
    refresh_snips(app);
    app->snips_dirty = 1;
    mark_dirty(app);
}

static int selected_snip_item(PrefsApp *app) {
    GtkTreeSelection *sel;
    GtkTreeModel *model = NULL;
    GtkTreeIter iter;
    GtkTreePath *path;
    int idx = -1;
    if (!app->snip_items) return -1;
    sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(app->snip_items));
    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) return -1;
    path = gtk_tree_model_get_path(model, &iter);
    if (path && gtk_tree_path_get_indices(path)) idx = gtk_tree_path_get_indices(path)[0];
    if (path) gtk_tree_path_free(path);
    return idx;
}

static void on_snip_del_cat(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    if (app->snip_sel < 0 || app->snip_sel >= app->snip_count || app->snips[app->snip_sel].is_builtin) return;
    snip_free_cat(&app->snips[app->snip_sel]);
    for (int i = app->snip_sel; i + 1 < app->snip_count; i++) {
        app->snips[i] = app->snips[i + 1];
    }
    app->snip_count--;
    memset(&app->snips[app->snip_count], 0, sizeof(SnipCat));
    app->snip_sel = app->snip_sel > 0 ? app->snip_sel - 1 : 0;
    if (app->snip_count <= 0) app->snip_sel = -1;
    refresh_snips(app);
    app->snips_dirty = 1;
    mark_dirty(app);
}

static void on_snip_del_item(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    if (app->snip_sel < 0 || app->snips[app->snip_sel].is_builtin) return;
    int idx = selected_snip_item(app);
    SnipCat *cat = &app->snips[app->snip_sel];
    if (idx < 0 || idx >= cat->count) return;
    free(cat->items[idx]);
    for (int i = idx; i + 1 < cat->count; i++) {
        cat->items[i] = cat->items[i + 1];
    }
    cat->count--;
    cat->items[cat->count] = NULL;
    refresh_snip_items(app);
    app->snips_dirty = 1;
    mark_dirty(app);
}

static void move_snip_item(PrefsApp *app, int delta) {
    if (app->snip_sel < 0 || app->snips[app->snip_sel].is_builtin) return;
    int idx = selected_snip_item(app);
    SnipCat *cat = &app->snips[app->snip_sel];
    int dest = idx + delta;
    if (idx < 0 || dest < 0 || dest >= cat->count) return;
    char *tmp = cat->items[idx];
    cat->items[idx] = cat->items[dest];
    cat->items[dest] = tmp;
    refresh_snip_items(app);
    {
        GtkTreePath *path = gtk_tree_path_new_from_indices(dest, -1);
        gtk_tree_selection_select_path(gtk_tree_view_get_selection(GTK_TREE_VIEW(app->snip_items)), path);
        gtk_tree_path_free(path);
    }
    app->snips_dirty = 1;
    mark_dirty(app);
}

static void on_snip_up(GtkButton *b, gpointer data) {
    (void)b;
    move_snip_item((PrefsApp *)data, -1);
}
static void on_snip_down(GtkButton *b, gpointer data) {
    (void)b;
    move_snip_item((PrefsApp *)data, 1);
}

static void on_snip_add_item(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    if (app->snip_sel < 0 || app->snip_sel >= app->snip_count) return;
    if (app->snips[app->snip_sel].is_builtin) {
        return;
    }
    const char *item = gtk_entry_get_text(GTK_ENTRY(app->snip_item));
    SnipCat *cat = &app->snips[app->snip_sel];
    if (!item[0] || !snip_append_item(cat, item)) return;
    gtk_entry_set_text(GTK_ENTRY(app->snip_item), "");
    refresh_snips(app);
    app->snips_dirty = 1;
    mark_dirty(app);
}

static void on_snip_grid(GtkToggleButton *b, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    if (app->suppress || app->snip_sel < 0) return;
    if (app->snips[app->snip_sel].is_builtin) return;
    app->snips[app->snip_sel].is_button_list = gtk_toggle_button_get_active(b);
    app->snips_dirty = 1;
    mark_dirty(app);
}

static GtkWidget *group_box(const char *title, GtkWidget *child) {
    GtkWidget *frame = gtk_frame_new(title);
    if (!GTK_IS_CONTAINER(child)) {
        GtkWidget *wrap = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
        gtk_box_pack_start(GTK_BOX(wrap), child, TRUE, TRUE, 0);
        child = wrap;
    }
    /* KeyKey GroupBox content uses .padding(6). */
    gtk_container_set_border_width(GTK_CONTAINER(child), 6);
    gtk_container_add(GTK_CONTAINER(frame), child);
    return frame;
}

static void ensure_combo_id(PrefsApp *app, GtkWidget *combo, const char *id, const char *kind) {
    (void)kind;
    if (!combo || !id || !id[0]) return;
    if (gtk_combo_box_set_active_id(GTK_COMBO_BOX(combo), id)) return;
    char label[220];
    snprintf(label, sizeof(label), "%s: %s", prefs_t(app, "自訂", "自定义", "Custom"), id);
    if (kind && !strcmp(kind, "color")) {
        snprintf(label, sizeof(label), "%s (%s)", prefs_t(app, "自訂", "自定义", "Custom"), id);
    }
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), id, label);
}

static GtkWidget *scrolled(GtkWidget *child) {
    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(sw, TRUE);
    gtk_widget_set_hexpand(sw, TRUE);
    gtk_container_add(GTK_CONTAINER(sw), child);
    return sw;
}

static GtkWidget *bordered_list(GtkWidget *child) {
    /* Preferences lists use a bordered wrapper.
     * Keep the CSS border on a wrapper so GtkScrolledWindow allocation
     * still shows the first selected row. */
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_set_name(box, "kk-bordered-list");
    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    /* GtkListBox natural width is the widest glyph. Force the Preferences pane width
     * so Preferences symbol rows are not clipped to a sliver. */
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_min_content_width(GTK_SCROLLED_WINDOW(sw), 240);
    gtk_scrolled_window_set_propagate_natural_width(GTK_SCROLLED_WINDOW(sw), TRUE);
    gtk_widget_set_halign(child, GTK_ALIGN_FILL);
    gtk_widget_set_hexpand(child, TRUE);
    gtk_container_add(GTK_CONTAINER(sw), child);
    gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(sw), GTK_SHADOW_NONE);
    gtk_widget_set_vexpand(sw, TRUE);
    gtk_widget_set_hexpand(sw, TRUE);
    gtk_box_pack_start(GTK_BOX(box), sw, TRUE, TRUE, 0);
    gtk_widget_set_vexpand(box, TRUE);
    gtk_widget_set_hexpand(box, TRUE);
    gtk_widget_set_halign(box, GTK_ALIGN_FILL);
    return box;
}

static void reveal_tree_selection(GtkWidget *view) {
    if (!view || !GTK_IS_TREE_VIEW(view)) return;
    if (!gtk_widget_get_realized(view) || !gtk_widget_get_mapped(view)) return;
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(view));
    GtkTreeModel *model = NULL;
    GtkTreeIter iter;
    GtkAdjustment *adj = gtk_scrollable_get_vadjustment(GTK_SCROLLABLE(view));
    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) {
        if (adj) gtk_adjustment_set_value(adj, gtk_adjustment_get_lower(adj));
        return;
    }
    GtkTreePath *path = gtk_tree_model_get_path(model, &iter);
    if (path && gtk_tree_path_get_indices(path) && gtk_tree_path_get_indices(path)[0] == 0 && adj) {
        gtk_adjustment_set_value(adj, gtk_adjustment_get_lower(adj));
    } else if (path) {
        gtk_tree_view_scroll_to_cell(GTK_TREE_VIEW(view), path, NULL, FALSE, 0.0, 0.0);
    }
    if (path) gtk_tree_path_free(path);
}

static gboolean reveal_pref_lists(gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    reveal_tree_selection(app->generic_list);
    reveal_tree_selection(app->phrase_list);
    reveal_tree_selection(app->snip_list);
    reveal_tree_selection(app->excl_list);
    return G_SOURCE_REMOVE;
}

static void expand_tree_column(GtkWidget *view, int index, int expand) {
    GtkTreeViewColumn *col = gtk_tree_view_get_column(GTK_TREE_VIEW(view), index);
    if (!col) return;
    gtk_tree_view_column_set_expand(col, expand);
    gtk_tree_view_column_set_sizing(col, GTK_TREE_VIEW_COLUMN_AUTOSIZE);
    gtk_tree_view_column_set_resizable(col, TRUE);
}

static GtkCellRenderer *tree_column_renderer(GtkWidget *view, int index);

/* Caption badges such as 內建 / Built-in must stay fully visible in the 230 px list. */
static void prefs_badge_column(GtkWidget *view, int index, int width) {
    GtkTreeViewColumn *col = gtk_tree_view_get_column(GTK_TREE_VIEW(view), index);
    GtkCellRenderer *badge = tree_column_renderer(view, index);
    if (badge) {
        g_object_set(badge, "foreground", "#888888", "xalign", 1.0, "scale", 0.85, NULL);
    }
    if (!col) return;
    gtk_tree_view_column_set_expand(col, FALSE);
    gtk_tree_view_column_set_sizing(col, GTK_TREE_VIEW_COLUMN_FIXED);
    gtk_tree_view_column_set_fixed_width(col, width);
    gtk_tree_view_column_set_resizable(col, FALSE);
}

static GtkCellRenderer *tree_column_renderer(GtkWidget *view, int index) {
    GtkTreeViewColumn *col = gtk_tree_view_get_column(GTK_TREE_VIEW(view), index);
    GList *cells;
    GtkCellRenderer *renderer = NULL;
    if (!col) return NULL;
    cells = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(col));
    if (cells) renderer = GTK_CELL_RENDERER(cells->data);
    g_list_free(cells);
    return renderer;
}

static GtkWidget *tree2(const char *a, const char *b) {
    GtkListStore *store = gtk_list_store_new(3, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    GtkWidget *view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), gtk_tree_view_column_new_with_attributes(a, gtk_cell_renderer_text_new(), "text", 0, NULL));
    gtk_tree_view_append_column(GTK_TREE_VIEW(view), gtk_tree_view_column_new_with_attributes(b, gtk_cell_renderer_text_new(), "text", 1, NULL));
    expand_tree_column(view, 0, TRUE);
    expand_tree_column(view, 1, TRUE);
    g_object_unref(store);
    return view;
}

static void on_shortcut_combo_changed(GtkComboBox *box, gpointer data) {
    (void)box;
    PrefsApp *app = (PrefsApp *)data;
    if (!app) return;
    refresh_shortcut_collision_hint(app);
}

static void on_canto_tones_toggled(GtkToggleButton *btn, gpointer data) {
    (void)btn;
    refresh_canto_tone_hint((PrefsApp *)data);
}

static void on_jump_to_general(GtkButton *btn, gpointer data) {
    (void)btn;
    PrefsApp *app = (PrefsApp *)data;
    if (app && app->notebook) {
        gtk_notebook_set_current_page(GTK_NOTEBOOK(app->notebook), PREFS_TAB_GENERAL);
    }
}

static GtkWidget *build_general(PrefsApp *app) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(box), 14);

    GtkWidget *mode = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    app->ui_lang = combo(app);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->ui_lang), "zh-HK", "繁體中文");
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->ui_lang), "zh-CN", "简体中文");
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->ui_lang), "en", "English");
    labeled_row(grid, 0, prefs_t(app, "介面語言：", "界面语言：", "Interface Language:"), app->ui_lang);
    g_signal_connect(app->ui_lang, "changed", G_CALLBACK(on_ui_lang_changed), app);

    GtkWidget *mods = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    app->mods_box = mods;
    reload_mods(app);
    prefs_localize_mod_names(app);
    app->primary = combo(app);
    for (int i = 0; i < app->mod_count; i++) {
        app->mod_checks[i] = gtk_check_button_new_with_label(app->mods[i].localized_name);
        g_signal_connect(app->mod_checks[i], "toggled", G_CALLBACK(on_mod_toggled), app);
        gtk_box_pack_start(GTK_BOX(mods), app->mod_checks[i], FALSE, FALSE, 0);
    }
    refresh_primary_combo(app);
    g_signal_connect(app->primary, "changed", G_CALLBACK(on_primary_changed), app);

    labeled_row(grid, 1, prefs_t(app, "主要輸入法：", "主要输入法：", "Primary Input Method:"), app->primary);
    app->initial_mode = combo(app);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->initial_mode), "Chinese", prefs_t(app, "中文", "中文", "Chinese"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->initial_mode), "English", prefs_t(app, "英文", "英文", "English"));
    labeled_row(grid, 2, prefs_t(app, "啟動預設模式：", "启动默认模式：", "Initial Input Mode:"), app->initial_mode);
    app->initial_mode_caps_hint = gtk_label_new(prefs_t(app,
        "已啟用 Caps Lock 切換中／英文：啟動模式跟隨鍵盤 Caps Lock 燈號（燈滅＝中文，燈亮＝英文），此選項暫時鎖定。",
        "已启用 Caps Lock 切换中／英文：启动模式跟随键盘 Caps Lock 指示灯（灯灭＝中文，灯亮＝英文），此选项暂时锁定。",
        "Caps Lock toggle is active: startup mode follows the keyboard Caps Lock state (OFF = Chinese, ON = English), so this setting is locked."));
    gtk_label_set_line_wrap(GTK_LABEL(app->initial_mode_caps_hint), TRUE);
    gtk_label_set_line_wrap_mode(GTK_LABEL(app->initial_mode_caps_hint), PANGO_WRAP_WORD_CHAR);
    gtk_label_set_xalign(GTK_LABEL(app->initial_mode_caps_hint), 0.0f);
    gtk_widget_set_hexpand(app->initial_mode_caps_hint, TRUE);
    gtk_widget_set_halign(app->initial_mode_caps_hint, GTK_ALIGN_FILL);
    gtk_widget_set_opacity(app->initial_mode_caps_hint, 0.55);
    gtk_widget_set_no_show_all(app->initial_mode_caps_hint, TRUE);
    gtk_grid_attach(GTK_GRID(grid), app->initial_mode_caps_hint, 1, 3, 1, 1);
    gtk_box_pack_start(GTK_BOX(mode), grid, FALSE, FALSE, 0);
    app->simplified = check(prefs_t(app, "簡體中文輸出 (OpenCC)", "简体中文输出 (OpenCC)", "Simplified Chinese Output (OpenCC)"), app);
    app->assoc = check(prefs_t(app, "啟用聯想詞 (Shift + 1..9)", "启用联想词 (Shift + 1..9)", "Enable Associated Phrases (Shift + 1..9)"), app);
    g_signal_connect(app->assoc, "toggled", G_CALLBACK(on_general_assoc), app);
    gtk_box_pack_start(GTK_BOX(mode), app->simplified, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(mode), app->assoc, FALSE, FALSE, 0);
    GtkWidget *mode_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(mode_grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(mode_grid), 10);
    app->assoc_mode = combo(app);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->assoc_mode), "Cantonese", prefs_t(app, "廣東話口語優先（預設）", "广东话口语优先（默认）", "Cantonese Everyday (Default)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->assoc_mode), "Written", prefs_t(app, "傳統書面語", "传统书面语", "Traditional Written Chinese"));
    g_signal_connect(app->assoc_mode, "changed", G_CALLBACK(on_assoc_mode_changed), app);
    labeled_row(mode_grid, 0, prefs_t(app, "聯想詞庫模式：", "联想词库模式：", "Assoc. Phrase Mode:"), app->assoc_mode);
    gtk_box_pack_start(GTK_BOX(mode), mode_grid, FALSE, FALSE, 0);
    app->assoc_space_pages = check(prefs_t(app,
        "按空白鍵翻頁聯想詞（多頁時翻至下一頁）",
        "按空格键翻页联想词（多页时翻至下一页）",
        "Space cycles associated phrase pages (multi-page)"), app);
    gtk_widget_set_margin_start(app->assoc_space_pages, 20);
    gtk_box_pack_start(GTK_BOX(mode), app->assoc_space_pages, FALSE, FALSE, 0);
    GtkWidget *assoc_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(assoc_row), gtk_label_new(prefs_t(app, "自訂聯想詞表：", "自定义联想词表：", "Custom Phrase Table:")), FALSE, FALSE, 0);
    app->assoc_imp = gtk_button_new_with_label(prefs_t(app, "匯入詞表...", "导入词表...", "Import..."));
    app->assoc_rst = gtk_button_new_with_label(prefs_t(app, "重設", "重置", "Reset"));
    app->assoc_status = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app->assoc_status), TRUE);
    gtk_label_set_lines(GTK_LABEL(app->assoc_status), 2);
    gtk_label_set_ellipsize(GTK_LABEL(app->assoc_status), PANGO_ELLIPSIZE_END);
    gtk_widget_set_opacity(app->assoc_status, 0.55);
    g_signal_connect(app->assoc_imp, "clicked", G_CALLBACK(on_assoc_import), app);
    g_signal_connect(app->assoc_rst, "clicked", G_CALLBACK(on_assoc_reset), app);
    gtk_box_pack_start(GTK_BOX(assoc_row), app->assoc_imp, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(assoc_row), app->assoc_rst, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(assoc_row), app->assoc_status, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(mode), assoc_row, FALSE, FALSE, 0);
    app->assoc_error = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app->assoc_error), TRUE);
    gtk_widget_set_halign(app->assoc_error, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(mode), app->assoc_error, FALSE, FALSE, 0);
    app->enable_english = check(prefs_t(app,
        "打英文單字直出粵語／繁體翻譯候選（如 but → 但係、forget → 唔記得、lift → 𨋢）",
        "打英文单词直出粤语／繁体翻译候选（如 but → 但係、forget → 唔記得、lift → 𨋢）",
        "English-to-Cantonese/Traditional translation candidates (e.g. but → 但係, forget → 唔記得, lift → 𨋢)"), app);
    g_signal_connect(app->enable_english, "toggled", G_CALLBACK(on_general_english), app);
    gtk_box_pack_start(GTK_BOX(mode), app->enable_english, FALSE, FALSE, 0);
    GtkWidget *en_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(en_row), gtk_label_new(prefs_t(app, "自訂英譯詞表：", "自定义英译词表：", "Custom EN Table:")), FALSE, FALSE, 0);
    app->en_imp = gtk_button_new_with_label(prefs_t(app, "匯入詞表...", "导入词表...", "Import..."));
    app->en_rst = gtk_button_new_with_label(prefs_t(app, "重設", "重置", "Reset"));
    app->en_status = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app->en_status), TRUE);
    gtk_label_set_lines(GTK_LABEL(app->en_status), 2);
    gtk_label_set_ellipsize(GTK_LABEL(app->en_status), PANGO_ELLIPSIZE_END);
    gtk_widget_set_opacity(app->en_status, 0.55);
    g_signal_connect(app->en_imp, "clicked", G_CALLBACK(on_english_import), app);
    g_signal_connect(app->en_rst, "clicked", G_CALLBACK(on_english_reset), app);
    gtk_box_pack_start(GTK_BOX(en_row), app->en_imp, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(en_row), app->en_rst, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(en_row), app->en_status, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(mode), en_row, FALSE, FALSE, 0);
    GtkWidget *en_hint = gtk_label_new(prefs_t(app,
        "格式支援 .txt / .tsv / .csv（UTF-8 / UTF-16 / Big5，每行：英文單字 + Tab 或 = + 逗號分隔譯詞）。",
        "格式支持 .txt / .tsv / .csv（UTF-8 / UTF-16 / Big5，每行：英文单词 + Tab 或 = + 逗号分隔译词）。",
        "Supports .txt / .tsv / .csv (UTF-8 / UTF-16 / Big5; one entry per line: word<Tab or =>cand1,cand2)."));
    gtk_label_set_line_wrap(GTK_LABEL(en_hint), TRUE);
    gtk_widget_set_halign(en_hint, GTK_ALIGN_START);
    gtk_widget_set_opacity(en_hint, 0.55);
    gtk_box_pack_start(GTK_BOX(mode), en_hint, FALSE, FALSE, 0);
    app->en_error = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app->en_error), TRUE);
    gtk_widget_set_halign(app->en_error, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(mode), app->en_error, FALSE, FALSE, 0);
    GtkWidget *rev_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(rev_grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(rev_grid), 10);
    app->reverse = combo(app);
    fill_reverse_combo(app);
    labeled_row(rev_grid, 0, prefs_t(app, "反查編碼：", "反查编码：", "Reverse Lookup:"), app->reverse);
    gtk_box_pack_start(GTK_BOX(mode), rev_grid, FALSE, FALSE, 0);
    GtkWidget *note = gtk_label_new(prefs_t(app,
        "註：「反查」於送出中文字後自動顯示字根／讀音提示；「一點通」按 ` 後可輸入 c倉頡／速成碼（支援 * / ? 萬用字元）、y粵拼／耶魯、p漢語拼音、b注音、u萬國碼或 =算式。",
        "注：“反查”于送出中文字后自动显示字根／读音提示；“一点通”按 ` 后可输入 c仓颉／速成码（支持 * / ? 通配符）、y粤拼／耶鲁、p汉语拼音、b注音、u万国码或 =算式。",
        "Tip: Reverse Lookup shows code/reading tooltips after committing; OneKey (`) supports c<Cangjie/Quick, * ? wildcards>, y<Jyutping/Yale>, p<Pinyin>, b<Bopomofo>, u<Unicode>, and =<math>."));
    gtk_label_set_line_wrap(GTK_LABEL(note), TRUE);
    gtk_widget_set_opacity(note, 0.55);
    gtk_box_pack_start(GTK_BOX(mode), note, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), group_box(prefs_t(app, "基本與模式設定", "基本与模式设置", "Mode & Language"), mode), FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box), group_box(prefs_t(app, "啟用的輸入法模組", "启用的输入法模块", "Enabled Input Methods"), mods), FALSE, FALSE, 0);

    GtkWidget *shortcuts = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *alpha_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(alpha_grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(alpha_grid), 10);
    app->alpha_toggle = combo(app);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->alpha_toggle), "",
                              prefs_t(app, "停用（預設，避免干擾 IDE 雙擊 Shift）", "停用（默认，避免干扰 IDE 双击 Shift）", "Disabled (Default, avoids IDE Double-Shift)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->alpha_toggle), "Shift",
                              prefs_t(app, "Shift 鍵", "Shift 键", "Shift key"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->alpha_toggle), "CapsLock",
                              prefs_t(app, "Caps Lock 鍵（亮燈＝英文）", "Caps Lock 键（亮灯＝英文）", "Caps Lock (LED on = English)"));
    g_signal_connect(app->alpha_toggle, "changed", G_CALLBACK(on_alpha_toggle_changed), app);
    labeled_row(alpha_grid, 0, prefs_t(app, "中／英切換鍵：", "中／英切换键：", "Chinese / EN Toggle:"), app->alpha_toggle);
    gtk_box_pack_start(GTK_BOX(shortcuts), alpha_grid, FALSE, FALSE, 0);
    app->commit_raw_ascii = check(prefs_t(app, "組字時按 Shift 送出已輸入英文字母", "组字时按 Shift 送出已输入英文字母", "Shift while composing outputs typed English"), app);
    gtk_widget_set_margin_start(app->commit_raw_ascii, 20);
    app->shift_space_full_width = check(prefs_t(app, "使用 Shift + 空白鍵切換全形／半形", "使用 Shift + 空格键切换全角／半角", "Shift + Space toggles Full / Half Width"), app);
    app->ctrl_backslash = check(prefs_t(app, "使用 Ctrl+\\ 循環切換輸入法", "使用 Ctrl+\\ 循环切换输入法", "Cycle Input Methods with Ctrl+\\"), app);
    gtk_box_pack_start(GTK_BOX(shortcuts), app->commit_raw_ascii, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(shortcuts), app->shift_space_full_width, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(shortcuts), app->ctrl_backslash, FALSE, FALSE, 0);
    GtkWidget *short_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(short_grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(short_grid), 10);
    app->simp_key = combo(app); fill_shortcut_combo(app, app->simp_key);
    g_signal_connect(app->simp_key, "changed", G_CALLBACK(on_shortcut_combo_changed), app);
    labeled_row(short_grid, 0, prefs_t(app, "繁簡切換鍵 (Ctrl+Alt+鍵)：", "繁简切换键 (Ctrl+Alt+键)：", "Traditional/Simplified Toggle (Ctrl+Alt+Key):"), app->simp_key);
    app->repeat_key = combo(app); fill_shortcut_combo(app, app->repeat_key);
    g_signal_connect(app->repeat_key, "changed", G_CALLBACK(on_shortcut_combo_changed), app);
    labeled_row(short_grid, 1, prefs_t(app, "重複上次輸入 (Ctrl+Alt+鍵)：", "重复上次输入 (Ctrl+Alt+键)：", "Repeat Last Commit (Ctrl+Alt+Key):"), app->repeat_key);
    app->shortcut_collision_hint = gtk_label_new(prefs_t(app,
        "⚠ 繁簡切換鍵與重複上次輸入使用了相同快捷鍵，請選擇不同字母。",
        "⚠ 繁简切换键与重复上次输入使用了相同快捷键，请选择不同字母。",
        "⚠ Traditional/Simplified Toggle and Repeat Last Commit share the same key; choose different letters."));
    gtk_label_set_line_wrap(GTK_LABEL(app->shortcut_collision_hint), TRUE);
    gtk_widget_set_halign(app->shortcut_collision_hint, GTK_ALIGN_START);
    gtk_widget_set_name(app->shortcut_collision_hint, "kk-save-error");
    gtk_widget_set_no_show_all(app->shortcut_collision_hint, TRUE);
    gtk_grid_attach(GTK_GRID(short_grid), app->shortcut_collision_hint, 1, 2, 1, 1);
    app->one_key = combo(app);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->one_key), "", prefs_t(app, "停用（預設）", "停用（默认）", "Disabled (Default)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->one_key), "`", "` (Backtick)");
    labeled_row(short_grid, 3, prefs_t(app, "一點通符號觸發鍵 (OneKey)：", "一点通符号触发键 (OneKey)：", "OneKey Trigger Key:"), app->one_key);
    gtk_box_pack_start(GTK_BOX(shortcuts), short_grid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), group_box(prefs_t(app, "全域快速鍵（首次安裝預設不干擾 IDE 與系統快速鍵）", "全局快捷键（首次安装默认不干扰 IDE 与系统快捷键）", "Global Shortcuts (Non-Intrusive Safe Defaults)"), shortcuts), FALSE, FALSE, 0);
    return scrolled(box);
}

static GtkWidget *build_cantonese(PrefsApp *app) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(box), 14);
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    app->canto_scheme = combo(app);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->canto_scheme), "NewYale", prefs_t(app, "新耶魯（推薦，兼容香港日常拼法）", "新耶鲁（推荐，兼容香港日常拼法）", "NewYale (Default, Multi-Habit HK)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->canto_scheme), "Yale", prefs_t(app, "耶魯拼音 (Yale)", "耶鲁拼音 (Yale)", "Yale Romanization"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->canto_scheme), "SidneyLau", prefs_t(app, "劉錫祥拼音 (Sidney Lau)", "刘锡祥拼音 (Sidney Lau)", "Sidney Lau"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->canto_scheme), "EduHK", prefs_t(app, "教院拼音 (EduHK)", "教院拼音 (EduHK)", "EduHK (ILE)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->canto_scheme), "Jyutping", prefs_t(app, "粵拼 (LSHK Jyutping)", "粤拼 (LSHK Jyutping)", "LSHK Jyutping"));
    labeled_row(grid, 0, prefs_t(app, "拼音方案：", "拼音方案：", "Romanization Scheme:"), app->canto_scheme);
    g_signal_connect(app->canto_scheme, "changed", G_CALLBACK(on_canto_scheme_changed), app);
    app->canto_fuzzy = check(prefs_t(app, "懶音容錯 (n/l, ng/零聲母, gw/g)", "懒音容错 (n/l, ng/零声母, gw/g)", "Fuzzy Cantonese Pronunciation (n/l, ng-, gw/g)"), app);
    app->canto_init_abbr = check(prefs_t(app, "首字母簡拼（如 mgs → 唔該晒、tst → 尖沙咀、dlc → 凍檸茶）", "首字母简拼（如 mgs → 唔该晒、tst → 尖沙咀、dlc → 冻柠茶）", "Initial abbreviations (e.g. mgs → 唔該晒, tst → 尖沙咀, dlc → 凍檸茶)"), app);
    app->canto_mixed_abbr = check(prefs_t(app, "首字母混拼（如 dunglc → 凍檸茶、gwongdw → 廣東話）", "首字母混拼（如 dunglc → 冻柠茶、gwongdw → 广东话）", "Mixed abbreviations (e.g. dunglc → 凍檸茶, gwongdw → 廣東話)"), app);
    app->canto_tones = check(prefs_t(app, "允許數字 1–6 輸入聲調", "允许数字 1–6 输入声调", "Allow Numeric Tone Input (1–6)"), app);
    g_signal_connect(app->canto_tones, "toggled", G_CALLBACK(on_canto_tones_toggled), app);
    app->canto_tone_hint = gtk_label_new(prefs_t(app,
        "提示：啟用數字聲調後，輸入拼音時按 1–6 會當作聲調輸入；請用方向鍵＋Enter 選字，或將下方選字鍵改為字母（例如 asdfghjkl）。",
        "提示：启用数字声调后，输入拼音时按 1–6 会当作声调输入；请用方向键＋Enter 选字，或将下方选字键改为字母（例如 asdfghjkl）。",
        "Note: When numeric tones are enabled, 1–6 enter tones while typing; select candidates with Arrow keys + Enter or change Selection Keys to letters (e.g. asdfghjkl)."));
    gtk_label_set_line_wrap(GTK_LABEL(app->canto_tone_hint), TRUE);
    gtk_widget_set_halign(app->canto_tone_hint, GTK_ALIGN_START);
    gtk_widget_set_opacity(app->canto_tone_hint, 0.65);
    gtk_widget_set_no_show_all(app->canto_tone_hint, TRUE);
    GtkWidget *roman = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_box_pack_start(GTK_BOX(roman), grid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(roman), app->canto_fuzzy, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(roman), app->canto_init_abbr, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(roman), app->canto_mixed_abbr, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(roman), app->canto_tones, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(roman), app->canto_tone_hint, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), group_box(prefs_t(app, "智慧粵語設定", "智慧粤语设置", "Smart Cantonese Settings"), roman), FALSE, FALSE, 0);

    GtkWidget *behavior = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    app->canto_sel = entry(app);
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->canto_sel), "1234567890");
    lock_field_width(app->canto_sel, 160);
    app->canto_buf = gtk_spin_button_new_with_range(5, 30, 1);
    mac_stepper(app->canto_buf);
    g_signal_connect(app->canto_buf, "value-changed", G_CALLBACK(on_stepper_changed), app);
    app->canto_punct = combo(app); fill_punct_combo(app, app->canto_punct);
    app->canto_space = combo(app);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->canto_space), "0", prefs_t(app, "往下翻頁（候選詞下一頁，預設）", "往下翻页（候选词下一页，默认）", "Next Candidate Page (Default)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->canto_space), "1", prefs_t(app, "送出高亮 / 第一個候選字", "送出高亮 / 第一个候选字", "Commit Highlighted / #1 Candidate"));
    GtkWidget *space_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(space_grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(space_grid), 10);
    labeled_row(space_grid, 0, prefs_t(app, "空白鍵行為：", "空格键行为：", "Space Key Behavior:"), app->canto_space);
    labeled_row(space_grid, 1, prefs_t(app, "選字鍵：", "选字键：", "Selection Keys:"), lock_field_box(app->canto_sel, 160));
    labeled_row_lab(space_grid, 2, prefs_t(app, "組字緩衝區長度：", "组字缓冲区长度：", "Composing Buffer Size:"), stepper_box(app->canto_buf), &app->canto_buf_lab);
    labeled_row(space_grid, 3, prefs_t(app, "標點符號寬度：", "标点符号宽度：", "Punctuation Style:"), app->canto_punct);
    gtk_box_pack_start(GTK_BOX(behavior), space_grid, FALSE, FALSE, 0);
    app->canto_dyn = check(prefs_t(app, "動態學習詞頻與常用字排序", "动态学习词频与常用字排序", "Use Dynamic Frequency Learning"), app);
    app->canto_show_pron = check(prefs_t(app,
        "候選字詞旁顯示粵拼與聲調（如 hoeng1 gong2）",
        "候选字词旁显示粤拼与声调（如 hoeng1 gong2）",
        "Show Cantonese Jyutping + tone next to candidates (e.g. hoeng1 gong2)"), app);
    app->canto_esc = check(prefs_t(app, "按 Esc 清除整個組字區", "按 Esc 清除整个组字区", "Clear Composing Text with Esc"), app);
    app->canto_shift = check(prefs_t(app, "按住 Shift 直接輸入大寫英文字母", "按住 Shift 直接输入大写英文字母", "Shift Always Commits Uppercase Letters"), app);
    app->canto_cursor = check(prefs_t(app, "句中選字後自動移至下一個詞", "句中选字后自动移至下一个词", "Advance Cursor to Next Word After Selection"), app);
    gtk_box_pack_start(GTK_BOX(behavior), app->canto_dyn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(behavior), app->canto_show_pron, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(behavior), app->canto_esc, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(behavior), app->canto_shift, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(behavior), app->canto_cursor, FALSE, FALSE, 0);
    GtkWidget *canto_tip = gtk_label_new(prefs_t(app,
        "進階小貼士：組字時按 Tab 可切換詞尾分界，Ctrl+2..6 可調整候選字序，Shift+←/→ 可微調選字範圍。",
        "进阶小贴士：组字时按 Tab 可切换词尾分界，Ctrl+2..6 可调整候选字序，Shift+←/→ 可微调选字范围。",
        "Tip: Press Tab to shift word boundaries while composing, Ctrl+2..6 to adjust candidate order, and Shift+Left/Right to resize selection."));
    gtk_label_set_line_wrap(GTK_LABEL(canto_tip), TRUE);
    gtk_widget_set_halign(canto_tip, GTK_ALIGN_START);
    gtk_widget_set_opacity(canto_tip, 0.55);
    gtk_box_pack_start(GTK_BOX(behavior), canto_tip, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), group_box(prefs_t(app, "選字與組字行為", "选字与组字行为", "Candidate & Composition Behavior"), behavior), FALSE, FALSE, 0);
    return scrolled(box);
}

static void fill_bpmf(PrefsApp *app, GtkWidget *combo) {
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "Standard", prefs_t(app, "標準注音鍵盤 (大千)", "标准注音键盘 (大千)", "Standard (DaChien)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "ETen", prefs_t(app, "倚天鍵盤", "倚天键盘", "ETen"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "Hsu", prefs_t(app, "許氏鍵盤", "许氏键盘", "Hsu"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "ETen26", prefs_t(app, "倚天 26 鍵", "倚天 26 键", "ETen 26-Key"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(combo), "HanyuPinyin", prefs_t(app, "漢語拼音", "汉语拼音", "Hanyu Pinyin"));
}

static GtkWidget *build_phonetic(PrefsApp *app) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(box), 14);

    GtkWidget *seg_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_halign(seg_bar, GTK_ALIGN_START);
    const char *seg_labels[3] = {
        prefs_t(app, "漢語拼音", "汉语拼音", "Hanyu Pinyin"),
        prefs_t(app, "好打注音", "好打注音", "Smart Phonetic"),
        prefs_t(app, "傳統注音", "传统注音", "Traditional Phonetic")
    };
    const char *seg_css[3] = {"kk-seg-left", "kk-seg-mid", "kk-seg-right"};
    GtkWidget *first_radio = NULL;
    for (int i = 0; i < 3; i++) {
        GtkWidget *btn = first_radio
            ? gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(first_radio), seg_labels[i])
            : gtk_radio_button_new_with_label(NULL, seg_labels[i]);
        if (!first_radio) first_radio = btn;
        gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(btn), FALSE);
        gtk_widget_set_name(btn, seg_css[i]);
        g_object_set_data(G_OBJECT(btn), "kk-ph-tab", GINT_TO_POINTER(i));
        g_signal_connect(btn, "toggled", G_CALLBACK(on_phonetic_seg_toggled), app);
        gtk_box_pack_start(GTK_BOX(seg_bar), btn, FALSE, FALSE, 0);
        app->phonetic_seg[i] = btn;
    }
    gtk_box_pack_start(GTK_BOX(box), seg_bar, FALSE, FALSE, 0);

    GtkWidget *pinyin = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *py_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(py_grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(py_grid), 10);
    app->pinyin_space = combo(app);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->pinyin_space), "0", prefs_t(app, "往下翻頁（候選詞下一頁，預設）", "往下翻页（候选词下一页，默认）", "Next Candidate Page (Default)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->pinyin_space), "1", prefs_t(app, "送出高亮 / 第一個候選字", "送出高亮 / 第一个候选字", "Commit Highlighted / #1 Candidate"));
    labeled_row(py_grid, 0, prefs_t(app, "空白鍵行為：", "空格键行为：", "Space Key Behavior:"), app->pinyin_space);
    app->pinyin_sel = entry(app);
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->pinyin_sel), "123456789");
    lock_field_width(app->pinyin_sel, 160);
    labeled_row(py_grid, 1, prefs_t(app, "選字鍵：", "选字键：", "Selection Keys:"), lock_field_box(app->pinyin_sel, 160));
    app->pinyin_punct = combo(app); fill_punct_combo(app, app->pinyin_punct);
    labeled_row(py_grid, 2, prefs_t(app, "標點符號寬度：", "标点符号宽度：", "Punctuation Style:"), app->pinyin_punct);
    app->pinyin_charset = combo(app); fill_charset_combo_ex(app, app->pinyin_charset, "");
    labeled_row(py_grid, 3, prefs_t(app, "輸出字元集範圍：", "输出字符集范围：", "Character Set:"), app->pinyin_charset);
    gtk_box_pack_start(GTK_BOX(pinyin), py_grid, FALSE, FALSE, 0);
    app->pinyin_tones = check(prefs_t(app,
        "以數字鍵 1–5 輸入聲調（啟用後改以箭咀鍵＋Enter／空白鍵選字）",
        "以数字键 1–5 输入声调（启用后改以方向键＋Enter／空格键选字）",
        "Use 1–5 as tone keys (select candidates with Arrow keys + Enter/Space)"), app);
    app->pinyin_dyn = check(prefs_t(app, "動態詞頻調整（常用詞自動排前）", "动态词频调整（常用词自动排前）", "Dynamic Word Frequency Learning"), app);
    app->pinyin_esc = check(prefs_t(app, "按 Esc 清除組字緩衝區", "按 Esc 清除组字缓冲区", "Clear Composing Buffer with Esc"), app);
    app->pinyin_shift = check(prefs_t(app, "按 Shift + 字母輸出大寫英文", "按 Shift + 字母输出大写英文", "Shift + Letter outputs uppercase English"), app);
    gtk_box_pack_start(GTK_BOX(pinyin), app->pinyin_tones, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(pinyin), app->pinyin_dyn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(pinyin), app->pinyin_esc, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(pinyin), app->pinyin_shift, FALSE, FALSE, 0);
    GtkWidget *py_note = gtk_label_new(prefs_t(app,
        "依循《漢語拼音方案》全拼輸入（ü 打 v：nv / lv / nve / lve，隔音符號 '，預設按 Tab 即時切換聲調）。",
        "依循《汉语拼音方案》全拼输入（ü 打 v：nv / lv / nve / lve，隔音符号 '，默认按 Tab 即时切换声调）。",
        "Orthodox Scheme of Hanyu Pinyin full-syllable input (type v for ü: nv / lv / nve / lve, ' syllable divider, press Tab to cycle tones)."));
    gtk_label_set_line_wrap(GTK_LABEL(py_note), TRUE);
    gtk_widget_set_halign(py_note, GTK_ALIGN_START);
    gtk_widget_set_opacity(py_note, 0.55);
    gtk_box_pack_start(GTK_BOX(pinyin), py_note, FALSE, FALSE, 0);
    app->py_pane = group_box(prefs_t(app, "漢語拼音（普通話繁體）", "汉语拼音（普通话繁体）", "Hanyu Pinyin (Traditional)"), pinyin);
    gtk_box_pack_start(GTK_BOX(box), app->py_pane, FALSE, FALSE, 0);

    GtkWidget *sm_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *sm_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(sm_grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(sm_grid), 10);
    app->smart_layout = combo(app); fill_bpmf(app, app->smart_layout);
    labeled_row(sm_grid, 0, prefs_t(app, "好打注音鍵盤：", "好打注音键盘：", "Smart Phonetic Layout:"), app->smart_layout);
    app->smart_sel = entry(app);
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->smart_sel), "123456789");
    lock_field_width(app->smart_sel, 160);
    labeled_row(sm_grid, 1, prefs_t(app, "選字鍵：", "选字键：", "Selection Keys:"), lock_field_box(app->smart_sel, 160));
    app->smart_buf = gtk_spin_button_new_with_range(5, 30, 1);
    mac_stepper(app->smart_buf);
    g_signal_connect(app->smart_buf, "value-changed", G_CALLBACK(on_stepper_changed), app);
    labeled_row_lab(sm_grid, 2, prefs_t(app, "組字緩衝區長度：", "组字缓冲区长度：", "Composing Buffer Size:"), stepper_box(app->smart_buf), &app->smart_buf_lab);
    gtk_box_pack_start(GTK_BOX(sm_box), sm_grid, FALSE, FALSE, 0);
    app->smart_space = check(prefs_t(app, "按空白鍵開啟候選字視窗", "按空格键开启候选字窗口", "Show Candidate List with Space"), app);
    app->smart_esc = check(prefs_t(app, "按 Esc 清除組字區", "按 Esc 清除组字区", "Clear Composing Text with Esc"), app);
    app->smart_shift = check(prefs_t(app, "Shift 直接輸入大寫字母", "Shift 直接输入大写字母", "Shift Always Commits Uppercase"), app);
    app->smart_cursor = check(prefs_t(app, "選字後自動移動游標", "选字后自动移动光标", "Move Cursor After Selection"), app);
    app->bpmf_corr = check(prefs_t(app, "啟用注音文自動校正", "启用注音文自动校正", "Enable Bopomofo Correction"), app);
    gtk_box_pack_start(GTK_BOX(sm_box), app->smart_space, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(sm_box), app->smart_esc, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(sm_box), app->smart_shift, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(sm_box), app->smart_cursor, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(sm_box), app->bpmf_corr, FALSE, FALSE, 0);
    app->sm_pane = group_box(prefs_t(app, "好打注音設定", "好打注音设置", "Smart Phonetic Settings"), sm_box);
    gtk_box_pack_start(GTK_BOX(box), app->sm_pane, FALSE, FALSE, 0);

    GtkWidget *tm_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *tm_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(tm_grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(tm_grid), 10);
    app->trad_layout = combo(app); fill_bpmf(app, app->trad_layout);
    labeled_row(tm_grid, 0, prefs_t(app, "傳統注音鍵盤：", "传统注音键盘：", "Traditional Phonetic Layout:"), app->trad_layout);
    app->trad_sel = entry(app);
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->trad_sel), "123456789");
    lock_field_width(app->trad_sel, 160);
    labeled_row(tm_grid, 1, prefs_t(app, "選字鍵：", "选字键：", "Selection Keys:"), lock_field_box(app->trad_sel, 160));
    gtk_box_pack_start(GTK_BOX(tm_box), tm_grid, FALSE, FALSE, 0);
    app->trad_unicode = check(prefs_t(app, "傳統注音允許非 Big-5 擴展字集 (Unicode)", "传统注音允许非 Big-5 扩展字集 (Unicode)", "Allow Non-Big5 Extended Unicode Characters"), app);
    gtk_box_pack_start(GTK_BOX(tm_box), app->trad_unicode, FALSE, FALSE, 0);
    app->tm_pane = group_box(prefs_t(app, "傳統注音設定", "传统注音设置", "Traditional Phonetic Settings"), tm_box);
    gtk_box_pack_start(GTK_BOX(box), app->tm_pane, FALSE, FALSE, 0);

    return scrolled(box);
}

static GtkWidget *build_tables(PrefsApp *app) {
    GtkWidget *paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    GtkWidget *left = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    app->generic_list = tree2(prefs_t(app, "碼表", "码表", "Table"), prefs_t(app, "來源", "来源", "Source"));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(app->generic_list), FALSE);
    prefs_badge_column(app->generic_list, 1, 64);
    g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(app->generic_list)), "changed", G_CALLBACK(on_generic_sel), app);
    gtk_box_pack_start(GTK_BOX(left), bordered_list(app->generic_list), TRUE, TRUE, 0);
    GtkWidget *btns = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *imp = gtk_button_new_with_label(prefs_t(app, "匯入 .cin...", "导入 .cin...", "Import .cin..."));
    app->generic_rm = gtk_button_new_with_label(prefs_t(app, "移除", "移除", "Remove"));
    gtk_widget_set_sensitive(app->generic_rm, FALSE);
    g_signal_connect(imp, "clicked", G_CALLBACK(on_import_cin), app);
    g_signal_connect(app->generic_rm, "clicked", G_CALLBACK(on_remove_cin), app);
    gtk_box_pack_start(GTK_BOX(btns), imp, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btns), app->generic_rm, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(left), btns, FALSE, FALSE, 0);
    app->tables_builtin_note = gtk_label_new(prefs_t(app,
        "內建模組不可移除（可於「一般」停用）；匯入的自訂 .cin 碼表可隨時移除。",
        "内置模块不可移除（可在“常规”停用）；导入的自定义 .cin 码表可随时移除。",
        "Built-in tables cannot be removed (disable them in General); imported custom .cin tables can be removed anytime."));
    gtk_label_set_line_wrap(GTK_LABEL(app->tables_builtin_note), TRUE);
    gtk_widget_set_halign(app->tables_builtin_note, GTK_ALIGN_START);
    gtk_widget_set_opacity(app->tables_builtin_note, 0.55);
    gtk_widget_set_no_show_all(app->tables_builtin_note, TRUE);
    gtk_box_pack_start(GTK_BOX(left), app->tables_builtin_note, FALSE, FALSE, 0);
    app->generic_error = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app->generic_error), TRUE);
    gtk_widget_set_halign(app->generic_error, GTK_ALIGN_START);
    gtk_widget_set_name(app->generic_error, "kk-generic-error");
    {
        GtkCssProvider *css = gtk_css_provider_new();
        gtk_css_provider_load_from_data(css, "#kk-generic-error { color: #c0392b; font-size: smaller; }", -1, NULL);
        gtk_style_context_add_provider(gtk_widget_get_style_context(app->generic_error),
                                       GTK_STYLE_PROVIDER(css),
                                       GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        g_object_unref(css);
    }
    gtk_box_pack_start(GTK_BOX(left), app->generic_error, FALSE, FALSE, 0);

    GtkWidget *right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_end(right, 8);
    app->gen_title = gtk_label_new("");
    gtk_widget_set_halign(app->gen_title, GTK_ALIGN_START);
    prefs_headline(app->gen_title);
    gtk_box_pack_start(GTK_BOX(right), app->gen_title, FALSE, FALSE, 0);
    app->gen_subtitle = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app->gen_subtitle), TRUE);
    gtk_widget_set_halign(app->gen_subtitle, GTK_ALIGN_START);
    gtk_widget_set_opacity(app->gen_subtitle, 0.55);
    gtk_widget_set_no_show_all(app->gen_subtitle, TRUE);
    gtk_box_pack_start(GTK_BOX(right), app->gen_subtitle, FALSE, FALSE, 0);

    /* Contextual Pane A: BlendedMixed */
    app->bm_pane = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_no_show_all(app->bm_pane, TRUE);
    GtkWidget *bm_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(bm_grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(bm_grid), 10);
    app->blended_cj_gen = combo(app);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->blended_cj_gen), "3", prefs_t(app, "三代優先（預設，同時支援三代＋五代字碼）", "三代优先（默认，同时支持三代＋五代字码）", "Cangjie 3 Priority (Default, CJ3 + CJ5 Dual-Code)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->blended_cj_gen), "5", prefs_t(app, "五代優先（香港字形，同時支援五代＋三代字碼）", "五代优先（香港字形，同时支持五代＋三代字码）", "Cangjie 5 Priority (HK, CJ5 + CJ3 Dual-Code)"));
    labeled_row(bm_grid, 0, prefs_t(app, "倉頡碼表世代：", "仓颉码表世代：", "Cangjie Generation:"), app->blended_cj_gen);
    app->blended_space = combo(app);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->blended_space), "0", prefs_t(app, "往下翻頁（候選詞下一頁，預設）", "往下翻页（候选词下一页，默认）", "Next Candidate Page (Default)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->blended_space), "1", prefs_t(app, "送出高亮 / 第一個候選字", "送出高亮 / 第一个候选字", "Commit Highlighted / #1 Candidate"));
    labeled_row(bm_grid, 1, prefs_t(app, "空白鍵行為：", "空格键行为：", "Space Key Behavior:"), app->blended_space);
    gtk_box_pack_start(GTK_BOX(app->bm_pane), group_box(prefs_t(app, "混合輸入設定", "混合输入设置", "Mixed Input Settings"), bm_grid), FALSE, FALSE, 0);
    GtkWidget *bm_helper_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    app->bm_summary_label = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app->bm_summary_label), TRUE);
    gtk_widget_set_halign(app->bm_summary_label, GTK_ALIGN_START);
    gtk_widget_set_opacity(app->bm_summary_label, 0.7);
    GtkWidget *jump_btn = gtk_button_new_with_label(prefs_t(app, "前往「一般」調整聯想詞與英譯設定...", "前往“常规”调整联想词与英译设置...", "Go to General for Associated Phrases & English..."));
    gtk_widget_set_halign(jump_btn, GTK_ALIGN_START);
    g_signal_connect(jump_btn, "clicked", G_CALLBACK(on_jump_to_general), app);
    gtk_box_pack_start(GTK_BOX(bm_helper_box), app->bm_summary_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bm_helper_box), jump_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->bm_pane), group_box(prefs_t(app, "共用輔助設定", "共用辅助设置", "Shared Helpers"), bm_helper_box), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(right), app->bm_pane, FALSE, FALSE, 0);

    /* Contextual Pane B: .cin tables (Cangjie, Quick, Cantonese .cin, 5-Stroke, Custom .cin) */
    app->cin_pane = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_no_show_all(app->cin_pane, TRUE);
    app->stroke_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    app->stroke_note = gtk_label_new(prefs_t(app,
        "內建香港五筆畫表格，支援標準 hspnz、粵語順手 wsadz，以及右側字母鍵 Ubuntu jklui（預設）或六碼／T5 uiojkl 模式與數字小鍵盤單手模式。",
        "内置香港五笔画码表，支持标准 hspnz、粤语顺手 wsadz，以及右侧字母键 Ubuntu jklui（默认）或六码／T5 uiojkl 模式与数字小键盘单手模式。",
        "Built-in Hong Kong 5-Stroke table supporting hspnz, Cantonese wsadz, right-hand Ubuntu jklui (default) or G6/T5 uiojkl mode, plus G6 one-handed Numpad mode below."));
    gtk_label_set_line_wrap(GTK_LABEL(app->stroke_note), TRUE);
    gtk_widget_set_halign(app->stroke_note, GTK_ALIGN_START);
    gtk_widget_set_opacity(app->stroke_note, 0.55);
    gtk_widget_set_no_show_all(app->stroke_note, TRUE);
    app->gen_uiojkl = check(prefs_t(app, "右側字母鍵改用 UIOJKL 模式（六碼／T5 筆畫）", "右侧字母键改用 UIOJKL 模式（六码／T5 笔画）", "Use UIOJKL right-hand layout (G6 / T5 style)"), app);
    app->gen_numpad = check(prefs_t(app, "啟用 G6 數字鍵盤單手操作 (NumPad 78945)", "启用 G6 数字键盘单手操作 (NumPad 78945)", "Enable G6 One-Handed Numpad Stroke Keys (NumPad 78945)"), app);
    gtk_box_pack_start(GTK_BOX(app->stroke_box), app->gen_uiojkl, FALSE, FALSE, 0);
    GtkWidget *uio_note = gtk_label_new(prefs_t(app,
        "啟用後：U I O J K = 一 丨 丿 丶 乛 · L = * 萬用（未勾選時預設為 Ubuntu JKLUIO：J K L U I = 一 丨 丿 丶 乛 · O = * 萬用；標準 hspnz 與 wsadz 均維持不變）。",
        "启用后：U I O J K = 一 丨 丿 丶 乛 · L = * 万用（未勾选时默认为 Ubuntu JKLUIO：J K L U I = 一 丨 丿 丶 乛 · O = * 万用；标准 hspnz 与 wsadz 均维持不变）。",
        "When enabled: U I O J K = 一 丨 丿 丶 乛 · L = * wildcard (default unchecked uses Ubuntu JKLUIO: J K L U I = 一 丨 丿 丶 乛 · O = * wildcard; hspnz & wsadz stay active)."));
    gtk_label_set_line_wrap(GTK_LABEL(uio_note), TRUE);
    gtk_widget_set_halign(uio_note, GTK_ALIGN_START);
    gtk_widget_set_opacity(uio_note, 0.55);
    gtk_box_pack_start(GTK_BOX(app->stroke_box), uio_note, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->stroke_box), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(app->stroke_box), app->gen_numpad, FALSE, FALSE, 0);
    GtkWidget *num_note = gtk_label_new(prefs_t(app,
        "鍵位：7=一  8=丨  9=丿  4=丶  5=乛  6=＊萬用字元  .=刪除/解鎖  0=鎖定候選（再按 1–9 選字）  +/*=下頁  -/÷=上頁  Enter=送出。\n字母區同時支援 hspnz、wsadz，以及預設 Ubuntu jklui+o 或上方六碼／T5 uiojkl。",
        "键位：7=一  8=丨  9=丿  4=丶  5=乛  6=＊通配符  .=删除/解锁  0=锁定候选（再按 1–9 选字）  +/*=下页  -/÷=上页  Enter=送出。\n字母区同时支持 hspnz、wsadz，以及默认 Ubuntu jklui+o 或上方六码／T5 uiojkl。",
        "Keys: 7=一  8=丨  9=丿  4=丶  5=乛  6=＊ wildcard  .=Delete/Unlock  0=Lock list for 1–9  +/*=Next  -/÷=Prev  Enter=Commit.\nMain keyboard simultaneously supports hspnz, wsadz, and default Ubuntu jklui+o or opt-in G6/T5 uiojkl above."));
    gtk_label_set_line_wrap(GTK_LABEL(num_note), TRUE);
    gtk_widget_set_halign(num_note, GTK_ALIGN_START);
    gtk_widget_set_opacity(num_note, 0.55);
    gtk_box_pack_start(GTK_BOX(app->stroke_box), num_note, FALSE, FALSE, 0);
    app->stroke_frame = group_box(prefs_t(app, "五筆畫鍵位與小鍵盤模式", "五笔画键位与小键盘模式", "5-Stroke Keymap & Numpad Options"), app->stroke_box);
    gtk_box_pack_start(GTK_BOX(app->cin_pane), app->stroke_note, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->cin_pane), app->stroke_frame, FALSE, FALSE, 0);

    GtkWidget *basic = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    app->gen_max = gtk_spin_button_new_with_range(1, 64, 1);
    mac_stepper(app->gen_max);
    g_signal_connect(app->gen_max, "value-changed", G_CALLBACK(on_stepper_changed), app);
    app->gen_max_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    app->gen_max_lab = gtk_label_new(prefs_t(app, "最大字根長度：", "最大字根长度：", "Maximum Radical Length:"));
    gtk_widget_set_halign(app->gen_max_lab, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(app->gen_max_row), app->gen_max_lab, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->gen_max_row), stepper_box(app->gen_max), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(basic), app->gen_max_row, FALSE, FALSE, 0);

    GtkWidget *punct_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    app->gen_punct = combo(app); fill_punct_combo(app, app->gen_punct);
    gtk_box_pack_start(GTK_BOX(punct_row), gtk_label_new(prefs_t(app, "標點符號寬度：", "标点符号宽度：", "Punctuation Style:")), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(punct_row), app->gen_punct, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(basic), punct_row, FALSE, FALSE, 0);

    app->gen_charset_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    app->gen_charset = combo(app); fill_charset_combo(app, app->gen_charset);
    gtk_box_pack_start(GTK_BOX(app->gen_charset_row), gtk_label_new(prefs_t(app, "輸出字元集範圍：", "输出字符集范围：", "Character Set:")), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->gen_charset_row), app->gen_charset, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(basic), app->gen_charset_row, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->cin_pane), group_box(prefs_t(app, "基本設定", "基本设置", "Basic Settings"), basic), FALSE, FALSE, 0);

    GtkWidget *typing = gtk_box_new(GTK_ORIENTATION_VERTICAL, 7);
    app->gen_compose_live = gtk_radio_button_new_with_label(NULL,
        prefs_t(app, "邊打邊組字（即時顯示候選字，推薦）", "边打边组字（实时显示候选字，推荐）", "Compose While Typing (Live candidates)"));
    app->gen_compose_space = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(app->gen_compose_live),
        prefs_t(app, "按空白鍵後組字（傳統倉頡／速成手感）", "按空格键后组字（传统仓颉／速成手感）", "Compose on Space (Classic Cangjie / Quick)"));
    g_signal_connect(app->gen_compose_live, "toggled", G_CALLBACK(on_any_changed), app);
    g_signal_connect(app->gen_compose_space, "toggled", G_CALLBACK(on_any_changed), app);
    app->gen_commit = check(prefs_t(app, "達最大字根數時自動送出", "达最大字根数时自动送出", "Auto-Commit at Maximum Radical Length"), app);
    app->gen_dyn = check(prefs_t(app, "動態常用字排序 (MRU)", "动态常用字排序 (MRU)", "Use Dynamic Frequency (MRU)"), app);
    app->gen_clear = check(prefs_t(app, "組字錯誤時清除輸入緩衝區", "组字错误时清除输入缓冲区", "Clear Reading Buffer on Error"), app);
    app->gen_space = check(prefs_t(app, "以空白鍵選出第一個候選字", "以空格键选出第一个候选字", "Use Space as First Candidate Selection Key"), app);
    app->gen_shift = check(prefs_t(app, "按 Shift + 字母輸出大寫英文", "按 Shift + 字母输出大写英文", "Shift + Letter outputs uppercase English"), app);
    app->gen_cj_wild = check(prefs_t(app, "啟用萬用字元查詢 (? 與 *)", "启用通配符查询 (? 与 *)", "Enable Wildcard Matching (? and *)"), app);
    g_signal_connect(app->gen_cj_wild, "toggled", G_CALLBACK(on_cj_wild_toggled), app);
    gtk_box_pack_start(GTK_BOX(typing), app->gen_compose_live, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(typing), app->gen_compose_space, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(typing), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(typing), app->gen_commit, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(typing), app->gen_dyn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(typing), app->gen_clear, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(typing), app->gen_space, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(typing), app->gen_shift, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(typing), app->gen_cj_wild, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->cin_pane), group_box(prefs_t(app, "輸入與選字行為", "输入与选字行为", "Typing Behavior"), typing), FALSE, FALSE, 0);

    GtkWidget *wild = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    app->gen_one = entry(app);
    app->gen_more = entry(app);
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->gen_one), "?");
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->gen_more), "*");
    gtk_entry_set_max_length(GTK_ENTRY(app->gen_one), 1);
    gtk_entry_set_max_length(GTK_ENTRY(app->gen_more), 1);
    lock_field_width(app->gen_one, 44);
    lock_field_width(app->gen_more, 44);
    GtkWidget *one_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(one_row), gtk_label_new(prefs_t(app, "單字萬用鍵：", "单字通配键：", "Match One:")), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(one_row), lock_field_box(app->gen_one, 44), FALSE, FALSE, 0);
    GtkWidget *more_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(more_row), gtk_label_new(prefs_t(app, "多字萬用鍵：", "多字通配键：", "Match Zero/More:")), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(more_row), lock_field_box(app->gen_more, 44), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(wild), one_row, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(wild), more_row, FALSE, FALSE, 0);
    app->gen_wild_frame = group_box(prefs_t(app, "萬用字元", "通配符", "Wildcards"), wild);
    gtk_box_pack_start(GTK_BOX(app->cin_pane), app->gen_wild_frame, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(right), app->cin_pane, FALSE, FALSE, 0);

    gtk_widget_set_size_request(left, 235, -1);
    gtk_paned_pack1(GTK_PANED(paned), left, FALSE, FALSE);
    gtk_paned_pack2(GTK_PANED(paned), scrolled(right), TRUE, FALSE);
    gtk_paned_set_position(GTK_PANED(paned), 235);
    gtk_widget_set_hexpand(paned, TRUE);
    gtk_widget_set_vexpand(paned, TRUE);
    GtkWidget *wrap = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(wrap), 14);
    gtk_widget_set_hexpand(wrap, TRUE);
    gtk_widget_set_vexpand(wrap, TRUE);
    gtk_box_pack_start(GTK_BOX(wrap), paned, TRUE, TRUE, 0);
    return wrap;
}

static GtkWidget *build_appearance(PrefsApp *app) {
    GtkWidget *split = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(split), 14);
    gtk_widget_set_hexpand(split, TRUE);
    gtk_widget_set_vexpand(split, TRUE);

    GtkWidget *left_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_widget_set_hexpand(left_box, TRUE);
    app->horiz = combo(app);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->horiz), "vertical", prefs_t(app, "直式候選窗 (經典 KeyKey)", "竖式候选窗 (经典 KeyKey)", "Vertical (Classic KeyKey)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->horiz), "horizontal", prefs_t(app, "橫式候選窗 (現代 Linux)", "横式候选窗 (现代 Linux)", "Horizontal (Modern Linux)"));
    g_signal_connect(app->horiz, "changed", G_CALLBACK(on_preview_changed), app);
    gtk_widget_set_no_show_all(app->horiz, TRUE);
    app->theme = combo(app);
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->theme), "Auto", prefs_t(app, "跟隨 Linux 系統主題", "跟随 Linux 系统主题", "Follow Linux System Theme"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->theme), "Light", prefs_t(app, "淺色主題 (Light)", "浅色主题 (Light)", "Light"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->theme), "Dark", prefs_t(app, "深色主題 (Dark)", "深色主题 (Dark)", "Dark"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(app->theme), "Classic", prefs_t(app, "經典 KeyKey 紫黑主題", "经典 KeyKey 紫黑主题", "Classic KeyKey Purple Dark"));
    g_signal_connect(app->theme, "changed", G_CALLBACK(on_theme_changed), app);
    app->font_size = gtk_spin_button_new_with_range(11, 32, 1);
    mac_stepper(app->font_size);
    g_signal_connect(app->font_size, "value-changed", G_CALLBACK(on_preview_changed), app);
    app->hi_preset = combo(app); fill_color_combo(app, app->hi_preset);
    app->bg_preset = combo(app); fill_color_combo(app, app->bg_preset);
    app->fg_preset = combo(app); fill_color_combo(app, app->fg_preset);
    app->hi_color = gtk_entry_new();
    app->bg_color = gtk_entry_new();
    app->fg_color = gtk_entry_new();
    gtk_widget_set_no_show_all(app->hi_color, TRUE);
    gtk_widget_set_no_show_all(app->bg_color, TRUE);
    gtk_widget_set_no_show_all(app->fg_color, TRUE);
    gtk_widget_hide(app->hi_color);
    gtk_widget_hide(app->bg_color);
    gtk_widget_hide(app->fg_color);
    g_signal_connect(app->hi_color, "changed", G_CALLBACK(on_color_entry_changed), app);
    g_signal_connect(app->bg_color, "changed", G_CALLBACK(on_color_entry_changed), app);
    g_signal_connect(app->fg_color, "changed", G_CALLBACK(on_color_entry_changed), app);
    app->hi_btn = gtk_color_button_new();
    app->bg_btn = gtk_color_button_new();
    app->fg_btn = gtk_color_button_new();
    g_object_set_data(G_OBJECT(app->hi_preset), "kk-entry", app->hi_color);
    g_object_set_data(G_OBJECT(app->bg_preset), "kk-entry", app->bg_color);
    g_object_set_data(G_OBJECT(app->fg_preset), "kk-entry", app->fg_color);
    g_object_set_data(G_OBJECT(app->hi_preset), "kk-color", app->hi_btn);
    g_object_set_data(G_OBJECT(app->bg_preset), "kk-color", app->bg_btn);
    g_object_set_data(G_OBJECT(app->fg_preset), "kk-color", app->fg_btn);
    g_object_set_data(G_OBJECT(app->hi_btn), "kk-entry", app->hi_color);
    g_object_set_data(G_OBJECT(app->bg_btn), "kk-entry", app->bg_color);
    g_object_set_data(G_OBJECT(app->fg_btn), "kk-entry", app->fg_color);
    g_object_set_data(G_OBJECT(app->hi_color), "kk-preset", app->hi_preset);
    g_object_set_data(G_OBJECT(app->bg_color), "kk-preset", app->bg_preset);
    g_object_set_data(G_OBJECT(app->fg_color), "kk-preset", app->fg_preset);
    g_signal_connect(app->hi_preset, "changed", G_CALLBACK(on_color_preset), app);
    g_signal_connect(app->bg_preset, "changed", G_CALLBACK(on_color_preset), app);
    g_signal_connect(app->fg_preset, "changed", G_CALLBACK(on_color_preset), app);
    g_signal_connect(app->hi_btn, "color-set", G_CALLBACK(on_color_button), app);
    g_signal_connect(app->bg_btn, "color-set", G_CALLBACK(on_color_button), app);
    g_signal_connect(app->fg_btn, "color-set", G_CALLBACK(on_color_button), app);
    /* Clean 2-widget color rows (Preset dropdown + Color Swatch button). */
    GtkWidget *hi_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *bg_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *fg_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(hi_row), app->hi_preset, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hi_row), app->hi_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hi_row), app->hi_color, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bg_row), app->bg_preset, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bg_row), app->bg_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bg_row), app->bg_color, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(fg_row), app->fg_preset, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(fg_row), app->fg_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(fg_row), app->fg_color, FALSE, FALSE, 0);
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    GtkWidget *horiz_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_halign(horiz_box, GTK_ALIGN_START);
    app->horiz_v = gtk_radio_button_new_with_label(NULL, prefs_t(app, "直式候選窗 (經典 KeyKey)", "竖式候选窗 (经典 KeyKey)", "Vertical (Classic KeyKey)"));
    app->horiz_h = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(app->horiz_v), prefs_t(app, "橫式候選窗 (現代 Linux)", "横式候选窗 (现代 Linux)", "Horizontal (Modern Linux)"));
    gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(app->horiz_v), FALSE);
    gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(app->horiz_h), FALSE);
    gtk_widget_set_name(app->horiz_v, "kk-seg-left");
    gtk_widget_set_name(app->horiz_h, "kk-seg-right");
    g_object_set_data(G_OBJECT(app->horiz_v), "kk-horiz", "vertical");
    g_object_set_data(G_OBJECT(app->horiz_h), "kk-horiz", "horizontal");
    g_signal_connect(app->horiz_v, "toggled", G_CALLBACK(on_horiz_radio), app);
    g_signal_connect(app->horiz_h, "toggled", G_CALLBACK(on_horiz_radio), app);
    gtk_box_pack_start(GTK_BOX(horiz_box), app->horiz_v, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(horiz_box), app->horiz_h, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(horiz_box), app->horiz, FALSE, FALSE, 0);
    labeled_row(grid, 0, prefs_t(app, "排列方向：", "排列方向：", "Orientation:"), horiz_box);
    labeled_row(grid, 1, prefs_t(app, "佈景主題：", "主题模式：", "Theme Mode:"), app->theme);
    labeled_row_lab(grid, 2, prefs_t(app, "候選字體大小：", "候选字体大小：", "Candidate Font Size:"), stepper_box(app->font_size), &app->font_size_lab);
    labeled_row(grid, 3, prefs_t(app, "選取反白色彩：", "选中高亮色彩：", "Text Highlight:"), hi_row);
    labeled_row(grid, 4, prefs_t(app, "候選窗背景色彩：", "候选窗背景色彩：", "Background:"), bg_row);
    labeled_row(grid, 5, prefs_t(app, "候選字文字色彩：", "候选字文字色彩：", "Text Color:"), fg_row);
    gtk_box_pack_start(GTK_BOX(left_box), group_box(prefs_t(app, "候選字視窗與主題", "候选字窗口与主题", "Candidate Window & Theme"), grid), FALSE, FALSE, 0);

    GtkWidget *windows = gtk_box_new(GTK_ORIENTATION_VERTICAL, 7);
    app->show_bar = check(prefs_t(app, "顯示浮動狀態列", "显示浮动状态栏", "Show Floating Status Bar"), app);
    g_signal_connect(app->show_bar, "toggled", G_CALLBACK(on_show_bar_toggled), app);
    app->trans_bar = check(prefs_t(app, "半透明浮動狀態列", "半透明浮动状态栏", "Transparent Floating Status Bar"), app);
    gtk_widget_set_margin_start(app->trans_bar, 20);
    app->float_buf = check(prefs_t(app, "使用浮動組字視窗（取代行內底線組字）", "使用浮动组字窗口（取代行内下划线组字）", "Use Floating Input Buffer Window"), app);
    app->follow_cursor = check(prefs_t(app, "標點符號鍵盤跟隨游標位置", "标点符号键盘跟随光标位置", "Punctuation Keyboard Follows Cursor"), app);
    app->notify = check(prefs_t(app, "切換模式時顯示短暫提示視窗 (750 ms)", "切换模式时显示短暂提示窗口 (750 ms)", "Show Brief Mode-Switch Toast (750 ms)"), app);
    app->sound = check(prefs_t(app, "輸入錯誤時播放提示音", "输入错误时播放提示音", "Play Sound on Typing Error"), app);
    gtk_box_pack_start(GTK_BOX(windows), app->show_bar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(windows), app->trans_bar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(windows), app->float_buf, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(windows), app->follow_cursor, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(windows), app->notify, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(windows), app->sound, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(left_box), group_box(prefs_t(app, "輔助視窗與提示", "辅助窗口与提示", "Floating Windows & Feedback"), windows), FALSE, FALSE, 0);

    /* Right sticky Live Preview card (bounded natural width so left controls never clip). */
    app->preview_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(app->preview_area, 224, 148);
    g_signal_connect(app->preview_area, "draw", G_CALLBACK(on_preview_draw), app);
    GtkWidget *preview_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_set_hexpand(app->preview_area, TRUE);
    gtk_widget_set_halign(app->preview_area, GTK_ALIGN_FILL);
    gtk_box_pack_start(GTK_BOX(preview_box), app->preview_area, FALSE, FALSE, 0);
    GtkWidget *preview_hint = gtk_label_new(prefs_t(app,
        "調整左側字型、排列或主題色彩時，此處即時更新預覽。",
        "调整左侧字体、排列或主题色彩时，此处实时更新预览。",
        "Updates live as you adjust font, orientation, or colors."));
    gtk_label_set_line_wrap(GTK_LABEL(preview_hint), TRUE);
    gtk_label_set_width_chars(GTK_LABEL(preview_hint), 20);
    gtk_label_set_max_width_chars(GTK_LABEL(preview_hint), 22);
    gtk_label_set_xalign(GTK_LABEL(preview_hint), 0.0f);
    gtk_widget_set_halign(preview_hint, GTK_ALIGN_START);
    gtk_widget_set_opacity(preview_hint, 0.55);
    gtk_box_pack_start(GTK_BOX(preview_box), preview_hint, FALSE, FALSE, 0);
    GtkWidget *preview_group = group_box(prefs_t(app, "即時預覽", "实时预览", "Live Preview"), preview_box);
    gtk_widget_set_valign(preview_group, GTK_ALIGN_START);
    gtk_widget_set_hexpand(preview_group, FALSE);
    gtk_widget_set_size_request(preview_group, 252, -1);

    GtkWidget *left_scroll = scrolled(left_box);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(left_scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_box_pack_start(GTK_BOX(split), left_scroll, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(split), preview_group, FALSE, FALSE, 0);
    return split;
}

static GtkWidget *build_phrases(PrefsApp *app) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 14);
    GtkWidget *note = gtk_label_new(prefs_t(app, "適用於「智慧粵語」、「漢語拼音」及「好打注音」整句詞庫（單字碼表如新耶魯、鬆馳耶魯、倉頡、速成及五筆畫於開啟常用度排序時會自動記憶字序）。", "适用于“智慧粤语”、“汉语拼音”及“好打注音”整句词库（单字码表如新耶鲁、松驰耶鲁、仓颉、速成及五笔画于开启常用度排序时会自动记忆字序）。", "Applies to Smart Cantonese, Hanyu Pinyin & Smart Phonetic phrase decoding (.cin tables such as NewYale, RelaxHK, Cangjie, Quick & 5-Stroke learn character order when dynamic frequency is enabled)."));
    gtk_label_set_line_wrap(GTK_LABEL(note), TRUE);
    gtk_widget_set_opacity(note, 0.55);
    gtk_box_pack_start(GTK_BOX(box), note, FALSE, FALSE, 0);
    app->phrase_mode = gtk_combo_box_text_new();
    prefs_scroll_keeps_value(app->phrase_mode);
    lock_field_width(app->phrase_mode, 240);
    refresh_phrase_mode_label(app);
    apply_default_phrase_mode(app);
    g_signal_connect(app->phrase_mode, "changed", G_CALLBACK(on_phrase_mode_changed), app);
    app->phrase_filter = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->phrase_filter), prefs_t(app, "搜尋詞彙或讀音...", "搜索词汇或读音...", "Filter phrases or readings..."));
    g_signal_connect(app->phrase_filter, "changed", G_CALLBACK(on_phrase_filter), app);
    GtkWidget *filter_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(filter_row), app->phrase_filter, TRUE, TRUE, 0);
    app->phrase_count = gtk_label_new("");
    gtk_widget_set_opacity(app->phrase_count, 0.55);
    gtk_box_pack_start(GTK_BOX(filter_row), app->phrase_count, FALSE, FALSE, 0);
    app->excl_btn = gtk_button_new_with_label(prefs_t(app, "管理已排除詞彙 (0)", "管理已排除词汇 (0)", "Exclusions (0)"));
    g_signal_connect(app->excl_btn, "clicked", G_CALLBACK(on_excl_manage), app);
    gtk_box_pack_start(GTK_BOX(filter_row), app->excl_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), filter_row, FALSE, FALSE, 0);
    app->phrase_list = tree2(prefs_t(app, "詞彙", "词汇", "Phrase"), prefs_t(app, "讀音", "读音", "Reading"));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(app->phrase_list), FALSE);
    {
        GtkCellRenderer *phrase = tree_column_renderer(app->phrase_list, 0);
        GtkCellRenderer *reading = tree_column_renderer(app->phrase_list, 1);
        GtkTreeViewColumn *phrase_col = gtk_tree_view_get_column(GTK_TREE_VIEW(app->phrase_list), 0);
        if (phrase) g_object_set(phrase, "weight", PANGO_WEIGHT_MEDIUM, "family", "Noto Sans CJK TC", NULL);
        if (reading) g_object_set(reading, "foreground", "#888888", "family", "Noto Sans CJK TC", NULL);
        if (phrase_col) {
            gtk_tree_view_column_set_sizing(phrase_col, GTK_TREE_VIEW_COLUMN_FIXED);
            gtk_tree_view_column_set_fixed_width(phrase_col, 160);
            gtk_tree_view_column_set_expand(phrase_col, FALSE);
            gtk_tree_view_column_set_resizable(phrase_col, TRUE);
        }
        expand_tree_column(app->phrase_list, 1, TRUE);
    }
    g_signal_connect(app->phrase_list, "row-activated", G_CALLBACK(on_phrase_row), app);
    app->phrase_empty_banner = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app->phrase_empty_banner), TRUE);
    gtk_widget_set_halign(app->phrase_empty_banner, GTK_ALIGN_START);
    gtk_widget_set_opacity(app->phrase_empty_banner, 0.6);
    gtk_widget_set_no_show_all(app->phrase_empty_banner, TRUE);
    gtk_box_pack_start(GTK_BOX(box), app->phrase_empty_banner, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), bordered_list(app->phrase_list), TRUE, TRUE, 0);
    GtkWidget *add_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    app->phrase_text = gtk_entry_new();
    app->phrase_reading = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->phrase_text), prefs_t(app, "詞彙（如：真係）", "词汇（如：真係）", "Phrase"));
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->phrase_reading), prefs_t(app, "讀音（自動填入或手動修改）", "读音（自动填入或手动修改）", "Reading"));
    GtkWidget *add = gtk_button_new_with_label(prefs_t(app, "新增", "新增", "Add"));
    app->phrase_add = add;
    gtk_widget_set_sensitive(add, FALSE);
    g_signal_connect(app->phrase_text, "changed", G_CALLBACK(on_phrase_text_changed), app);
    g_signal_connect(add, "clicked", G_CALLBACK(on_phrase_add), app);
    gtk_box_pack_start(GTK_BOX(row), gtk_label_new(prefs_t(app, "讀音模式：", "读音模式：", "Mode:")), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row), lock_field_box(app->phrase_mode, 240), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(row), app->phrase_text, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(row), app->phrase_reading, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(row), add, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(add_box), row, FALSE, FALSE, 0);
    GtkWidget *act = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *edit = gtk_button_new_with_label(prefs_t(app, "編輯選取詞彙...", "编辑选取词汇...", "Edit Selected..."));
    GtkWidget *del = gtk_button_new_with_label(prefs_t(app, "刪除選取詞彙", "删除选取词汇", "Delete Selected"));
    app->phrase_edit = edit;
    app->phrase_del = del;
    gtk_widget_set_sensitive(edit, FALSE);
    gtk_widget_set_sensitive(del, FALSE);
    g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(app->phrase_list)), "changed", G_CALLBACK(on_phrase_sel), app);
    GtkWidget *imp = gtk_button_new_with_label(prefs_t(app, "匯入詞庫...", "导入词库...", "Import..."));
    GtkWidget *exp = gtk_button_new_with_label(prefs_t(app, "匯出詞庫...", "导出词库...", "Export..."));
    g_signal_connect(edit, "clicked", G_CALLBACK(on_phrase_edit), app);
    g_signal_connect(del, "clicked", G_CALLBACK(on_phrase_del), app);
    g_signal_connect(imp, "clicked", G_CALLBACK(on_phrase_import), app);
    g_signal_connect(exp, "clicked", G_CALLBACK(on_phrase_export), app);
    gtk_box_pack_start(GTK_BOX(act), edit, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(act), del, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(act), exp, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(act), imp, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(add_box), act, FALSE, FALSE, 0);
    app->phrase_status = gtk_label_new("");
    gtk_widget_set_halign(app->phrase_status, GTK_ALIGN_START);
    gtk_widget_set_opacity(app->phrase_status, 0.55);
    gtk_box_pack_start(GTK_BOX(add_box), app->phrase_status, FALSE, FALSE, 0);
    GtkWidget *save_now_note = gtk_label_new(prefs_t(app,
        "新增、編輯或刪除詞彙會立即儲存至個人詞庫資料庫，無需另按「套用」。",
        "新增、编辑或删除词汇会立即保存至个人词库数据库，无需另按“应用”。",
        "Adding, editing, or deleting phrases saves immediately to your phrase database without clicking Apply."));
    gtk_label_set_line_wrap(GTK_LABEL(save_now_note), TRUE);
    gtk_widget_set_halign(save_now_note, GTK_ALIGN_START);
    gtk_widget_set_opacity(save_now_note, 0.55);
    gtk_box_pack_start(GTK_BOX(add_box), save_now_note, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), group_box(prefs_t(app, "新增使用者詞彙", "新增用户词汇", "Add User Phrase"), add_box), FALSE, FALSE, 0);
    app->excl_list = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(app->excl_list), GTK_SELECTION_NONE);
    g_object_ref_sink(app->excl_list);
    return box;
}

static GtkWidget *build_snippets(PrefsApp *app) {
    GtkWidget *split = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    GtkWidget *left = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *cat_title = gtk_label_new(prefs_t(app, "分類清單", "分类清单", "Categories"));
    gtk_widget_set_halign(cat_title, GTK_ALIGN_START);
    prefs_headline(cat_title);
    gtk_box_pack_start(GTK_BOX(left), cat_title, FALSE, FALSE, 0);
    GtkListStore *store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_STRING);
    app->snip_list = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(app->snip_list), FALSE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(app->snip_list),
                                gtk_tree_view_column_new_with_attributes("", gtk_cell_renderer_text_new(), "text", 0, NULL));
    GtkCellRenderer *badge = gtk_cell_renderer_text_new();
    gtk_tree_view_append_column(GTK_TREE_VIEW(app->snip_list),
                                gtk_tree_view_column_new_with_attributes("", badge, "text", 1, NULL));
    expand_tree_column(app->snip_list, 0, TRUE);
    prefs_badge_column(app->snip_list, 1, 72);
    g_object_unref(store);
    g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(app->snip_list)), "changed", G_CALLBACK(on_snip_sel), app);
    gtk_box_pack_start(GTK_BOX(left), bordered_list(app->snip_list), TRUE, TRUE, 0);
    GtkWidget *cat_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    app->snip_name = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->snip_name), prefs_t(app, "新增自訂分類...", "新增自定义分类...", "New category..."));
    GtkWidget *addc = gtk_button_new_with_label("+");
    app->snip_del_cat = gtk_button_new_with_label("-");
    g_signal_connect(addc, "clicked", G_CALLBACK(on_snip_add_cat), app);
    g_signal_connect(app->snip_del_cat, "clicked", G_CALLBACK(on_snip_del_cat), app);
    gtk_box_pack_start(GTK_BOX(cat_row), app->snip_name, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(cat_row), addc, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(cat_row), app->snip_del_cat, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(left), cat_row, FALSE, FALSE, 0);
    gtk_widget_set_size_request(left, 230, -1);

    GtkWidget *right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    app->snip_title = gtk_label_new("");
    gtk_widget_set_halign(app->snip_title, GTK_ALIGN_START);
    prefs_headline(app->snip_title);
    gtk_box_pack_start(GTK_BOX(head), app->snip_title, TRUE, TRUE, 0);
    app->snip_grid = check(prefs_t(app, "符號按鈕格線顯示", "符号按钮网格显示", "Symbol Button Grid"), app);
    g_signal_connect(app->snip_grid, "toggled", G_CALLBACK(on_snip_grid), app);
    gtk_box_pack_end(GTK_BOX(head), app->snip_grid, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(right), head, FALSE, FALSE, 0);
    app->snip_missing_lexicon_banner = gtk_label_new(prefs_t(app,
        "⚠ 尚未載入內建符號分類，請確認系統詞庫 KeyKeyLexicon.klm 完整可讀。",
        "⚠ 尚未加载内置符号分类，请确认系统词库 KeyKeyLexicon.klm 完整可读。",
        "⚠ Built-in symbol categories could not be loaded. Confirm KeyKeyLexicon.klm is intact and readable."));
    gtk_label_set_line_wrap(GTK_LABEL(app->snip_missing_lexicon_banner), TRUE);
    gtk_widget_set_halign(app->snip_missing_lexicon_banner, GTK_ALIGN_START);
    gtk_widget_set_name(app->snip_missing_lexicon_banner, "kk-save-error");
    gtk_widget_set_no_show_all(app->snip_missing_lexicon_banner, TRUE);
    gtk_box_pack_start(GTK_BOX(right), app->snip_missing_lexicon_banner, FALSE, FALSE, 0);
    app->snip_readonly_banner = gtk_label_new(prefs_t(app,
        "此為內建唯讀分類；如需自訂符號或罐頭訊息，請於左側輸入名稱並按「+」建立新自訂分類。",
        "此为内置只读分类；如需自定义符号或罐头讯息，请在左侧输入名称并按“+”建立新自定义分类。",
        "This is a read-only built-in category. Create a custom category on the left (+) to add or edit your own snippets."));
    gtk_label_set_line_wrap(GTK_LABEL(app->snip_readonly_banner), TRUE);
    gtk_widget_set_halign(app->snip_readonly_banner, GTK_ALIGN_START);
    gtk_widget_set_opacity(app->snip_readonly_banner, 0.6);
    gtk_widget_set_no_show_all(app->snip_readonly_banner, TRUE);
    gtk_box_pack_start(GTK_BOX(right), app->snip_readonly_banner, FALSE, FALSE, 0);
    {
        GtkListStore *store = gtk_list_store_new(1, G_TYPE_STRING);
        app->snip_items = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));
        gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(app->snip_items), FALSE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(app->snip_items),
                                    gtk_tree_view_column_new_with_attributes("", gtk_cell_renderer_text_new(), "text", 0, NULL));
        expand_tree_column(app->snip_items, 0, TRUE);
        gtk_tree_selection_set_mode(gtk_tree_view_get_selection(GTK_TREE_VIEW(app->snip_items)), GTK_SELECTION_SINGLE);
        g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(app->snip_items)), "changed",
                         G_CALLBACK(on_snip_item_sel), app);
        g_object_unref(store);
    }
    gtk_widget_set_hexpand(app->snip_items, TRUE);
    gtk_box_pack_start(GTK_BOX(right), bordered_list(app->snip_items), TRUE, TRUE, 0);
    app->snip_item = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->snip_item), prefs_t(app, "新增符號或罐頭訊息...", "新增符号或罐头讯息...", "New symbol or snippet..."));
    app->snip_add_item = gtk_button_new_with_label(prefs_t(app, "加入", "加入", "Add"));
    app->snip_del_item = gtk_button_new_with_label(prefs_t(app, "刪除", "删除", "Delete"));
    app->snip_up = gtk_button_new_with_label("↑");
    app->snip_down = gtk_button_new_with_label("↓");
    g_signal_connect(app->snip_add_item, "clicked", G_CALLBACK(on_snip_add_item), app);
    g_signal_connect(app->snip_del_item, "clicked", G_CALLBACK(on_snip_del_item), app);
    g_signal_connect(app->snip_up, "clicked", G_CALLBACK(on_snip_up), app);
    g_signal_connect(app->snip_down, "clicked", G_CALLBACK(on_snip_down), app);
    app->snip_edit_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(app->snip_edit_row), app->snip_item, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(app->snip_edit_row), app->snip_add_item, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->snip_edit_row), app->snip_del_item, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->snip_edit_row), app->snip_up, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app->snip_edit_row), app->snip_down, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(right), app->snip_edit_row, FALSE, FALSE, 0);
    gtk_widget_set_hexpand(right, TRUE);
    gtk_widget_set_vexpand(right, TRUE);
    gtk_box_pack_start(GTK_BOX(split), left, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(split), right, TRUE, TRUE, 0);
    /* KeyKey fills the remaining Preferences width, matching the Generic tab. */
    gtk_widget_set_hexpand(split, TRUE);
    gtk_widget_set_vexpand(split, TRUE);
    GtkWidget *wrap = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_container_set_border_width(GTK_CONTAINER(wrap), 14);
    gtk_widget_set_hexpand(wrap, TRUE);
    gtk_widget_set_vexpand(wrap, TRUE);
    gtk_box_pack_start(GTK_BOX(wrap), split, TRUE, TRUE, 0);
    return wrap;
}

static char *read_text_file(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return strdup("");
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) n = 0;
    char *buf = (char *)malloc((size_t)n + 1);
    if (!buf) {
        fclose(f);
        return strdup("");
    }
    size_t got = fread(buf, 1, (size_t)n, f);
    buf[got] = 0;
    fclose(f);
    return buf;
}

static void first_existing_path(char *out, size_t out_len, const char *a, const char *b, const char *c) {
    const char *cands[] = { a, b, c, NULL };
    for (int i = 0; cands[i]; i++) {
        if (cands[i][0] && access(cands[i], F_OK) == 0) {
            snprintf(out, out_len, "%s", cands[i]);
            return;
        }
    }
    snprintf(out, out_len, "%s", c && c[0] ? c : (b && b[0] ? b : (a ? a : "")));
}

static void on_show_notices(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    char license_txt[4200], license_plain[4200], notices_data[4200];
    char license_path[4200], notices_path[4200];
    snprintf(license_txt, sizeof(license_txt), "%s/LICENSE.txt", app->sess.data_dir);
    snprintf(license_plain, sizeof(license_plain), "%s/LICENSE", app->sess.data_dir);
    snprintf(notices_data, sizeof(notices_data), "%s/THIRD_PARTY_NOTICES.md", app->sess.data_dir);
    first_existing_path(license_path, sizeof(license_path), license_txt, license_plain, "/usr/share/doc/keykey/copyright");
    first_existing_path(notices_path, sizeof(notices_path), notices_data, "/usr/share/doc/keykey/THIRD_PARTY_NOTICES.md", NULL);
    char *license = read_text_file(license_path);
    char *notices = read_text_file(notices_path);
    GtkWidget *dialog = gtk_dialog_new_with_buttons("",
                                                    GTK_WINDOW(app->window), GTK_DIALOG_MODAL,
                                                    prefs_t(app, "關閉", "关闭", "Close"), GTK_RESPONSE_CLOSE, NULL);
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_container_set_border_width(GTK_CONTAINER(content), 16);
    gtk_box_set_spacing(GTK_BOX(content), 10);
    GtkWidget *headline = gtk_label_new("MIT License & Third-Party Notices");
    gtk_widget_set_halign(headline, GTK_ALIGN_START);
    prefs_headline(headline);
    gtk_box_pack_start(GTK_BOX(content), headline, FALSE, FALSE, 0);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_size_request(scroll, 620, 420);
    GtkWidget *view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(view), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(view), TRUE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(view), GTK_WRAP_WORD_CHAR);
    gtk_widget_set_name(view, "kk-notices");
    {
        GtkCssProvider *css = gtk_css_provider_new();
        gtk_css_provider_load_from_data(css,
            "#kk-notices, #kk-notices text { font-family: Monospace, \"Noto Sans Mono\", monospace; font-size: 10pt; }",
            -1, NULL);
        gtk_style_context_add_provider(gtk_widget_get_style_context(view),
                                       GTK_STYLE_PROVIDER(css),
                                       GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        g_object_unref(css);
    }
    GString *text = g_string_new(license);
    g_string_append(text, "\n\n---\n\n");
    g_string_append(text, notices);
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(view)), text->str, -1);
    gtk_container_add(GTK_CONTAINER(scroll), view);
    gtk_box_pack_start(GTK_BOX(content), scroll, TRUE, TRUE, 0);
    gtk_widget_show_all(dialog);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    g_string_free(text, TRUE);
    free(license);
    free(notices);
}

static int allowed_github_https(const char *url) {
    if (!url || strncmp(url, "https://", 8) != 0) return 0;
    const char *host = url + 8;
    const char *slash = strchr(host, '/');
    size_t n = slash ? (size_t)(slash - host) : strlen(host);
    char name[128];
    if (n >= sizeof(name)) return 0;
    memcpy(name, host, n);
    name[n] = 0;
    for (char *p = name; *p; p++) *p = (char)g_ascii_tolower(*p);
    if (!strcmp(name, "api.github.com") || !strcmp(name, "github.com")) return 1;
    size_t len = strlen(name);
    const char *suf = ".githubusercontent.com";
    size_t sl = strlen(suf);
    return len > sl && !strcmp(name + len - sl, suf);
}

static int extract_json_string_after(const char *json, const char *key, char *out, size_t out_len) {
    const char *p = strstr(json, key);
    if (!p) return 0;
    const char *q1 = strchr(p + strlen(key), '"');
    const char *q2 = q1 ? strchr(q1 + 1, '"') : NULL;
    if (!q1 || !q2 || (size_t)(q2 - q1 - 1) >= out_len) return 0;
    memcpy(out, q1 + 1, (size_t)(q2 - q1 - 1));
    out[q2 - q1 - 1] = 0;
    return 1;
}

static void find_release_asset(const char *json, const char *want_name, char *url, size_t url_len) {
    url[0] = 0;
    const char *p = json;
    while ((p = strstr(p, "\"browser_download_url\"")) != NULL) {
        char candidate[512] = {0};
        if (extract_json_string_after(p, "\"browser_download_url\"", candidate, sizeof(candidate))) {
            const char *base = strrchr(candidate, '/');
            if (base && !strcmp(base + 1, want_name) && allowed_github_https(candidate)) {
                snprintf(url, url_len, "%s", candidate);
                return;
            }
        }
        p += 22;
    }
}

typedef struct {
    PrefsApp *app;
    int download;
    char json_path[64];
    char sums_path[64];
    char deb_path[64];
    char code_path[64];
} UpdateJob;

static void restore_update_controls(PrefsApp *app, const LivePrefs *live) {
    if (!app || !live) return;
    if (live->update_busy) {
        set_update_busy_controls(app, live->update_busy > 1);
        return;
    }
    set_update_idle_controls(app);
    if (app->download_btn && live->download_ready) {
        gtk_widget_set_sensitive(app->download_btn, TRUE);
        gtk_widget_show(app->download_btn);
    }
    if (app->notes_btn && live->notes_ready) {
        gtk_widget_show(app->notes_btn);
    }
}

static void set_update_idle_controls(PrefsApp *app) {
    app->update_busy = 0;
    app->update_pid = 0;
    if (app->update_btn) gtk_widget_show(app->update_btn);
    if (app->cancel_update_btn) gtk_widget_hide(app->cancel_update_btn);
    if (app->update_spinner) {
        gtk_spinner_stop(GTK_SPINNER(app->update_spinner));
        gtk_widget_hide(app->update_spinner);
    }
}

static void set_update_busy_controls(PrefsApp *app, int downloading) {
    app->update_busy = downloading ? 2 : 1;
    if (app->update_btn) gtk_widget_hide(app->update_btn);
    if (app->cancel_update_btn) {
        gtk_button_set_label(GTK_BUTTON(app->cancel_update_btn),
                             downloading ? prefs_t(app, "取消下載", "取消下载", "Cancel Download")
                                         : prefs_t(app, "取消", "取消", "Cancel"));
        gtk_widget_show(app->cancel_update_btn);
    }
    if (app->update_spinner) {
        gtk_widget_show(app->update_spinner);
        gtk_spinner_start(GTK_SPINNER(app->update_spinner));
    }
}

static void set_update_status(PrefsApp *app, const char *text, const char *color) {
    if (!app->update_status) return;
    gtk_label_set_text(GTK_LABEL(app->update_status), text ? text : "");
    if (color && color[0]) {
        gchar *escaped = g_markup_escape_text(text ? text : "", -1);
        gchar *markup = g_strdup_printf("<span foreground=\"%s\">%s</span>", color,
                                        escaped ? escaped : "");
        gtk_label_set_markup(GTK_LABEL(app->update_status), markup);
        g_free(markup);
        g_free(escaped);
    }
}

static void refresh_update_status_text(PrefsApp *app) {
    char text[400];
    if (!app) return;
    switch (app->update_kind) {
        case 1:
            set_update_status(app, prefs_t(app, "正在檢查 GitHub Releases...", "正在检查 GitHub Releases...", "Checking GitHub Releases..."), NULL);
            break;
        case 2:
            snprintf(text, sizeof(text), prefs_t(app, "目前已是最新版本 (v%s)。", "目前已是最新版本 (v%s)。", "You are up to date (v%s)."), KEYKEY_APP_VERSION);
            set_update_status(app, text, "#1e8449");
            break;
        case 3:
            snprintf(text, sizeof(text), prefs_t(app, "發現新版本：v%s", "发现新版本：v%s", "New version available: v%s"),
                     app->latest_ver[0] ? app->latest_ver : app->update_detail);
            set_update_status(app, text, kk_ui_system_prefers_dark() ? "#c4b5fd" : "#6c3483");
            break;
        case 4:
            set_update_status(app, prefs_t(app, "正在下載並驗證 SHA-256...", "正在下载并验证 SHA-256...", "Downloading and verifying SHA-256..."), NULL);
            break;
        case 5:
            set_update_status(app, app->update_detail, "#1e8449");
            break;
        case 6:
            snprintf(text, sizeof(text), prefs_t(app, "檢查或驗證失敗：%s", "检查或验证失败：%s", "Update check failed: %s"), app->update_detail);
            set_update_status(app, text, "#c0392b");
            break;
        default:
            if (app->update_status) gtk_label_set_text(GTK_LABEL(app->update_status), "");
            break;
    }
}

static void set_update_failed(PrefsApp *app, const char *msg) {
    app->update_kind = 6;
    snprintf(app->update_detail, sizeof(app->update_detail), "%s", msg ? msg : "");
    refresh_update_status_text(app);
}

static int is_safe_release_version(const char *ver) {
    if (!ver || !ver[0] || strlen(ver) >= 64 || strstr(ver, "..")) return 0;
    int has_digit = 0;
    for (const unsigned char *p = (const unsigned char *)ver; *p; p++) {
        if (*p >= '0' && *p <= '9') {
            has_digit = 1;
            continue;
        }
        if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') ||
            *p == '.' || *p == '_' || *p == '-') {
            continue;
        }
        return 0;
    }
    return has_digit;
}

static int is_safe_pkg_asset_name(const char *name) {
    if (!name || !name[0] || strlen(name) >= 256) return 0;
    if (strchr(name, '/') || strchr(name, '\\') || strstr(name, "..")) return 0;
    return (g_str_has_suffix(name, ".deb") || g_str_has_suffix(name, ".rpm")) ? 1 : 0;
}

static int os_release_line_has_token(const char *line, const char *tok) {
    if (!line || !tok || !tok[0]) return 0;
    size_t tlen = strlen(tok);
    const char *p = line;
    while (*p) {
        while (*p && !g_ascii_isalnum(*p) && *p != '_' && *p != '-') p++;
        const char *start = p;
        while (*p && (g_ascii_isalnum(*p) || *p == '_' || *p == '-')) p++;
        if ((size_t)(p - start) == tlen && g_ascii_strncasecmp(start, tok, tlen) == 0) {
            return 1;
        }
    }
    return 0;
}

static int detect_prefer_rpm_from_os_release(const char *path) {
    if (!path || !path[0]) return -1;
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    char line[512];
    int saw_rpm = 0;
    int saw_deb = 0;
    while (fgets(line, sizeof(line), f)) {
        const char *val = NULL;
        if (strncmp(line, "ID=", 3) == 0) val = line + 3;
        else if (strncmp(line, "ID_LIKE=", 8) == 0) val = line + 8;
        if (!val) continue;
        if (os_release_line_has_token(val, "fedora") ||
            os_release_line_has_token(val, "rhel") ||
            os_release_line_has_token(val, "centos") ||
            os_release_line_has_token(val, "rocky") ||
            os_release_line_has_token(val, "almalinux") ||
            os_release_line_has_token(val, "suse") ||
            os_release_line_has_token(val, "opensuse") ||
            os_release_line_has_token(val, "mageia") ||
            os_release_line_has_token(val, "openmandriva")) {
            saw_rpm = 1;
        }
        if (os_release_line_has_token(val, "ubuntu") ||
            os_release_line_has_token(val, "debian")) {
            saw_deb = 1;
        }
    }
    fclose(f);
    if (saw_rpm && !saw_deb) return 1;
    if (saw_deb) return 0;
    return -1;
}

static int detect_prefer_rpm_package(void) {
    const char *override = getenv("KEYKEY_PKG_FORMAT");
    if (override && override[0]) {
        if (!strcasecmp(override, "rpm")) return 1;
        if (!strcasecmp(override, "deb")) return 0;
    }
    int from_os = detect_prefer_rpm_from_os_release("/etc/os-release");
    if (from_os >= 0) return from_os;
    if (access("/etc/redhat-release", F_OK) == 0 && access("/etc/debian_version", F_OK) != 0) {
        return 1;
    }
    return 0;
}

static void format_release_asset_name(const char *ver, int prefer_rpm, const char *machine,
                                      char *out, size_t out_len) {
    int is_arm64 = (machine && (!strcmp(machine, "aarch64") || !strcmp(machine, "arm64")));
    if (prefer_rpm) {
        snprintf(out, out_len, "keykey-%s-1.%s.rpm", ver, is_arm64 ? "aarch64" : "x86_64");
    } else {
        snprintf(out, out_len, "keykey_%s_%s.deb", ver, is_arm64 ? "arm64" : "amd64");
    }
}

static uint64_t g_copy_atomic_seq = 0;

static int copy_file_atomic_0644(const char *src_path, const char *dest_path) {
    if (!src_path || !dest_path || !src_path[0] || !dest_path[0]) return -1;
    FILE *in = fopen(src_path, "rb");
    if (!in) return -1;

    char part_path[1152];
    int out_fd = -1;
    for (int attempt = 0; attempt < 16; attempt++) {
        uint64_t seq = __atomic_add_fetch(&g_copy_atomic_seq, 1, __ATOMIC_RELAXED);
        int pn = snprintf(part_path, sizeof(part_path), "%s.part.%d.%llu",
                          dest_path, (int)getpid(), (unsigned long long)seq);
        if (pn < 0 || (size_t)pn >= sizeof(part_path)) {
            fclose(in);
            return -1;
        }
        out_fd = open(part_path, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0644);
        if (out_fd >= 0) break;
        if (errno != EEXIST) {
            fclose(in);
            return -1;
        }
    }
    if (out_fd < 0) {
        fclose(in);
        return -1;
    }
    if (fchmod(out_fd, 0644) != 0) {
        close(out_fd);
        fclose(in);
        unlink(part_path);
        return -1;
    }

    unsigned char buf[65536];
    int ok = 1;
    for (;;) {
        size_t n = fread(buf, 1, sizeof(buf), in);
        if (n > 0) {
            size_t off = 0;
            while (off < n) {
                ssize_t w = write(out_fd, buf + off, n - off);
                if (w < 0) {
                    if (errno == EINTR) continue;
                    ok = 0;
                    break;
                }
                off += (size_t)w;
            }
            if (!ok) break;
        }
        if (n < sizeof(buf)) {
            if (ferror(in)) ok = 0;
            break;
        }
    }
    if (fclose(in) != 0) ok = 0;
    if (ok && fsync(out_fd) != 0 && errno != EINVAL) ok = 0;
    if (close(out_fd) != 0) ok = 0;
    if (!ok) {
        unlink(part_path);
        return -1;
    }
    if (rename(part_path, dest_path) != 0) {
        unlink(part_path);
        return -1;
    }
    (void)kk_linux_sync_parent_dir(dest_path);
    unlink(src_path);
    return 0;
}

static int stage_deb_atomic_0644(const char *src_path, const char *dest_path) {
    if (!src_path || !dest_path || !src_path[0] || !dest_path[0]) return -1;
    if (chmod(src_path, 0644) == 0 && rename(src_path, dest_path) == 0) {
        (void)kk_linux_sync_parent_dir(dest_path);
        return 0;
    }
    return copy_file_atomic_0644(src_path, dest_path);
}

static int is_existing_dir(const char *path) {
    struct stat st;
    return path && path[0] && stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

static void finish_verified_download_ex(PrefsApp *app, const char *sums_path, const char *deb_path,
                                        const char *override_dir, char *out_dest, size_t out_dest_len,
                                        int spawn_open) {
    if (!is_safe_pkg_asset_name(app->asset_name)) {
        set_update_failed(app, "Invalid installer asset filename.");
        unlink(sums_path);
        unlink(deb_path);
        return;
    }

    FILE *sf = fopen(sums_path, "r");
    char expected[80] = {0};
    if (sf) {
        char line[512];
        while (fgets(line, sizeof(line), sf)) {
            char hash[80] = {0}, file[256] = {0};
            if (sscanf(line, "%79s %255s", hash, file) == 2) {
                if (file[0] == '*') memmove(file, file + 1, strlen(file));
                if (!strcmp(file, app->asset_name) && strlen(hash) == 64) {
                    snprintf(expected, sizeof(expected), "%s", hash);
                    break;
                }
            }
        }
        fclose(sf);
    }
    if (!expected[0]) {
        char missing[320];
        snprintf(missing, sizeof(missing), "SHA256SUMS.txt does not contain checksum for %s.",
                 app->asset_name[0] ? app->asset_name : "installer");
        set_update_failed(app, missing);
        unlink(sums_path);
        unlink(deb_path);
        return;
    }

    gchar *sha_argv[] = {"sha256sum", (gchar *)deb_path, NULL};
    gchar *sha_out = NULL;
    gint status = 0;
    if (!g_spawn_sync(NULL, sha_argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL,
                      &sha_out, NULL, &status, NULL) ||
        !WIFEXITED(status) || WEXITSTATUS(status) != 0 || !sha_out) {
        set_update_failed(app, prefs_t(app, "無法計算安裝檔 SHA-256。", "无法计算安装包 SHA-256。", "Unable to compute the installer SHA-256."));
        unlink(sums_path);
        unlink(deb_path);
        g_free(sha_out);
        return;
    }
    char actual[80] = {0};
    sscanf(sha_out, "%79s", actual);
    g_free(sha_out);
    for (char *p = expected; *p; p++) *p = (char)g_ascii_tolower(*p);
    for (char *p = actual; *p; p++) *p = (char)g_ascii_tolower(*p);
    unlink(sums_path);
    if (strcmp(expected, actual) != 0) {
        char detail[160];
        snprintf(detail, sizeof(detail), "SHA-256 verification failed! Expected %.16s..., got %.16s...", expected, actual);
        set_update_failed(app, detail);
        unlink(deb_path);
        return;
    }

    char dl_buf[768] = {0};
    const char *target_dir = "/tmp";
    if (is_existing_dir(override_dir)) {
        target_dir = override_dir;
    } else {
        const char *xdg_dl = g_get_user_special_dir(G_USER_DIRECTORY_DOWNLOAD);
        if (is_existing_dir(xdg_dl)) {
            target_dir = xdg_dl;
        } else {
            const char *home = getenv("HOME");
            if (home && home[0]) {
                int dn = snprintf(dl_buf, sizeof(dl_buf), "%s/Downloads", home);
                if (dn > 0 && (size_t)dn < sizeof(dl_buf) && is_existing_dir(dl_buf)) {
                    target_dir = dl_buf;
                }
            }
        }
    }

    char dest[1024];
    int dn = snprintf(dest, sizeof(dest), "%s/%s", target_dir, app->asset_name);
    int staged = (dn > 0 && (size_t)dn < sizeof(dest) && stage_deb_atomic_0644(deb_path, dest) == 0);
    if (!staged && strcmp(target_dir, "/tmp") != 0) {
        dn = snprintf(dest, sizeof(dest), "/tmp/%s", app->asset_name);
        staged = (dn > 0 && (size_t)dn < sizeof(dest) && stage_deb_atomic_0644(deb_path, dest) == 0);
    }
    if (!staged) {
        set_update_failed(app, prefs_t(app, "無法儲存已驗證的安裝檔。", "无法保存已验证的安装包。", "Unable to save the verified installer."));
        unlink(deb_path);
        return;
    }
    if (out_dest && out_dest_len > 0) {
        snprintf(out_dest, out_dest_len, "%s", dest);
    }

    app->update_kind = 5;
    snprintf(app->update_detail, sizeof(app->update_detail),
             "SHA-256 OK (%.12s...) -> %.280s", actual, app->asset_name);
    refresh_update_status_text(app);
    if (spawn_open) {
        gchar *open_argv[] = {"xdg-open", dest, NULL};
        g_spawn_async(NULL, open_argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL);
    }
}

static void finish_verified_download(PrefsApp *app, const char *sums_path, const char *deb_path) {
    finish_verified_download_ex(app, sums_path, deb_path, NULL, NULL, 0, 1);
}

static void apply_release_json(PrefsApp *app, const char *out) {
    char latest[64] = {0};
    extract_json_string_after(out, "\"tag_name\"", latest, sizeof(latest));
    extract_json_string_after(out, "\"html_url\"", app->release_url, sizeof(app->release_url));
    if (!latest[0]) {
        set_update_failed(app, "Invalid release metadata.");
        return;
    }
    const char *ver = latest[0] == 'v' || latest[0] == 'V' ? latest + 1 : latest;
    if (!is_safe_release_version(ver)) {
        set_update_failed(app, "Invalid release version tag.");
        return;
    }
    snprintf(app->latest_ver, sizeof(app->latest_ver), "%s", ver);
    if (compare_semver(KEYKEY_APP_VERSION, ver) >= 0) {
        app->update_kind = 2;
        app->update_detail[0] = 0;
        refresh_update_status_text(app);
        return;
    }
    struct utsname u;
    const char *machine = (uname(&u) == 0) ? u.machine : "x86_64";
    format_release_asset_name(ver, detect_prefer_rpm_package(), machine,
                              app->asset_name, sizeof(app->asset_name));
    find_release_asset(out, app->asset_name, app->pkg_url, sizeof(app->pkg_url));
    find_release_asset(out, "SHA256SUMS.txt", app->sums_url, sizeof(app->sums_url));
    app->update_kind = 3;
    snprintf(app->update_detail, sizeof(app->update_detail), "%s", ver);
    refresh_update_status_text(app);
    if (app->pkg_url[0] && app->sums_url[0]) {
        if (app->download_btn) {
            gtk_widget_set_sensitive(app->download_btn, TRUE);
            gtk_widget_show(app->download_btn);
        }
    }
    if (app->notes_btn) {
        if (app->release_url[0]) gtk_link_button_set_uri(GTK_LINK_BUTTON(app->notes_btn), app->release_url);
        gtk_widget_show(app->notes_btn);
    }
}

static void on_update_child(GPid pid, gint status, gpointer data) {
    UpdateJob *job = (UpdateJob *)data;
    PrefsApp *app = job->app;
    g_spawn_close_pid(pid);
    if (app->update_pid == pid) app->update_pid = 0;
    if (!app->update_busy) {
        unlink(job->json_path);
        unlink(job->sums_path);
        unlink(job->deb_path);
        if (job->code_path[0]) unlink(job->code_path);
        g_free(job);
        return;
    }
    int downloading = job->download;
    set_update_idle_controls(app);
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        if (downloading) {
            set_update_failed(app, WIFEXITED(status) && WEXITSTATUS(status) == 22
                ? "Failed to fetch SHA256SUMS.txt."
                : "Installer download failed or exceeded size cap.");
        } else {
            char code[16] = {0};
            FILE *cf = job->code_path[0] ? fopen(job->code_path, "r") : NULL;
            if (cf) {
                if (fgets(code, sizeof(code), cf)) {
                    size_t n = strlen(code);
                    while (n > 0 && (code[n - 1] == '\n' || code[n - 1] == '\r')) code[--n] = 0;
                }
                fclose(cf);
            }
            if (code[0] && strcmp(code, "000") != 0 && strcmp(code, "200") != 0) {
                char http[32];
                snprintf(http, sizeof(http), "HTTP %s", code);
                set_update_failed(app, http);
            } else {
                set_update_failed(app, prefs_t(app, "無法連線 GitHub Releases。", "无法连线 GitHub Releases。", "Unable to reach GitHub Releases."));
            }
        }
        unlink(job->json_path);
        unlink(job->sums_path);
        unlink(job->deb_path);
        if (job->code_path[0]) unlink(job->code_path);
        g_free(job);
        return;
    }
    if (downloading) {
        finish_verified_download(app, job->sums_path, job->deb_path);
    } else {
        gchar *out = NULL;
        char code[16] = {0};
        FILE *cf = job->code_path[0] ? fopen(job->code_path, "r") : NULL;
        if (cf) {
            if (fgets(code, sizeof(code), cf)) {
                size_t n = strlen(code);
                while (n > 0 && (code[n - 1] == '\n' || code[n - 1] == '\r')) code[--n] = 0;
            }
            fclose(cf);
        }
        if (code[0] && strcmp(code, "200") != 0) {
            char http[32];
            snprintf(http, sizeof(http), "HTTP %s", code);
            set_update_failed(app, http);
        } else if (!g_file_get_contents(job->json_path, &out, NULL, NULL) || !out) {
            set_update_failed(app, "Invalid release metadata.");
        } else {
            apply_release_json(app, out);
            g_free(out);
        }
        unlink(job->json_path);
        if (job->code_path[0]) unlink(job->code_path);
    }
    g_free(job);
}

static void on_cancel_update(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    if (app->update_pid) {
        kill(app->update_pid, SIGTERM);
    }
    set_update_idle_controls(app);
    app->update_kind = 0;
    app->update_detail[0] = 0;
    gtk_label_set_text(GTK_LABEL(app->update_status), "");
}

static void on_download_update(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    if (!app->pkg_url[0] || !app->sums_url[0] || !app->asset_name[0]) {
        set_update_failed(app, "Release is missing verified GitHub HTTPS installer or SHA256SUMS.txt URL.");
        return;
    }
    if (!allowed_github_https(app->pkg_url) || !allowed_github_https(app->sums_url)) {
        set_update_failed(app, prefs_t(app, "更新網址不在 GitHub HTTPS 允許清單內。", "更新网址不在 GitHub HTTPS 允许清单内。", "The update URL is outside the GitHub HTTPS allowlist."));
        return;
    }
    UpdateJob *job = g_new0(UpdateJob, 1);
    job->app = app;
    job->download = 1;
    snprintf(job->sums_path, sizeof(job->sums_path), "/tmp/keykey-SHA256SUMS-XXXXXX");
    snprintf(job->deb_path, sizeof(job->deb_path), "/tmp/keykey-update-XXXXXX");
    int sums_fd = mkstemp(job->sums_path);
    int deb_fd = mkstemp(job->deb_path);
    if (sums_fd < 0 || deb_fd < 0) {
        set_update_failed(app, prefs_t(app, "無法建立暫存檔。", "无法建立暂存档。", "Unable to create a temporary file."));
        if (sums_fd >= 0) close(sums_fd);
        if (deb_fd >= 0) close(deb_fd);
        g_free(job);
        return;
    }
    close(sums_fd);
    close(deb_fd);
    app->update_kind = 4;
    refresh_update_status_text(app);
    set_update_busy_controls(app, 1);
    gchar *argv[] = {
        "/bin/sh", "-c",
        "curl -fsSL --proto '=https' --max-redirs 5 -o \"$1\" \"$2\" || exit 22; "
        "curl -fsSL --proto '=https' --max-redirs 5 -o \"$3\" \"$4\" || exit 23",
        "sh",
        job->sums_path, app->sums_url, job->deb_path, app->pkg_url,
        NULL
    };
    GError *error = NULL;
    if (!g_spawn_async(NULL, argv, NULL, G_SPAWN_DO_NOT_REAP_CHILD | G_SPAWN_SEARCH_PATH, NULL, NULL, &app->update_pid, &error)) {
        set_update_failed(app, error ? error->message : prefs_t(app, "下載失敗。", "下载失败。", "Download failed."));
        if (error) g_error_free(error);
        set_update_idle_controls(app);
        unlink(job->sums_path);
        unlink(job->deb_path);
        g_free(job);
        return;
    }
    g_child_watch_add(app->update_pid, on_update_child, job);
}

static void on_check_update(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    app->pkg_url[0] = app->sums_url[0] = app->asset_name[0] = app->latest_ver[0] = 0;
    if (app->download_btn) {
        gtk_widget_set_sensitive(app->download_btn, FALSE);
        gtk_widget_hide(app->download_btn);
    }
    if (app->notes_btn) gtk_widget_hide(app->notes_btn);
    app->update_kind = 1;
    refresh_update_status_text(app);
    UpdateJob *job = g_new0(UpdateJob, 1);
    job->app = app;
    snprintf(job->json_path, sizeof(job->json_path), "/tmp/keykey-release-XXXXXX");
    snprintf(job->code_path, sizeof(job->code_path), "/tmp/keykey-http-XXXXXX");
    int fd = mkstemp(job->json_path);
    int code_fd = mkstemp(job->code_path);
    if (fd < 0 || code_fd < 0) {
        set_update_failed(app, prefs_t(app, "無法建立暫存檔。", "无法建立暂存档。", "Unable to create a temporary file."));
        if (fd >= 0) close(fd);
        if (code_fd >= 0) close(code_fd);
        g_free(job);
        return;
    }
    close(fd);
    close(code_fd);
    set_update_busy_controls(app, 0);
    gchar *ua_hdr = g_strdup_printf("User-Agent: KeyKeyLinux/%s", KEYKEY_APP_VERSION);
    gchar *argv[] = {
        "/bin/sh", "-c",
        "curl -sSL --proto '=https' --max-redirs 5 "
        "-H 'Accept: application/vnd.github+json' "
        "-H \"$1\" -o \"$2\" -w '%{http_code}' "
        "'https://api.github.com/repos/keithligh/KeyKeyLinux/releases/latest' > \"$3\"",
        "sh",
        ua_hdr, job->json_path, job->code_path,
        NULL
    };
    GError *error = NULL;
    if (!g_spawn_async(NULL, argv, NULL, G_SPAWN_DO_NOT_REAP_CHILD | G_SPAWN_SEARCH_PATH, NULL, NULL, &app->update_pid, &error)) {
        set_update_failed(app, error ? error->message : prefs_t(app, "無法連線 GitHub Releases。", "无法连线 GitHub Releases。", "Unable to reach GitHub Releases."));
        if (error) g_error_free(error);
        set_update_idle_controls(app);
        unlink(job->json_path);
        unlink(job->code_path);
        g_free(ua_hdr);
        g_free(job);
        return;
    }
    g_free(ua_hdr);
    g_child_watch_add(app->update_pid, on_update_child, job);
}

static gboolean on_about_emblem(GtkWidget *widget, cairo_t *cr, gpointer data) {
    (void)data;
    GtkAllocation alloc;
    gtk_widget_get_allocation(widget, &alloc);
    kk_draw_keycap_emblem(cr, 0, 0, alloc.width < alloc.height ? alloc.width : alloc.height);
    return FALSE;
}

static void on_tab_clicked(GtkButton *btn, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    if (app->tab_syncing) return;
    int index = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "kk-tab"));
    if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(btn))) {
        app->tab_syncing = 1;
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(btn), TRUE);
        app->tab_syncing = 0;
        return;
    }
    if (gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook)) != index) {
        gtk_notebook_set_current_page(GTK_NOTEBOOK(app->notebook), index);
    }
}

static void on_notebook_switch(GtkNotebook *nb, GtkWidget *page, guint index, gpointer data) {
    (void)nb;
    (void)page;
    PrefsApp *app = (PrefsApp *)data;
    if (!app->suppress) {
        if (app->active_tab == PREFS_TAB_TABLES) commit_generic_pane(app);
    }
    app->active_tab = (int)index;
    app->tab_syncing = 1;
    for (int i = 0; i < PREFS_TAB_COUNT; i++) {
        if (!app->tab_btns[i]) continue;
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->tab_btns[i]), (int)index == i);
        gtk_widget_queue_draw(app->tab_btns[i]);
    }
    app->tab_syncing = 0;
    if (!app->suppress) {
        if ((int)index == PREFS_TAB_TABLES) load_generic_pane(app);
        else if ((int)index == PREFS_TAB_PHONETIC) select_phonetic_subtab(app, app->phonetic_subtab);
    }
    refresh_sandbox_apply_bar(app);
    g_idle_add(reveal_pref_lists, app);
}

static GtkWidget *build_tab_bar(PrefsApp *app) {
    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_set_homogeneous(GTK_BOX(bar), FALSE);
    const char *tabs[PREFS_TAB_COUNT][3] = {
        {"一般", "常规", "General"},
        {"智慧粵語", "智慧粤语", "Smart Cantonese"},
        {"混合與碼表", "混合与码表", "Mixed & Tables"},
        {"拼音／注音", "拼音／注音", "Pinyin / Phonetic"},
        {"個人詞庫", "个人词库", "Phrases"},
        {"符號常用", "符号常用", "Snippets"},
        {"外觀與提示", "外观与提示", "Appearance"},
        {"關於", "关于", "About"}
    };
    for (int i = 0; i < PREFS_TAB_COUNT; i++) {
        GtkWidget *btn = gtk_toggle_button_new();
        GtkWidget *inner = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3);
        GtkWidget *icon = tab_icon(i);
        GtkWidget *label = gtk_label_new(prefs_t(app, tabs[i][0], tabs[i][1], tabs[i][2]));
        /* KeyKey tab titles use lineLimit(1); chips grow past 74 px instead of wrapping. */
        gtk_label_set_line_wrap(GTK_LABEL(label), FALSE);
        gtk_label_set_lines(GTK_LABEL(label), 1);
        gtk_label_set_single_line_mode(GTK_LABEL(label), TRUE);
        gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_NONE);
        gtk_label_set_width_chars(GTK_LABEL(label), -1);
        gtk_label_set_max_width_chars(GTK_LABEL(label), -1);
        gtk_box_pack_start(GTK_BOX(inner), icon, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(inner), label, FALSE, FALSE, 0);
        gtk_container_add(GTK_CONTAINER(btn), inner);
        gtk_container_set_border_width(GTK_CONTAINER(btn), 0);
        gtk_widget_set_size_request(btn, 74, 46);
        gtk_widget_set_hexpand(btn, FALSE);
        gtk_widget_set_vexpand(btn, FALSE);
        gtk_widget_set_halign(btn, GTK_ALIGN_START);
        gtk_button_set_relief(GTK_BUTTON(btn), GTK_RELIEF_NONE);
        gtk_widget_set_name(btn, "kk-tab");
        /* KeyKey tab chips are click-only; Space must not activate the first tab. */
        gtk_widget_set_can_focus(btn, FALSE);
        g_object_set_data(G_OBJECT(btn), "kk-tab", GINT_TO_POINTER(i));
        g_signal_connect(btn, "clicked", G_CALLBACK(on_tab_clicked), app);
        gtk_box_pack_start(GTK_BOX(bar), btn, FALSE, FALSE, 0);
        app->tab_btns[i] = btn;
        app->tab_labels[i] = label;
    }
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->tab_btns[0]), TRUE);
    /* The parent wrap centers this strip; keep the chips at their 74×46 size. */
    gtk_widget_set_halign(bar, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(bar, GTK_ALIGN_START);
    /* KeyKey tab strip uses .padding(.horizontal, 10) and .padding(.vertical, 8). */
    gtk_widget_set_margin_start(bar, 10);
    gtk_widget_set_margin_end(bar, 10);
    gtk_widget_set_margin_top(bar, 8);
    gtk_widget_set_margin_bottom(bar, 8);
    return bar;
}

static GtkWidget *build_about(PrefsApp *app) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    gtk_container_set_border_width(GTK_CONTAINER(box), 14);
    GtkWidget *about_head = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    GtkWidget *emblem = gtk_drawing_area_new();
    gtk_widget_set_size_request(emblem, 64, 64);
    g_signal_connect(emblem, "draw", G_CALLBACK(on_about_emblem), NULL);
    gtk_box_pack_start(GTK_BOX(about_head), emblem, FALSE, FALSE, 0);
    GtkWidget *about_text = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget *about_title = gtk_label_new(NULL);
    app->about_title = about_title;
    {
        int dark = kk_ui_system_prefers_dark();
        gtk_label_set_markup(GTK_LABEL(about_title),
                             dark ? "<span weight=\"bold\" foreground=\"#c4b5fd\">KeyKey  " KEYKEY_APP_VERSION "</span>"
                                  : "<span weight=\"bold\" foreground=\"#581c87\">KeyKey  " KEYKEY_APP_VERSION "</span>");
    }
    gtk_widget_set_halign(about_title, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(about_text), about_title, FALSE, FALSE, 0);
    GtkWidget *lead = gtk_label_new(prefs_t(app, "粵語優先、齊備全套繁體中文輸入法，承襲經典 KeyKey 的流暢體驗。", "粤语优先、齐备全套繁体中文输入法，承袭经典 KeyKey 的流畅体验。", "Cantonese-first Traditional Chinese IME suite, carrying forward classic KeyKey."));
    gtk_label_set_line_wrap(GTK_LABEL(lead), TRUE);
    gtk_widget_set_halign(lead, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(about_text), lead, FALSE, FALSE, 0);
    GtkWidget *author_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_pack_start(GTK_BOX(author_row), gtk_label_new(prefs_t(app, "KeyKeyLinux 由 Keith Li 創作，歡迎於", "KeyKeyLinux 由 Keith Li 创作，欢迎在", "KeyKeyLinux created by Keith Li, follow me on")), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(author_row), gtk_link_button_new_with_label("https://www.linkedin.com/in/keithlihk/", "LinkedIn"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(author_row), gtk_label_new(prefs_t(app, "或", "或", "or")), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(author_row), gtk_link_button_new_with_label("https://keithli.com/", "keithli.com"), FALSE, FALSE, 0);
    if (strcmp(app->ui_lang_code, "en") && strncasecmp(app->ui_lang_code, "en", 2)) {
        gtk_box_pack_start(GTK_BOX(author_row), gtk_label_new(prefs_t(app, "追蹤我", "关注我", "")), FALSE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(about_text), author_row, FALSE, FALSE, 0);
    {
        /* KeyKey About GitHub link is a leading caption Link, not a centered button. */
        GtkWidget *github = gtk_link_button_new_with_label(
            "https://github.com/keithligh/KeyKeyLinux/releases",
            prefs_t(app, "GitHub 專案首頁與最新版本 (github.com/keithligh/KeyKeyLinux/releases)",
                    "GitHub 项目主页与最新版本 (github.com/keithligh/KeyKeyLinux/releases)",
                    "GitHub Project & Latest Releases (github.com/keithligh/KeyKeyLinux/releases)"));
        gtk_widget_set_name(github, "kk-about-github");
        gtk_widget_set_halign(github, GTK_ALIGN_START);
        gtk_widget_set_hexpand(github, FALSE);
        gtk_box_pack_start(GTK_BOX(about_text), github, FALSE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(about_head), about_text, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), about_head, FALSE, FALSE, 0);

    char *dbver = kk_bytes_to_cstr(kk_runtime_database_version(app->sess.runtime));
    char *sqlite_ver = kk_bytes_to_cstr(kk_sqlite_runtime_version());
    char info[9000];
    if (app->sess.runtime) {
        snprintf(info, sizeof(info),
                 "Lexicon: %s (%s) | Unigrams: %llu | Bigrams: %llu | SQLite: %s",
                 dbver && dbver[0] ? dbver : "unknown",
                 kk_runtime_is_mmap_active(app->sess.runtime) ? "Zero-Copy mmap Active" : "Fallback Mode",
                 (unsigned long long)kk_runtime_unigram_count(app->sess.runtime),
                 (unsigned long long)kk_runtime_bigram_count(app->sess.runtime),
                 sqlite_ver && sqlite_ver[0] ? sqlite_ver : "unknown");
    } else {
        snprintf(info, sizeof(info), "Lexicon unavailable (%s)",
                 app->sess.runtime_error[0] ? app->sess.runtime_error : "");
    }
    free(dbver);
    free(sqlite_ver);
    GtkWidget *diag = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    GtkWidget *paths = gtk_label_new(info);
    gtk_label_set_line_wrap(GTK_LABEL(paths), TRUE);
    gtk_widget_set_halign(paths, GTK_ALIGN_START);
    gtk_label_set_selectable(GTK_LABEL(paths), TRUE);
    PangoAttrList *mono = pango_attr_list_new();
    pango_attr_list_insert(mono, pango_attr_family_new("Monospace"));
    pango_attr_list_insert(mono, pango_attr_size_new(10 * PANGO_SCALE));
    gtk_label_set_attributes(GTK_LABEL(paths), mono);
    char user_line[4300];
    snprintf(user_line, sizeof(user_line), "User Data: %s", app->sess.user_dir);
    GtkWidget *user_paths = gtk_label_new(user_line);
    gtk_widget_set_halign(user_paths, GTK_ALIGN_START);
    gtk_label_set_selectable(GTK_LABEL(user_paths), TRUE);
    {
        PangoAttrList *user_mono = pango_attr_list_new();
        pango_attr_list_insert(user_mono, pango_attr_family_new("Monospace"));
        pango_attr_list_insert(user_mono, pango_attr_size_new(9 * PANGO_SCALE));
        gtk_label_set_attributes(GTK_LABEL(user_paths), user_mono);
        pango_attr_list_unref(user_mono);
        gtk_widget_set_opacity(user_paths, 0.55);
    }
    pango_attr_list_unref(mono);
    gtk_box_pack_start(GTK_BOX(diag), paths, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(diag), user_paths, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), group_box(prefs_t(app, "核心引擎狀態（離線零聯網輸入法）", "核心引擎状态（离线零联网输入法）", "Engine Diagnostics (Offline Privacy-First IME)"), diag), FALSE, FALSE, 0);

    GtkWidget *upd_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *upd_note = gtk_label_new(prefs_t(app,
        "輸入法核心程序完全不聯網；僅在您手動點擊下方按鈕時，由此偏好設定程式向 GitHub Releases 檢查更新並驗證 SHA256SUMS.txt。",
        "输入法核心程序完全不联网；仅在您手动点击下方按钮时，由此偏好设置程序向 GitHub Releases 检查更新并验证 SHA256SUMS.txt。",
        "The IME server never connects to the internet. Update checks run strictly when you click below, with mandatory SHA256SUMS.txt verification."));
    gtk_label_set_line_wrap(GTK_LABEL(upd_note), TRUE);
    gtk_widget_set_halign(upd_note, GTK_ALIGN_START);
    gtk_widget_set_opacity(upd_note, 0.55);
    GtkWidget *upd = gtk_button_new_with_label(prefs_t(app, "立即檢查更新", "立即检查更新", "Check for Updates"));
    app->update_btn = upd;
    g_signal_connect(upd, "clicked", G_CALLBACK(on_check_update), app);
    app->cancel_update_btn = gtk_button_new_with_label(prefs_t(app, "取消", "取消", "Cancel"));
    gtk_widget_set_no_show_all(app->cancel_update_btn, TRUE);
    g_signal_connect(app->cancel_update_btn, "clicked", G_CALLBACK(on_cancel_update), app);
    app->download_btn = gtk_button_new_with_label(prefs_t(app, "下載並驗證安裝檔", "下载并验证安装包", "Download & Verify Installer"));
    gtk_widget_set_sensitive(app->download_btn, FALSE);
    gtk_widget_set_no_show_all(app->download_btn, TRUE);
    g_signal_connect(app->download_btn, "clicked", G_CALLBACK(on_download_update), app);
    app->notes_btn = gtk_link_button_new_with_label("https://github.com/keithligh/KeyKeyLinux/releases",
                                                    prefs_t(app, "檢視發佈說明", "查看发布说明", "Release Notes"));
    gtk_widget_set_no_show_all(app->notes_btn, TRUE);
    app->update_status = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(app->update_status), TRUE);
    gtk_widget_set_halign(app->update_status, GTK_ALIGN_START);
    app->update_spinner = gtk_spinner_new();
    gtk_widget_set_no_show_all(app->update_spinner, TRUE);
    GtkWidget *upd_status_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(upd_status_row), app->update_spinner, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(upd_status_row), app->update_status, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(upd_box), upd_note, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(upd_box), upd_status_row, FALSE, FALSE, 0);
    GtkWidget *upd_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(upd_row), upd, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(upd_row), app->cancel_update_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(upd_row), app->download_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(upd_row), app->notes_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(upd_box), upd_row, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), group_box(prefs_t(app, "手動檢查更新（含強制 SHA-256 校驗）", "手动检查更新（含强制 SHA-256 校验）", "Manual Software Update (Mandatory SHA-256 Verification)"), upd_box), FALSE, FALSE, 0);

    GtkWidget *notice_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *notice_note = gtk_label_new(prefs_t(app,
        "包含 OpenVanilla、McBopomofo、OpenFormosa、YuetYam、Rime Cantonese、OpenCC、Unicode Unihan、NewYale、混合輸入英譯詞庫及鬆馳耶魯 (RelaxHK，Keith Li 基於耶魯個人修訂的 .cin) 授權聲明。",
        "包含 OpenVanilla、McBopomofo、OpenFormosa、YuetYam、Rime Cantonese、OpenCC、Unicode Unihan、NewYale、混合输入英译词库及松驰耶鲁 (RelaxHK，Keith Li 基于耶鲁个人修订的 .cin) 授权声明。",
        "Includes mandatory attributions for OpenVanilla, McBopomofo, OpenFormosa, YuetYam, Rime Cantonese, OpenCC, Unicode Unihan, NewYale, built-in Mixed English translation lexicon, and RelaxHK (Keith Li's personal Yale-derived Cantonese .cin)."));
    gtk_label_set_line_wrap(GTK_LABEL(notice_note), TRUE);
    gtk_widget_set_halign(notice_note, GTK_ALIGN_START);
    gtk_widget_set_hexpand(notice_note, TRUE);
    GtkWidget *notices = gtk_button_new_with_label(prefs_t(app, "檢視授權與鳴謝...", "查看授权与鸣谢...", "View Notices..."));
    g_signal_connect(notices, "clicked", G_CALLBACK(on_show_notices), app);
    gtk_box_pack_start(GTK_BOX(notice_box), notice_note, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(notice_box), notices, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), group_box(prefs_t(app, "開源授權與第三方語料鳴謝 (MIT License)", "开源授权与第三方语料鸣谢 (MIT License)", "Open-Source License & Third-Party Corpus Notices"), notice_box), FALSE, FALSE, 0);
    return scrolled(box);
}

static void remember_sandbox_text(PrefsApp *app, const char *preedit) {
    if (!app || !app->sandbox) return;
    const char *typed = gtk_entry_get_text(GTK_ENTRY(app->sandbox));
    if (typed && typed[0]) {
        snprintf(app->sandbox_keep, sizeof(app->sandbox_keep), "%s", typed);
        return;
    }
    if (preedit && preedit[0]) {
        snprintf(app->sandbox_keep, sizeof(app->sandbox_keep), "%s", preedit);
    }
}

static void on_sandbox_changed(GtkEditable *editable, gpointer data) {
    (void)editable;
    remember_sandbox_text((PrefsApp *)data, NULL);
}

static void on_sandbox_preedit(GtkEntry *entry, gchar *preedit, gpointer data) {
    (void)entry;
    remember_sandbox_text((PrefsApp *)data, preedit);
}

static void refresh_sandbox_apply_bar(PrefsApp *app) {
    if (!app || !app->sandbox_apply_bar) return;
    if (app->sandbox_apply_note) {
        gtk_label_set_text(GTK_LABEL(app->sandbox_apply_note),
                           prefs_t(app,
                                   "尚有未套用的設定變更 — 按「立即套用」即可在下方測試最新設定。",
                                   "尚有未应用的设置更改 — 按“立即应用”即可在下方测试最新设置。",
                                   "Unapplied changes — click Apply Now to test your updated settings below."));
    }
    if (app->sandbox_apply_btn) {
        gtk_button_set_label(GTK_BUTTON(app->sandbox_apply_btn), prefs_t(app, "立即套用", "立即应用", "Apply Now"));
    }
    if (app->dirty) {
        gtk_widget_show(app->sandbox_apply_bar);
        if (app->sandbox_apply_icon) gtk_widget_show(app->sandbox_apply_icon);
        if (app->sandbox_apply_note) gtk_widget_show(app->sandbox_apply_note);
        if (app->sandbox_apply_btn) gtk_widget_show(app->sandbox_apply_btn);
    } else {
        gtk_widget_hide(app->sandbox_apply_bar);
    }
}

static void refresh_alpha_toggle_state(PrefsApp *app) {
    if (!app) return;
    const char *toggle = app->alpha_toggle ? combo_id(app->alpha_toggle) : "";
    int shift_on = !strcmp(toggle, "Shift");
    int caps_on = !strcmp(toggle, "CapsLock");
    if (app->commit_raw_ascii) {
        gtk_widget_set_sensitive(app->commit_raw_ascii, shift_on);
        if (!shift_on) {
            int saved = app->suppress;
            app->suppress = 1;
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->commit_raw_ascii), FALSE);
            app->suppress = saved;
        }
    }
    if (app->initial_mode) {
        gtk_widget_set_sensitive(app->initial_mode, !caps_on);
    }
    if (app->initial_mode_caps_hint) {
        gtk_widget_set_visible(app->initial_mode_caps_hint, caps_on);
    }
}

static void on_alpha_toggle_changed(GtkComboBox *box, gpointer data) {
    (void)box;
    refresh_alpha_toggle_state((PrefsApp *)data);
}

static void refresh_shortcut_collision_hint(PrefsApp *app) {
    if (!app || !app->shortcut_collision_hint) return;
    const char *sk = app->simp_key ? combo_id(app->simp_key) : "";
    const char *rk = app->repeat_key ? combo_id(app->repeat_key) : "";
    int collide = sk[0] && rk[0] && !strcmp(sk, rk);
    gtk_widget_set_visible(app->shortcut_collision_hint, collide);
}

static void refresh_canto_tone_hint(PrefsApp *app) {
    if (!app || !app->canto_tone_hint) return;
    int on = app->canto_tones && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_tones));
    gtk_widget_set_visible(app->canto_tone_hint, on);
}

static void refresh_trans_bar_sensitivity(PrefsApp *app) {
    if (!app || !app->trans_bar) return;
    int show = app->show_bar && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->show_bar));
    gtk_widget_set_sensitive(app->trans_bar, show);
}

static void on_show_bar_toggled(GtkToggleButton *btn, gpointer data) {
    (void)btn;
    refresh_trans_bar_sensitivity((PrefsApp *)data);
}

static void select_phonetic_subtab(PrefsApp *app, int idx) {
    if (!app) return;
    if (idx < 0 || idx > 2) idx = 0;
    app->phonetic_subtab = idx;
    int saved = app->suppress;
    app->suppress = 1;
    if (app->phonetic_seg[idx]) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->phonetic_seg[idx]), TRUE);
    }
    if (app->py_pane) gtk_widget_set_visible(app->py_pane, idx == 0);
    if (app->sm_pane) gtk_widget_set_visible(app->sm_pane, idx == 1);
    if (app->tm_pane) gtk_widget_set_visible(app->tm_pane, idx == 2);
    app->suppress = saved;
}

static void on_phonetic_seg_toggled(GtkToggleButton *btn, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    if (!app || app->suppress || !gtk_toggle_button_get_active(btn)) return;
    int idx = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "kk-ph-tab"));
    select_phonetic_subtab(app, idx);
}

static gboolean hide_applied_pulse(gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    if (!app) return G_SOURCE_REMOVE;
    app->applied_timer_id = 0;
    if (app->applied_label) gtk_widget_hide(app->applied_label);
    return G_SOURCE_REMOVE;
}

static void show_applied_pulse(PrefsApp *app) {
    if (!app || !app->applied_label) return;
    if (app->applied_timer_id) {
        g_source_remove(app->applied_timer_id);
        app->applied_timer_id = 0;
    }
    gtk_label_set_text(GTK_LABEL(app->applied_label),
                       prefs_t(app, "✓ 已套用", "✓ 已应用", "✓ Applied"));
    gtk_widget_show(app->applied_label);
    app->applied_timer_id = g_timeout_add(2200, hide_applied_pulse, app);
}

static void on_sandbox_drawer_toggle(GtkToggleButton *btn, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    if (!app) return;
    app->sandbox_open = gtk_toggle_button_get_active(btn) ? 1 : 0;
    gtk_button_set_label(GTK_BUTTON(btn),
                         app->sandbox_open
                         ? prefs_t(app, "試打區 ▴", "试打区 ▴", "Sandbox ▴")
                         : prefs_t(app, "試打區 ▾", "试打区 ▾", "Sandbox ▾"));
    if (app->sandbox_drawer) {
        if (app->sandbox_open) {
            show_no_show_all_pane(app->sandbox_drawer);
            refresh_sandbox_apply_bar(app);
            if (app->sandbox) gtk_widget_grab_focus(app->sandbox);
        } else {
            gtk_widget_hide(app->sandbox_drawer);
        }
    }
}

/* Reversible factory reset: resets UI settings in-memory and marks dirty (preserves UiLanguage,
 * user SQLite phrases DB, UserCannedMessages.plist, custom Assoc/EN tables, and imported .cin files). */
static void apply_factory_defaults_in_memory(PrefsApp *app) {
    if (!app) return;
    app->suppress = 1;
    clear_cin_drafts();

    for (int i = 0; i < app->mod_count; i++) {
        int enabled = strcasecmp(app->mods[i].identifier, "Generic-NewYale-cin") != 0;
        if (app->mod_checks && app->mod_checks[i]) {
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->mod_checks[i]), enabled);
        }
    }
    refresh_primary_combo(app);
    combo_set(app->primary, "SmartCantonese");
    combo_set(app->initial_mode, "Chinese");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->simplified), FALSE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->assoc), FALSE);
    combo_set(app->assoc_mode, "Cantonese");
    if (app->assoc_space_pages) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->assoc_space_pages), FALSE);
    if (app->enable_english) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->enable_english), FALSE);
    combo_set(app->reverse, "");
    if (app->alpha_toggle) combo_set(app->alpha_toggle, "");
    if (app->commit_raw_ascii) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->commit_raw_ascii), FALSE);
    if (app->shift_space_full_width) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->shift_space_full_width), FALSE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->ctrl_backslash), TRUE);
    combo_set(app->simp_key, "");
    combo_set(app->repeat_key, "");
    combo_set(app->one_key, "");

    /* SmartCantonese v1.2.1 defaults */
    combo_set(app->canto_scheme, "NewYale");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_fuzzy), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_init_abbr), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_mixed_abbr), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_tones), FALSE);
    combo_set(app->canto_space, "0");
    gtk_entry_set_text(GTK_ENTRY(app->canto_sel), "1234567890");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->canto_buf), 15);
    combo_set(app->canto_punct, "");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_dyn), TRUE);
    if (app->canto_show_pron) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_show_pron), FALSE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_esc), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_shift), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_cursor), TRUE);

    /* BlendedMixed v1.2.1 defaults */
    if (app->blended_cj_gen) combo_set(app->blended_cj_gen, "3");
    if (app->blended_space) combo_set(app->blended_space, "0");

    /* Built-in .cin defaults staged as drafts so Apply writes factory defaults without wiping custom tables */
    for (int i = 0; i < app->generic_count; i++) {
        const char *id = app->generic_ids[i];
        TableModuleKind kind = table_module_kind(id);
        if (kind == TABLE_KIND_BLENDED) continue;
        GenericDraft *d = generic_draft_for(id, 1);
        if (!d) continue;
        d->valid = 1;
        d->max_len = 20;
        d->punct[0] = 0;
        snprintf(d->charset, sizeof(d->charset), "%s",
                 (kind == TABLE_KIND_CANGJIE || kind == TABLE_KIND_QUICK) ? "BIG5-HKSCS" : "");
        d->commit_at_max = 0;
        d->dyn = (kind == TABLE_KIND_CANGJIE || !strcmp(id, "Generic-simplex-cin")) ? 0 : 1;
        d->clear_on_error = (kind == TABLE_KIND_CANGJIE || kind == TABLE_KIND_QUICK) ? 1 : 0;
        d->auto_compose = (kind == TABLE_KIND_CANTO_CIN || kind == TABLE_KIND_STROKE5) ? 1 : 0;
        d->space_first = 0;
        d->shift_upper = 0;
        d->cj_wild = (kind == TABLE_KIND_CANGJIE) ? 1 : 0;
        d->cj_wild_touched = (kind == TABLE_KIND_CANGJIE) ? 1 : 0;
        snprintf(d->one, sizeof(d->one), "?");
        snprintf(d->more, sizeof(d->more), "*");
        d->uiojkl = 0;
        d->numpad = 0;
    }
    load_generic_pane(app);

    /* Pinyin / Phonetic v1.2.1 defaults */
    if (app->pinyin_space) combo_set(app->pinyin_space, "0");
    gtk_entry_set_text(GTK_ENTRY(app->pinyin_sel), "123456789");
    combo_set(app->pinyin_punct, "");
    combo_set(app->pinyin_charset, "");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->pinyin_tones), FALSE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->pinyin_dyn), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->pinyin_esc), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->pinyin_shift), TRUE);
    combo_set(app->smart_layout, "Standard");
    combo_set(app->trad_layout, "Standard");
    gtk_entry_set_text(GTK_ENTRY(app->smart_sel), "123456789");
    if (app->trad_sel) gtk_entry_set_text(GTK_ENTRY(app->trad_sel), "123456789");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->smart_buf), 15);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->smart_space), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->smart_esc), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->smart_shift), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->smart_cursor), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->bpmf_corr), FALSE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->trad_unicode), TRUE);

    /* Appearance defaults */
    combo_set(app->horiz, "vertical");
    if (app->horiz_v) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->horiz_v), TRUE);
    combo_set(app->theme, "Auto");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(app->font_size), 14);
    load_color(app, app->hi_preset, app->hi_color, "");
    load_color(app, app->bg_preset, app->bg_color, "");
    load_color(app, app->fg_preset, app->fg_color, "");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->show_bar), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->trans_bar), FALSE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->float_buf), FALSE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->follow_cursor), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->notify), FALSE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->sound), TRUE);

    refresh_alpha_toggle_state(app);
    refresh_shortcut_collision_hint(app);
    refresh_canto_tone_hint(app);
    refresh_trans_bar_sensitivity(app);
    refresh_assoc_controls(app);
    refresh_english_status(app);
    refresh_blended_summary(app);
    refresh_stepper_labels(app);
    refresh_preview(app);
    app->suppress = 0;
    mark_dirty(app);
}

static void on_restore_defaults(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    GtkWidget *dlg = gtk_message_dialog_new(
        GTK_WINDOW(app->window), GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION, GTK_BUTTONS_NONE, "%s",
        prefs_t(app,
                "確定要將設定還原為 KeyKey 出廠預設值？",
                "确定要将设置还原为 KeyKey 出厂默认值？",
                "Restore KeyKey settings to factory defaults?"));
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dlg), "%s",
        prefs_t(app,
                "此操作只會先套用到視窗預覽，按「套用」或「確定」才會寫入磁碟（按「取消」可隨時放棄）。\n您的介面語言、個人詞庫、自訂符號與罐頭訊息、自訂聯想／英譯詞表及已匯入的 .cin 碼表都會完整保留。",
                "此操作只会先应用到窗口预览，按“应用”或“确定”才会写入磁盘（按“取消”可随时放弃）。\n您的界面语言、个人词库、自定义符号与罐头讯息、自定义联想／英译词表及已导入的 .cin 码表都会完整保留。",
                "Changes stay in memory until you click Apply or OK (click Cancel to revert).\nYour interface language, user phrase database, custom snippets, custom phrase/English tables, and imported .cin files are preserved."));
    gtk_dialog_add_buttons(GTK_DIALOG(dlg),
                           prefs_t(app, "取消", "取消", "Cancel"), GTK_RESPONSE_CANCEL,
                           prefs_t(app, "還原預設值", "还原默认值", "Restore Defaults"), GTK_RESPONSE_ACCEPT, NULL);
    gint resp = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    if (resp == GTK_RESPONSE_ACCEPT) {
        apply_factory_defaults_in_memory(app);
    }
}

static int spawn_keykey_tool(PrefsApp *app, const char *prog) {
    if (!prog || !prog[0]) return 0;
    char self_path[4096];
    char sibling[4200];
    sibling[0] = 0;
    ssize_t n = readlink("/proc/self/exe", self_path, sizeof(self_path) - 1);
    if (n > 0) {
        self_path[n] = 0;
        char *slash = strrchr(self_path, '/');
        if (slash) {
            *slash = 0;
            snprintf(sibling, sizeof(sibling), "%s/%s", self_path, prog);
        }
    }
    int use_sibling = sibling[0] && access(sibling, X_OK) == 0;
    const char *argv_buf[2] = { use_sibling ? sibling : prog, NULL };
    GSpawnFlags flags = use_sibling ? G_SPAWN_DEFAULT : G_SPAWN_SEARCH_PATH;
    GError *err = NULL;
    if (!g_spawn_async(NULL, (gchar **)argv_buf, NULL, flags, NULL, NULL, NULL, &err)) {
        char msg[512];
        snprintf(msg, sizeof(msg),
                 prefs_t(app,
                         "無法啟動 %s：%s",
                         "无法启动 %s：%s",
                         "Failed to launch %s: %s"),
                 prog, (err && err->message) ? err->message : "unknown error");
        set_prefs_error(app, msg);
        if (err) g_error_free(err);
        return 0;
    }
    return 1;
}

static void on_open_setup_wizard(GtkButton *b, gpointer data) {
    (void)b;
    spawn_keykey_tool((PrefsApp *)data, "keykey-setup");
}

static void on_open_typing_pad(GtkButton *b, gpointer data) {
    (void)b;
    spawn_keykey_tool((PrefsApp *)data, "keykey-pad");
}

static gboolean on_prefs_delete_event(GtkWidget *widget, GdkEvent *event, gpointer data) {
    (void)widget;
    (void)event;
    PrefsApp *app = (PrefsApp *)data;
    if (!app || !app->dirty) return FALSE;
    GtkWidget *dlg = gtk_message_dialog_new(
        GTK_WINDOW(app->window), GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING, GTK_BUTTONS_NONE, "%s",
        prefs_t(app, "尚有未儲存的設定變更", "尚有未保存的设置更改", "You have unsaved preference changes"));
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dlg), "%s",
        prefs_t(app, "關閉視窗前要儲存目前變更嗎？", "关闭窗口前要保存当前更改吗？", "Save your changes before closing Preferences?"));
    gtk_dialog_add_buttons(GTK_DIALOG(dlg),
                           prefs_t(app, "不儲存", "不保存", "Discard"), GTK_RESPONSE_NO,
                           prefs_t(app, "取消", "取消", "Cancel"), GTK_RESPONSE_CANCEL,
                           prefs_t(app, "儲存並關閉", "保存并关闭", "Save & Close"), GTK_RESPONSE_YES, NULL);
    gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_YES);
    gint resp = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    if (resp == GTK_RESPONSE_YES) {
        if (!save_all(app)) return TRUE;
        return FALSE;
    }
    if (resp == GTK_RESPONSE_NO) {
        return FALSE;
    }
    return TRUE;
}

static void prefs_plist_path(PrefsApp *app, char *out, size_t out_len) {
    snprintf(out, out_len, "%s/com.keykeywin.KeyKey.plist", app && app->sess.user_dir[0] ? app->sess.user_dir : "");
}

static void remember_plist_mtime(PrefsApp *app) {
    char path[4200];
    struct stat st;
    prefs_plist_path(app, path, sizeof(path));
    if (stat(path, &st) == 0) {
        app->plist_mtime = st.st_mtim.tv_sec;
        app->plist_mtime_nsec = st.st_mtim.tv_nsec;
        app->plist_size = st.st_size;
    }
}

static int plist_stamp_changed(PrefsApp *app, const struct stat *st) {
    return st->st_mtim.tv_sec != app->plist_mtime ||
           st->st_mtim.tv_nsec != app->plist_mtime_nsec ||
           st->st_size != app->plist_size;
}

static void reload_prefs_if_clean(PrefsApp *app) {
    if (!app || app->suppress || app->dirty || app->ignore_watch) return;
    app->ignore_watch = 1;
    kk_linux_reload(&app->sess);
    load_all(app);
    refresh_assoc_status(app);
    refresh_english_status(app);
    refresh_snips(app);
    remember_plist_mtime(app);
    app->ignore_watch = 0;
}

static void on_plist_changed(GFileMonitor *monitor, GFile *file, GFile *other,
                             GFileMonitorEvent event, gpointer data) {
    char *name;
    char *other_name;
    (void)monitor;
    if (event != G_FILE_MONITOR_EVENT_CHANGED && event != G_FILE_MONITOR_EVENT_CREATED &&
        event != G_FILE_MONITOR_EVENT_CHANGES_DONE_HINT &&
        event != G_FILE_MONITOR_EVENT_ATTRIBUTE_CHANGED &&
        event != G_FILE_MONITOR_EVENT_MOVED &&
        event != G_FILE_MONITOR_EVENT_RENAMED) {
        return;
    }
    name = file ? g_file_get_basename(file) : NULL;
    other_name = other ? g_file_get_basename(other) : NULL;
    if (!name ||
        !strcmp(name, "com.keykeywin.KeyKey.plist") || !strcmp(name, ".keykey_reload_gen") ||
        (other_name && (!strcmp(other_name, "com.keykeywin.KeyKey.plist") || !strcmp(other_name, ".keykey_reload_gen")))) {
        reload_prefs_if_clean((PrefsApp *)data);
    }
    g_free(name);
    g_free(other_name);
}

static gboolean on_prefs_focus_in(GtkWidget *widget, GdkEventFocus *event, gpointer data) {
    (void)widget;
    (void)event;
    reload_prefs_if_clean((PrefsApp *)data);
    return FALSE;
}

static gboolean poll_prefs_plist(gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    char path[4200];
    struct stat st;
    if (!app) return FALSE;
    prefs_plist_path(app, path, sizeof(path));
    if (stat(path, &st) == 0 && plist_stamp_changed(app, &st)) {
        reload_prefs_if_clean(app);
    }
    return TRUE;
}

static void watch_prefs_plist(PrefsApp *app) {
    GFile *dir;
    if (!app || !app->sess.user_dir[0] || app->plist_monitor) return;
    dir = g_file_new_for_path(app->sess.user_dir);
    app->plist_monitor = g_file_monitor_directory(dir, G_FILE_MONITOR_WATCH_MOVES, NULL, NULL);
    g_object_unref(dir);
    if (app->plist_monitor) {
        g_signal_connect(app->plist_monitor, "changed", G_CALLBACK(on_plist_changed), app);
    }
    remember_plist_mtime(app);
    if (!app->plist_poll_id) {
        app->plist_poll_id = g_timeout_add(400, poll_prefs_plist, app);
    }
}

static int g_sync_selftest_rc = 1;

static int write_primary_method(PrefsApp *app, const char *method) {
    KkPlist *g;
    int ok;
    if (!app || !method || !method[0]) return 0;
    g = kk_linux_plist_open(&app->sess, NULL);
    if (!g) return 0;
    kk_linux_plist_set(g, "PrimaryInputMethod", method);
    ok = kk_linux_plist_write(g);
    kk_linux_plist_close(g);
    return ok;
}

static char *read_primary_method(PrefsApp *app) {
    KkPlist *g;
    char *primary;
    if (!app) return NULL;
    g = kk_linux_plist_open(&app->sess, NULL);
    if (!g) return NULL;
    primary = kk_linux_plist_get(g, "PrimaryInputMethod", "SmartCantonese");
    kk_linux_plist_close(g);
    return primary;
}

static gboolean prefs_sync_selftest_apply_guard(gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    const char *ui = combo_id(app->primary);
    char *disk;
    if (strcmp(ui, "Generic-simplex-cin")) {
        fprintf(stderr, "prefs-sync-selftest: dirty Preferences reloaded over unsaved edits: %s\n", ui);
        gtk_main_quit();
        return FALSE;
    }
    printf("dirty_ui_primary=%s\n", ui);
    if (!save_all(app)) {
        fprintf(stderr, "prefs-sync-selftest: Apply failed\n");
        gtk_main_quit();
        return FALSE;
    }
    disk = read_primary_method(app);
    if (!disk || strcmp(disk, "HanyuPinyin")) {
        fprintf(stderr, "prefs-sync-selftest: Apply overwrote the live input method: %s\n",
                disk ? disk : "");
        free(disk);
        gtk_main_quit();
        return FALSE;
    }
    printf("apply_disk_primary=%s\n", disk);
    free(disk);
    ui = combo_id(app->primary);
    if (strcmp(ui, "HanyuPinyin")) {
        fprintf(stderr, "prefs-sync-selftest: Apply did not adopt the live input method: %s\n", ui);
        gtk_main_quit();
        return FALSE;
    }
    printf("prefs-sync-selftest OK\n");
    g_sync_selftest_rc = 0;
    gtk_main_quit();
    return FALSE;
}

static gboolean prefs_sync_selftest_dirty_write(gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    const char *ui = combo_id(app->primary);
    if (strcmp(ui, "Generic-simplex-cin")) {
        fprintf(stderr, "prefs-sync-selftest: live reload did not adopt Quick 3: %s\n", ui);
        gtk_main_quit();
        return FALSE;
    }
    printf("reload_primary=%s\n", ui);
    app->dirty = 1;
    if (!write_primary_method(app, "HanyuPinyin")) {
        fprintf(stderr, "prefs-sync-selftest: could not write the live input method\n");
        gtk_main_quit();
        return FALSE;
    }
    g_timeout_add(900, prefs_sync_selftest_apply_guard, app);
    return FALSE;
}

static gboolean prefs_sync_selftest_reload_write(gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    if (!write_primary_method(app, "Generic-simplex-cin")) {
        fprintf(stderr, "prefs-sync-selftest: could not write Quick 3\n");
        gtk_main_quit();
        return FALSE;
    }
    g_timeout_add(1200, prefs_sync_selftest_dirty_write, app);
    return FALSE;
}

static void on_prefs_system_theme_changed(void *user) {
    PrefsApp *app = (PrefsApp *)user;
    int dark = kk_ui_system_prefers_dark();
    kk_ui_sync_gtk_dark_theme(dark);
    if (!app) return;
    if (app->about_title && GTK_IS_LABEL(app->about_title)) {
        gtk_label_set_markup(GTK_LABEL(app->about_title),
                             dark ? "<span weight=\"bold\" foreground=\"#c4b5fd\">KeyKey  " KEYKEY_APP_VERSION "</span>"
                                  : "<span weight=\"bold\" foreground=\"#581c87\">KeyKey  " KEYKEY_APP_VERSION "</span>");
    }
    if (app->update_kind == 3) {
        refresh_update_status_text(app);
    }
    if (app->preview_area) {
        refresh_default_color_swatches(app);
        refresh_preview(app);
    }
}

static int prefs_enter_focus_exempt(const PrefsApp *app, GtkWidget *focus) {
    if (!focus) return 0;
    if (app && focus == app->ok_btn) return 0;
    return GTK_IS_ENTRY(focus) || GTK_IS_TEXT_VIEW(focus) || GTK_IS_SPIN_BUTTON(focus) ||
           GTK_IS_BUTTON(focus) || GTK_IS_COMBO_BOX(focus) || GTK_IS_TREE_VIEW(focus);
}

static gboolean on_prefs_key(GtkWidget *widget, GdkEventKey *event, gpointer data);

typedef struct {
    int stage;
    int ok;
} PortalThemeTestState;

static gboolean on_portal_test_timeout(gpointer data) {
    PortalThemeTestState *st = (PortalThemeTestState *)data;
    st->ok = 0;
    gtk_main_quit();
    return G_SOURCE_REMOVE;
}

static void on_portal_test_theme_changed(void *user) {
    PortalThemeTestState *st = (PortalThemeTestState *)user;
    int dark = kk_ui_system_prefers_dark();
    kk_ui_sync_gtk_dark_theme(dark);
    KkAppearance a;
    memset(&a, 0, sizeof(a));
    snprintf(a.theme_mode, sizeof(a.theme_mode), "Auto");
    unsigned r = 0, g = 0, b = 0;
    kk_ui_palette_rgb(&a, "background", &r, &g, &b);
    GtkSettings *settings = gtk_settings_get_default();
    gboolean prefer_dark = FALSE;
    if (settings) g_object_get(settings, "gtk-application-prefer-dark-theme", &prefer_dark, NULL);

    if (st->stage == 0 && dark == 0 && !prefer_dark && !kk_ui_gtk_chrome_is_dark() && r > 200) {
        st->stage = 1;
        printf("STAGE1_LIGHT\n");
        fflush(stdout);
    } else if (st->stage == 1 && dark == 1 && prefer_dark && kk_ui_gtk_chrome_is_dark() && r < 60) {
        st->stage = 2;
        st->ok = 1;
        gtk_main_quit();
    }
}

static int run_theme_portal_selftest(int *argc, char ***argv) {
    unsetenv("KEYKEY_SYSTEM_COLOR_SCHEME");
    gtk_init(argc, argv);
    int init_dark = kk_ui_system_prefers_dark();
    kk_ui_sync_gtk_dark_theme(init_dark);
    KkAppearance a;
    memset(&a, 0, sizeof(a));
    snprintf(a.theme_mode, sizeof(a.theme_mode), "Auto");
    unsigned r = 0, g = 0, b = 0;
    kk_ui_palette_rgb(&a, "background", &r, &g, &b);
    GtkSettings *settings = gtk_settings_get_default();
    gboolean prefer_dark = FALSE;
    if (settings) g_object_get(settings, "gtk-application-prefer-dark-theme", &prefer_dark, NULL);
    if (init_dark != 1 || !prefer_dark || !kk_ui_gtk_chrome_is_dark() || r >= 60) {
        fprintf(stderr, "theme-portal-selftest: initial portal dark state failed (dark=%d prefer=%d chrome_dark=%d r=%u)\n",
                init_dark, (int)prefer_dark, kk_ui_gtk_chrome_is_dark(), r);
        return 1;
    }
    PortalThemeTestState st = {0, 0};
    kk_ui_watch_system_theme(on_portal_test_theme_changed, &st);
    guint tid = g_timeout_add(5000, on_portal_test_timeout, &st);
    printf("READY\n");
    fflush(stdout);
    gtk_main();
    g_source_remove(tid);
    kk_ui_unwatch_system_theme(on_portal_test_theme_changed, &st);
    if (!st.ok) {
        fprintf(stderr, "theme-portal-selftest: timed out waiting for SettingChanged transitions (stage=%d)\n", st.stage);
        return 1;
    }
    printf("theme-portal-selftest OK\n");
    return 0;
}

static int run_prefs_sync_selftest(PrefsApp *app) {
    {
        char ann[128];
        kk_ui_format_candidate_annotation("grmbc (+\xE9\x87\x91) \xC2\xB7 \xE5\x80\x89", 1, ann, sizeof(ann));
        if (strcmp(ann, "+\xE9\x87\x91\xC2\xB7\xE5\x80\x89") != 0) {
            fprintf(stderr, "prefs-sync-selftest: horizontal radical hint format mismatch: %s\n", ann);
            return 1;
        }
        kk_ui_format_candidate_annotation("grmbc (+\xE9\x87\x91) \xC2\xB7 \xE5\x80\x89", 0, ann, sizeof(ann));
        if (strcmp(ann, "grmbc (+\xE9\x87\x91) \xC2\xB7 \xE5\x80\x89") != 0) {
            fprintf(stderr, "prefs-sync-selftest: vertical radical hint format mismatch: %s\n", ann);
            return 1;
        }
        kk_ui_format_candidate_annotation("ok \xC2\xB7 \xE8\x8B\xB1\xE8\xAD\xAF\xC2\xB7\xE7\xB2\xB5", 1, ann, sizeof(ann));
        if (strcmp(ann, "\xE8\xAD\xAF\xC2\xB7\xE7\xB2\xB5") != 0) {
            fprintf(stderr, "prefs-sync-selftest: horizontal zh-HK EN+Canto tag mismatch: %s\n", ann);
            return 1;
        }
        kk_ui_format_candidate_annotation("ok \xC2\xB7 \xE8\x8B\xB1\xE8\xAF\x91\xC2\xB7\xE7\xB2\xA4", 1, ann, sizeof(ann));
        if (strcmp(ann, "\xE8\xAF\x91\xC2\xB7\xE7\xB2\xA4") != 0) {
            fprintf(stderr, "prefs-sync-selftest: horizontal zh-CN EN+Canto tag mismatch: %s\n", ann);
            return 1;
        }
        kk_ui_format_candidate_annotation("but \xC2\xB7 \xE8\x8B\xB1\xE8\xAD\xAF", 1, ann, sizeof(ann));
        if (strcmp(ann, "\xE8\xAD\xAF") != 0) {
            fprintf(stderr, "prefs-sync-selftest: horizontal EN tag mismatch: %s\n", ann);
            return 1;
        }
        kk_ui_format_candidate_annotation("EN", 1, ann, sizeof(ann));
        if (strcmp(ann, "EN") != 0) {
            fprintf(stderr, "prefs-sync-selftest: horizontal literal EN mismatch: %s\n", ann);
            return 1;
        }
    }
    g_sync_selftest_rc = 1;
    if (!write_primary_method(app, "SmartCantonese")) {
        fprintf(stderr, "prefs-sync-selftest: could not seed Smart Cantonese\n");
        return 1;
    }
    kk_linux_reload(&app->sess);
    load_all(app);
    {
        KkAppearance a;
        if (!app->shift_space_full_width ||
            gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->shift_space_full_width)) ||
            kk_linux_get_appearance(&app->sess, &a) != 0 ||
            a.toggle_full_width_with_shift_space != 0) {
            fprintf(stderr, "prefs-sync-selftest: ToggleFullWidthWithShiftSpace did not default to false\n");
            return 1;
        }
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->shift_space_full_width), TRUE);
        if (!save_all(app) || kk_linux_get_appearance(&app->sess, &a) != 0 ||
            a.toggle_full_width_with_shift_space != 1) {
            fprintf(stderr, "prefs-sync-selftest: ToggleFullWidthWithShiftSpace=true did not persist/reload\n");
            return 1;
        }
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->shift_space_full_width), FALSE);
        if (!save_all(app) || kk_linux_get_appearance(&app->sess, &a) != 0 ||
            a.toggle_full_width_with_shift_space != 0) {
            fprintf(stderr, "prefs-sync-selftest: ToggleFullWidthWithShiftSpace=false did not persist/reload\n");
            return 1;
        }
        /* v1.1.3 (Issue #41) & v1.2.1 3-option alpha_toggle: Caps Lock locks InitialInputMode with hint,
         * Shift enables commit_raw_ascii, Disabled disables commit_raw_ascii. */
        {
            char orig_mode[32];
            char orig_toggle[16];
            snprintf(orig_mode, sizeof(orig_mode), "%s", combo_id(app->initial_mode));
            snprintf(orig_toggle, sizeof(orig_toggle), "%s", combo_id(app->alpha_toggle));
            combo_set(app->initial_mode, "English");
            combo_set(app->alpha_toggle, "CapsLock");
            if (gtk_widget_get_sensitive(app->initial_mode) ||
                !app->initial_mode_caps_hint ||
                !gtk_widget_get_visible(app->initial_mode_caps_hint) ||
                gtk_widget_get_sensitive(app->commit_raw_ascii) ||
                strcmp(combo_id(app->initial_mode), "English") != 0) {
                fprintf(stderr, "prefs-sync-selftest: Caps Lock toggle did not lock InitialInputMode with hint\n");
                return 1;
            }
            if (!save_all(app) || kk_linux_get_appearance(&app->sess, &a) != 0 ||
                !a.caps_lock_alphanumeric || strcmp(a.initial_input_mode, "English") != 0) {
                fprintf(stderr, "prefs-sync-selftest: InitialInputMode was not preserved in plist under Caps Lock toggle\n");
                return 1;
            }
            combo_set(app->alpha_toggle, "Shift");
            if (!gtk_widget_get_sensitive(app->initial_mode) ||
                gtk_widget_get_visible(app->initial_mode_caps_hint) ||
                !gtk_widget_get_sensitive(app->commit_raw_ascii) ||
                strcmp(combo_id(app->initial_mode), "English") != 0) {
                fprintf(stderr, "prefs-sync-selftest: Shift toggle did not unlock InitialInputMode and enable commit_raw_ascii\n");
                return 1;
            }
            combo_set(app->initial_mode, orig_mode[0] ? orig_mode : "Chinese");
            combo_set(app->alpha_toggle, orig_toggle);
            refresh_alpha_toggle_state(app);
            if (!save_all(app)) {
                fprintf(stderr, "prefs-sync-selftest: could not restore pre-Issue41 preferences\n");
                return 1;
            }
        }
        /* Issue #1: Verify Auto theme follows system color-scheme without self-latching GTK prefer-dark. */
        {
            const char *prev_env = getenv("KEYKEY_SYSTEM_COLOR_SCHEME");
            char saved_env[64] = {0};
            if (prev_env) snprintf(saved_env, sizeof(saved_env), "%s", prev_env);
            KkAppearance ta;
            memset(&ta, 0, sizeof(ta));
            unsigned r = 0, g = 0, b = 0;
            GtkSettings *settings = gtk_settings_get_default();
            gboolean prefer_dark = FALSE;

            setenv("KEYKEY_SYSTEM_COLOR_SCHEME", "prefer-dark", 1);
            kk_ui_sync_gtk_dark_theme(kk_ui_system_prefers_dark());
            snprintf(ta.theme_mode, sizeof(ta.theme_mode), "Auto");
            kk_ui_palette_rgb(&ta, "background", &r, &g, &b);
            if (settings) g_object_get(settings, "gtk-application-prefer-dark-theme", &prefer_dark, NULL);
            if (kk_ui_system_prefers_dark() != 1 || !prefer_dark || !kk_ui_gtk_chrome_is_dark() || r >= 60) {
                fprintf(stderr, "prefs-sync-selftest: Issue #1 Auto dark theme failed (dark=%d prefer=%d chrome_dark=%d r=%u)\n",
                        kk_ui_system_prefers_dark(), (int)prefer_dark, kk_ui_gtk_chrome_is_dark(), r);
                return 1;
            }
            snprintf(ta.theme_mode, sizeof(ta.theme_mode), "Light");
            kk_ui_palette_rgb(&ta, "background", &r, &g, &b);
            if (r <= 200) {
                fprintf(stderr, "prefs-sync-selftest: Explicit Light theme did not override system dark (r=%u)\n", r);
                return 1;
            }

            setenv("KEYKEY_SYSTEM_COLOR_SCHEME", "prefer-light", 1);
            kk_ui_sync_gtk_dark_theme(kk_ui_system_prefers_dark());
            snprintf(ta.theme_mode, sizeof(ta.theme_mode), "Auto");
            kk_ui_palette_rgb(&ta, "background", &r, &g, &b);
            if (settings) g_object_get(settings, "gtk-application-prefer-dark-theme", &prefer_dark, NULL);
            if (kk_ui_system_prefers_dark() != 0 || prefer_dark || kk_ui_gtk_chrome_is_dark() || r <= 200) {
                fprintf(stderr, "prefs-sync-selftest: Issue #1 Auto light theme self-latched dark (dark=%d prefer=%d chrome_dark=%d r=%u)\n",
                        kk_ui_system_prefers_dark(), (int)prefer_dark, kk_ui_gtk_chrome_is_dark(), r);
                return 1;
            }
            snprintf(ta.theme_mode, sizeof(ta.theme_mode), "Dark");
            kk_ui_palette_rgb(&ta, "background", &r, &g, &b);
            if (r >= 60) {
                fprintf(stderr, "prefs-sync-selftest: Explicit Dark theme did not override system light (r=%u)\n", r);
                return 1;
            }

            if (prev_env) setenv("KEYKEY_SYSTEM_COLOR_SCHEME", saved_env, 1);
            else unsetenv("KEYKEY_SYSTEM_COLOR_SCHEME");
            kk_ui_sync_gtk_dark_theme(kk_ui_system_prefers_dark());
        }
        /* v1.1.4: Verify ShowCantonesePronunciation, AssociatedPhraseSpacePages mirror/gating,
         * LivePrefs draft preservation, and horizontal/vertical candidate annotation formatting. */
        {
            char fmt[160];
            const char *long_jp = "gwong2 dung1 waa2 jyut6 ping3 sing1 diu6 sau2 ci3 zik6 zip3 hin2 si6 ceot1 lai4 gwong2 dung1 waa2 jyut6 ping3";
            kk_ui_format_candidate_annotation("hoeng1 gong2", 1, fmt, sizeof(fmt));
            if (strcmp(fmt, "hoeng1 gong2") != 0) {
                fprintf(stderr, "prefs-sync-selftest: horizontal annotation corrupted 'hoeng1 gong2' -> '%s'\n", fmt);
                return 1;
            }
            kk_ui_format_candidate_annotation("aa3 baa4 aa3 maa1", 1, fmt, sizeof(fmt));
            if (strcmp(fmt, "aa3 baa4 aa3 maa1") != 0) {
                fprintf(stderr, "prefs-sync-selftest: horizontal annotation corrupted 'aa3 baa4 aa3 maa1' -> '%s'\n", fmt);
                return 1;
            }
            kk_ui_format_candidate_annotation("haang4", 0, fmt, sizeof(fmt));
            if (strcmp(fmt, "haang4") != 0) {
                fprintf(stderr, "prefs-sync-selftest: vertical annotation corrupted 'haang4' -> '%s'\n", fmt);
                return 1;
            }
            kk_ui_format_candidate_annotation(long_jp, 1, fmt, sizeof(fmt));
            if (strcmp(fmt, long_jp) != 0) {
                fprintf(stderr, "prefs-sync-selftest: >96-byte Jyutping annotation truncated -> '%s'\n", fmt);
                return 1;
            }
            kk_ui_format_candidate_annotation("hong \xC2\xB7 英譯", 1, fmt, sizeof(fmt));
            if (strcmp(fmt, "譯") != 0) {
                fprintf(stderr, "prefs-sync-selftest: horizontal extra_en annotation mismatch -> '%s'\n", fmt);
                return 1;
            }
            kk_ui_format_candidate_annotation("rrrd (+木) \xC2\xB7 倉", 1, fmt, sizeof(fmt));
            if (strcmp(fmt, "+木\xC2\xB7倉") != 0) {
                fprintf(stderr, "prefs-sync-selftest: horizontal BlendedMixed annotation mismatch -> '%s'\n", fmt);
                return 1;
            }

            if (!app->assoc_space_pages || !app->canto_show_pron ||
                gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->assoc_space_pages)) ||
                gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_show_pron))) {
                fprintf(stderr, "prefs-sync-selftest: v1.1.4 checkboxes did not default to false\n");
                return 1;
            }
            int orig_assoc = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->assoc));
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->assoc), TRUE);
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->assoc_space_pages), TRUE);
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_show_pron), TRUE);
            if (!gtk_widget_get_sensitive(app->assoc_space_pages)) {
                fprintf(stderr, "prefs-sync-selftest: AssociatedPhraseSpacePages sensitivity failed when assoc=true\n");
                return 1;
            }
            /* Uncheck master assoc: sensitivity disables non-destructively while checked state persists to plist. */
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->assoc), FALSE);
            if (gtk_widget_get_sensitive(app->assoc_space_pages) ||
                !gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->assoc_space_pages))) {
                fprintf(stderr, "prefs-sync-selftest: disabling master assoc did not non-destructively lock AssociatedPhraseSpacePages\n");
                return 1;
            }
            if (!save_all(app)) {
                fprintf(stderr, "prefs-sync-selftest: save_all failed for v1.1.4 keys\n");
                return 1;
            }
            KkPlist *gp = kk_linux_plist_open(&app->sess, NULL);
            KkPlist *cp = kk_linux_plist_open(&app->sess, "SmartCantonese");
            int saved_assoc_sp = kk_linux_plist_get_bool(gp, "AssociatedPhraseSpacePages", 0);
            int saved_canto_pron = kk_linux_plist_get_bool(cp, "ShowCantonesePronunciation", 0);
            kk_linux_plist_close(gp);
            kk_linux_plist_close(cp);
            if (!saved_assoc_sp || !saved_canto_pron) {
                fprintf(stderr, "prefs-sync-selftest: v1.1.4 plist persistence failed (assoc_sp=%d canto_pron=%d)\n",
                        saved_assoc_sp, saved_canto_pron);
                return 1;
            }
            LivePrefs lp;
            stash_live_prefs(app, &lp);
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->assoc_space_pages), FALSE);
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_show_pron), FALSE);
            restore_live_prefs(app, &lp);
            free(lp.mod_on);
            if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->assoc_space_pages)) ||
                !gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_show_pron))) {
                fprintf(stderr, "prefs-sync-selftest: LivePrefs stash/restore dropped v1.1.4 toggles\n");
                return 1;
            }
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->assoc), orig_assoc);
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->assoc_space_pages), FALSE);
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->canto_show_pron), FALSE);
            if (!save_all(app)) {
                fprintf(stderr, "prefs-sync-selftest: could not restore pre-v1.1.4 preferences\n");
                return 1;
            }
        }
        /* v1.2.1: Verify absent-key Cantonese-first defaults, seed_missing_only upgrade preservation,
         * Generic-NewYale-cin absent-key suppression, and reversible in-memory Restore Defaults. */
        {
            char g_path[4200], c_path[4200], bm_path[4200], py_path[4200];
            snprintf(g_path, sizeof(g_path), "%s/com.keykeywin.KeyKey.plist", app->sess.user_dir);
            snprintf(c_path, sizeof(c_path), "%s/com.keykeywin.KeyKey.SmartCantonese.plist", app->sess.user_dir);
            snprintf(bm_path, sizeof(bm_path), "%s/com.keykeywin.KeyKey.BlendedMixed.plist", app->sess.user_dir);
            snprintf(py_path, sizeof(py_path), "%s/com.keykeywin.KeyKey.HanyuPinyin.plist", app->sess.user_dir);
            unlink(g_path);
            unlink(c_path);
            unlink(bm_path);
            unlink(py_path);
            /* Write minimal valid plists with keys absent so EngineRuntime::reload_if_changed replaces
             * any previously cached in-memory plist state from earlier selftest stages. */
            if (!write_primary_method(app, "SmartCantonese")) {
                fprintf(stderr, "prefs-sync-selftest: could not seed minimal v1.2.1 plist\n");
                return 1;
            }
            load_all(app);
            if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_fuzzy)) ||
                !gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_init_abbr)) ||
                !gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_mixed_abbr)) ||
                strcmp(combo_id(app->canto_space), "0") != 0 ||
                strcmp(combo_id(app->blended_space), "0") != 0 ||
                strcmp(combo_id(app->pinyin_space), "0") != 0) {
                fprintf(stderr, "prefs-sync-selftest: v1.2.1 absent-key defaults mismatch\n");
                return 1;
            }
            int newyale_idx = -1;
            for (int i = 0; i < app->mod_count; i++) {
                if (!strcmp(app->mods[i].identifier, "Generic-NewYale-cin")) {
                    newyale_idx = i;
                    break;
                }
            }
            if (newyale_idx != 2 ||
                strcmp(app->mods[0].identifier, "SmartCantonese") != 0 ||
                strcmp(app->mods[1].identifier, "BlendedMixed") != 0 ||
                strcmp(app->mods[3].identifier, "Generic-Relaxhk-cin") != 0 ||
                gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->mod_checks[newyale_idx]))) {
                fprintf(stderr, "prefs-sync-selftest: v1.2.1 IM order or absent-key NewYale suppression failed (newyale_idx=%d)\n",
                        newyale_idx);
                return 1;
            }
            /* Upgrading NewYale user (PrimaryInputMethod == Generic-NewYale-cin, key absent) keeps NewYale checked. */
            unlink(g_path);
            if (!write_primary_method(app, "Generic-NewYale-cin")) {
                fprintf(stderr, "prefs-sync-selftest: could not seed NewYale primary plist\n");
                return 1;
            }
            load_all(app);
            if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->mod_checks[newyale_idx]))) {
                fprintf(stderr, "prefs-sync-selftest: PrimaryInputMethod=Generic-NewYale-cin did not stay enabled\n");
                return 1;
            }
            /* Explicit empty ModulesSuppressedFromUI <array/> keeps NewYale checked even when SmartCantonese is primary. */
            {
                const char *empty_sup =
                    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                    "<plist version=\"1.0\"><dict>"
                    "<key>PrimaryInputMethod</key><string>SmartCantonese</string>"
                    "<key>ModulesSuppressedFromUI</key><array/>"
                    "</dict></plist>\n";
                if (kk_linux_write_atomic(g_path, empty_sup, strlen(empty_sup), 1) != 0) {
                    fprintf(stderr, "prefs-sync-selftest: could not write explicit empty ModulesSuppressedFromUI\n");
                    return 1;
                }
                load_all(app);
                if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->mod_checks[newyale_idx]))) {
                    fprintf(stderr, "prefs-sync-selftest: explicit empty ModulesSuppressedFromUI did not keep NewYale enabled\n");
                    return 1;
                }
            }
            /* Explicit saved false / true values survive load_all (seed_missing_only). */
            KkPlist *cp = kk_linux_plist_open(&app->sess, "SmartCantonese");
            kk_linux_plist_set_bool(cp, "FuzzyLazySounds", 0);
            kk_linux_plist_set_bool(cp, "EnablePhonologicalAbbreviations", 0);
            kk_linux_plist_set_bool(cp, "EnableMixedPhonologicalAbbreviations", 0);
            kk_linux_plist_set_bool(cp, "UseSpaceAsFirstCandidateSelectionKey", 1);
            kk_linux_plist_write(cp);
            kk_linux_plist_close(cp);
            KkPlist *bmp = kk_linux_plist_open(&app->sess, "BlendedMixed");
            kk_linux_plist_set_bool(bmp, "UseSpaceAsFirstCandidateSelectionKey", 1);
            kk_linux_plist_write(bmp);
            kk_linux_plist_close(bmp);
            load_all(app);
            if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_fuzzy)) ||
                gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_init_abbr)) ||
                gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_mixed_abbr)) ||
                strcmp(combo_id(app->canto_space), "1") != 0 ||
                strcmp(combo_id(app->blended_space), "1") != 0) {
                fprintf(stderr, "prefs-sync-selftest: seed_missing_only clobbered explicit user plist values\n");
                return 1;
            }
            /* Reversible Restore Defaults mutates in-memory only (dirty=1) and load_all reverts cleanly. */
            apply_factory_defaults_in_memory(app);
            if (!app->dirty ||
                !gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_fuzzy)) ||
                strcmp(combo_id(app->canto_space), "0") != 0 ||
                strcmp(combo_id(app->blended_space), "0") != 0) {
                fprintf(stderr, "prefs-sync-selftest: apply_factory_defaults_in_memory did not reset widgets or set dirty\n");
                return 1;
            }
            load_all(app);
            if (app->dirty || gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->canto_fuzzy)) ||
                strcmp(combo_id(app->canto_space), "1") != 0) {
                fprintf(stderr, "prefs-sync-selftest: Restore Defaults was not reversible via load_all\n");
                return 1;
            }
            /* Verify GTK 3 no-show-all panes (Tab 2 Mixed/Tables editors + global Sandbox drawer)
             * actually reveal their child widgets when activated. */
            if (app->generic_count >= 2 && app->bm_pane && app->cin_pane &&
                app->blended_cj_gen && app->gen_punct) {
                app->generic_sel = 0; /* BlendedMixed */
                load_generic_pane(app);
                if (!gtk_widget_get_visible(app->bm_pane) ||
                    !gtk_widget_get_visible(app->blended_cj_gen) ||
                    gtk_widget_get_visible(app->cin_pane)) {
                    fprintf(stderr, "prefs-sync-selftest: Tab 2 BlendedMixed pane or child stayed hidden\n");
                    return 1;
                }
                app->generic_sel = 1; /* Generic-NewYale-cin (.cin pane) */
                load_generic_pane(app);
                if (!gtk_widget_get_visible(app->cin_pane) ||
                    !gtk_widget_get_visible(app->gen_punct) ||
                    gtk_widget_get_visible(app->bm_pane)) {
                    fprintf(stderr, "prefs-sync-selftest: Tab 2 .cin pane or child stayed hidden\n");
                    return 1;
                }
                app->generic_sel = 0;
                load_generic_pane(app);
            }
            if (app->sandbox_toggle && app->sandbox_drawer && app->sandbox) {
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->sandbox_toggle), TRUE);
                if (!gtk_widget_get_visible(app->sandbox_drawer) ||
                    !gtk_widget_get_visible(app->sandbox)) {
                    fprintf(stderr, "prefs-sync-selftest: Sandbox drawer or entry stayed hidden on toggle\n");
                    return 1;
                }
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->sandbox_toggle), FALSE);
            }
            /* Restore clean SmartCantonese baseline for live-reload test stage. */
            unlink(g_path);
            unlink(c_path);
            unlink(bm_path);
            unlink(py_path);
            write_primary_method(app, "SmartCantonese");
            load_all(app);
        }
        /* Philosophy alignment: verify GMarkupParser snippets round-trip (entities, multiline, >1024B, BOM,
         * out-of-order keys, <true/>, corrupt XML banner) and localized assoc/english error helpers. */
        {
            char snip_path[4200];
            snprintf(snip_path, sizeof(snip_path), "%s/UserCannedMessages.plist", app->sess.user_dir);
            const char *cat_name = "R&D <Lab> \"Quotes\" 'Apos'";
            char long_item[1700];
            size_t pos = 0;
            pos += (size_t)snprintf(long_item + pos, sizeof(long_item) - pos, "Line1 & <tag> \"q\" 'a' &amp;\nLine2 ");
            while (pos + 12 < sizeof(long_item) - 1) {
                memcpy(long_item + pos, "ABCDEFGHIJ", 10);
                pos += 10;
            }
            long_item[pos] = '\0';

            SnipCat *c_test = snip_append_cat(app);
            if (!c_test) {
                fprintf(stderr, "prefs-sync-selftest: snip_append_cat failed\n");
                return 1;
            }
            snprintf(c_test->name, sizeof(c_test->name), "%s", cat_name);
            c_test->is_builtin = 0;
            c_test->is_button_list = 1;
            snip_append_item(c_test, long_item);
            if (save_snips(app) != 0) {
                fprintf(stderr, "prefs-sync-selftest: save_snips #1 failed\n");
                return 1;
            }
            load_snips(app);
            if (save_snips(app) != 0) {
                fprintf(stderr, "prefs-sync-selftest: save_snips #2 failed\n");
                return 1;
            }
            load_snips(app);
            int matched = 0;
            for (int i = 0; i < app->snip_count; i++) {
                if (!app->snips[i].is_builtin && !strcmp(app->snips[i].name, cat_name) &&
                    app->snips[i].is_button_list == 1 && app->snips[i].count == 1 &&
                    !strcmp(app->snips[i].items[0], long_item)) {
                    matched = 1;
                }
            }
            if (!matched) {
                fprintf(stderr, "prefs-sync-selftest: snippets XML round-trip corrupted entities or >1024B item\n");
                return 1;
            }
            /* Verify UTF-8 BOM + out-of-order keys + <true/> tag parsing. */
            const char *bom_xml =
                "\xEF\xBB\xBF<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                "<plist version=\"1.0\"><dict><key>CannedMessages</key><array><dict>"
                "<key>Messages</key><array><string>A &amp; B</string></array>"
                "<key>IsButtonList</key><true/>"
                "<key>Name</key><string>BOM&amp;Order</string>"
                "</dict></array></dict></plist>\n";
            if (kk_linux_write_atomic(snip_path, bom_xml, strlen(bom_xml), 1) != 0) {
                fprintf(stderr, "prefs-sync-selftest: failed writing BOM snippet fixture\n");
                return 1;
            }
            load_snips(app);
            if (app->snip_load_err[0] || app->snip_count < 1 || app->snips[0].is_builtin ||
                strcmp(app->snips[0].name, "BOM&Order") != 0 || !app->snips[0].is_button_list ||
                app->snips[0].count != 1 || strcmp(app->snips[0].items[0], "A & B") != 0) {
                fprintf(stderr, "prefs-sync-selftest: BOM/out-of-order/<true/> snippet parse failed\n");
                return 1;
            }
            /* Verify deeply nested unrelated metadata (>32 levels) and CDATA text preserve CannedMessages. */
            GString *deep_xml = g_string_new("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<plist version=\"1.0\"><dict><key>DeepMeta</key>");
            for (int d = 0; d < 40; d++) g_string_append(deep_xml, "<dict><key>k</key>");
            g_string_append(deep_xml, "<string>v</string>");
            for (int d = 0; d < 40; d++) g_string_append(deep_xml, "</dict>");
            g_string_append(deep_xml,
                "<key>CannedMessages</key><array><dict><key>Name</key><string><![CDATA[Deep&CDATA]]></string>"
                "<key>Messages</key><array><string><![CDATA[A & B <CDATA>]]></string></array></dict></array></dict></plist>\n");
            if (kk_linux_write_atomic(snip_path, deep_xml->str, deep_xml->len, 1) != 0) {
                g_string_free(deep_xml, TRUE);
                fprintf(stderr, "prefs-sync-selftest: failed writing deep/CDATA snippet fixture\n");
                return 1;
            }
            g_string_free(deep_xml, TRUE);
            load_snips(app);
            if (app->snip_load_failed || app->snip_load_err[0] || app->snip_count < 1 ||
                app->snips[0].is_builtin || strcmp(app->snips[0].name, "Deep&CDATA") != 0 ||
                app->snips[0].count != 1 || strcmp(app->snips[0].items[0], "A & B <CDATA>") != 0) {
                fprintf(stderr, "prefs-sync-selftest: deep nesting (>32) / CDATA snippet parse failed\n");
                return 1;
            }

            /* Verify corrupt UserCannedMessages.plist surfaces a visible error across load_all
             * and is NEVER overwritten by save_snips() or unrelated save_all(). */
            const char *bad_xml = "<plist><dict><broken>";
            if (kk_linux_write_atomic(snip_path, bad_xml, strlen(bad_xml), 1) != 0) {
                fprintf(stderr, "prefs-sync-selftest: failed writing corrupt snippet fixture\n");
                return 1;
            }
            load_all(app);
            const char *err_txt = app->error ? gtk_label_get_text(GTK_LABEL(app->error)) : "";
            if (!app->snip_load_failed || !err_txt || !err_txt[0]) {
                fprintf(stderr, "prefs-sync-selftest: corrupt UserCannedMessages.plist did not populate error banner\n");
                return 1;
            }
            if (save_snips(app) == 0) {
                fprintf(stderr, "prefs-sync-selftest: save_snips overwrote corrupt UserCannedMessages.plist\n");
                return 1;
            }
            if (!save_all(app)) {
                fprintf(stderr, "prefs-sync-selftest: unrelated save_all failed when UserCannedMessages.plist was unmodified\n");
                return 1;
            }
            gchar *disk_after = NULL;
            gsize disk_after_len = 0;
            if (!g_file_get_contents(snip_path, &disk_after, &disk_after_len, NULL) ||
                strcmp(disk_after ? disk_after : "", bad_xml) != 0) {
                g_free(disk_after);
                fprintf(stderr, "prefs-sync-selftest: save_all clobbered corrupt UserCannedMessages.plist on disk\n");
                return 1;
            }
            g_free(disk_after);
            err_txt = app->error ? gtk_label_get_text(GTK_LABEL(app->error)) : "";
            if (!err_txt || !err_txt[0]) {
                fprintf(stderr, "prefs-sync-selftest: save_all cleared corrupt snippet error banner\n");
                return 1;
            }
            unlink(snip_path);
            load_all(app);

            /* Verify localized assoc & english import error helpers preserve line numbers across locales. */
            char saved_lang[16];
            snprintf(saved_lang, sizeof(saved_lang), "%s", app->ui_lang_code);
            char loc_buf[256];
            snprintf(app->ui_lang_code, sizeof(app->ui_lang_code), "zh-HK");
            localize_assoc_error(app, "Line 7 has no continuation tails after the delimiter.", loc_buf, sizeof(loc_buf));
            if (!strstr(loc_buf, "第 7 行")) {
                fprintf(stderr, "prefs-sync-selftest: localize_assoc_error zh-HK failed: '%s'\n", loc_buf);
                return 1;
            }
            localize_english_error(app, "Line 3 English key must contain only ASCII letters A-Z.", loc_buf, sizeof(loc_buf));
            if (!strstr(loc_buf, "第 3 行")) {
                fprintf(stderr, "prefs-sync-selftest: localize_english_error zh-HK failed: '%s'\n", loc_buf);
                return 1;
            }
            snprintf(app->ui_lang_code, sizeof(app->ui_lang_code), "en");
            localize_assoc_error(app, "Line 7 has no continuation tails after the delimiter.", loc_buf, sizeof(loc_buf));
            if (strcmp(loc_buf, "Line 7 has no continuation tails after the delimiter.") != 0) {
                fprintf(stderr, "prefs-sync-selftest: localize_assoc_error en mismatch: '%s'\n", loc_buf);
                return 1;
            }
            snprintf(app->ui_lang_code, sizeof(app->ui_lang_code), "%s", saved_lang);

            /* v1.2.2 KeyKeyWin#46: pal.live sync, luminance-safe highlight_fg, and candidate annotation legibility. */
            {
                KkAppearance pa;
                unsigned bgr = 0, bgg = 0, bgb = 0;
                unsigned hr = 0, hg = 0, hb = 0;
                unsigned lr = 0, lg = 0, lb = 0;
                unsigned lr2 = 0, lg2 = 0, lb2 = 0;
                unsigned fr = 0, fg = 0, fb = 0;
                unsigned ar = 0, ag = 0, ab = 0;

                /* 1. Dark theme default: pal.live must track theme accent instead of hardcoded grey (66,66,66). */
                memset(&pa, 0, sizeof(pa));
                snprintf(pa.theme_mode, sizeof(pa.theme_mode), "Dark");
                kk_ui_palette_rgb(&pa, "background", &bgr, &bgg, &bgb);
                kk_ui_palette_rgb(&pa, "highlight", &hr, &hg, &hb);
                kk_ui_palette_rgb(&pa, "live", &lr, &lg, &lb);
                if (hb > hr + 20 && !(lb > lr + 10 && lb > bgb + 10)) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 Dark default pal.live not synced to blue accent (%u,%u,%u)\n", lr, lg, lb);
                    return 1;
                }
                /* Explicit Blue vs Red on Dark theme must produce distinct hue-matched live tints. */
                snprintf(pa.highlight_color, sizeof(pa.highlight_color), "Blue");
                kk_ui_palette_rgb(&pa, "live", &lr, &lg, &lb);
                snprintf(pa.highlight_color, sizeof(pa.highlight_color), "Red");
                kk_ui_palette_rgb(&pa, "live", &lr2, &lg2, &lb2);
                if (!(lb > lr + 20) || !(lr2 > lb2 + 20)) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 Dark Blue/Red pal.live mismatch blue=(%u,%u,%u) red=(%u,%u,%u)\n",
                            lr, lg, lb, lr2, lg2, lb2);
                    return 1;
                }
                /* Light theme + Red highlight must tint live row reddish. */
                memset(&pa, 0, sizeof(pa));
                snprintf(pa.theme_mode, sizeof(pa.theme_mode), "Light");
                snprintf(pa.highlight_color, sizeof(pa.highlight_color), "Red");
                kk_ui_palette_rgb(&pa, "live", &lr, &lg, &lb);
                if (!(lr > lb + 15)) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 Light Red pal.live not tinted red (%u,%u,%u)\n", lr, lg, lb);
                    return 1;
                }
                /* Classic default preserves tuned purple live tint; custom Green overrides it. */
                memset(&pa, 0, sizeof(pa));
                snprintf(pa.theme_mode, sizeof(pa.theme_mode), "Classic");
                kk_ui_palette_rgb(&pa, "live", &lr, &lg, &lb);
                if (lr != 87 || lg != 56 || lb != 133) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 Classic default pal.live drifted (%u,%u,%u)\n", lr, lg, lb);
                    return 1;
                }
                snprintf(pa.highlight_color, sizeof(pa.highlight_color), "Green");
                kk_ui_palette_rgb(&pa, "live", &lr2, &lg2, &lb2);
                if (lg2 <= lg + 15) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 Classic + Green did not update pal.live (%u,%u,%u)\n", lr2, lg2, lb2);
                    return 1;
                }
                /* Black highlight on Dark bg must still stay visibly separated from bg via visibility floor. */
                memset(&pa, 0, sizeof(pa));
                snprintf(pa.theme_mode, sizeof(pa.theme_mode), "Dark");
                snprintf(pa.highlight_color, sizeof(pa.highlight_color), "Black");
                kk_ui_palette_rgb(&pa, "background", &bgr, &bgg, &bgb);
                kk_ui_palette_rgb(&pa, "live", &lr, &lg, &lb);
                int l1_diff = abs((int)lr - (int)bgr) + abs((int)lg - (int)bgg) + abs((int)lb - (int)bgb);
                if (l1_diff < 20) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 Black-on-Dark live visibility floor failed (diff=%d)\n", l1_diff);
                    return 1;
                }

                /* 2. Luminance-safe highlight_fg: dark/mid presets -> white, bright presets -> dark. */
                const char *dark_hi[] = {"Blue", "Purple", "Red"};
                for (size_t k = 0; k < sizeof(dark_hi) / sizeof(dark_hi[0]); k++) {
                    memset(&pa, 0, sizeof(pa));
                    snprintf(pa.theme_mode, sizeof(pa.theme_mode), "Dark");
                    snprintf(pa.highlight_color, sizeof(pa.highlight_color), "%s", dark_hi[k]);
                    kk_ui_palette_rgb(&pa, "highlight_fg", &fr, &fg, &fb);
                    if (fr != 255 || fg != 255 || fb != 255) {
                        fprintf(stderr, "prefs-sync-selftest: v1.2.2 highlight_fg for %s expected white, got (%u,%u,%u)\n",
                                dark_hi[k], fr, fg, fb);
                        return 1;
                    }
                }
                const char *bright_hi[] = {"Yellow", "#FFFF00", "LightGray", "White", "#009600"};
                for (size_t k = 0; k < sizeof(bright_hi) / sizeof(bright_hi[0]); k++) {
                    memset(&pa, 0, sizeof(pa));
                    snprintf(pa.theme_mode, sizeof(pa.theme_mode), "Dark");
                    snprintf(pa.highlight_color, sizeof(pa.highlight_color), "%s", bright_hi[k]);
                    kk_ui_palette_rgb(&pa, "highlight_fg", &fr, &fg, &fb);
                    if (fr > 40 || fg > 40 || fb > 40) {
                        fprintf(stderr, "prefs-sync-selftest: v1.2.2 highlight_fg for %s expected dark, got (%u,%u,%u)\n",
                                bright_hi[k], fr, fg, fb);
                        return 1;
                    }
                }
                /* Saturated green bg (#009600) + mid-grey highlight (#888888) in Light mode must keep live-row contrast >= 4.5. */
                {
                    memset(&pa, 0, sizeof(pa));
                    snprintf(pa.theme_mode, sizeof(pa.theme_mode), "Light");
                    snprintf(pa.background_color, sizeof(pa.background_color), "#009600");
                    snprintf(pa.highlight_color, sizeof(pa.highlight_color), "#888888");
                    kk_ui_palette_rgb(&pa, "live", &lr, &lg, &lb);
                    /* Verify highlight_fg on the composited saturated green tone selects high-contrast dark ink. */
                    KkAppearance probe;
                    memset(&probe, 0, sizeof(probe));
                    snprintf(probe.theme_mode, sizeof(probe.theme_mode), "Light");
                    snprintf(probe.highlight_color, sizeof(probe.highlight_color), "#%02X%02X%02X", lr, lg, lb);
                    kk_ui_palette_rgb(&probe, "highlight_fg", &fr, &fg, &fb);
                    if (fr > 40 || fg > 40 || fb > 40) {
                        fprintf(stderr, "prefs-sync-selftest: v1.2.2 saturated green live row (%u,%u,%u) expected dark contrast fg, got (%u,%u,%u)\n",
                                lr, lg, lb, fr, fg, fb);
                        return 1;
                    }
                }

                /* 3. Candidate annotation font scale (0.80x, clamped 11..26) & high-contrast annotation palette. */
                if (kk_ui_candidate_annotation_font(11) != 11 ||
                    kk_ui_candidate_annotation_font(14) != 11 ||
                    kk_ui_candidate_annotation_font(16) != 13 ||
                    kk_ui_candidate_annotation_font(20) != 16 ||
                    kk_ui_candidate_annotation_font(24) != 19 ||
                    kk_ui_candidate_annotation_font(32) != 26 ||
                    kk_ui_candidate_annotation_font(40) != 26) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 kk_ui_candidate_annotation_font scaling mismatch\n");
                    return 1;
                }
                memset(&pa, 0, sizeof(pa));
                snprintf(pa.theme_mode, sizeof(pa.theme_mode), "Dark");
                kk_ui_palette_rgb(&pa, "annotation", &ar, &ag, &ab);
                if (ar < 200 || ag < 205 || ab < 215) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 Dark annotation contrast too low (%u,%u,%u)\n", ar, ag, ab);
                    return 1;
                }
                snprintf(pa.background_color, sizeof(pa.background_color), "White");
                kk_ui_palette_rgb(&pa, "annotation", &ar, &ag, &ab);
                if (ar > 75 || ag > 75 || ab > 85) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 Dark+White-bg annotation did not flip dark (%u,%u,%u)\n", ar, ag, ab);
                    return 1;
                }
                memset(&pa, 0, sizeof(pa));
                snprintf(pa.theme_mode, sizeof(pa.theme_mode), "Light");
                kk_ui_palette_rgb(&pa, "annotation", &ar, &ag, &ab);
                if (ar > 75 || ag > 80 || ab > 95) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 Light annotation contrast too weak (%u,%u,%u)\n", ar, ag, ab);
                    return 1;
                }
            }

            /* 4. KeyKeyLinux#2: in-app Setup Wizard & Typing Pad launchers + no_show_all sandbox drawer + spawn error. */
            if (!app->setup_wizard_btn || !app->open_pad_btn) {
                fprintf(stderr, "prefs-sync-selftest: v1.2.2 missing setup_wizard_btn or open_pad_btn\n");
                return 1;
            }
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->sandbox_toggle), TRUE);
            if (!gtk_widget_get_visible(app->sandbox_drawer) || !gtk_widget_get_visible(app->open_pad_btn)) {
                fprintf(stderr, "prefs-sync-selftest: v1.2.2 opening sandbox drawer left open_pad_btn hidden\n");
                return 1;
            }
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->sandbox_toggle), FALSE);
            if (gtk_widget_get_visible(app->sandbox_drawer)) {
                fprintf(stderr, "prefs-sync-selftest: v1.2.2 closing sandbox drawer failed\n");
                return 1;
            }
            if (spawn_keykey_tool(app, "keykey-nonexistent-tool-v122") != 0) {
                fprintf(stderr, "prefs-sync-selftest: v1.2.2 spawn_keykey_tool unexpectedly succeeded for nonexistent binary\n");
                return 1;
            }
            if (!app->error || !gtk_label_get_text(GTK_LABEL(app->error))[0]) {
                fprintf(stderr, "prefs-sync-selftest: v1.2.2 spawn_keykey_tool did not surface failure in error banner\n");
                return 1;
            }
            set_prefs_error(app, "");

            /* 5. KeyKeyWin v1.2.2 parity: Return/Enter focus exemption for interactive widgets (excluding ok_btn). */
            if (!prefs_enter_focus_exempt(app, app->hi_btn) ||
                !prefs_enter_focus_exempt(app, app->setup_wizard_btn) ||
                !prefs_enter_focus_exempt(app, app->theme) ||
                !prefs_enter_focus_exempt(app, app->generic_list) ||
                !prefs_enter_focus_exempt(app, app->sandbox) ||
                prefs_enter_focus_exempt(app, app->ok_btn) ||
                prefs_enter_focus_exempt(app, NULL)) {
                fprintf(stderr, "prefs-sync-selftest: v1.2.2 prefs_enter_focus_exempt classification mismatch\n");
                return 1;
            }
            {
                gtk_widget_show_all(app->window);
                gtk_notebook_set_current_page(GTK_NOTEBOOK(app->notebook), PREFS_TAB_APPEARANCE);
                gtk_widget_grab_focus(app->hi_btn);
                GdkEventKey kev;
                memset(&kev, 0, sizeof(kev));
                kev.type = GDK_KEY_PRESS;
                kev.keyval = GDK_KEY_Return;
                if (on_prefs_key(app->window, &kev, app) != FALSE) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 Return on focused hi_btn was swallowed instead of activating button\n");
                    return 1;
                }
                gtk_widget_hide(app->window);
            }

            /* 6. KeyKeyWin v1.2.2 parity: Cangjie custom/partial wildcards preserved unless explicitly toggled or reset. */
            {
                int cj_idx = -1;
                for (int gi = 0; gi < app->generic_count; gi++) {
                    if (!strcmp(app->generic_ids[gi], "Generic-cj-cin")) { cj_idx = gi; break; }
                }
                if (cj_idx < 0) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 Generic-cj-cin missing from generic list\n");
                    return 1;
                }
                /* 6a. Custom "%" / "#" survives unrelated Cangjie edit. */
                KkPlist *cjp = kk_linux_plist_open(&app->sess, "Generic-cj-cin");
                if (!cjp) { fprintf(stderr, "prefs-sync-selftest: cannot open Generic-cj-cin\n"); return 1; }
                kk_linux_plist_set(cjp, "MatchOneChar", "%");
                kk_linux_plist_set(cjp, "MatchZeroOrMoreChar", "#");
                kk_linux_plist_write(cjp);
                kk_linux_plist_close(cjp);
                clear_cin_drafts();
                app->generic_sel = cj_idx;
                load_generic_pane(app);
                if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_cj_wild))) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 custom wildcards did not activate gen_cj_wild\n");
                    return 1;
                }
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_dyn),
                                             !gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_dyn)));
                if (!save_all(app)) { fprintf(stderr, "prefs-sync-selftest: v1.2.2 save_all failed on custom wildcard test\n"); return 1; }
                cjp = kk_linux_plist_open(&app->sess, "Generic-cj-cin");
                char *w1 = kk_linux_plist_get_keep_empty(cjp, "MatchOneChar", "");
                char *w2 = kk_linux_plist_get_keep_empty(cjp, "MatchZeroOrMoreChar", "");
                kk_linux_plist_close(cjp);
                if (strcmp(w1, "%") != 0 || strcmp(w2, "#") != 0) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 unrelated save clobbered custom wildcards ('%s','%s')\n", w1, w2);
                    free(w1); free(w2);
                    return 1;
                }
                free(w1); free(w2);

                /* 6b. Partial "?" / "" loads gen_cj_wild active and survives unrelated edit. */
                cjp = kk_linux_plist_open(&app->sess, "Generic-cj-cin");
                kk_linux_plist_set(cjp, "MatchOneChar", "?");
                kk_linux_plist_set(cjp, "MatchZeroOrMoreChar", "");
                kk_linux_plist_write(cjp);
                kk_linux_plist_close(cjp);
                clear_cin_drafts();
                app->generic_sel = cj_idx;
                load_generic_pane(app);
                if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_cj_wild))) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 partial MatchOneChar-only wildcard did not activate gen_cj_wild\n");
                    return 1;
                }
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_dyn),
                                             !gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->gen_dyn)));
                if (!save_all(app)) { fprintf(stderr, "prefs-sync-selftest: v1.2.2 save_all failed on partial wildcard test\n"); return 1; }
                cjp = kk_linux_plist_open(&app->sess, "Generic-cj-cin");
                w1 = kk_linux_plist_get_keep_empty(cjp, "MatchOneChar", "");
                w2 = kk_linux_plist_get_keep_empty(cjp, "MatchZeroOrMoreChar", "");
                kk_linux_plist_close(cjp);
                if (strcmp(w1, "?") != 0 || strcmp(w2, "") != 0) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 unrelated save clobbered partial wildcard ('%s','%s')\n", w1, w2);
                    free(w1); free(w2);
                    return 1;
                }
                free(w1); free(w2);

                /* 6c. Explicit toggle OFF -> ""/"", then ON -> "?"/"*". */
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_cj_wild), FALSE);
                if (!save_all(app)) { fprintf(stderr, "prefs-sync-selftest: v1.2.2 save_all failed on explicit wild OFF\n"); return 1; }
                cjp = kk_linux_plist_open(&app->sess, "Generic-cj-cin");
                w1 = kk_linux_plist_get_keep_empty(cjp, "MatchOneChar", "x");
                w2 = kk_linux_plist_get_keep_empty(cjp, "MatchZeroOrMoreChar", "x");
                kk_linux_plist_close(cjp);
                if (w1[0] != 0 || w2[0] != 0) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 explicit wild OFF did not clear ('%s','%s')\n", w1, w2);
                    free(w1); free(w2);
                    return 1;
                }
                free(w1); free(w2);
                gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->gen_cj_wild), TRUE);
                if (!save_all(app)) { fprintf(stderr, "prefs-sync-selftest: v1.2.2 save_all failed on explicit wild ON\n"); return 1; }
                cjp = kk_linux_plist_open(&app->sess, "Generic-cj-cin");
                w1 = kk_linux_plist_get_keep_empty(cjp, "MatchOneChar", "");
                w2 = kk_linux_plist_get_keep_empty(cjp, "MatchZeroOrMoreChar", "");
                kk_linux_plist_close(cjp);
                if (strcmp(w1, "?") != 0 || strcmp(w2, "*") != 0) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 explicit wild ON did not write ?/* ('%s','%s')\n", w1, w2);
                    free(w1); free(w2);
                    return 1;
                }
                free(w1); free(w2);

                /* 6d. Factory reset overwrites custom wildcards back to "?" / "*". */
                cjp = kk_linux_plist_open(&app->sess, "Generic-cj-cin");
                kk_linux_plist_set(cjp, "MatchOneChar", "%");
                kk_linux_plist_set(cjp, "MatchZeroOrMoreChar", "#");
                kk_linux_plist_write(cjp);
                kk_linux_plist_close(cjp);
                apply_factory_defaults_in_memory(app);
                if (!save_all(app)) { fprintf(stderr, "prefs-sync-selftest: v1.2.2 save_all failed after factory reset\n"); return 1; }
                cjp = kk_linux_plist_open(&app->sess, "Generic-cj-cin");
                w1 = kk_linux_plist_get_keep_empty(cjp, "MatchOneChar", "");
                w2 = kk_linux_plist_get_keep_empty(cjp, "MatchZeroOrMoreChar", "");
                kk_linux_plist_close(cjp);
                if (strcmp(w1, "?") != 0 || strcmp(w2, "*") != 0) {
                    fprintf(stderr, "prefs-sync-selftest: v1.2.2 factory reset did not restore ?/* ('%s','%s')\n", w1, w2);
                    free(w1); free(w2);
                    return 1;
                }
                free(w1); free(w2);
                load_all(app);
            }
        }
    }
    remember_plist_mtime(app);
    g_timeout_add(200, prefs_sync_selftest_reload_write, app);
    gtk_main();
    return g_sync_selftest_rc;
}

static void on_apply(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    if (save_all(app)) {
        show_applied_pulse(app);
    }
}
static void on_ok(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    if (!app->dirty || save_all(app)) gtk_main_quit();
}
static void on_cancel(GtkButton *b, gpointer data) {
    (void)b;
    PrefsApp *app = (PrefsApp *)data;
    load_all(app);
    gtk_main_quit();
}

static gboolean on_prefs_escape(GtkAccelGroup *group, GObject *acceleratable,
                               guint keyval, GdkModifierType mods, gpointer data) {
    (void)group;
    (void)acceleratable;
    (void)keyval;
    (void)mods;
    on_cancel(NULL, data);
    return TRUE;
}

static gboolean on_prefs_key(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    PrefsApp *app = (PrefsApp *)data;
    if (!event) return FALSE;
    if (event->keyval == GDK_KEY_Escape) {
        on_cancel(NULL, app);
        return TRUE;
    }
    if (event->keyval == GDK_KEY_Return || event->keyval == GDK_KEY_KP_Enter) {
        GtkWidget *focus = gtk_window_get_focus(GTK_WINDOW(widget));
        if (prefs_enter_focus_exempt(app, focus)) {
            return FALSE;
        }
        on_ok(NULL, app);
        return TRUE;
    }
    if (event->keyval == GDK_KEY_space || event->keyval == GDK_KEY_KP_Space) {
        GtkWidget *focus = gtk_window_get_focus(GTK_WINDOW(widget));
        /* Match KeyKey: Space types or activates the focused control, and never switches tabs. */
        if (!focus || focus == widget) return TRUE;
        if (GTK_IS_ENTRY(focus) || GTK_IS_TEXT_VIEW(focus) || GTK_IS_SPIN_BUTTON(focus)) return FALSE;
        if (GTK_IS_BUTTON(focus) || GTK_IS_TOGGLE_BUTTON(focus) || GTK_IS_CHECK_BUTTON(focus) ||
            GTK_IS_COMBO_BOX(focus) || GTK_IS_TREE_VIEW(focus)) {
            return FALSE;
        }
        return TRUE;
    }
    return FALSE;
}

static int dump_ux(void) {
    KkLinuxSession sess;
    char lang[16];
    const char *tabs_hk[PREFS_TAB_COUNT] = {"一般", "智慧粵語", "混合與碼表", "拼音／注音", "個人詞庫", "符號常用", "外觀與提示", "關於"};
    const char *tabs_cn[PREFS_TAB_COUNT] = {"常规", "智慧粤语", "混合与码表", "拼音／注音", "个人词库", "符号常用", "外观与提示", "关于"};
    const char *tabs_en[PREFS_TAB_COUNT] = {"General", "Smart Cantonese", "Mixed & Tables", "Pinyin / Phonetic", "Phrases", "Snippets", "Appearance", "About"};
    const char **tabs = tabs_hk;
    int i;

    memset(&sess, 0, sizeof(sess));
    if (kk_linux_session_open(&sess, NULL, NULL) != 0) {
        fprintf(stderr, "keykey-preferences --dump-ux: %s\n",
                sess.runtime_error[0] ? sess.runtime_error : "session initialization failed");
        return 1;
    }

    printf("preferences_tabs=%d\n", PREFS_TAB_COUNT);
    printf("floating_bar=1\n");
    printf("candidate_panel=1\n");
    printf("symbol_panel=1\n");
    printf("punctuation_keyboard=1\n");
    printf("ssot=KeyKey\n");

    snprintf(lang, sizeof(lang), "zh-HK");
    KkPlist *g = kk_linux_plist_open(&sess, NULL);
    char *saved = kk_linux_plist_get(g, "UiLanguage", "zh-HK");
    normalize_ui_language(saved && saved[0] ? saved : "zh-HK", lang, sizeof(lang));
    free(saved);
    kk_linux_plist_close(g);
    if (!strcmp(lang, "en")) tabs = tabs_en;
    else if (!strcmp(lang, "zh-CN")) tabs = tabs_cn;
    printf("ui_language=%s\n", lang);
    printf("window_title=%s\n", kk_linux_pick_ui_lang(lang, "KeyKey — 偏好設定", "KeyKey — 偏好设置", "KeyKey — Preferences"));
    for (i = 0; i < PREFS_TAB_COUNT; i++) {
        printf("tab.%d=%s\n", i, tabs[i]);
    }
    printf("sandbox_placeholder=%s\n",
           kk_linux_pick_ui_lang(lang,
                                 "在此處直接切換 KeyKey 測試輸入...",
                                 "在此处直接切换 KeyKey 测试输入...",
                                 "Type here with KeyKey to test..."));
    printf("gear_symbols=%s\n",
           kk_linux_pick_ui_lang(lang,
                                 "符號與罐頭訊息表 (Ctrl+Alt+.)",
                                 "符号与罐头讯息表 (Ctrl+Alt+.)",
                                 "Symbols & Snippets (Ctrl+Alt+.)"));
    printf("gear_keyboard=%s\n",
           kk_linux_pick_ui_lang(lang,
                                 "標點符號鍵盤 (Ctrl+Alt+,)",
                                 "标点符号键盘 (Ctrl+Alt+,)",
                                 "Punctuation Keyboard (Ctrl+Alt+,)"));
    printf("gear_reverse=%s\n",
           kk_linux_pick_ui_lang(lang, "反查編碼", "反查编码", "Reverse Lookup"));
    printf("symbol_window_title=%s\n",
           kk_linux_pick_ui_lang(lang, "符號與罐頭訊息表", "符号与罐头讯息表", "Symbols & Snippets"));
    printf("punctuation_window_title=%s\n",
           kk_linux_pick_ui_lang(lang, "標點符號鍵盤", "标点符号键盘", "Punctuation Keyboard"));
    {
        /* Preferences lists all configured modules (including default-suppressed NewYale) in canonical order. */
        KkImInfo *ims = NULL;
        int n = kk_linux_list_ims_all(&sess, 1, &ims);
        sort_custom_im_list(sess.user_dir, ims, n);
        for (i = 0; i < n; i++) {
            char prefs_name[128];
            kk_linux_prefs_im_name(&sess, ims[i].identifier, ims[i].localized_name,
                                   lang, prefs_name, sizeof(prefs_name));
            printf("im.%s=%s\n", ims[i].identifier, prefs_name);
        }
        kk_linux_ims_free(ims);
    }
    kk_linux_session_close(&sess);
    return 0;
}

static int tab_index_for_name(const char *name) {
    if (!strcmp(name, "general")) return PREFS_TAB_GENERAL;
    if (!strcmp(name, "cantonese")) return PREFS_TAB_CANTONESE;
    if (!strcmp(name, "mixed") || !strcmp(name, "tables") ||
        !strcmp(name, "cangjie") || !strcmp(name, "simplex") || !strcmp(name, "generic")) return PREFS_TAB_TABLES;
    if (!strcmp(name, "phonetic") || !strcmp(name, "pinyin")) return PREFS_TAB_PHONETIC;
    if (!strcmp(name, "phrases")) return PREFS_TAB_PHRASES;
    if (!strcmp(name, "snippets") || !strcmp(name, "symbols")) return PREFS_TAB_SNIPPETS;
    if (!strcmp(name, "appearance")) return PREFS_TAB_APPEARANCE;
    if (!strcmp(name, "about") || !strcmp(name, "update")) return PREFS_TAB_ABOUT;
    return PREFS_TAB_GENERAL;
}

static int run_updater_selftest(void) {
    PrefsApp app;
    memset(&app, 0, sizeof(app));
    snprintf(app.ui_lang_code, sizeof(app.ui_lang_code), "en");

    apply_release_json(&app,
                       "{\"tag_name\":\"v9.9.9/../evil\","
                       "\"html_url\":\"https://github.com/keithligh/KeyKeyLinux/releases/tag/v9.9.9\"}");
    if (app.update_kind != 6) {
        fprintf(stderr, "updater-selftest: unsafe version tag was not rejected\n");
        return 1;
    }

    const char *prev_pkg_fmt = getenv("KEYKEY_PKG_FORMAT");
    char saved_pkg_fmt[32] = {0};
    if (prev_pkg_fmt) snprintf(saved_pkg_fmt, sizeof(saved_pkg_fmt), "%s", prev_pkg_fmt);

    struct utsname u;
    const char *machine = (uname(&u) == 0) ? u.machine : "x86_64";
    char want_deb[128], want_rpm[128];
    format_release_asset_name("9.9.9", 0, machine, want_deb, sizeof(want_deb));
    format_release_asset_name("9.9.9", 1, machine, want_rpm, sizeof(want_rpm));
    char json[1536];
    snprintf(json, sizeof(json),
             "{\"tag_name\":\"v9.9.9\","
             "\"html_url\":\"https://github.com/keithligh/KeyKeyLinux/releases/tag/v9.9.9\","
             "\"assets\":["
             "{\"browser_download_url\":\"https://github.com/keithligh/KeyKeyLinux/releases/download/v9.9.9/%s\"},"
             "{\"browser_download_url\":\"https://github.com/keithligh/KeyKeyLinux/releases/download/v9.9.9/%s\"},"
             "{\"browser_download_url\":\"https://github.com/keithligh/KeyKeyLinux/releases/download/v9.9.9/SHA256SUMS.txt\"}"
             "]}",
             want_deb, want_rpm);

    /* Verify live host /etc/os-release detection with KEYKEY_PKG_FORMAT unset. */
    unsetenv("KEYKEY_PKG_FORMAT");
    int host_prefer_rpm = detect_prefer_rpm_package();
    PrefsApp live_app;
    memset(&live_app, 0, sizeof(live_app));
    snprintf(live_app.ui_lang_code, sizeof(live_app.ui_lang_code), "en");
    apply_release_json(&live_app, json);
    if (live_app.update_kind != 3 || strcmp(live_app.latest_ver, "9.9.9") != 0 ||
        strcmp(live_app.asset_name, host_prefer_rpm ? want_rpm : want_deb) != 0 ||
        !live_app.pkg_url[0] || !live_app.sums_url[0]) {
        fprintf(stderr, "updater-selftest: live /etc/os-release release selection failed (prefer_rpm=%d got=%s)\n",
                host_prefer_rpm, live_app.asset_name);
        if (saved_pkg_fmt[0]) setenv("KEYKEY_PKG_FORMAT", saved_pkg_fmt, 1); else unsetenv("KEYKEY_PKG_FORMAT");
        return 1;
    }

    setenv("KEYKEY_PKG_FORMAT", "deb", 1);
    memset(&app, 0, sizeof(app));
    snprintf(app.ui_lang_code, sizeof(app.ui_lang_code), "en");
    apply_release_json(&app, json);
    if (app.update_kind != 3 || strcmp(app.latest_ver, "9.9.9") != 0 ||
        strcmp(app.asset_name, want_deb) != 0 || !app.pkg_url[0] || !app.sums_url[0]) {
        fprintf(stderr, "updater-selftest: valid v9.9.9 .deb release JSON parse failed\n");
        if (saved_pkg_fmt[0]) setenv("KEYKEY_PKG_FORMAT", saved_pkg_fmt, 1); else unsetenv("KEYKEY_PKG_FORMAT");
        return 1;
    }

    PrefsApp rpm_app;
    setenv("KEYKEY_PKG_FORMAT", "rpm", 1);
    memset(&rpm_app, 0, sizeof(rpm_app));
    snprintf(rpm_app.ui_lang_code, sizeof(rpm_app.ui_lang_code), "en");
    apply_release_json(&rpm_app, json);
    if (rpm_app.update_kind != 3 || strcmp(rpm_app.latest_ver, "9.9.9") != 0 ||
        strcmp(rpm_app.asset_name, want_rpm) != 0 || !rpm_app.pkg_url[0] || !rpm_app.sums_url[0]) {
        fprintf(stderr, "updater-selftest: valid v9.9.9 .rpm release JSON parse failed (got=%s)\n", rpm_app.asset_name);
        if (saved_pkg_fmt[0]) setenv("KEYKEY_PKG_FORMAT", saved_pkg_fmt, 1); else unsetenv("KEYKEY_PKG_FORMAT");
        return 1;
    }

    if (saved_pkg_fmt[0]) setenv("KEYKEY_PKG_FORMAT", saved_pkg_fmt, 1); else unsetenv("KEYKEY_PKG_FORMAT");
    const char *want_asset = want_deb;

    char tmp_root[] = "/tmp/keykey-upd-test-XXXXXX";
    if (!mkdtemp(tmp_root)) {
        fprintf(stderr, "updater-selftest: mkdtemp failed\n");
        return 1;
    }
    char dl_dir[256];
    snprintf(dl_dir, sizeof(dl_dir), "%s/dl", tmp_root);
    if (mkdir(dl_dir, 0755) != 0) {
        rmdir(tmp_root);
        fprintf(stderr, "updater-selftest: mkdir dl failed\n");
        return 1;
    }

    const char *payload = "KEYKEY_DEB_SELFTEST_PAYLOAD\n";
    char copy_src[256], copy_dst[320];
    snprintf(copy_src, sizeof(copy_src), "%s/raw-copy-src", tmp_root);
    snprintf(copy_dst, sizeof(copy_dst), "%s/copied.deb", dl_dir);
    int cfd = open(copy_src, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (cfd < 0 || write(cfd, payload, strlen(payload)) != (ssize_t)strlen(payload) || close(cfd) != 0) {
        if (cfd >= 0) close(cfd);
        fprintf(stderr, "updater-selftest: could not seed copy test\n");
        return 1;
    }
    struct stat cst;
    if (copy_file_atomic_0644(copy_src, copy_dst) != 0 ||
        stat(copy_dst, &cst) != 0 || (cst.st_mode & 0777) != 0644 ||
        access(copy_src, F_OK) == 0) {
        fprintf(stderr, "updater-selftest: copy_file_atomic_0644 failed\n");
        unlink(copy_src);
        unlink(copy_dst);
        rmdir(dl_dir);
        rmdir(tmp_root);
        return 1;
    }
    unlink(copy_dst);

    char deb_path[256], sums_path[256];
    snprintf(deb_path, sizeof(deb_path), "%s/keykey-update-raw", tmp_root);
    snprintf(sums_path, sizeof(sums_path), "%s/SHA256SUMS", tmp_root);
    int dfd = open(deb_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (dfd < 0 || write(dfd, payload, strlen(payload)) != (ssize_t)strlen(payload) || close(dfd) != 0) {
        if (dfd >= 0) close(dfd);
        fprintf(stderr, "updater-selftest: could not write deb fixture\n");
        return 1;
    }
    gchar *sha_argv[] = {"sha256sum", deb_path, NULL};
    gchar *sha_out = NULL;
    gint sha_status = 0;
    if (!g_spawn_sync(NULL, sha_argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL,
                      &sha_out, NULL, &sha_status, NULL) ||
        !WIFEXITED(sha_status) || WEXITSTATUS(sha_status) != 0 || !sha_out) {
        g_free(sha_out);
        fprintf(stderr, "updater-selftest: sha256sum failed\n");
        return 1;
    }
    char digest[80] = {0};
    sscanf(sha_out, "%79s", digest);
    g_free(sha_out);

    char sums_line[384];
    int sn = snprintf(sums_line, sizeof(sums_line), "%s  %s\n", digest, want_asset);
    if (sn <= 0 || (size_t)sn >= sizeof(sums_line) ||
        kk_linux_write_atomic(sums_path, sums_line, (size_t)sn, 1) != 0) {
        fprintf(stderr, "updater-selftest: could not write sums fixture\n");
        return 1;
    }

    char out_dest[1024] = {0};
    finish_verified_download_ex(&app, sums_path, deb_path, dl_dir, out_dest, sizeof(out_dest), 0);
    struct stat st;
    if (app.update_kind != 5 || !g_str_has_suffix(out_dest, ".deb") ||
        stat(out_dest, &st) != 0 || (st.st_mode & 0777) != 0644 ||
        (size_t)st.st_size != strlen(payload) ||
        access(deb_path, F_OK) == 0 || access(sums_path, F_OK) == 0) {
        fprintf(stderr, "updater-selftest: valid verified download staging failed (kind=%d dest=%s)\n",
                app.update_kind, out_dest);
        unlink(out_dest);
        unlink(deb_path);
        unlink(sums_path);
        rmdir(dl_dir);
        rmdir(tmp_root);
        return 1;
    }
    unlink(out_dest);

    /* Also verify RPM verified download staging end-to-end. */
    dfd = open(deb_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (dfd < 0 || write(dfd, payload, strlen(payload)) != (ssize_t)strlen(payload) || close(dfd) != 0) {
        if (dfd >= 0) close(dfd);
        fprintf(stderr, "updater-selftest: could not write rpm fixture\n");
        rmdir(dl_dir);
        rmdir(tmp_root);
        return 1;
    }
    sn = snprintf(sums_line, sizeof(sums_line), "%s  %s\n", digest, want_rpm);
    if (sn <= 0 || (size_t)sn >= sizeof(sums_line) ||
        kk_linux_write_atomic(sums_path, sums_line, (size_t)sn, 1) != 0) {
        fprintf(stderr, "updater-selftest: could not write rpm sums fixture\n");
        unlink(deb_path);
        rmdir(dl_dir);
        rmdir(tmp_root);
        return 1;
    }
    out_dest[0] = 0;
    finish_verified_download_ex(&rpm_app, sums_path, deb_path, dl_dir, out_dest, sizeof(out_dest), 0);
    if (rpm_app.update_kind != 5 || !g_str_has_suffix(out_dest, ".rpm") ||
        stat(out_dest, &st) != 0 || (st.st_mode & 0777) != 0644 ||
        (size_t)st.st_size != strlen(payload) ||
        access(deb_path, F_OK) == 0 || access(sums_path, F_OK) == 0) {
        fprintf(stderr, "updater-selftest: valid verified RPM download staging failed (kind=%d dest=%s)\n",
                rpm_app.update_kind, out_dest);
        unlink(out_dest);
        unlink(deb_path);
        unlink(sums_path);
        rmdir(dl_dir);
        rmdir(tmp_root);
        return 1;
    }
    unlink(out_dest);

    dfd = open(deb_path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (dfd >= 0) {
        ssize_t wn = write(dfd, payload, strlen(payload));
        (void)wn;
        close(dfd);
    }
    sn = snprintf(sums_line, sizeof(sums_line),
                  "0000000000000000000000000000000000000000000000000000000000000000  %s\n",
                  want_asset);
    if (sn > 0 && (size_t)sn < sizeof(sums_line)) {
        (void)kk_linux_write_atomic(sums_path, sums_line, (size_t)sn, 1);
    }
    out_dest[0] = 0;
    finish_verified_download_ex(&app, sums_path, deb_path, dl_dir, out_dest, sizeof(out_dest), 0);
    if (app.update_kind != 6 || access(deb_path, F_OK) == 0 || access(sums_path, F_OK) == 0) {
        fprintf(stderr, "updater-selftest: bad SHA-256 was not rejected and cleaned up\n");
        unlink(deb_path);
        unlink(sums_path);
        rmdir(dl_dir);
        rmdir(tmp_root);
        return 1;
    }

    /* Verify /etc/os-release parser token matching across synthetic distro fixtures. */
    {
        static const struct {
            const char *name;
            const char *content;
            int expected;
        } osrel_cases[] = {
            {"fedora", "NAME=\"Fedora Linux\"\nID=fedora\nVERSION_ID=41\n", 1},
            {"fedora-like", "ID=nobara\nID_LIKE=\"fedora\"\n", 1},
            {"ubuntu", "NAME=\"Ubuntu\"\nID=ubuntu\nID_LIKE=debian\n", 0},
            {"substring-guard", "ID=myfedora\nID_LIKE=arch\n", -1},
        };
        char osrel_path[256];
        snprintf(osrel_path, sizeof(osrel_path), "%s/os-release", tmp_root);
        for (size_t i = 0; i < sizeof(osrel_cases) / sizeof(osrel_cases[0]); i++) {
            if (kk_linux_write_atomic(osrel_path, osrel_cases[i].content,
                                      strlen(osrel_cases[i].content), 1) != 0) {
                fprintf(stderr, "updater-selftest: could not write os-release fixture %s\n", osrel_cases[i].name);
                unlink(osrel_path);
                rmdir(dl_dir);
                rmdir(tmp_root);
                return 1;
            }
            int got = detect_prefer_rpm_from_os_release(osrel_path);
            if (got != osrel_cases[i].expected) {
                fprintf(stderr, "updater-selftest: os-release fixture %s got=%d want=%d\n",
                        osrel_cases[i].name, got, osrel_cases[i].expected);
                unlink(osrel_path);
                rmdir(dl_dir);
                rmdir(tmp_root);
                return 1;
            }
        }
        unlink(osrel_path);
        if (detect_prefer_rpm_from_os_release(osrel_path) != -1) {
            fprintf(stderr, "updater-selftest: missing os-release did not return -1\n");
            rmdir(dl_dir);
            rmdir(tmp_root);
            return 1;
        }
    }

    rmdir(dl_dir);
    rmdir(tmp_root);
    printf("updater-selftest OK (host_pkg=%s)\n", host_prefer_rpm ? "rpm" : "deb");
    return 0;
}

int main(int argc, char **argv) {
    const char *open_tab = NULL;
    const char *import_cin = NULL;
    int check_update = 0;
    int sync_selftest = 0;
    int exit_code = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            printf("Usage: keykey-preferences [--tab NAME] [--import-cin FILE] [--dump-ux]\n"
                   "       keykey-preferences --prefs-sync-selftest\n"
                   "       keykey-preferences --theme-portal-selftest\n"
                   "       keykey-preferences --updater-selftest\n");
            return 0;
        }
        if (!strcmp(argv[i], "--dump-ux")) return dump_ux();
        if (!strcmp(argv[i], "--updater-selftest")) return run_updater_selftest();
        if (!strcmp(argv[i], "--theme-portal-selftest")) return run_theme_portal_selftest(&argc, &argv);
        if (!strcmp(argv[i], "--prefs-sync-selftest")) sync_selftest = 1;
        if (!strcmp(argv[i], "--tab") && i + 1 < argc) open_tab = argv[++i];
        else if (!strcmp(argv[i], "--import-cin") && i + 1 < argc) import_cin = argv[++i];
        else if (!import_cin && argv[i][0] != '-' && strstr(argv[i], ".cin")) import_cin = argv[i];
    }
    if (open_tab && !strcmp(open_tab, "update")) check_update = 1;
    if (!g_getenv("GTK_IM_MODULE")) g_setenv("GTK_IM_MODULE", "ibus", FALSE);
    if (!g_getenv("XMODIFIERS")) g_setenv("XMODIFIERS", "@im=ibus", FALSE);
    gtk_init(&argc, &argv);
    kk_ui_sync_gtk_dark_theme(kk_ui_system_prefers_dark());
    /* GtkEntry caches placeholder layout on first size request, so install CSS first. */
    {
        GtkCssProvider *css = gtk_css_provider_new();
        gtk_css_provider_load_from_data(css,
            "#kk-save-error { color: #c0392b; font-size: smaller; }"
            "#kk-save-banner { background-color: rgba(192, 57, 43, 0.08); padding: 6px 14px; }"
            "#kk-sandbox-info { color: #e67e22; font-size: 13pt; }"
            "#kk-tab, #kk-tab:hover, #kk-tab:active, #kk-tab:checked {"
            "  min-width: 74px; min-height: 46px; padding: 1px 4px;"
            "  background-image: none; border: none; box-shadow: none;"
            "  color: @theme_fg_color;"
            "}"
            "#kk-tab label, #kk-tab:hover label, #kk-tab:checked label { font-size: 11pt; color: @theme_fg_color; }"
            "#kk-tab:checked { background-color: rgba(53, 132, 228, 0.18); border-radius: 7px; }"
            "#kk-tab:checked label { font-weight: 600; font-size: 11pt; color: @theme_fg_color; }"
            "#kk-bordered-list {"
            "  border: 1px solid alpha(@theme_fg_color, 0.22);"
            "  border-radius: 6px;"
            "  background-color: @theme_base_color;"
            "}"
            "#kk-seg-left, #kk-seg-mid, #kk-seg-right { border-radius: 0; min-height: 28px; padding: 4px 12px; }"
            "#kk-seg-left { border-top-left-radius: 6px; border-bottom-left-radius: 6px; }"
            "#kk-seg-mid { margin-left: -1px; }"
            "#kk-seg-right { border-top-right-radius: 6px; border-bottom-right-radius: 6px; margin-left: -1px; }"
            "#kk-seg-left:checked, #kk-seg-mid:checked, #kk-seg-right:checked { background-image: none; background-color: #3584e4; color: #ffffff; border-color: #2f74c8; }"
            "#kk-seg-left:checked label, #kk-seg-mid:checked label, #kk-seg-right:checked label { color: #ffffff; }"
            "#kk-applied-ok { color: #1e8449; font-weight: 600; }"
            "#kk-w44 { min-width: 44px; }"
            "#kk-w96 { min-width: 96px; }"
            "#kk-w160 { min-width: 160px; }"
            "#kk-w240 { min-width: 240px; }"
            "#kk-w340 { min-width: 340px; }"
            /* Placeholders use theme-relative secondary gray so Light and Dark modes both stay legible. */
            "@define-color placeholder_text_color alpha(@theme_fg_color, 0.52);"
            "#kk-about-github { padding: 0; min-height: 0; }"
            "#kk-about-github label { font-size: 10pt; }"
            /* Mixed readings such as 粵:zan,hai need a CJK face; Inter alone draws tofu. */
            "treeview, treeview.view { font-family: \"Noto Sans CJK TC\", \"Noto Sans CJK SC\", Inter, sans-serif; }",
            -1, NULL);
        gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
                                                 GTK_STYLE_PROVIDER(css),
                                                 GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        g_object_unref(css);
    }
    PrefsApp app;
    memset(&app, 0, sizeof(app));
    if (kk_linux_session_open(&app.sess, NULL, NULL) != 0) {
        fprintf(stderr, "keykey-preferences: %s\n",
                app.sess.runtime_error[0] ? app.sess.runtime_error : "session initialization failed");
        if (!sync_selftest) {
            char lang[16];
            kk_linux_boot_ui_language(NULL, lang, sizeof(lang));
            GtkWidget *dialog = gtk_message_dialog_new(
                NULL, 0, GTK_MESSAGE_ERROR, GTK_BUTTONS_CLOSE, "%s",
                kk_linux_pick_ui_lang(lang,
                    "無法啟動 KeyKey 偏好設定。請確認詞庫檔案（Databases/KeyKeyLexicon.klm）存在且可讀取。",
                    "无法启动 KeyKey 偏好设置。请确认词库文件（Databases/KeyKeyLexicon.klm）存在且可读取。",
                    "Could not start KeyKey Preferences. Confirm that Databases/KeyKeyLexicon.klm exists and is readable."));
            if (app.sess.runtime_error[0]) {
                gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dialog), "%s", app.sess.runtime_error);
            }
            gtk_dialog_run(GTK_DIALOG(dialog));
            gtk_widget_destroy(dialog);
        }
        return 1;
    }
    {
        KkPlist *g = kk_linux_plist_open(&app.sess, NULL);
        char *lang = kk_linux_plist_get(g, "UiLanguage", "zh-HK");
        kk_linux_normalize_ui_lang(lang && lang[0] ? lang : "zh-HK", app.ui_lang_code, sizeof(app.ui_lang_code));
        free(lang);
        kk_linux_plist_close(g);
    }

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app.window), prefs_t(&app, "KeyKey — 偏好設定", "KeyKey — 偏好设置", "KeyKey — Preferences"));
    gtk_window_set_default_size(GTK_WINDOW(app.window), 900, 680);
    gtk_widget_set_size_request(app.window, 840, 620);
    g_signal_connect(app.window, "delete-event", G_CALLBACK(on_prefs_delete_event), &app);
    g_signal_connect(app.window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    g_signal_connect(app.window, "key-press-event", G_CALLBACK(on_prefs_key), &app);
    g_signal_connect(app.window, "focus-in-event", G_CALLBACK(on_prefs_focus_in), &app);
    {
        GtkAccelGroup *accels = gtk_accel_group_new();
        gtk_window_add_accel_group(GTK_WINDOW(app.window), accels);
        gtk_accel_group_connect(accels, GDK_KEY_Escape, 0, GTK_ACCEL_VISIBLE,
                                g_cclosure_new(G_CALLBACK(on_prefs_escape), &app, NULL));
        g_object_unref(accels);
    }

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_set_border_width(GTK_CONTAINER(root), 0);
    gtk_container_add(GTK_CONTAINER(app.window), root);
    app.notebook = gtk_notebook_new();
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(app.notebook), TRUE);
    gtk_notebook_set_show_tabs(GTK_NOTEBOOK(app.notebook), FALSE);
    gtk_notebook_set_show_border(GTK_NOTEBOOK(app.notebook), FALSE);
    gtk_widget_set_can_focus(app.notebook, FALSE);
    gtk_widget_set_vexpand(app.notebook, TRUE);
    app.tab_bar = build_tab_bar(&app);
    {
        /* The eight-tab strip is centered and only as tall as the chips.
         * Do not expand the strip vertically. */
        GtkWidget *tab_wrap = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
        gtk_widget_set_hexpand(tab_wrap, TRUE);
        gtk_widget_set_halign(tab_wrap, GTK_ALIGN_FILL);
        gtk_box_set_center_widget(GTK_BOX(tab_wrap), app.tab_bar);
        gtk_box_pack_start(GTK_BOX(root), tab_wrap, FALSE, TRUE, 0);
    }
    gtk_box_pack_start(GTK_BOX(root), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), app.notebook, TRUE, TRUE, 0);
    g_signal_connect(app.notebook, "switch-page", G_CALLBACK(on_notebook_switch), &app);

    app.suppress = 1;
    gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), build_general(&app), gtk_label_new(prefs_t(&app, "一般", "常规", "General")));
    gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), build_cantonese(&app), gtk_label_new(prefs_t(&app, "智慧粵語", "智慧粤语", "Smart Cantonese")));
    gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), build_tables(&app), gtk_label_new(prefs_t(&app, "混合與碼表", "混合与码表", "Mixed & Tables")));
    gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), build_phonetic(&app), gtk_label_new(prefs_t(&app, "拼音／注音", "拼音／注音", "Pinyin / Phonetic")));
    gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), build_phrases(&app), gtk_label_new(prefs_t(&app, "個人詞庫", "个人词库", "Phrases")));
    gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), build_snippets(&app), gtk_label_new(prefs_t(&app, "符號常用", "符号常用", "Snippets")));
    gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), build_appearance(&app), gtk_label_new(prefs_t(&app, "外觀與提示", "外观与提示", "Appearance")));
    gtk_notebook_append_page(GTK_NOTEBOOK(app.notebook), build_about(&app), gtk_label_new(prefs_t(&app, "關於", "关于", "About")));

    app.error = gtk_label_new("");
    gtk_widget_set_halign(app.error, GTK_ALIGN_START);
    gtk_widget_set_name(app.error, "kk-save-error");
    app.error_banner = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_widget_set_name(app.error_banner, "kk-save-banner");
    gtk_widget_hide(app.error_banner);
    gtk_box_pack_start(GTK_BOX(app.error_banner), gtk_label_new("⚠"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app.error_banner), app.error, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(root), app.error_banner, FALSE, FALSE, 0);

    /* Collapsible global Sandbox drawer usable across all 8 tabs. */
    app.sandbox_drawer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_set_margin_start(app.sandbox_drawer, 14);
    gtk_widget_set_margin_end(app.sandbox_drawer, 14);
    gtk_widget_set_margin_top(app.sandbox_drawer, 8);
    gtk_widget_set_margin_bottom(app.sandbox_drawer, 4);
    gtk_widget_set_no_show_all(app.sandbox_drawer, TRUE);
    app.sandbox_apply_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_no_show_all(app.sandbox_apply_bar, TRUE);
    app.sandbox_apply_icon = gtk_label_new("ⓘ");
    gtk_widget_set_name(app.sandbox_apply_icon, "kk-sandbox-info");
    app.sandbox_apply_note = gtk_label_new(prefs_t(&app,
        "尚有未套用的設定變更 — 按「立即套用」即可在下方測試最新設定。",
        "尚有未应用的设置更改 — 按“立即应用”即可在下方测试最新设置。",
        "Unapplied changes — click Apply Now to test your updated settings below."));
    gtk_label_set_line_wrap(GTK_LABEL(app.sandbox_apply_note), TRUE);
    gtk_widget_set_halign(app.sandbox_apply_note, GTK_ALIGN_START);
    gtk_widget_set_opacity(app.sandbox_apply_note, 0.7);
    app.sandbox_apply_btn = gtk_button_new_with_label(prefs_t(&app, "立即套用", "立即应用", "Apply Now"));
    g_signal_connect(app.sandbox_apply_btn, "clicked", G_CALLBACK(on_apply), &app);
    gtk_box_pack_start(GTK_BOX(app.sandbox_apply_bar), app.sandbox_apply_icon, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app.sandbox_apply_bar), app.sandbox_apply_note, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(app.sandbox_apply_bar), app.sandbox_apply_btn, FALSE, FALSE, 0);
    GtkWidget *sandbox_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    app.sandbox = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app.sandbox),
                                   prefs_t(&app, "在此處直接切換 KeyKey 測試輸入...", "在此处直接切换 KeyKey 测试输入...", "Type here with KeyKey to test..."));
    g_signal_connect(app.sandbox, "changed", G_CALLBACK(on_sandbox_changed), &app);
    g_signal_connect(app.sandbox, "preedit-changed", G_CALLBACK(on_sandbox_preedit), &app);
    gtk_widget_set_size_request(app.sandbox, -1, 32);
    app.open_pad_btn = gtk_button_new_with_label(prefs_t(&app, "獨立試打視窗...", "独立试打窗口...", "Typing Pad..."));
    g_signal_connect(app.open_pad_btn, "clicked", G_CALLBACK(on_open_typing_pad), &app);
    gtk_box_pack_start(GTK_BOX(sandbox_row), app.sandbox, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(sandbox_row), app.open_pad_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app.sandbox_drawer), app.sandbox_apply_bar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(app.sandbox_drawer), sandbox_row, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), app.sandbox_drawer, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(root), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 0);

    GtkWidget *buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    /* KeyKey footer uses .padding(.horizontal, 14) and .padding(.vertical, 10). */
    gtk_widget_set_margin_start(buttons, 14);
    gtk_widget_set_margin_end(buttons, 14);
    gtk_widget_set_margin_top(buttons, 10);
    gtk_widget_set_margin_bottom(buttons, 10);
    app.restore_defaults_btn = gtk_button_new_with_label(prefs_t(&app, "還原預設值...", "还原默认值...", "Restore Defaults..."));
    g_signal_connect(app.restore_defaults_btn, "clicked", G_CALLBACK(on_restore_defaults), &app);
    app.sandbox_toggle = gtk_toggle_button_new_with_label(prefs_t(&app, "試打區 ▾", "试打区 ▾", "Sandbox ▾"));
    g_signal_connect(app.sandbox_toggle, "toggled", G_CALLBACK(on_sandbox_drawer_toggle), &app);
    app.setup_wizard_btn = gtk_button_new_with_label(prefs_t(&app, "設定精靈...", "设置向导...", "Setup Wizard..."));
    g_signal_connect(app.setup_wizard_btn, "clicked", G_CALLBACK(on_open_setup_wizard), &app);
    app.applied_label = gtk_label_new("");
    gtk_widget_set_name(app.applied_label, "kk-applied-ok");
    gtk_widget_set_no_show_all(app.applied_label, TRUE);
    GtkWidget *ok = gtk_button_new_with_label(prefs_t(&app, "確定", "确定", "OK"));
    GtkWidget *cancel = gtk_button_new_with_label(prefs_t(&app, "取消", "取消", "Cancel"));
    GtkWidget *apply = gtk_button_new_with_label(prefs_t(&app, "套用", "应用", "Apply"));
    app.ok_btn = ok;
    app.cancel_btn = cancel;
    app.apply_btn = apply;
    gtk_widget_set_sensitive(apply, FALSE);
    g_signal_connect(ok, "clicked", G_CALLBACK(on_ok), &app);
    g_signal_connect(cancel, "clicked", G_CALLBACK(on_cancel), &app);
    g_signal_connect(apply, "clicked", G_CALLBACK(on_apply), &app);
    gtk_box_pack_start(GTK_BOX(buttons), app.restore_defaults_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(buttons), app.sandbox_toggle, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(buttons), app.setup_wizard_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(buttons), app.applied_label, FALSE, FALSE, 6);
    gtk_box_pack_end(GTK_BOX(buttons), ok, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(buttons), apply, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(buttons), cancel, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), buttons, FALSE, FALSE, 0);

    load_all(&app);
    watch_prefs_plist(&app);
    refresh_assoc_status(&app);
    if (import_cin) {
        char err[256] = {0};
        gtk_notebook_set_current_page(GTK_NOTEBOOK(app.notebook), PREFS_TAB_TABLES);
        if (kk_linux_import_cin(&app.sess, import_cin, err, sizeof(err)) == 0) {
            refresh_generic_list(&app);
            fill_reverse_combo(&app);
            refresh_general_modules(&app);
            select_generic_from_cin_path(&app, import_cin);
            if (app.generic_sel >= 0 && app.generic_sel < app.generic_count) {
                enable_general_module(&app, app.generic_ids[app.generic_sel]);
            }
        } else if (app.generic_error) {
            gtk_label_set_text(GTK_LABEL(app.generic_error), err);
        } else {
            set_prefs_error(&app, err);
        }
    }
    kk_ui_watch_system_theme(on_prefs_system_theme_changed, &app);
    if (sync_selftest) {
        exit_code = run_prefs_sync_selftest(&app);
    } else {
        gtk_widget_show_all(app.window);
        /* Leave keyboard focus off the tab chips so Space cannot switch pages.
         * Do not grab the toplevel: that would keep IBus from focusing the sandbox. */
        gtk_window_set_focus(GTK_WINDOW(app.window), NULL);
        if (app.error_banner && (!gtk_label_get_text(GTK_LABEL(app.error)) || !gtk_label_get_text(GTK_LABEL(app.error))[0])) {
            gtk_widget_hide(app.error_banner);
        }
        refresh_sandbox_apply_bar(&app);
        refresh_snips(&app);
        refresh_assoc_controls(&app);
        select_phonetic_subtab(&app, app.phonetic_subtab);
        refresh_alpha_toggle_state(&app);
        refresh_shortcut_collision_hint(&app);
        refresh_canto_tone_hint(&app);
        refresh_trans_bar_sensitivity(&app);
        if (open_tab) {
            gtk_notebook_set_current_page(GTK_NOTEBOOK(app.notebook), tab_index_for_name(open_tab));
        }
        on_notebook_switch(GTK_NOTEBOOK(app.notebook), NULL, (guint)gtk_notebook_get_current_page(GTK_NOTEBOOK(app.notebook)), &app);
        g_idle_add(reveal_pref_lists, &app);
        if (check_update) {
            on_check_update(NULL, &app);
        }
        sync_generic_stroke_visibility(&app);
        gtk_main();
    }
    kk_ui_unwatch_system_theme(on_prefs_system_theme_changed, &app);
    if (app.applied_timer_id) {
        g_source_remove(app.applied_timer_id);
        app.applied_timer_id = 0;
    }
    free(app.custom_assoc_text);
    free(app.custom_en_text);
    snip_clear_all(&app);
    free(app.mods);
    free(app.mod_checks);
    free(app.generic_ids);
    free(app.generic_names);
    free(app.generic_builtin);
    free(g_generic_drafts);
    g_generic_drafts = NULL;
    if (app.plist_poll_id) {
        g_source_remove(app.plist_poll_id);
        app.plist_poll_id = 0;
    }
    if (app.plist_monitor) {
        g_object_unref(app.plist_monitor);
        app.plist_monitor = NULL;
    }
    kk_linux_session_close(&app.sess);
    return exit_code;
}
