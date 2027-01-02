/* KeyKey GTK chrome for Ubuntu. MIT License. */
#ifndef KEYKEY_UI_H
#define KEYKEY_UI_H

#include "keykey_linux.h"
#include <cairo.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct KkUiHost KkUiHost;

typedef struct {
    void (*cycle_im)(void *user);
    void (*select_im)(void *user, const char *identifier);
    void (*toggle_alpha)(void *user);
    void (*toggle_width)(void *user);
    void (*toggle_simplified)(void *user);
    void (*select_candidate)(void *user, uint32_t page_local_idx);
    void (*change_page)(void *user, int next_page);
    void (*commit_text)(void *user, const char *text);
    void (*commit_composition)(void *user);
    void (*hold_preedit)(void *user, int hold);
    void (*open_prefs)(void *user);
    void (*open_pad)(void *user);
    void (*state_changed)(void *user);
    void *user;
} KkUiCallbacks;

KkUiHost *kk_ui_create(KkLinuxSession *sess, const KkUiCallbacks *cb);
void kk_ui_destroy(KkUiHost *ui);
void kk_ui_refresh_appearance(KkUiHost *ui);
void kk_ui_apply_snapshot(KkUiHost *ui, const KkSnapshot *snap);
void kk_ui_set_caret(KkUiHost *ui, int x, int y, int w, int h);
void kk_ui_set_focused(KkUiHost *ui, int focused);
int  kk_ui_is_focused(const KkUiHost *ui);
int  kk_ui_hw_caps_lock_on(void);
void kk_ui_set_im_active(KkUiHost *ui, int active);
void kk_ui_set_bar_visible(KkUiHost *ui, int visible);
void kk_ui_hide_transient(KkUiHost *ui);
void kk_ui_hide_all(KkUiHost *ui);
void kk_ui_show_reading_cover(KkUiHost *ui, const char *reading);
void kk_ui_hide_reading_cover(KkUiHost *ui);
void kk_ui_dismiss_tooltip(KkUiHost *ui);
void kk_ui_toggle_symbols(KkUiHost *ui);
void kk_ui_toggle_punctuation(KkUiHost *ui);
void kk_ui_toast(KkUiHost *ui, const char *text);
int  kk_ui_symbols_visible(KkUiHost *ui);
int  kk_ui_punctuation_visible(KkUiHost *ui);
int  kk_ui_gear_menu_open(KkUiHost *ui);
int  kk_ui_handle_symbol_key(KkUiHost *ui, uint32_t keyval, uint32_t state);
int  kk_ui_dismiss_symbols_on_escape(KkUiHost *ui, uint32_t keyval);
const char *kk_ui_punctuation_for_key(KkUiHost *ui, uint32_t keyval);
typedef void (*KkUiThemeChangedFn)(void *user);
int  kk_ui_system_prefers_dark(void);
int  kk_ui_gtk_chrome_is_dark(void);
void kk_ui_sync_gtk_dark_theme(int prefer_dark);
void kk_ui_watch_system_theme(KkUiThemeChangedFn cb, void *user);
void kk_ui_unwatch_system_theme(KkUiThemeChangedFn cb, void *user);
void kk_draw_keycap_emblem(cairo_t *cr, double x, double y, double size);
void kk_draw_appearance_preview(cairo_t *cr, const KkAppearance *appearance, int width, int height);
void kk_ui_highlight_rgb(const KkAppearance *appearance, unsigned *r, unsigned *g, unsigned *b);
/* Roles: "highlight", "highlight_fg", "live", "annotation", "background", "text". */
void kk_ui_palette_rgb(const KkAppearance *appearance, const char *role, unsigned *r, unsigned *g, unsigned *b);
int  kk_ui_candidate_annotation_font(int font);
void kk_ui_format_candidate_annotation(const char *raw, int horizontal, char *out, size_t out_len);

#ifdef __cplusplus
}
#endif

#endif /* KEYKEY_UI_H */
