/* KeyKey for Ubuntu — shared Linux frontend helpers. MIT License. */
#ifndef KEYKEY_LINUX_H
#define KEYKEY_LINUX_H

#include "keykey_engine_ffi.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int handled;
    int state_changed;
    int beep;
    char *committed_text;
    char *composing_text;
    uint32_t cursor_index_utf16;
    uint32_t *highlight_starts;
    uint32_t *highlight_lengths;
    uint32_t highlight_count;
    int candidate_visible;
    int candidate_horizontal;
    uint32_t highlighted_candidate_index;
    uint32_t current_page;
    uint32_t page_count;
    uint32_t candidates_per_page;
    char **candidates;
    uint32_t candidate_count;
    char *selection_keys;
    char *tool_tip_text;
    char *candidate_header;
    char **candidate_annotations;
    uint32_t candidate_annotation_count;
    int candidate_in_control;
    uint32_t reading_start_utf16;
    uint32_t reading_length_utf16;
    int open_symbol_window;
    int open_punctuation_keyboard;
    char *status_toast;
} KkSnapshot;

typedef struct {
    char identifier[128];
    char localized_name[128];
    int suppressed;
} KkImInfo;

typedef struct {
    char key[160];         /* "" for Off, or canonical "ReverseLookup-..." */
    char menu_label[180];  /* Concise submenu label for Gear Menu & IBus Top-Bar */
    char prefs_label[180]; /* Full combo label for Preferences */
} KkReverseLookupOption;

typedef struct {
    int horizontal_candidate_panel;
    char theme_mode[32];
    int candidate_font_size;
    int show_notify_window;
    int ignore_shift_toggle;
    int commit_raw_ascii_on_shift_toggle;
    int toggle_full_width_with_shift_space;
    int caps_lock_alphanumeric;
    char initial_input_mode[32];
    char chinese_converter_toggle_key[8];
    char ui_language[16];
    int toggle_im_with_ctrl_backslash;
    char repeat_last_commit_text_key[8];
    char one_key_trigger[8];
    int play_sound_on_typing_error;
    int show_floating_bar;
    int floating_bar_mini_mode;
    int floating_bar_pos_x;
    int floating_bar_pos_y;
    int transparent_status_bar;
    int use_floating_input_buffer;
    int keyboard_follow_cursor;
    char highlight_color[16];
    char background_color[16];
    char text_color[16];
    int last_symbol_table_page;
} KkAppearance;

typedef struct {
    char name[128];
    int is_button_list;
    char **items;
    char **labels;
    uint32_t count;
} KkSymbolCategory;

typedef struct {
    KkRuntime *runtime;
    KkSession *session;
    char data_dir[4096];
    char user_dir[4096];
    int alphanumeric;
    int full_width;
    int shift_down;
    int shift_used;
    int64_t shift_down_us;
    int lshift_held;
    int rshift_held;
    int shift_used_during_hold;
    int caps_lock_on;
    int keycode_evdev;
    char runtime_error[512];
    char reload_gen[160];
} KkLinuxSession;

void kk_snapshot_init(KkSnapshot *snap);
void kk_snapshot_free(KkSnapshot *snap);
int  kk_snapshot_decode(KkBytes bytes, KkSnapshot *out);

char *kk_bytes_to_cstr(KkBytes bytes);

int  kk_resolve_data_dir(char *out, size_t out_len);
int  kk_resolve_user_dir(char *out, size_t out_len);
int  kk_linux_sync_parent_dir(const char *target_path);
int  kk_linux_write_atomic(const char *target_path, const void *bytes, size_t len, int require_non_empty);
int  kk_linux_any_session_busy(void);

int  kk_linux_session_open(KkLinuxSession *sess, const char *data_dir, const char *user_dir);
void kk_linux_session_close(KkLinuxSession *sess);

/* Translate an X11/IBus/GDK key event into a KeyKey snapshot. */
void kk_linux_handle_key(KkLinuxSession *sess,
                         uint32_t keyval,
                         uint32_t state,
                         int is_release,
                         KkSnapshot *out);
void kk_linux_handle_key_ex(KkLinuxSession *sess,
                            uint32_t keyval,
                            uint32_t keycode,
                            uint32_t state,
                            int is_release,
                            KkSnapshot *out);

int  kk_linux_available_ims(KkLinuxSession *sess, KkImInfo *out, int max_out);
int  kk_linux_list_ims(KkLinuxSession *sess, KkImInfo *out, int max_out, int include_suppressed);
int  kk_linux_list_ims_all(KkLinuxSession *sess, int include_suppressed, KkImInfo **out);
void kk_linux_ims_free(KkImInfo *ims);
void kk_linux_normalize_ui_lang(const char *raw, char *out, size_t out_len);
const char *kk_linux_pick_ui_lang(const char *lang, const char *hk, const char *cn, const char *en);
void kk_linux_boot_ui_language(const char *user_dir, char *out, size_t out_len);
void kk_linux_localize_im_name(const char *identifier, const char *fallback, const char *ui_lang,
                               char *out, size_t out_len);
void kk_linux_prefs_im_name(KkLinuxSession *sess, const char *identifier, const char *fallback,
                            const char *ui_lang, char *out, size_t out_len);
int  kk_linux_is_builtin_generic_module(const char *module_id);
int  kk_linux_custom_cin_localized_name(KkLinuxSession *sess, const char *identifier, const char *ui_lang,
                                        char *out, size_t out_len);
void kk_linux_im_badge(const char *identifier, const char *localized_name, char *out, size_t out_len);
int  kk_linux_set_primary_im(KkLinuxSession *sess, const char *identifier);
void kk_linux_select_im(KkLinuxSession *sess, const char *identifier, KkSnapshot *out);
char *kk_linux_primary_im_localized(KkLinuxSession *sess);
int  kk_linux_cycle_im(KkLinuxSession *sess);
void kk_linux_cycle_im_toast(KkLinuxSession *sess, KkSnapshot *out);
char *kk_linux_decode_traditional_text(const unsigned char *bytes, size_t n, char *err, size_t err_len);
int  kk_linux_import_cin(KkLinuxSession *sess, const char *path, char *err, size_t err_len);
int  kk_linux_remove_cin(KkLinuxSession *sess, const char *identifier, char *err, size_t err_len);
void kk_linux_seed_generic_doc(KkLinuxSession *sess, KkPlist *doc, const char *module_id);
int  kk_linux_seed_generic_plist(KkLinuxSession *sess, const char *module_id, int write_if_changed);

void kk_linux_detect_system_locale(char *out, size_t out_len);
int  kk_linux_get_appearance(KkLinuxSession *sess, KkAppearance *out);
void kk_linux_reload(KkLinuxSession *sess);
void kk_linux_signal_config_reload(const char *user_dir);
int  kk_linux_check_config_reload(KkLinuxSession *sess, int now);
void kk_linux_snapshot(KkLinuxSession *sess, int handled, KkSnapshot *out);
int  kk_linux_dismiss_associated(KkLinuxSession *sess, KkSnapshot *out);
void kk_linux_select_candidate(KkLinuxSession *sess, uint32_t page_local_idx, KkSnapshot *out);
void kk_linux_change_page(KkLinuxSession *sess, int next_page, KkSnapshot *out);
void kk_linux_commit_text(KkLinuxSession *sess, const char *text, KkSnapshot *out);
void kk_linux_repeat_last(KkLinuxSession *sess, KkSnapshot *out);
int  kk_linux_toggle_sc(KkLinuxSession *sess);
void kk_linux_toggle_sc_toast(KkLinuxSession *sess, KkSnapshot *out);
int  kk_linux_is_sc(KkLinuxSession *sess);
void kk_linux_reset_shift_hold(KkLinuxSession *sess);
int  kk_linux_is_caps_lock_upper(const KkLinuxSession *sess, const KkAppearance *appearance);
void kk_linux_click_alpha_indicator(KkLinuxSession *sess, int hw_caps_on, KkSnapshot *out);
void kk_linux_toggle_alphanumeric(KkLinuxSession *sess, KkSnapshot *out);
void kk_linux_toggle_full_width(KkLinuxSession *sess);
void kk_linux_toggle_full_width_toast(KkLinuxSession *sess, KkSnapshot *out);
void kk_linux_on_global_click(KkLinuxSession *sess, KkSnapshot *out);
void kk_linux_focus_out(KkLinuxSession *sess, KkSnapshot *out);
char *kk_linux_residue_text(KkLinuxSession *sess);
void kk_linux_share_input_mode(KkLinuxSession *sess);
void kk_linux_adopt_shared_input_mode(KkLinuxSession *sess);
void kk_linux_commit_composition(KkLinuxSession *sess, KkSnapshot *out);
int  kk_linux_parse_candidate_color(const char *raw, unsigned *r, unsigned *g, unsigned *b);
void kk_linux_normalize_candidate_color(const char *raw, char *out, size_t out_len);
char *kk_linux_alloc_fullwidth_ascii(const char *in);
uint32_t kk_linux_utf16_to_chars(const char *utf8, uint32_t utf16_off);

int  kk_linux_symbol_categories(KkLinuxSession *sess, KkSymbolCategory **out, int *count);
void kk_linux_symbol_categories_free(KkSymbolCategory *cats, int count);

void kk_linux_plist_path(KkLinuxSession *sess, const char *suffix, char *out, size_t out_len);
KkPlist *kk_linux_plist_open(KkLinuxSession *sess, const char *suffix);
char *kk_linux_plist_get(KkPlist *plist, const char *key, const char *fallback);
int  kk_linux_plist_has(KkPlist *plist, const char *key);
char *kk_linux_plist_get_keep_empty(KkPlist *plist, const char *key, const char *fallback);
int  kk_linux_plist_get_bool(KkPlist *plist, const char *key, int fallback);
int  kk_linux_plist_keyboard_follow_cursor(KkPlist *plist);
int  kk_linux_plist_get_int(KkPlist *plist, const char *key, int fallback);
void kk_linux_plist_set(KkPlist *plist, const char *key, const char *value);
void kk_linux_plist_set_bool(KkPlist *plist, const char *key, int value);
int  kk_linux_plist_get_array(KkPlist *plist, const char *key, char ***out, int *count);
void kk_linux_plist_set_array(KkPlist *plist, const char *key, char **vals, int count);
void kk_linux_plist_remove(KkPlist *plist, const char *key);
int  kk_linux_plist_write(KkPlist *plist);
void kk_linux_plist_close(KkPlist *plist);
void kk_linux_string_list_free(char **vals, int count);

void kk_linux_phrase_db_path(KkLinuxSession *sess, char *out, size_t out_len);
int  kk_linux_phrase_count(KkLinuxSession *sess);
int  kk_linux_phrase_row(KkLinuxSession *sess, int index, char **phrase, char **reading);
int  kk_linux_phrase_add(KkLinuxSession *sess, const char *phrase, const char *reading);
void kk_linux_normalize_phrase_add(const char *mode, const char *scheme, const char *raw, char *out, size_t out_len);
void kk_linux_normalize_phrase_update(const char *old_reading, const char *scheme, const char *raw, char *out, size_t out_len);
int  kk_linux_phrase_delete(KkLinuxSession *sess, int index);
int  kk_linux_phrase_delete_phrase(KkLinuxSession *sess, const char *phrase, const char *reading);
int  kk_linux_set_reverse_lookup(KkLinuxSession *sess, const char *identifier);
char *kk_linux_active_reverse_lookup(KkLinuxSession *sess);
int  kk_linux_list_reverse_lookups(KkLinuxSession *sess, const char *ui_lang,
                                   KkReverseLookupOption **out);
void kk_linux_reverse_lookups_free(KkReverseLookupOption *opts);
int  kk_linux_reverse_lookup_matches(const char *active_rev, const char *opt_key);
int  kk_linux_phrase_import(KkLinuxSession *sess, const char *path);
int  kk_linux_phrase_export(KkLinuxSession *sess, const char *path);
char *kk_linux_phrase_reading_for_char(KkLinuxSession *sess, const char *ch);
int  kk_linux_exclusion_count(KkLinuxSession *sess);
int  kk_linux_exclusion_row(KkLinuxSession *sess, int index, char **phrase, char **reading);
int  kk_linux_exclusion_add(KkLinuxSession *sess, const char *phrase, const char *reading);
int  kk_linux_exclusion_remove(KkLinuxSession *sess, const char *phrase, const char *reading);
int  kk_linux_parse_custom_assoc(const unsigned char *bytes, size_t n,
                                 char **normalized, int *heads, int *tails,
                                 char *err, size_t err_len);
int  kk_linux_parse_custom_english(const unsigned char *bytes, size_t n,
                                   char **normalized, int *words, int *cands,
                                   char *err, size_t err_len);

#ifdef __cplusplus
}
#endif

#endif /* KEYKEY_LINUX_H */
