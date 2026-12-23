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
    int open_symbol_window;
    int open_punctuation_keyboard;
} KkSnapshot;

typedef struct {
    char identifier[128];
    char localized_name[128];
    int suppressed;
} KkImInfo;

typedef struct {
    KkRuntime *runtime;
    KkSession *session;
    char data_dir[4096];
    char user_dir[4096];
    int alphanumeric;
    int full_width;
} KkLinuxSession;

void kk_snapshot_init(KkSnapshot *snap);
void kk_snapshot_free(KkSnapshot *snap);
int  kk_snapshot_decode(KkBytes bytes, KkSnapshot *out);

char *kk_bytes_to_cstr(KkBytes bytes);

int  kk_resolve_data_dir(char *out, size_t out_len);
int  kk_resolve_user_dir(char *out, size_t out_len);

int  kk_linux_session_open(KkLinuxSession *sess, const char *data_dir, const char *user_dir);
void kk_linux_session_close(KkLinuxSession *sess);

/* Translate an X11/IBus/GDK key event into a KeyKey snapshot. */
void kk_linux_handle_key(KkLinuxSession *sess,
                         uint32_t keyval,
                         uint32_t state,
                         int is_release,
                         KkSnapshot *out);

int  kk_linux_available_ims(KkLinuxSession *sess, KkImInfo *out, int max_out);
int  kk_linux_set_primary_im(KkLinuxSession *sess, const char *identifier);
char *kk_linux_primary_im_localized(KkLinuxSession *sess);
int  kk_linux_cycle_im(KkLinuxSession *sess);
int  kk_linux_import_cin(KkLinuxSession *sess, const char *path, char *err, size_t err_len);

#ifdef __cplusplus
}
#endif

#endif /* KEYKEY_LINUX_H */
