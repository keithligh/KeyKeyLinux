/* KeyKey IBus engine for Ubuntu. Offline; talks only to the local IBus daemon. */
#include "keykey_linux.h"
#include "keykey_ui.h"

#include <gtk/gtk.h>
#include <ibus.h>
#include <stdlib.h>
#include <string.h>

#define KEYKEY_TYPE_ENGINE (keykey_engine_get_type())

typedef struct _KeyKeyEngine {
    IBusEngine parent;
    KkLinuxSession sess;
    KkUiHost *ui;
    GFileMonitor *reload_monitor;
    int ready;
    int secure;
} KeyKeyEngine;

typedef struct _KeyKeyEngineClass {
    IBusEngineClass parent;
} KeyKeyEngineClass;

G_DEFINE_TYPE(KeyKeyEngine, keykey_engine, IBUS_TYPE_ENGINE)

static IBusBus *g_bus = NULL;
static KeyKeyEngine *g_active = NULL;

static void apply_snapshot(KeyKeyEngine *engine, KkSnapshot *snap) {
    IBusEngine *ibus = IBUS_ENGINE(engine);
    KkAppearance appearance;
    kk_linux_get_appearance(&engine->sess, &appearance);

    if (snap->committed_text && snap->committed_text[0]) {
        IBusText *text = ibus_text_new_from_string(snap->committed_text);
        ibus_engine_commit_text(ibus, text);
    }

    if (!appearance.use_floating_input_buffer && snap->composing_text && snap->composing_text[0]) {
        guint len = (guint)g_utf8_strlen(snap->composing_text, -1);
        IBusText *preedit = ibus_text_new_from_string(snap->composing_text);
        ibus_text_append_attribute(preedit, IBUS_ATTR_TYPE_UNDERLINE, IBUS_ATTR_UNDERLINE_SINGLE, 0, len);
        unsigned hr = 0, hg = 0, hb = 0;
        kk_ui_highlight_rgb(&appearance, &hr, &hg, &hb);
        guint hi_rgb = (hr << 16) | (hg << 8) | hb;
        for (uint32_t i = 0; i < snap->highlight_count; i++) {
            guint start = kk_linux_utf16_to_chars(snap->composing_text, snap->highlight_starts[i]);
            guint end = kk_linux_utf16_to_chars(snap->composing_text, snap->highlight_starts[i] + snap->highlight_lengths[i]);
            if (end > len) end = len;
            if (start < end) {
                ibus_text_append_attribute(preedit, IBUS_ATTR_TYPE_UNDERLINE, IBUS_ATTR_UNDERLINE_DOUBLE, start, end);
                ibus_text_append_attribute(preedit, IBUS_ATTR_TYPE_BACKGROUND, hi_rgb, start, end);
                ibus_text_append_attribute(preedit, IBUS_ATTR_TYPE_FOREGROUND, 0xffffff, start, end);
            }
        }
        if (snap->reading_length_utf16 > 0) {
            guint start = kk_linux_utf16_to_chars(snap->composing_text, snap->reading_start_utf16);
            guint end = kk_linux_utf16_to_chars(snap->composing_text, snap->reading_start_utf16 + snap->reading_length_utf16);
            if (end > len) end = len;
            if (start < end) {
                ibus_text_append_attribute(preedit, IBUS_ATTR_TYPE_UNDERLINE, IBUS_ATTR_UNDERLINE_DOUBLE, start, end);
            }
        }
        guint cursor = kk_linux_utf16_to_chars(snap->composing_text, snap->cursor_index_utf16);
        if (cursor > len) cursor = len;
        ibus_engine_update_preedit_text(ibus, preedit, cursor, TRUE);
    } else {
        ibus_engine_hide_preedit_text(ibus);
    }

    /* KeyKey draws its own candidate panel. Hide the generic IBus lookup table. */
    ibus_engine_hide_lookup_table(ibus);
    ibus_engine_hide_auxiliary_text(ibus);

    if (engine->ui) {
        kk_ui_set_caret(engine->ui, ibus->cursor_area.x, ibus->cursor_area.y,
                        ibus->cursor_area.width, ibus->cursor_area.height);
        kk_ui_apply_snapshot(engine->ui, snap);
    }
}

static void ui_cycle(void *user) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_cycle_im_toast(&engine->sess, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}
static void ui_select_im(void *user, const char *identifier) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_select_im(&engine->sess, identifier, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}
static void ui_alpha(void *user) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_toggle_alphanumeric(&engine->sess, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}
static void ui_width(void *user) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_toggle_full_width_toast(&engine->sess, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}
static void ui_simp(void *user) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_toggle_sc_toast(&engine->sess, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}
static void ui_select(void *user, uint32_t idx) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_select_candidate(&engine->sess, idx, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}
static void ui_page(void *user, int next) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_change_page(&engine->sess, next, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}
static void ui_commit(void *user, const char *text) {
    KeyKeyEngine *engine = (KeyKeyEngine *)user;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_commit_text(&engine->sess, text, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}
static void ui_prefs(void *user) {
    (void)user;
    g_spawn_command_line_async("keykey-preferences", NULL);
}
static void ui_pad(void *user) {
    (void)user;
    g_spawn_command_line_async("keykey-pad", NULL);
}

static void ensure_ui(KeyKeyEngine *engine) {
    if (engine->ui || !engine->ready) {
        return;
    }
    if (!gtk_init_check(NULL, NULL)) {
        return;
    }
    KkUiCallbacks cb = {
        .cycle_im = ui_cycle,
        .select_im = ui_select_im,
        .toggle_alpha = ui_alpha,
        .toggle_width = ui_width,
        .toggle_simplified = ui_simp,
        .select_candidate = ui_select,
        .change_page = ui_page,
        .commit_text = ui_commit,
        .open_prefs = ui_prefs,
        .open_pad = ui_pad,
        .user = engine
    };
    engine->ui = kk_ui_create(&engine->sess, &cb);
}

static gboolean keykey_engine_process_key_event(IBusEngine *ibus, guint keyval, guint keycode, guint state) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        return FALSE;
    }
    if (engine->secure) {
        return FALSE;
    }
    ensure_ui(engine);
    int is_release = (state & IBUS_RELEASE_MASK) ? 1 : 0;
    int pure_mod = keyval == IBUS_KEY_Shift_L || keyval == IBUS_KEY_Shift_R ||
                   keyval == IBUS_KEY_Control_L || keyval == IBUS_KEY_Control_R ||
                   keyval == IBUS_KEY_Alt_L || keyval == IBUS_KEY_Alt_R ||
                   keyval == IBUS_KEY_Super_L || keyval == IBUS_KEY_Super_R ||
                   keyval == IBUS_KEY_Caps_Lock;
    if (!is_release && engine->ui && !pure_mod) {
        kk_ui_dismiss_tooltip(engine->ui);
    }
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_handle_key_ex(&engine->sess, keyval, keycode, state, is_release, &snap);
    if (pure_mod && snap.handled && engine->ui) {
        kk_ui_dismiss_tooltip(engine->ui);
    }
    if (snap.handled || snap.state_changed ||
        (snap.committed_text && snap.committed_text[0]) ||
        (snap.tool_tip_text && snap.tool_tip_text[0]) ||
        (snap.status_toast && snap.status_toast[0]) ||
        snap.beep || snap.open_symbol_window || snap.open_punctuation_keyboard) {
        apply_snapshot(engine, &snap);
    }
    int handled = snap.handled;
    kk_snapshot_free(&snap);
    return handled ? TRUE : FALSE;
}

static void keykey_engine_enable(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (engine->ready) {
        ensure_ui(engine);
        if (engine->ui) {
            kk_ui_refresh_appearance(engine->ui);
            kk_ui_set_im_active(engine->ui, 1);
        }
    }
}

static void keykey_engine_disable(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (engine->ready) {
        KkSnapshot snap;
        kk_snapshot_init(&snap);
        kk_linux_commit_composition(&engine->sess, &snap);
        if (snap.committed_text && snap.committed_text[0]) {
            ibus_engine_commit_text(ibus, ibus_text_new_from_string(snap.committed_text));
        }
        kk_snapshot_free(&snap);
        kk_linux_share_input_mode(&engine->sess);
        /* KeyKeyMac deactivateServer flushes learned phrases when the IM deactivates. */
        kk_session_deactivate(engine->sess.session, engine->sess.runtime);
        ibus_engine_hide_preedit_text(ibus);
        ibus_engine_hide_lookup_table(ibus);
        if (engine->ui) {
            kk_ui_set_im_active(engine->ui, 0);
        }
    }
}

static void keykey_engine_focus_in(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (engine->ready) {
        kk_linux_check_config_reload(&engine->sess, 0);
        kk_linux_adopt_shared_input_mode(&engine->sess);
        kk_session_activate(engine->sess.session, engine->sess.runtime);
        ensure_ui(engine);
        g_active = engine;
        if (engine->ui) {
            kk_ui_refresh_appearance(engine->ui);
            kk_ui_set_im_active(engine->ui, 1);
            kk_ui_set_focused(engine->ui, 1);
        }
    }
    IBUS_ENGINE_CLASS(keykey_engine_parent_class)->focus_in(ibus);
}

static void keykey_engine_focus_out(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (engine->ready) {
        KkSnapshot snap;
        kk_snapshot_init(&snap);
        kk_linux_focus_out(&engine->sess, &snap);
        if (snap.committed_text && snap.committed_text[0]) {
            ibus_engine_commit_text(ibus, ibus_text_new_from_string(snap.committed_text));
        }
        kk_snapshot_free(&snap);
        ibus_engine_hide_preedit_text(ibus);
        ibus_engine_hide_lookup_table(ibus);
        if (engine->ui) {
            kk_ui_set_focused(engine->ui, 0);
            kk_ui_refresh_appearance(engine->ui);
        }
        if (g_active == engine) {
            g_active = NULL;
        }
    }
    IBUS_ENGINE_CLASS(keykey_engine_parent_class)->focus_out(ibus);
}

static void keykey_engine_reset(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (engine->ready) {
        KkSnapshot snap;
        kk_snapshot_init(&snap);
        kk_linux_commit_composition(&engine->sess, &snap);
        if (snap.committed_text && snap.committed_text[0]) {
            ibus_engine_commit_text(ibus, ibus_text_new_from_string(snap.committed_text));
        }
        kk_snapshot_free(&snap);
        ibus_engine_hide_preedit_text(ibus);
        ibus_engine_hide_lookup_table(ibus);
        if (engine->ui) {
            kk_ui_hide_transient(engine->ui);
        }
    }
}

static void keykey_engine_candidate_clicked(IBusEngine *ibus, guint index, guint button, guint state) {
    (void)button;
    (void)state;
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        return;
    }
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_select_candidate(&engine->sess, index, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}

static void keykey_engine_page_down(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        return;
    }
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_change_page(&engine->sess, 1, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}

static void keykey_engine_page_up(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        return;
    }
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_change_page(&engine->sess, 0, &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}

static void on_reload_marker(GFileMonitor *monitor, GFile *file, GFile *other,
                             GFileMonitorEvent event, gpointer data) {
    (void)monitor;
    (void)file;
    (void)other;
    (void)event;
    KeyKeyEngine *engine = (KeyKeyEngine *)data;
    if (!engine->ready) return;
    kk_linux_check_config_reload(&engine->sess, 1);
    if (engine->ui) kk_ui_refresh_appearance(engine->ui);
    if (engine->sess.session &&
        (kk_session_is_composing(engine->sess.session) ||
         kk_session_is_candidate_visible(engine->sess.session))) {
        KkSnapshot snap;
        kk_snapshot_init(&snap);
        kk_linux_snapshot(&engine->sess, 1, &snap);
        apply_snapshot(engine, &snap);
        kk_snapshot_free(&snap);
    }
}

static void keykey_engine_init(KeyKeyEngine *engine) {
    engine->ready = kk_linux_session_open(&engine->sess, NULL, NULL) == 0;
    engine->ui = NULL;
    engine->reload_monitor = NULL;
    if (engine->ready) {
        char path[4200];
        snprintf(path, sizeof(path), "%s/.keykey_reload_gen", engine->sess.user_dir);
        GFile *file = g_file_new_for_path(path);
        engine->reload_monitor = g_file_monitor_file(file, G_FILE_MONITOR_NONE, NULL, NULL);
        g_object_unref(file);
        if (engine->reload_monitor) {
            g_signal_connect(engine->reload_monitor, "changed", G_CALLBACK(on_reload_marker), engine);
        }
    }
}

static void keykey_engine_finalize(GObject *object) {
    KeyKeyEngine *engine = (KeyKeyEngine *)object;
    if (engine->ui) {
        kk_ui_destroy(engine->ui);
        engine->ui = NULL;
    }
    if (engine->reload_monitor) {
        g_file_monitor_cancel(engine->reload_monitor);
        g_object_unref(engine->reload_monitor);
        engine->reload_monitor = NULL;
    }
    if (engine->ready) {
        kk_linux_session_close(&engine->sess);
        engine->ready = 0;
    }
    G_OBJECT_CLASS(keykey_engine_parent_class)->finalize(object);
}

static void keykey_engine_set_content_type(IBusEngine *ibus, guint purpose, guint hints) {
    (void)hints;
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    engine->secure = (purpose == IBUS_INPUT_PURPOSE_PASSWORD || purpose == IBUS_INPUT_PURPOSE_PIN);
    if (engine->secure && engine->ui) {
        kk_ui_hide_transient(engine->ui);
        kk_ui_set_focused(engine->ui, 0);
    }
}

static void keykey_engine_class_init(KeyKeyEngineClass *klass) {
    IBusEngineClass *engine_class = IBUS_ENGINE_CLASS(klass);
    GObjectClass *object_class = G_OBJECT_CLASS(klass);
    engine_class->process_key_event = keykey_engine_process_key_event;
    engine_class->enable = keykey_engine_enable;
    engine_class->disable = keykey_engine_disable;
    engine_class->focus_in = keykey_engine_focus_in;
    engine_class->focus_out = keykey_engine_focus_out;
    engine_class->reset = keykey_engine_reset;
    engine_class->candidate_clicked = keykey_engine_candidate_clicked;
    engine_class->page_up = keykey_engine_page_up;
    engine_class->page_down = keykey_engine_page_down;
    engine_class->set_content_type = keykey_engine_set_content_type;
    object_class->finalize = keykey_engine_finalize;
}

static void start_ibus(void) {
    ibus_init();
    gtk_init_check(NULL, NULL);
    g_bus = ibus_bus_new();
    if (!ibus_bus_is_connected(g_bus)) {
        g_printerr("KeyKey: cannot connect to IBus daemon\n");
        exit(1);
    }
    IBusFactory *factory = ibus_factory_new(ibus_bus_get_connection(g_bus));
    ibus_factory_add_engine(factory, "keykey", KEYKEY_TYPE_ENGINE);
    ibus_bus_request_name(g_bus, "org.freedesktop.IBus.KeyKey", 0);
    ibus_main();
}

int main(int argc, char **argv) {
    int ibus_mode = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--ibus")) {
            ibus_mode = 1;
        }
    }
    if (!ibus_mode) {
        g_printerr("ibus-engine-keykey is started by IBus. Use --ibus.\n");
        return 1;
    }
    start_ibus();
    return 0;
}
