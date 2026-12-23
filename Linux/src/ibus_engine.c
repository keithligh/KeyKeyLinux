/* KeyKey IBus engine for Ubuntu. Offline; talks only to the local IBus daemon. */
#include "keykey_linux.h"

#include <ibus.h>
#include <string.h>

#define KEYKEY_TYPE_ENGINE (keykey_engine_get_type())

typedef struct _KeyKeyEngine {
    IBusEngine parent;
    KkLinuxSession sess;
    int ready;
} KeyKeyEngine;

typedef struct _KeyKeyEngineClass {
    IBusEngineClass parent;
} KeyKeyEngineClass;

G_DEFINE_TYPE(KeyKeyEngine, keykey_engine, IBUS_TYPE_ENGINE)

static IBusBus *g_bus = NULL;

static void apply_snapshot(KeyKeyEngine *engine, KkSnapshot *snap) {
    IBusEngine *ibus = IBUS_ENGINE(engine);
    if (snap->committed_text && snap->committed_text[0]) {
        IBusText *text = ibus_text_new_from_string(snap->committed_text);
        ibus_engine_commit_text(ibus, text);
    }

    if (snap->composing_text && snap->composing_text[0]) {
        IBusText *preedit = ibus_text_new_from_string(snap->composing_text);
        ibus_text_append_attribute(preedit, IBUS_ATTR_TYPE_UNDERLINE, IBUS_ATTR_UNDERLINE_SINGLE, 0,
                                   (guint)g_utf8_strlen(snap->composing_text, -1));
        ibus_engine_update_preedit_text(ibus, preedit, (guint)g_utf8_strlen(snap->composing_text, -1), TRUE);
    } else {
        ibus_engine_hide_preedit_text(ibus);
    }

    if (snap->candidate_visible && snap->candidate_count > 0) {
        guint page_size = snap->candidates_per_page ? snap->candidates_per_page : 10;
        if (page_size > 16) {
            page_size = 16;
        }
        IBusLookupTable *table = ibus_lookup_table_new(page_size, snap->highlighted_candidate_index, TRUE, TRUE);
        for (uint32_t i = 0; i < snap->candidate_count; i++) {
            ibus_lookup_table_append_candidate(table, ibus_text_new_from_string(snap->candidates[i]));
        }
        ibus_engine_update_lookup_table(ibus, table, TRUE);
        ibus_engine_show_lookup_table(ibus);
    } else {
        ibus_engine_hide_lookup_table(ibus);
    }

    if (snap->tool_tip_text && snap->tool_tip_text[0]) {
        ibus_engine_update_auxiliary_text(ibus, ibus_text_new_from_string(snap->tool_tip_text), TRUE);
    } else {
        ibus_engine_hide_auxiliary_text(ibus);
    }
}

static gboolean keykey_engine_process_key_event(IBusEngine *ibus, guint keyval, guint keycode, guint state) {
    (void)keycode;
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        return FALSE;
    }
    int is_release = (state & IBUS_RELEASE_MASK) ? 1 : 0;
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    kk_linux_handle_key(&engine->sess, keyval, state, is_release, &snap);
    if (snap.handled) {
        apply_snapshot(engine, &snap);
    }
    int handled = snap.handled;
    kk_snapshot_free(&snap);
    return handled ? TRUE : FALSE;
}

static void keykey_engine_focus_in(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (engine->ready) {
        kk_runtime_check_reload(engine->sess.runtime, 0, 0);
        kk_session_activate(engine->sess.session, engine->sess.runtime);
    }
    IBUS_ENGINE_CLASS(keykey_engine_parent_class)->focus_in(ibus);
}

static void keykey_engine_focus_out(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (engine->ready) {
        if (kk_session_is_composing(engine->sess.session)) {
            char *residue = kk_bytes_to_cstr(kk_session_residue_text(engine->sess.session, engine->sess.runtime));
            if (residue && residue[0]) {
                ibus_engine_commit_text(ibus, ibus_text_new_from_string(residue));
            }
            free(residue);
        }
        kk_session_deactivate(engine->sess.session, engine->sess.runtime);
        ibus_engine_hide_preedit_text(ibus);
        ibus_engine_hide_lookup_table(ibus);
    }
    IBUS_ENGINE_CLASS(keykey_engine_parent_class)->focus_out(ibus);
}

static void keykey_engine_reset(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (engine->ready) {
        kk_session_clear(engine->sess.session);
        ibus_engine_hide_preedit_text(ibus);
        ibus_engine_hide_lookup_table(ibus);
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
    kk_snapshot_decode(kk_session_select_candidate(engine->sess.session, engine->sess.runtime, index), &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}

static void keykey_engine_page_down(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        return;
    }
    KkSnapshot snap;
    kk_snapshot_decode(kk_session_change_page(engine->sess.session, engine->sess.runtime, 1), &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}

static void keykey_engine_page_up(IBusEngine *ibus) {
    KeyKeyEngine *engine = (KeyKeyEngine *)ibus;
    if (!engine->ready) {
        return;
    }
    KkSnapshot snap;
    kk_snapshot_decode(kk_session_change_page(engine->sess.session, engine->sess.runtime, 0), &snap);
    apply_snapshot(engine, &snap);
    kk_snapshot_free(&snap);
}

static void keykey_engine_init(KeyKeyEngine *engine) {
    engine->ready = kk_linux_session_open(&engine->sess, NULL, NULL) == 0;
}

static void keykey_engine_finalize(GObject *object) {
    KeyKeyEngine *engine = (KeyKeyEngine *)object;
    if (engine->ready) {
        kk_linux_session_close(&engine->sess);
        engine->ready = 0;
    }
    G_OBJECT_CLASS(keykey_engine_parent_class)->finalize(object);
}

static void keykey_engine_class_init(KeyKeyEngineClass *klass) {
    IBusEngineClass *engine_class = IBUS_ENGINE_CLASS(klass);
    GObjectClass *object_class = G_OBJECT_CLASS(klass);
    engine_class->process_key_event = keykey_engine_process_key_event;
    engine_class->focus_in = keykey_engine_focus_in;
    engine_class->focus_out = keykey_engine_focus_out;
    engine_class->reset = keykey_engine_reset;
    engine_class->candidate_clicked = keykey_engine_candidate_clicked;
    engine_class->page_up = keykey_engine_page_up;
    engine_class->page_down = keykey_engine_page_down;
    object_class->finalize = keykey_engine_finalize;
}

static void start_ibus(void) {
    ibus_init();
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
