/* Headless KeyKey CLI for Ubuntu smoke tests and scripting. */
#include "keykey_linux.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void usage(FILE *out) {
    fprintf(out,
            "Usage: keykey-cli [--data-dir DIR] [--user-dir DIR] [--im ID] --keys STRING\n"
            "       keykey-cli --list-ims\n"
            "       keykey-cli --parse-assoc FILE\n"
            "       keykey-cli --parse-english FILE\n"
            "       keykey-cli --parity-selftest\n");
}

int main(int argc, char **argv) {
    const char *data_dir = NULL;
    const char *user_dir = NULL;
    const char *im = NULL;
    const char *keys = NULL;
    const char *assoc_path = NULL;
    const char *english_path = NULL;
    int list_ims = 0;
    int parity_selftest = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--data-dir") && i + 1 < argc) {
            data_dir = argv[++i];
        } else if (!strcmp(argv[i], "--user-dir") && i + 1 < argc) {
            user_dir = argv[++i];
        } else if (!strcmp(argv[i], "--im") && i + 1 < argc) {
            im = argv[++i];
        } else if (!strcmp(argv[i], "--keys") && i + 1 < argc) {
            keys = argv[++i];
        } else if (!strcmp(argv[i], "--list-ims")) {
            list_ims = 1;
        } else if (!strcmp(argv[i], "--parse-assoc") && i + 1 < argc) {
            assoc_path = argv[++i];
        } else if (!strcmp(argv[i], "--parse-english") && i + 1 < argc) {
            english_path = argv[++i];
        } else if (!strcmp(argv[i], "--parity-selftest")) {
            parity_selftest = 1;
        } else if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            usage(stdout);
            return 0;
        } else {
            usage(stderr);
            return 2;
        }
    }

    if (assoc_path) {
        FILE *f = fopen(assoc_path, "rb");
        if (!f) {
            fprintf(stderr, "cannot open %s\n", assoc_path);
            return 1;
        }
        if (fseek(f, 0, SEEK_END) != 0) {
            fclose(f);
            fprintf(stderr, "cannot read %s\n", assoc_path);
            return 1;
        }
        long n = ftell(f);
        if (n < 0 || fseek(f, 0, SEEK_SET) != 0) {
            fclose(f);
            fprintf(stderr, "cannot read %s\n", assoc_path);
            return 1;
        }
        unsigned char *buf = (unsigned char *)malloc(n > 0 ? (size_t)n : 1);
        size_t got = (buf && n > 0) ? fread(buf, 1, (size_t)n, f) : 0;
        fclose(f);
        char *normalized = NULL;
        int heads = 0, tails = 0;
        char err[256] = {0};
        int rc = kk_linux_parse_custom_assoc(buf, got, &normalized, &heads, &tails, err, sizeof(err));
        free(buf);
        if (rc != 0) {
            fprintf(stderr, "%s\n", err);
            return 1;
        }
        printf("heads=%d tails=%d\n%s", heads, tails, normalized);
        free(normalized);
        return 0;
    }

    if (english_path) {
        FILE *f = fopen(english_path, "rb");
        if (!f) {
            fprintf(stderr, "cannot open %s\n", english_path);
            return 1;
        }
        if (fseek(f, 0, SEEK_END) != 0) {
            fclose(f);
            fprintf(stderr, "cannot read %s\n", english_path);
            return 1;
        }
        long n = ftell(f);
        if (n < 0 || fseek(f, 0, SEEK_SET) != 0) {
            fclose(f);
            fprintf(stderr, "cannot read %s\n", english_path);
            return 1;
        }
        unsigned char *buf = (unsigned char *)malloc(n > 0 ? (size_t)n : 1);
        size_t got = (buf && n > 0) ? fread(buf, 1, (size_t)n, f) : 0;
        fclose(f);
        char *normalized = NULL;
        int words = 0, cands = 0;
        char err[256] = {0};
        int rc = kk_linux_parse_custom_english(buf, got, &normalized, &words, &cands, err, sizeof(err));
        free(buf);
        if (rc != 0) {
            fprintf(stderr, "%s\n", err);
            return 1;
        }
        printf("words=%d cands=%d\n%s", words, cands, normalized);
        free(normalized);
        return 0;
    }

    char selftest_user[64] = {0};
    if (parity_selftest && !user_dir) {
        snprintf(selftest_user, sizeof(selftest_user), "/tmp/keykey-parity-XXXXXX");
        if (!mkdtemp(selftest_user)) {
            fprintf(stderr, "parity-selftest: cannot create temp user dir\n");
            return 1;
        }
        user_dir = selftest_user;
    }

    KkLinuxSession sess;
    if (kk_linux_session_open(&sess, data_dir, user_dir) != 0) {
        return 1;
    }
    if (im) {
        kk_linux_set_primary_im(&sess, im);
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
    }

    if (parity_selftest) {
        /* v1.1.3 (Issue #41): Before any shared input mode is seeded, verify preserved
         * InitialInputMode=English does NOT seed alphanumeric=1 when Caps Lock toggle is ON,
         * and DOES seed alphanumeric=1 when Caps Lock toggle is OFF. */
        {
            char caps_dir[] = "/tmp/keykey-v113-caps-XXXXXX";
            if (!mkdtemp(caps_dir)) {
                fprintf(stderr, "parity-selftest: cannot create temp dir for v1.1.3 CapsLock startup check\n");
                kk_linux_session_close(&sess);
                return 1;
            }
            char plist_f[256];
            snprintf(plist_f, sizeof(plist_f), "%s/com.keykeywin.KeyKey.plist", caps_dir);
            int ok = 0;
            KkLinuxSession s_seed;
            if (kk_linux_session_open(&s_seed, data_dir, caps_dir) == 0) {
                KkPlist *pg = kk_linux_plist_open(&s_seed, NULL);
                kk_linux_plist_set(pg, "InitialInputMode", "English");
                kk_linux_plist_set_bool(pg, "EnablesCapsLockAsAlphanumericModeToggle", 1);
                kk_linux_plist_write(pg);
                kk_linux_plist_close(pg);
                kk_linux_session_close(&s_seed);

                KkLinuxSession s_caps;
                if (kk_linux_session_open(&s_caps, data_dir, caps_dir) == 0) {
                    int caps_alpha = s_caps.alphanumeric;
                    KkPlist *pg2 = kk_linux_plist_open(&s_caps, NULL);
                    kk_linux_plist_set_bool(pg2, "EnablesCapsLockAsAlphanumericModeToggle", 0);
                    kk_linux_plist_write(pg2);
                    kk_linux_plist_close(pg2);
                    kk_linux_session_close(&s_caps);

                    KkLinuxSession s_eng;
                    if (kk_linux_session_open(&s_eng, data_dir, caps_dir) == 0) {
                        int eng_alpha = s_eng.alphanumeric;
                        kk_linux_session_close(&s_eng);
                        ok = (caps_alpha == 0 && eng_alpha == 1);
                    }
                }
            }
            unlink(plist_f);
            rmdir(caps_dir);
            if (!ok) {
                fprintf(stderr, "parity-selftest: v1.1.3 InitialInputMode vs CapsLock startup guard failed\n");
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        kk_linux_set_primary_im(&sess, "SmartCantonese");
        KkPlist *g = kk_linux_plist_open(&sess, NULL);
        char *around[1] = { "AssociatedPhrase" };
        kk_linux_plist_set_array(g, "ActivatedAroundFilters", around, 1);
        kk_linux_plist_set_bool(g, "IgnoreShiftAsAlphanumericModeToggleKey", 0);
        kk_linux_plist_set_bool(g, "EnablesCapsLockAsAlphanumericModeToggle", 0);
        kk_linux_plist_write(g);
        kk_linux_plist_close(g);
        kk_linux_reload(&sess);
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);

        KkSnapshot snap;
        kk_snapshot_init(&snap);
        const char *commit_keys = "mgoi1";
        for (const char *p = commit_keys; *p; p++) {
            kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
        }
        if (!snap.candidate_visible) {
            fprintf(stderr, "parity-selftest: associated candidates did not open\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        /* v1.1.2: Verify ToggleFullWidthWithShiftSpace defaults to false in an isolated fresh profile. */
        {
            char fresh_dir[] = "/tmp/keykey-v112-def-XXXXXX";
            if (!mkdtemp(fresh_dir)) {
                fprintf(stderr, "parity-selftest: cannot create isolated temp user dir for default check\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            KkLinuxSession def_sess;
            KkAppearance def_app;
            int open_rc = kk_linux_session_open(&def_sess, data_dir, fresh_dir);
            int app_rc = (open_rc == 0) ? kk_linux_get_appearance(&def_sess, &def_app) : -1;
            if (open_rc == 0) kk_linux_session_close(&def_sess);
            {
                char plist_f[256];
                snprintf(plist_f, sizeof(plist_f), "%s/com.keykeywin.KeyKey.plist", fresh_dir);
                unlink(plist_f);
                rmdir(fresh_dir);
            }
            if (open_rc != 0 || app_rc != 0 || def_app.toggle_full_width_with_shift_space) {
                fprintf(stderr, "parity-selftest: ToggleFullWidthWithShiftSpace should default to false\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        /* Save any pre-existing ToggleFullWidthWithShiftSpace in --user-dir and test default-off cleanly. */
        int had_shift_space_pref = 0;
        int prev_shift_space_pref = 0;
        g = kk_linux_plist_open(&sess, NULL);
        had_shift_space_pref = kk_linux_plist_has(g, "ToggleFullWidthWithShiftSpace");
        if (had_shift_space_pref) {
            prev_shift_space_pref = kk_linux_plist_get_bool(g, "ToggleFullWidthWithShiftSpace", 0);
        }
        kk_linux_plist_set_bool(g, "ToggleFullWidthWithShiftSpace", 0);
        kk_linux_plist_write(g);
        kk_linux_plist_close(g);
        kk_linux_reload(&sess);
        kk_session_clear(sess.session);
        sess.full_width = 0;
        kk_linux_handle_key(&sess, ' ', 1, 0, &snap);
        if (snap.handled || sess.full_width) {
            fprintf(stderr, "parity-selftest: default-off Shift+Space unexpectedly toggled full width\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        /* Default-off Shift+Space while already full-width commits full-width space. */
        sess.full_width = 1;
        kk_linux_handle_key(&sess, ' ', 1, 0, &snap);
        if (!snap.handled || !sess.full_width || !snap.committed_text || strcmp(snap.committed_text, "\xE3\x80\x80") != 0) {
            fprintf(stderr, "parity-selftest: default-off Shift+Space in full-width mode did not commit ideographic space\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        sess.full_width = 0;

        /* Opt into ToggleFullWidthWithShiftSpace=true and verify standalone toggle + rollover guard. */
        g = kk_linux_plist_open(&sess, NULL);
        kk_linux_plist_set_bool(g, "ToggleFullWidthWithShiftSpace", 1);
        kk_linux_plist_write(g);
        kk_linux_plist_close(g);
        kk_linux_reload(&sess);
        kk_session_clear(sess.session);
        for (const char *p = commit_keys; *p; p++) {
            kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
        }
        if (!snap.candidate_visible) {
            fprintf(stderr, "parity-selftest: associated candidates did not reopen before opt-in Shift+Space\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_handle_key(&sess, ' ', 1, 0, &snap);
        if (snap.candidate_visible || !sess.full_width) {
            fprintf(stderr, "parity-selftest: opted-in Shift+Space did not dismiss associated phrases and toggle full width\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        /* Held-Shift rollover ("Shift + I" then "Space" while Shift stays held) must NOT toggle full width. */
        sess.full_width = 0;
        sess.alphanumeric = 0;
        kk_session_clear(sess.session);
        kk_linux_handle_key_ex(&sess, 0xffe1, 50, 0, 0, &snap); /* LShift down */
        kk_linux_handle_key_ex(&sess, 'I', 31, 1, 0, &snap);   /* Shift + I */
        kk_linux_handle_key_ex(&sess, ' ', 65, 1, 0, &snap);   /* Space while Shift still held */
        if (snap.handled || sess.full_width) {
            fprintf(stderr, "parity-selftest: held-Shift rollover (Shift+I then Space) toggled full width\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        /* Full-width rollover Shift+Space still commits ideographic space without toggling off. */
        sess.full_width = 1;
        kk_linux_handle_key_ex(&sess, ' ', 65, 1, 0, &snap);
        if (!snap.handled || !sess.full_width || !snap.committed_text || strcmp(snap.committed_text, "\xE3\x80\x80") != 0) {
            fprintf(stderr, "parity-selftest: full-width held-Shift rollover did not commit ideographic space\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        /* Overlapping LShift + RShift hold preserves shift_used_during_hold and blocks toggle + Shift tap. */
        sess.full_width = 0;
        kk_linux_handle_key_ex(&sess, 0xffe2, 62, 1, 0, &snap); /* RShift down while LShift held */
        kk_linux_handle_key_ex(&sess, 0xffe1, 50, 1, 1, &snap); /* LShift up while RShift still held */
        kk_linux_handle_key_ex(&sess, ' ', 65, 1, 0, &snap);    /* Space under overlapping RShift */
        if (snap.handled || sess.full_width) {
            fprintf(stderr, "parity-selftest: overlapping LShift+RShift rollover toggled full width\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_handle_key_ex(&sess, 0xffe2, 62, 0, 1, &snap); /* RShift up */
        if (sess.alphanumeric) {
            fprintf(stderr, "parity-selftest: overlapping LShift+RShift release triggered bare Shift tap\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        /* Caps Lock uppercase preservation, [ A ] indicator predicate, Shift 2x2 guard, and [ A ] click. */
        {
            KkAppearance cur_app;
            kk_linux_get_appearance(&sess, &cur_app);
            sess.alphanumeric = 0;
            sess.full_width = 0;
            kk_session_clear(sess.session);
            kk_linux_handle_key_ex(&sess, 'A', 38, 1u << 1, 0, &snap); /* ST_LOCK */
            if (!snap.handled || !snap.committed_text || strcmp(snap.committed_text, "A") != 0 ||
                sess.alphanumeric != 0 || !kk_linux_is_caps_lock_upper(&sess, &cur_app)) {
                fprintf(stderr, "parity-selftest: Caps Lock did not commit uppercase A with honest [ A ] state\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            /* Bare Shift tap underneath Caps Lock must NOT flip alphanumeric 0 -> 1. */
            kk_linux_handle_key_ex(&sess, 0xffe1, 50, (1u << 1) | 1u, 0, &snap);
            kk_linux_handle_key_ex(&sess, 0xffe1, 50, (1u << 1), 1, &snap);
            if (sess.alphanumeric != 0) {
                fprintf(stderr, "parity-selftest: bare Shift tap latched alphanumeric 0 -> 1 under Caps Lock\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            /* Bare Shift tap underneath Caps Lock MUST still allow clearing alphanumeric 1 -> 0. */
            sess.alphanumeric = 1;
            kk_linux_handle_key_ex(&sess, 0xffe1, 50, (1u << 1) | 1u, 0, &snap);
            kk_linux_handle_key_ex(&sess, 0xffe1, 50, (1u << 1), 1, &snap);
            if (!snap.handled || sess.alphanumeric != 0) {
                fprintf(stderr, "parity-selftest: bare Shift tap failed to clear alphanumeric 1 -> 0 under Caps Lock\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            /* Clicking [ A ] clears underlying English latch 1 -> 0 without status toast, never flips 0 -> 1, and shows Caps Lock hint. */
            sess.alphanumeric = 1;
            kk_linux_click_alpha_indicator(&sess, 1, &snap);
            if (sess.alphanumeric != 0 || (snap.status_toast && snap.status_toast[0]) ||
                !snap.tool_tip_text || !strstr(snap.tool_tip_text, "Caps Lock")) {
                fprintf(stderr, "parity-selftest: [ A ] click did not clear English latch cleanly with Caps Lock tooltip\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_click_alpha_indicator(&sess, 1, &snap);
            if (sess.alphanumeric != 0 || !snap.tool_tip_text || !strstr(snap.tool_tip_text, "Caps Lock")) {
                fprintf(stderr, "parity-selftest: [ A ] click flipped alphanumeric 0 -> 1 under Caps Lock\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            sess.caps_lock_on = 0;
        }
        sess.full_width = 0;
        sess.alphanumeric = 0;
        kk_session_clear(sess.session);
        kk_linux_handle_key(&sess, 'm', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'g', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'o', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'i', 0, 0, &snap);
        if (!snap.composing_text || !snap.composing_text[0] || !snap.candidate_visible) {
            fprintf(stderr, "parity-selftest: expected composing candidates before mid-composition Shift+Space\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_handle_key(&sess, ' ', 1, 0, &snap);
        if (!snap.handled || sess.full_width || !snap.composing_text || !snap.composing_text[0] ||
            !snap.candidate_visible) {
            fprintf(stderr, "parity-selftest: Shift+Space while composing cleared the candidate snapshot\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        /* Restore ToggleFullWidthWithShiftSpace so repeated --user-dir runs stay idempotent. */
        g = kk_linux_plist_open(&sess, NULL);
        if (had_shift_space_pref) {
            kk_linux_plist_set_bool(g, "ToggleFullWidthWithShiftSpace", prev_shift_space_pref);
        } else {
            kk_linux_plist_remove(g, "ToggleFullWidthWithShiftSpace");
        }
        kk_linux_plist_write(g);
        kk_linux_plist_close(g);
        kk_linux_reload(&sess);
        kk_session_clear(sess.session);
        kk_linux_handle_key(&sess, 'm', 0, 0, &snap);
        if (!snap.composing_text || !snap.composing_text[0]) {
            fprintf(stderr, "parity-selftest: expected composing text before Shift tap\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_handle_key_ex(&sess, 0xffe1, 0, 1, 0, &snap);
        kk_linux_handle_key_ex(&sess, 0xffe1, 0, 0, 1, &snap);
        if (!snap.handled || !sess.alphanumeric) {
            fprintf(stderr, "parity-selftest: Shift tap did not switch to English\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_snapshot(&sess, 0, &snap);
        if ((snap.composing_text && snap.composing_text[0]) || snap.candidate_visible) {
            fprintf(stderr, "parity-selftest: Shift tap left composition or candidates open\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        sess.alphanumeric = 0;
        kk_linux_handle_key_ex(&sess, 0xffd1, 0, 0, 0, &snap);
        if (snap.handled) {
            fprintf(stderr, "parity-selftest: idle F20 should pass through\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_session_clear(sess.session);
        kk_linux_handle_key(&sess, 'm', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'g', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'o', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'i', 0, 0, &snap);
        if (!snap.composing_text || !snap.composing_text[0]) {
            fprintf(stderr, "parity-selftest: expected composing text before Super pass-through\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        /* Super chords pass through. IBus may report Super as MOD4. */
        kk_linux_handle_key_ex(&sess, 'c', 0, 1u << 6, 0, &snap);
        if (snap.handled) {
            fprintf(stderr, "parity-selftest: Super/MOD4+C should pass through while composing\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_snapshot(&sess, 0, &snap);
        if (!snap.composing_text || !snap.composing_text[0]) {
            fprintf(stderr, "parity-selftest: Super/MOD4+C cleared composition\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_handle_key_ex(&sess, 'c', 0, 1u << 26, 0, &snap);
        if (snap.handled) {
            fprintf(stderr, "parity-selftest: Super+C should pass through while composing\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_snapshot(&sess, 0, &snap);
        if (!snap.composing_text || !snap.composing_text[0]) {
            fprintf(stderr, "parity-selftest: Super+C cleared composition\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_session_clear(sess.session);
        g = kk_linux_plist_open(&sess, NULL);
        kk_linux_plist_set_bool(g, "ShouldUseFloatingInputBuffer", 1);
        kk_linux_plist_write(g);
        kk_linux_plist_close(g);
        usleep(300000);
        kk_linux_handle_key(&sess, 'x', 0, 0, &snap);
        KkAppearance appearance;
        if (kk_linux_get_appearance(&sess, &appearance) != 0 || !appearance.use_floating_input_buffer) {
            fprintf(stderr, "parity-selftest: idle key did not reload Preferences\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_commit_composition(&sess, &snap);
        if ((snap.composing_text && snap.composing_text[0]) || snap.candidate_visible) {
            fprintf(stderr, "parity-selftest: commit composition left residue open\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_set_primary_im(&sess, "SmartMandarin");
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
        sess.alphanumeric = 0;
        sess.full_width = 0;
        kk_linux_handle_key_ex(&sess, '1', 10, 1, 0, &snap);
        if (!snap.composing_text || !strstr(snap.composing_text, "！")) {
            fprintf(stderr, "parity-selftest: Shift+1 did not compose ！ (got %s)\n",
                    snap.composing_text ? snap.composing_text : "");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        {
            char bad_path[] = "/tmp/keykey-bad-XXXXXX.cin";
            int fd = mkstemps(bad_path, 4);
            if (fd < 0) {
                fprintf(stderr, "parity-selftest: cannot create invalid cin\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            const char *bad = "%ename Bad\n%chardef begin\n%chardef end\n";
            if (write(fd, bad, strlen(bad)) < 0) {
                close(fd);
                unlink(bad_path);
                fprintf(stderr, "parity-selftest: cannot write invalid cin\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            close(fd);
            char err[256] = {0};
            if (kk_linux_import_cin(&sess, bad_path, err, sizeof(err)) == 0 ||
                !strstr(err, "No valid %chardef entries found")) {
                fprintf(stderr, "parity-selftest: invalid cin was not rejected (%s)\n", err);
                unlink(bad_path);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            unlink(bad_path);
        }
        {
            /* KeyKey CinHelper rejects UTF-16 .cin files that contain a NUL code unit. */
            char nul_path[] = "/tmp/keykey-utf16-nul-XXXXXX.cin";
            int fd = mkstemps(nul_path, 4);
            if (fd < 0) {
                fprintf(stderr, "parity-selftest: cannot create UTF-16 NUL cin\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            unsigned char nul_cin[] = {
                0xFF, 0xFE,
                '%', 0x00, 'e', 0x00, 'n', 0x00, 'a', 0x00, 'm', 0x00, 'e', 0x00, ' ', 0x00,
                'N', 0x00, 'u', 0x00, 'l', 0x00, '\n', 0x00,
                0x00, 0x00,
                '%', 0x00, 'c', 0x00, 'h', 0x00, 'a', 0x00, 'r', 0x00, 'd', 0x00, 'e', 0x00, 'f', 0x00,
                ' ', 0x00, 'b', 0x00, 'e', 0x00, 'g', 0x00, 'i', 0x00, 'n', 0x00, '\n', 0x00,
                'a', 0x00, ' ', 0x00, 0x32, 0x75, '\n', 0x00,
                '%', 0x00, 'c', 0x00, 'h', 0x00, 'a', 0x00, 'r', 0x00, 'd', 0x00, 'e', 0x00, 'f', 0x00,
                ' ', 0x00, 'e', 0x00, 'n', 0x00, 'd', 0x00, '\n', 0x00
            };
            if (write(fd, nul_cin, sizeof(nul_cin)) < 0) {
                close(fd);
                unlink(nul_path);
                fprintf(stderr, "parity-selftest: cannot write UTF-16 NUL cin\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            close(fd);
            char err[256] = {0};
            if (kk_linux_import_cin(&sess, nul_path, err, sizeof(err)) == 0 ||
                !strstr(err, "Binary NUL code unit detected in UTF-16LE file.")) {
                fprintf(stderr, "parity-selftest: UTF-16LE NUL cin was not rejected (%s)\n", err);
                unlink(nul_path);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            unlink(nul_path);
        }
        {
            unsigned char assoc_nul[] = {
                0xFF, 0xFE,
                0x5C, 0x55, ' ', 0x00, 0x8B, 0x8A, ',', 0x00,
                0x00, 0x00,
                0x8B, 0x8A, 0x0A, 0x00
            };
            char *normalized = NULL;
            int heads = 0, tails = 0;
            char err[256] = {0};
            if (kk_linux_parse_custom_assoc(assoc_nul, sizeof(assoc_nul), &normalized, &heads, &tails, err, sizeof(err)) == 0 ||
                !strstr(err, "Binary NUL code unit detected in UTF-16LE file.")) {
                fprintf(stderr, "parity-selftest: UTF-16LE NUL associated-phrase file was not rejected (%s)\n", err);
                free(normalized);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            free(normalized);
        }
        kk_linux_set_primary_im(&sess, "SmartCantonese");
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
        sess.alphanumeric = 0;
        kk_linux_handle_key(&sess, 'm', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'g', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'o', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'i', 0, 0, &snap);
        if (!snap.composing_text || !snap.composing_text[0]) {
            fprintf(stderr, "parity-selftest: expected composing text before symbol shortcut\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_toggle_full_width_toast(&sess, &snap);
        if (!snap.composing_text || !snap.composing_text[0]) {
            fprintf(stderr, "parity-selftest: width toggle cleared composing snapshot\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_toggle_sc_toast(&sess, &snap);
        if (!snap.composing_text || !snap.composing_text[0]) {
            fprintf(stderr, "parity-selftest: simplified toggle cleared composing snapshot\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        sess.full_width = 0;
        if (kk_linux_is_sc(&sess)) kk_linux_toggle_sc(&sess);
        g = kk_linux_plist_open(&sess, NULL);
        kk_linux_plist_set(g, "ChineseConverterToggleKey", "s");
        kk_linux_plist_write(g);
        kk_linux_plist_close(g);
        kk_linux_reload(&sess);
        kk_linux_handle_key_ex(&sess, 's', 39, 12, 0, &snap);
        if (!snap.composing_text || !snap.composing_text[0]) {
            fprintf(stderr, "parity-selftest: Ctrl+Alt+S cleared composing snapshot\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        if (kk_linux_is_sc(&sess)) kk_linux_toggle_sc(&sess);
        kk_linux_handle_key_ex(&sess, '.', 60, 12, 0, &snap);
        if (!snap.open_symbol_window || !snap.composing_text || !snap.composing_text[0]) {
            fprintf(stderr, "parity-selftest: Ctrl+Alt+. cleared composing snapshot\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
        sess.alphanumeric = 0;
        for (const char *p = commit_keys; *p; p++) {
            kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
        }
        if (!snap.candidate_visible) {
            fprintf(stderr, "parity-selftest: associated candidates did not reopen\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_handle_key_ex(&sess, '.', 60, 12, 0, &snap);
        if (!snap.open_symbol_window || snap.candidate_visible) {
            fprintf(stderr, "parity-selftest: Ctrl+Alt+. did not dismiss associated phrases\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        for (const char *p = commit_keys; *p; p++) {
            kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
        }
        kk_linux_handle_key_ex(&sess, ',', 59, 12, 0, &snap);
        if (!snap.open_punctuation_keyboard || snap.candidate_visible) {
            fprintf(stderr, "parity-selftest: Ctrl+Alt+, did not dismiss associated phrases\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        for (const char *p = commit_keys; *p; p++) {
            kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
        }
        kk_linux_toggle_sc_toast(&sess, &snap);
        if (snap.candidate_visible) {
            fprintf(stderr, "parity-selftest: simplified toggle did not dismiss associated phrases\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        if (kk_linux_is_sc(&sess)) kk_linux_toggle_sc(&sess);
        for (const char *p = commit_keys; *p; p++) {
            kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
        }
        if (!snap.candidate_visible) {
            fprintf(stderr, "parity-selftest: associated candidates did not reopen before Ctrl+Alt+S\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_handle_key_ex(&sess, 's', 39, 12, 0, &snap);
        if (snap.candidate_visible || !kk_linux_is_sc(&sess)) {
            fprintf(stderr, "parity-selftest: Ctrl+Alt+S did not dismiss associated phrases and switch to simplified\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        if (kk_linux_is_sc(&sess)) kk_linux_toggle_sc(&sess);
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
        sess.alphanumeric = 0;
        kk_linux_handle_key(&sess, 'm', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'g', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'o', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'i', 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, 0xfe20, 0, 1, 0, &snap);
        if (!snap.handled) {
            fprintf(stderr, "parity-selftest: Shift+Tab was not handled while composing\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
        sess.alphanumeric = 0;
        kk_linux_handle_key_ex(&sess, 'm', 50, 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, 'g', 34, 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, 'o', 24, 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, 'i', 23, 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, ' ', 57, 0, 0, &snap);
        if (!snap.candidate_visible || snap.current_page != 1) {
            fprintf(stderr, "parity-selftest: evdev Space keycode did not flip page on mgoi (vis=%d page=%u commit=%s)\n",
                    snap.candidate_visible, snap.current_page,
                    snap.committed_text ? snap.committed_text : "");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
        kk_linux_handle_key_ex(&sess, 'm', 50, 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, 'g', 34, 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, 'o', 24, 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, 'i', 23, 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, '1', 2, 0, 0, &snap);
        if (!snap.committed_text || strcmp(snap.committed_text, "唔該") != 0) {
            fprintf(stderr, "parity-selftest: mgoi + 1 did not commit 唔該 (got %s composing %s)\n",
                    snap.committed_text ? snap.committed_text : "",
                    snap.composing_text ? snap.composing_text : "");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        if (kk_linux_utf16_to_chars("𨋢a", 2) != 1 || kk_linux_utf16_to_chars("唔該", 1) != 1) {
            fprintf(stderr, "parity-selftest: UTF-16 caret mapping failed\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        g = kk_linux_plist_open(&sess, NULL);
        kk_linux_plist_set_bool(g, "EnablesCapsLockAsAlphanumericModeToggle", 1);
        kk_linux_plist_write(g);
        kk_linux_plist_close(g);
        kk_linux_reload(&sess);
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
        sess.alphanumeric = 1;
        sess.full_width = 1;
        kk_linux_handle_key_ex(&sess, 'a', 38, 1 << 1, 0, &snap);
        if (!snap.committed_text || strcmp(snap.committed_text, "ａ") != 0) {
            fprintf(stderr, "parity-selftest: Caps Lock + full width did not commit ａ (got %s)\n",
                    snap.committed_text ? snap.committed_text : "");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        {
            KkLinuxSession other;
            if (kk_linux_session_open(&other, data_dir, user_dir) != 0 ||
                !other.alphanumeric || !other.full_width) {
                fprintf(stderr, "parity-selftest: shared input mode did not follow to a new session\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_session_close(&other);
        }
        g = kk_linux_plist_open(&sess, NULL);
        kk_linux_plist_set_bool(g, "ShouldUseFloatingInputBuffer", 0);
        kk_linux_plist_write(g);
        kk_linux_plist_close(g);
        kk_linux_signal_config_reload(sess.user_dir);
        if (!kk_linux_check_config_reload(&sess, 1)) {
            fprintf(stderr, "parity-selftest: reload marker did not refresh Preferences\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        if (kk_linux_get_appearance(&sess, &appearance) != 0 || appearance.use_floating_input_buffer) {
            fprintf(stderr, "parity-selftest: signaled reload left floating buffer enabled\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        sess.alphanumeric = 0;
        sess.full_width = 0;
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
        kk_linux_handle_key_ex(&sess, 0, 38, 0, 0, &snap);
        if (!snap.handled || !snap.composing_text || !snap.composing_text[0]) {
            fprintf(stderr, "parity-selftest: non-ASCII keyval did not fall back to the US-ANSI key\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_session_clear(sess.session);
        sess.alphanumeric = 0;
        g = kk_linux_plist_open(&sess, NULL);
        kk_linux_plist_set_bool(g, "IgnoreShiftAsAlphanumericModeToggleKey", 0);
        kk_linux_plist_set_bool(g, "CommitRawAsciiOnShiftToggle", 0);
        kk_linux_plist_set_bool(g, "EnablesCapsLockAsAlphanumericModeToggle", 0);
        kk_linux_plist_set(g, "CandidateListFontSize", "32");
        kk_linux_plist_write(g);
        kk_linux_plist_close(g);
        kk_linux_reload(&sess);
        kk_session_activate(sess.session, sess.runtime);
        if (kk_linux_get_appearance(&sess, &appearance) != 0 || appearance.candidate_font_size != 32) {
            fprintf(stderr, "parity-selftest: CandidateListFontSize 32 did not persist (got %d)\n",
                    appearance.candidate_font_size);
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_handle_key(&sess, 'n', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'g', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'o', 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, 0xffe1, 0, 1, 0, &snap);
        kk_linux_handle_key_ex(&sess, 0xffe1, 0, 0, 1, &snap);
        if (!snap.committed_text || strcmp(snap.committed_text, "我") != 0) {
            fprintf(stderr, "parity-selftest: default Shift tap did not commit Chinese residue 我 (got %s)\n",
                    snap.committed_text ? snap.committed_text : "");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        sess.alphanumeric = 0;
        kk_session_clear(sess.session);
        g = kk_linux_plist_open(&sess, NULL);
        kk_linux_plist_set_bool(g, "CommitRawAsciiOnShiftToggle", 1);
        kk_linux_plist_write(g);
        kk_linux_plist_close(g);
        kk_linux_reload(&sess);
        kk_session_activate(sess.session, sess.runtime);
        if (kk_linux_get_appearance(&sess, &appearance) != 0 || !appearance.commit_raw_ascii_on_shift_toggle) {
            fprintf(stderr, "parity-selftest: CommitRawAsciiOnShiftToggle did not reload\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        const char *raw_keys = "github";
        for (const char *p = raw_keys; *p; p++) {
            kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
        }
        kk_linux_handle_key_ex(&sess, 0xffe1, 0, 1, 0, &snap);
        kk_linux_handle_key_ex(&sess, 0xffe1, 0, 0, 1, &snap);
        if (!snap.committed_text || strcmp(snap.committed_text, "github") != 0) {
            fprintf(stderr, "parity-selftest: Shift raw ASCII did not commit github (got %s)\n",
                    snap.committed_text ? snap.committed_text : "");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        sess.alphanumeric = 0;
        kk_session_clear(sess.session);
        kk_linux_set_primary_im(&sess, "Generic-cj-cin");
        kk_session_activate(sess.session, sess.runtime);
        kk_linux_handle_key(&sess, 'g', 0, 0, &snap);
        kk_linux_handle_key(&sess, 'i', 0, 0, &snap);
        kk_linux_handle_key(&sess, 't', 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, 0xff0d, 0, 1, 0, &snap);
        if (!snap.committed_text || strcmp(snap.committed_text, "git") != 0 || sess.alphanumeric) {
            fprintf(stderr, "parity-selftest: Cangjie Shift+Return did not commit git in Chinese (got %s)\n",
                    snap.committed_text ? snap.committed_text : "");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        g = kk_linux_plist_open(&sess, NULL);
        kk_linux_plist_set(g, "OneKeyTriggerKey", "`");
        kk_linux_plist_write(g);
        kk_linux_plist_close(g);
        kk_linux_reload(&sess);
        kk_linux_set_primary_im(&sess, "SmartCantonese");
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
        sess.alphanumeric = 0;
        kk_linux_handle_key(&sess, '`', 0, 0, &snap);
        if (!snap.candidate_visible || !snap.selection_keys || strncmp(snap.selection_keys, "·", strlen("·")) != 0) {
            fprintf(stderr, "parity-selftest: OneKey masked selection keys were not middle dots (got %s)\n",
                    snap.selection_keys ? snap.selection_keys : "");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_session_close(&sess);
        if (kk_linux_session_open(&sess, data_dir, user_dir) != 0) {
            fprintf(stderr, "parity-selftest: cannot reopen session for evdev shortcut checks\n");
            kk_snapshot_free(&snap);
            return 1;
        }
        kk_linux_set_primary_im(&sess, "SmartCantonese");
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
        sess.alphanumeric = 0;
        kk_linux_handle_key_ex(&sess, 0xffe3, 29, 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, 0xffe9, 56, 1 << 2, 0, &snap);
        kk_linux_handle_key_ex(&sess, 0, 52, 12, 0, &snap);
        if (!snap.open_symbol_window) {
            fprintf(stderr, "parity-selftest: evdev Ctrl+Alt+. with an empty keyval did not open the symbol table\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        kk_linux_session_close(&sess);
        if (kk_linux_session_open(&sess, data_dir, user_dir) != 0) {
            fprintf(stderr, "parity-selftest: cannot reopen session for evdev Ctrl+backslash\n");
            kk_snapshot_free(&snap);
            return 1;
        }
        kk_linux_set_primary_im(&sess, "SmartCantonese");
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
        sess.alphanumeric = 0;
        kk_linux_handle_key_ex(&sess, 0xffe3, 29, 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, 0, 43, 1 << 2, 0, &snap);
        {
            char *primary = kk_bytes_to_cstr(kk_runtime_primary_im(sess.runtime));
            int cycled = primary && strcmp(primary, "SmartCantonese") != 0;
            if (!snap.handled || !cycled) {
                fprintf(stderr, "parity-selftest: evdev Ctrl+\\ with an empty keyval did not cycle input methods (got %s)\n",
                        primary ? primary : "");
                free(primary);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            free(primary);
        }
        kk_linux_set_primary_im(&sess, "SmartCantonese");
        kk_session_clear(sess.session);
        kk_session_activate(sess.session, sess.runtime);
        sess.alphanumeric = 0;
        {
            KkPlist *follow = kk_linux_plist_open(&sess, NULL);
            kk_linux_plist_set_bool(follow, "ShouldKeyboardFollowCursor", 0);
            kk_linux_plist_set_bool(follow, "KeyboardFormShouldFollowCursor", 1);
            kk_linux_plist_write(follow);
            kk_linux_plist_close(follow);
            kk_linux_reload(&sess);
            KkAppearance follow_app;
            kk_linux_get_appearance(&sess, &follow_app);
            follow = kk_linux_plist_open(&sess, NULL);
            if (!follow_app.keyboard_follow_cursor || !kk_linux_plist_keyboard_follow_cursor(follow)) {
                fprintf(stderr, "parity-selftest: KeyboardFormShouldFollowCursor did not take precedence over the legacy key\n");
                kk_linux_plist_close(follow);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_plist_close(follow);
        }
        kk_linux_handle_key_ex(&sess, 'm', 50, 0, 0, &snap);
        kk_linux_handle_key_ex(&sess, 'z', 52, 12, 0, &snap);
        if (!snap.open_symbol_window) {
            fprintf(stderr, "parity-selftest: Ctrl+Alt did not use the hardware period key after IBus reported a transformed keyval\n");
            kk_snapshot_free(&snap);
            kk_linux_session_close(&sess);
            return 1;
        }
        {
            if (!kk_linux_seed_generic_plist(&sess, "Generic-NewYale-cin", 1) ||
                !kk_linux_seed_generic_plist(&sess, "Generic-simplex5-hk-cin", 1) ||
                kk_linux_seed_generic_plist(NULL, "Generic-NewYale-cin", 1) != 0) {
                fprintf(stderr, "parity-selftest: kk_linux_seed_generic_plist return contract failed\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            KkPlist *ny = kk_linux_plist_open(&sess, "Generic-NewYale-cin");
            KkPlist *sx = kk_linux_plist_open(&sess, "Generic-simplex5-hk-cin");
            int ny_max = kk_linux_plist_get_int(ny, "MaximumRadicalLength", 0);
            int ny_auto = kk_linux_plist_get_bool(ny, "ComposeWhileTyping", 0);
            int sx_max = kk_linux_plist_get_int(sx, "MaximumRadicalLength", 0);
            char *sx_one = kk_linux_plist_get_keep_empty(sx, "MatchOneChar", "?");
            int sx_wild_empty = sx_one && !sx_one[0];
            free(sx_one);
            kk_linux_plist_close(ny);
            kk_linux_plist_close(sx);
            if (ny_max != 12 || !ny_auto || sx_max != 2 || !sx_wild_empty) {
                fprintf(stderr, "parity-selftest: Generic plist defaults did not match KeyKey (NewYale max=%d auto=%d Quick5 max=%d emptyWild=%d)\n",
                        ny_max, ny_auto, sx_max, sx_wild_empty);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        {
            char locale[16];
            const char *old_lang = getenv("LANG");
            char saved[80];
            saved[0] = 0;
            if (old_lang) snprintf(saved, sizeof(saved), "%s", old_lang);
            setenv("LANG", "zh_CN.UTF-8", 1);
            unsetenv("LANGUAGE");
            unsetenv("LC_ALL");
            unsetenv("LC_MESSAGES");
            kk_linux_detect_system_locale(locale, sizeof(locale));
            if (saved[0]) setenv("LANG", saved, 1);
            else unsetenv("LANG");
            if (strcmp(locale, "zh_CN") != 0) {
                fprintf(stderr, "parity-selftest: zh_CN system locale was not detected (got %s)\n", locale);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        {
            char *big = (char *)malloc(4097 * 8 + 8);
            size_t off = 0;
            int heads = 0, tails = 0;
            char err[256] = {0};
            char *normalized = NULL;
            if (!big) {
                fprintf(stderr, "parity-selftest: cannot allocate custom assoc fixture\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            for (int i = 0; i < 4097; i++) {
                unsigned cp = 0x4E00u + (unsigned)i;
                big[off++] = (char)(0xE0 | (cp >> 12));
                big[off++] = (char)(0x80 | ((cp >> 6) & 0x3F));
                big[off++] = (char)(0x80 | (cp & 0x3F));
                big[off++] = ' ';
                big[off++] = (char)0xE5;
                big[off++] = (char)0x95;
                big[off++] = (char)0x8A;
                big[off++] = '\n';
            }
            big[off] = 0;
            if (kk_linux_parse_custom_assoc((unsigned char *)big, off, &normalized, &heads, &tails, err, sizeof(err)) != 0 ||
                heads != 4097) {
                fprintf(stderr, "parity-selftest: custom assoc rejected %d heads (%s)\n", heads, err);
                free(big);
                free(normalized);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            free(big);
            free(normalized);
        }
        {
            char generic_dir[512];
            snprintf(generic_dir, sizeof(generic_dir), "%s/DataTables/Generic", sess.user_dir);
            mkdir(generic_dir, 0755);
            for (int i = 1; i <= 40; i++) {
                char path[560];
                snprintf(path, sizeof(path), "%s/custom%02d.cin", generic_dir, i);
                FILE *f = fopen(path, "w");
                if (!f) {
                    fprintf(stderr, "parity-selftest: cannot write custom cin %s\n", path);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
                fprintf(f, "%%ename custom%02d\n%%cname 自訂%02d\n%%keyname begin\na a\n%%keyname end\n%%chardef begin\na 甲\n%%chardef end\n", i, i);
                fclose(f);
            }
            kk_linux_reload(&sess);
            KkImInfo *ims = NULL;
            int n = kk_linux_list_ims_all(&sess, 0, &ims);
            int custom_n = 0;
            for (int i = 0; i < n; i++) {
                if (!strncmp(ims[i].identifier, "Generic-custom", 14)) custom_n++;
            }
            kk_linux_ims_free(ims);
            if (custom_n < 40) {
                fprintf(stderr, "parity-selftest: custom .cin tables were truncated (listed %d of 40, total %d)\n", custom_n, n);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        {
            char path[560];
            char name[128];
            char err[160];
            snprintf(path, sizeof(path), "%s/DataTables/Generic/custom-juFE.cin", sess.user_dir);
            FILE *f = fopen(path, "w");
            if (!f) {
                fprintf(stderr, "parity-selftest: cannot write hyphenated custom cin\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            fprintf(f, "%%ename Demo\n%%cname 示範\n%%tcname 示範\n%%scname 示范\n%%chardef begin\na 甲\n%%chardef end\n");
            fclose(f);
            kk_linux_reload(&sess);
            if (!kk_linux_custom_cin_localized_name(&sess, "Generic-custom-juFE-cin", "zh-HK", name, sizeof(name)) ||
                strcmp(name, "示範")) {
                fprintf(stderr, "parity-selftest: zh-HK custom .cin name was %s\n", name);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            if (!kk_linux_custom_cin_localized_name(&sess, "Generic-custom-juFE-cin", "zh-CN", name, sizeof(name)) ||
                strcmp(name, "示范")) {
                fprintf(stderr, "parity-selftest: zh-CN custom .cin name was %s\n", name);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            if (!kk_linux_custom_cin_localized_name(&sess, "Generic-custom-juFE-cin", "en", name, sizeof(name)) ||
                strcmp(name, "Demo")) {
                fprintf(stderr, "parity-selftest: English custom .cin name was %s\n", name);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            if (kk_linux_remove_cin(&sess, "Generic-custom-juFE-cin", err, sizeof(err)) != 0 ||
                access(path, F_OK) == 0) {
                fprintf(stderr, "parity-selftest: hyphenated custom .cin could not be removed (%s)\n", err);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        {
            KkPlist *canto = kk_linux_plist_open(&sess, "SmartCantonese");
            kk_linux_plist_set(canto, "CandidateSelectionKeys", "1234567890abcdefghijklmnopqrstuvwxyzABCD");
            kk_linux_plist_write(canto);
            kk_linux_plist_close(canto);
            kk_linux_set_primary_im(&sess, "SmartCantonese");
            kk_linux_reload(&sess);
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            kk_linux_handle_key(&sess, 'n', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'e', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'i', 0, 0, &snap);
            if (snap.candidate_count <= 32 || !snap.selection_keys || strlen(snap.selection_keys) < 40) {
                fprintf(stderr, "parity-selftest: candidate page stayed capped (count=%u keys=%s)\n",
                        snap.candidate_count, snap.selection_keys ? snap.selection_keys : "");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        {
            kk_linux_set_primary_im(&sess, "HanyuPinyin");
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            const char *py_page_keys = "wo ";
            for (const char *p = py_page_keys; *p; p++) {
                kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
            }
            if (!snap.candidate_visible || snap.current_page != 1) {
                fprintf(stderr, "parity-selftest: HanyuPinyin wo + Space default did not flip page (vis=%d page=%u)\n",
                        snap.candidate_visible, snap.current_page);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_handle_key(&sess, 0xff1b, 0, 0, &snap);
            const char *py_keys = "wo1";
            for (const char *p = py_keys; *p; p++) {
                kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
            }
            if (!snap.committed_text || strcmp(snap.committed_text, "我")) {
                fprintf(stderr, "parity-selftest: HanyuPinyin wo + 1 did not commit 我\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        {
            /* Fresh session so X11/evdev detection is unknown, matching the first
             * IBus Tab/Return after a layout that has not locked yet. */
            kk_linux_session_close(&sess);
            if (kk_linux_session_open(&sess, data_dir, user_dir) != 0) {
                fprintf(stderr, "parity-selftest: cannot reopen session for Hanyu Pinyin Tab\n");
                kk_snapshot_free(&snap);
                return 1;
            }
            kk_linux_set_primary_im(&sess, "HanyuPinyin");
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            kk_linux_handle_key(&sess, 'd', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'a', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'o', 0, 0, &snap);
            kk_linux_handle_key_ex(&sess, 0xff09, 23, 0, 0, &snap);
            if (!snap.composing_text || strcmp(snap.composing_text, "dāo") ||
                !snap.candidate_count || strcmp(snap.candidates[0], "刀")) {
                fprintf(stderr, "parity-selftest: X11 Tab keycode did not cycle Hanyu Pinyin dao to 刀 (composing %s first %s)\n",
                        snap.composing_text ? snap.composing_text : "",
                        snap.candidate_count ? snap.candidates[0] : "");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_handle_key_ex(&sess, 0xff0d, 36, 0, 0, &snap);
            if (!snap.committed_text || strcmp(snap.committed_text, "dao")) {
                fprintf(stderr, "parity-selftest: X11 Return keycode did not commit raw dao (got %s composing %s)\n",
                        snap.committed_text ? snap.committed_text : "",
                        snap.composing_text ? snap.composing_text : "");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_session_close(&sess);
            if (kk_linux_session_open(&sess, data_dir, user_dir) != 0) {
                fprintf(stderr, "parity-selftest: cannot reopen session for evdev Hanyu Pinyin Tab\n");
                kk_snapshot_free(&snap);
                return 1;
            }
            kk_linux_set_primary_im(&sess, "HanyuPinyin");
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            kk_linux_handle_key(&sess, 'd', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'a', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'o', 0, 0, &snap);
            kk_linux_handle_key_ex(&sess, 0xff09, 15, 0, 0, &snap);
            if (!snap.composing_text || strcmp(snap.composing_text, "dāo") ||
                !snap.candidate_count || strcmp(snap.candidates[0], "刀")) {
                fprintf(stderr, "parity-selftest: evdev Tab keycode did not cycle Hanyu Pinyin dao to 刀 (composing %s first %s)\n",
                        snap.composing_text ? snap.composing_text : "",
                        snap.candidate_count ? snap.candidates[0] : "");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_handle_key_ex(&sess, ' ', 65, 0, 0, &snap);
            if (!snap.candidate_visible || snap.current_page != 1) {
                fprintf(stderr, "parity-selftest: Space after evdev Tab did not flip page on dāo (vis=%d page=%u commit=%s)\n",
                        snap.candidate_visible, snap.current_page,
                        snap.committed_text ? snap.committed_text : "");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_handle_key_ex(&sess, 0xff55, 112, 0, 0, &snap);
            kk_linux_handle_key_ex(&sess, '1', 10, 0, 0, &snap);
            if (!snap.committed_text || strcmp(snap.committed_text, "刀")) {
                fprintf(stderr, "parity-selftest: 1 after evdev Tab did not commit 刀 (got %s)\n",
                        snap.committed_text ? snap.committed_text : "");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_handle_key(&sess, 'd', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'a', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'o', 0, 0, &snap);
            kk_linux_handle_key_ex(&sess, 0xff1b, 9, 0, 0, &snap);
            if (snap.composing_text && snap.composing_text[0]) {
                fprintf(stderr, "parity-selftest: X11 Esc keycode did not clear Hanyu Pinyin composing text (got %s)\n",
                        snap.composing_text);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        {
            char normalized[128];
            char *phrase = NULL, *reading = NULL;
            kk_linux_normalize_phrase_add("Pinyin", "newyale", "拼調:tiao2,yin1,ci2", normalized, sizeof(normalized));
            if (strcmp(normalized, "拼調:tiao2,yin1,ci2")) {
                fprintf(stderr, "parity-selftest: Pinyin add rewrote explicit 拼調 reading to %s\n", normalized);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_normalize_phrase_add("Pinyin", "newyale", "zhong qing xia", normalized, sizeof(normalized));
            if (strcmp(normalized, "pinyin:zhong,qing,xia")) {
                fprintf(stderr, "parity-selftest: unprefixed Pinyin add became %s\n", normalized);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_normalize_phrase_update("拼調:tiao2,yin1,ci2", "newyale", "diao4 yin1 ci2", normalized, sizeof(normalized));
            if (strcmp(normalized, "拼調:diao4,yin1,ci2")) {
                fprintf(stderr, "parity-selftest: toned Pinyin update became %s\n", normalized);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            if (!kk_linux_phrase_add(&sess, "調音詞", "拼調:tiao2,yin1,ci2")) {
                fprintf(stderr, "parity-selftest: toned Pinyin phrase add failed\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            {
                int found = 0;
                int n = kk_linux_phrase_count(&sess);
                for (int i = 0; i < n; i++) {
                    free(phrase);
                    free(reading);
                    phrase = NULL;
                    reading = NULL;
                    if (kk_linux_phrase_row(&sess, i, &phrase, &reading) != 0) continue;
                    if (phrase && reading && !strcmp(phrase, "調音詞") && !strcmp(reading, "拼調:tiao2,yin1,ci2")) {
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    fprintf(stderr, "parity-selftest: toned Pinyin phrase was not stored as 拼調:tiao2,yin1,ci2\n");
                    free(phrase);
                    free(reading);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
            }
            free(phrase);
            free(reading);
        }
        {
            kk_linux_set_primary_im(&sess, "SmartCantonese");
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            sess.alphanumeric = 0;
            kk_linux_handle_key(&sess, 'm', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'g', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'o', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'i', 0, 0, &snap);
            if (!snap.composing_text || !snap.composing_text[0] || !snap.candidate_visible) {
                fprintf(stderr, "parity-selftest: expected composing candidates before Ctrl+\\\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_handle_key_ex(&sess, '\\', 51, 1u << 2, 0, &snap);
            {
                char *primary = kk_bytes_to_cstr(kk_runtime_primary_im(sess.runtime));
                int cycled = primary && strcmp(primary, "SmartCantonese") != 0;
                if (!snap.handled || !cycled || snap.candidate_visible ||
                    (snap.composing_text && snap.composing_text[0])) {
                    fprintf(stderr, "parity-selftest: Ctrl+\\ while composing left candidates open (im %s visible %d composing %s)\n",
                            primary ? primary : "", snap.candidate_visible,
                            snap.composing_text ? snap.composing_text : "");
                    free(primary);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
                free(primary);
            }
            kk_linux_set_primary_im(&sess, "SmartCantonese");
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            kk_linux_handle_key(&sess, 'm', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'g', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'o', 0, 0, &snap);
            kk_linux_handle_key(&sess, 'i', 0, 0, &snap);
            kk_linux_handle_key(&sess, '1', 0, 0, &snap);
            if (!snap.candidate_visible) {
                fprintf(stderr, "parity-selftest: associated candidates did not open before Ctrl+\\\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_handle_key_ex(&sess, '\\', 51, 1u << 2, 0, &snap);
            if (snap.candidate_visible) {
                fprintf(stderr, "parity-selftest: Ctrl+\\ left associated candidates open\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_set_primary_im(&sess, "SmartCantonese");
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            kk_linux_handle_key_ex(&sess, '9', 18, 1u << 2, 0, &snap);
            kk_linux_handle_key(&sess, '1', 0, 0, &snap);
            kk_linux_handle_key(&sess, '+', 0, 0, &snap);
            kk_linux_handle_key(&sess, '2', 0, 0, &snap);
            kk_linux_handle_key(&sess, ' ', 0, 0, &snap);
            if (!snap.committed_text || strcmp(snap.committed_text, "3") != 0) {
                fprintf(stderr, "parity-selftest: Ctrl+9 evaluator did not commit 3 (got %s)\n",
                        snap.committed_text ? snap.committed_text : "");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        /* v1.0.35 + v1.0.36 parity: BlendedMixed, candidate_annotations, EnableEnglishTranslation, CustomEnglishTranslation.txt, wildcard zero-match. */
        {
            char badge[16] = {0};
            kk_linux_im_badge("BlendedMixed", "", badge, sizeof(badge));
            if (strcmp(badge, "混") != 0) {
                fprintf(stderr, "parity-selftest: BlendedMixed badge expected 混 (got %s)\n", badge);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            static const char *const k_v121_order[12] = {
                "SmartCantonese",
                "BlendedMixed",
                "Generic-NewYale-cin",
                "Generic-Relaxhk-cin",
                "Generic-simplex-cin",
                "Generic-cj-cin",
                "Generic-simplex5-hk-cin",
                "Generic-cj5-hk-cin",
                "Generic-stroke5-cin",
                "HanyuPinyin",
                "SmartMandarin",
                "TraditionalMandarin",
            };
            KkImInfo *all_ims = NULL;
            int all_n = kk_linux_list_ims_all(&sess, 1, &all_ims);
            int order_ok = (all_n >= 12);
            for (int i = 0; order_ok && i < 12; i++) {
                if (strcmp(all_ims[i].identifier, k_v121_order[i]) != 0) {
                    fprintf(stderr, "parity-selftest: v1.2.1 canonical IM order mismatch at #%d (want=%s got=%s)\n",
                            i + 1, k_v121_order[i], all_ims[i].identifier);
                    order_ok = 0;
                }
            }
            kk_linux_ims_free(all_ims);
            if (!order_ok) {
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            kk_linux_set_primary_im(&sess, "BlendedMixed");
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            sess.alphanumeric = 0;
            sess.full_width = 0;

            /* tlw -> #1 苖 (Cangjie 3 exact 廿中田, tlw · 倉) + 銅鑼灣 (@CI: acronym, tlw · 粵) */
            const char *tlw = "tlw";
            for (const char *p = tlw; *p; p++) kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
            int has_tlw_phrase = 0;
            for (uint32_t i = 0; i < snap.candidate_count; i++) {
                if (snap.candidates[i] && !strcmp(snap.candidates[i], "銅鑼灣")) has_tlw_phrase = 1;
            }
            if (!snap.candidate_visible || snap.candidate_count < 2 ||
                strcmp(snap.candidates[0], "苖") != 0 || !has_tlw_phrase ||
                snap.candidate_annotation_count < 1 || !snap.candidate_annotations[0] ||
                !strstr(snap.candidate_annotations[0], "倉")) {
                fprintf(stderr, "parity-selftest: BlendedMixed tlw failed (c0=%s ann0=%s has_phrase=%d)\n",
                        snap.candidate_count > 0 ? snap.candidates[0] : "",
                        snap.candidate_annotation_count > 0 ? snap.candidate_annotations[0] : "",
                        has_tlw_phrase);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            /* dllm -> prefix Cangjie completion (dllmi · 倉 -> 蜤) + Cantonese @CI: acronyms (dllm · 粵) */
            kk_session_clear(sess.session);
            const char *dllm = "dllm";
            for (const char *p = dllm; *p; p++) kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
            int has_dllm_canto = 0;
            for (uint32_t i = 0; i < snap.candidate_annotation_count; i++) {
                if (snap.candidate_annotations[i] && !strcmp(snap.candidate_annotations[i], "dllm · 粵")) {
                    has_dllm_canto = 1;
                }
            }
            if (!snap.candidate_visible || snap.candidate_count < 2 ||
                strcmp(snap.candidates[0], "蜤") != 0 ||
                snap.candidate_annotation_count < 1 || !snap.candidate_annotations[0] ||
                strcmp(snap.candidate_annotations[0], "dllmi (+戈) · 倉") != 0 ||
                !has_dllm_canto) {
                fprintf(stderr, "parity-selftest: BlendedMixed dllm prefix/acronym check failed (c0=%s ann0=%s has_canto=%d)\n",
                        snap.candidate_count > 0 ? snap.candidates[0] : "",
                        snap.candidate_annotation_count > 0 ? snap.candidate_annotations[0] : "",
                        has_dllm_canto);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            /* BlendedMixed CangjieGeneration=5 reloads cleanly */
            {
                KkPlist *bm = kk_linux_plist_open(&sess, "BlendedMixed");
                kk_linux_plist_set(bm, "CangjieGeneration", "5");
                kk_linux_plist_write(bm);
                kk_linux_plist_close(bm);
                kk_linux_reload(&sess);
                kk_session_clear(sess.session);
                kk_session_activate(sess.session, sess.runtime);
                kk_linux_handle_key(&sess, 'a', 0, 0, &snap);
                if (!snap.candidate_visible || snap.candidate_count < 1 || strcmp(snap.candidates[0], "日") != 0) {
                    fprintf(stderr, "parity-selftest: BlendedMixed CangjieGeneration=5 'a' did not rank 日 first\n");
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
                bm = kk_linux_plist_open(&sess, "BlendedMixed");
                kk_linux_plist_set(bm, "CangjieGeneration", "3");
                kk_linux_plist_write(bm);
                kk_linux_plist_close(bm);
                kk_linux_reload(&sess);
                kk_session_clear(sess.session);
                kk_session_activate(sess.session, sess.runtime);
            }

            /* but -> 但係 (英譯) and sometimes -> 有時 */
            kk_session_clear(sess.session);
            const char *but = "but";
            for (const char *p = but; *p; p++) kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
            int has_but_hk = 0, has_but_ann = 0;
            for (uint32_t i = 0; i < snap.candidate_count; i++) {
                if (snap.candidates[i] && !strcmp(snap.candidates[i], "但係")) {
                    has_but_hk = 1;
                    if (i < snap.candidate_annotation_count && snap.candidate_annotations[i] &&
                        strstr(snap.candidate_annotations[i], "英譯")) {
                        has_but_ann = 1;
                    }
                }
            }
            if (!has_but_hk || !has_but_ann) {
                fprintf(stderr, "parity-selftest: BlendedMixed but missing 但係 / 英譯 annotation\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            kk_session_clear(sess.session);
            const char *sometimes = "sometimes";
            for (const char *p = sometimes; *p; p++) kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
            int has_sometimes = 0;
            for (uint32_t i = 0; i < snap.candidate_count; i++) {
                if (snap.candidates[i] && !strcmp(snap.candidates[i], "有時")) has_sometimes = 1;
            }
            if (!has_sometimes) {
                fprintf(stderr, "parity-selftest: BlendedMixed sometimes missing 有時\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            /* meeting + Enter commits literal English */
            kk_session_clear(sess.session);
            const char *meeting = "meeting";
            for (const char *p = meeting; *p; p++) kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
            kk_linux_handle_key(&sess, 0xff0d, 0, 0, &snap);
            if (!snap.committed_text || strcmp(snap.committed_text, "meeting") != 0) {
                fprintf(stderr, "parity-selftest: BlendedMixed meeting+Enter did not commit meeting (got %s)\n",
                        snap.committed_text ? snap.committed_text : "");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            /* v1.0.36 wildcard zero-match closes empty visible candidate state */
            kk_session_clear(sess.session);
            const char *wild_miss = "a*zzzzz";
            for (const char *p = wild_miss; *p; p++) kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
            if (snap.candidate_visible) {
                fprintf(stderr, "parity-selftest: BlendedMixed wildcard zero-match left candidates visible\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            /* Global EnableEnglishTranslation across Quick 3, SmartCantonese, 5-Stroke, HanyuPinyin */
            g = kk_linux_plist_open(&sess, NULL);
            kk_linux_plist_set_bool(g, "EnableEnglishTranslation", 1);
            kk_linux_plist_write(g);
            kk_linux_plist_close(g);
            kk_linux_reload(&sess);

            kk_linux_set_primary_im(&sess, "Generic-simplex-cin");
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            for (const char *p = but; *p; p++) kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
            int quick_has_but = 0;
            for (uint32_t i = 0; i < snap.candidate_count; i++) {
                if (snap.candidates[i] && !strcmp(snap.candidates[i], "但係")) quick_has_but = 1;
            }
            if (!quick_has_but) {
                fprintf(stderr, "parity-selftest: Quick 3 EnableEnglishTranslation but missing 但係\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            const char *en_ims[3] = { "SmartCantonese", "Generic-stroke5-cin", "HanyuPinyin" };
            for (int m = 0; m < 3; m++) {
                kk_linux_set_primary_im(&sess, en_ims[m]);
                kk_session_clear(sess.session);
                kk_session_activate(sess.session, sess.runtime);
                const char *forget = "forget";
                for (const char *p = forget; *p; p++) kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
                int has_forget = 0;
                for (uint32_t i = 0; i < snap.candidate_count; i++) {
                    if (snap.candidates[i] && !strcmp(snap.candidates[i], "唔記得")) has_forget = 1;
                }
                if (!has_forget) {
                    fprintf(stderr, "parity-selftest: %s EnableEnglishTranslation forget missing 唔記得\n", en_ims[m]);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
            }

            /* CustomEnglishTranslation.txt hot-reload override */
            char en_path[4200];
            snprintf(en_path, sizeof(en_path), "%s/CustomEnglishTranslation.txt", sess.user_dir);
            FILE *ef = fopen(en_path, "wb");
            if (!ef) {
                fprintf(stderr, "parity-selftest: cannot write CustomEnglishTranslation.txt\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            fputs("lift\t專屬電梯,𨋢\n", ef);
            fclose(ef);
            kk_linux_reload(&sess);
            kk_linux_set_primary_im(&sess, "BlendedMixed");
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            const char *lift = "lift";
            for (const char *p = lift; *p; p++) kk_linux_handle_key(&sess, (unsigned char)*p, 0, 0, &snap);
            int has_custom_en = 0;
            for (uint32_t i = 0; i < snap.candidate_count; i++) {
                if (snap.candidates[i] && !strcmp(snap.candidates[i], "專屬電梯")) has_custom_en = 1;
            }
            unlink(en_path);
            if (!has_custom_en) {
                fprintf(stderr, "parity-selftest: CustomEnglishTranslation.txt hot-reload did not surface 專屬電梯\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            /* 20,000-distinct-key hash-index & UTF-8 0xA0 trailing-byte (你) regression check */
            {
                const int total_keys = 20000;
                size_t cap = (size_t)(total_keys + 2) * 16 + 64;
                char *big_en = (char *)malloc(cap);
                size_t used = 0;
                if (!big_en) {
                    fprintf(stderr, "parity-selftest: OOM allocating 20k custom English fixture\n");
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
                for (int i = 0; i < total_keys; i++) {
                    char w[6];
                    int v = i;
                    for (int d = 4; d >= 0; d--) {
                        w[d] = (char)('a' + (v % 26));
                        v /= 26;
                    }
                    w[5] = 0;
                    used += (size_t)snprintf(big_en + used, cap - used, "%s\t好\n", w);
                }
                used += (size_t)snprintf(big_en + used, cap - used, "aaaaa\t你\n");
                char *norm_en = NULL;
                int words = 0, cands = 0;
                char err[256] = {0};
                int rc = kk_linux_parse_custom_english((const unsigned char *)big_en, used,
                                                       &norm_en, &words, &cands, err, sizeof(err));
                free(big_en);
                if (rc != 0 || words != total_keys || cands != total_keys + 1 ||
                    !norm_en || !strstr(norm_en, "aaaaa\t好,你\n")) {
                    fprintf(stderr, "parity-selftest: 20k custom English parser failed (rc=%d words=%d cands=%d err=%s)\n",
                            rc, words, cands, err);
                    free(norm_en);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
                free(norm_en);
            }
        }
        /* v1.0.38 BlendedMixed: shifted ':' after idle digit '2' passes through half-width,
         * and focus-out resets the digit context so '.' returns to full-width '。'. */
        {
            kk_linux_set_primary_im(&sess, "BlendedMixed");
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            kk_linux_handle_key(&sess, '2', 0, 0, &snap);
            if (snap.handled) {
                fprintf(stderr, "parity-selftest: idle digit '2' in BlendedMixed should pass through\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_handle_key(&sess, ':', 1, 0, &snap);
            if (snap.handled) {
                fprintf(stderr, "parity-selftest: post-digit shifted ':' in BlendedMixed should pass through half-width\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_focus_out(&sess, &snap);
            kk_session_activate(sess.session, sess.runtime);
            kk_linux_handle_key(&sess, '.', 0, 0, &snap);
            if (!snap.handled || !snap.committed_text || strcmp(snap.committed_text, "\xE3\x80\x82") != 0) {
                fprintf(stderr, "parity-selftest: post-focus-out '.' in BlendedMixed did not commit full-width period: handled=%d committed=%s\n",
                        snap.handled, snap.committed_text ? snap.committed_text : "");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        /* Unified ReverseLookup-* SSOT check: exact 11 canonical options + custom .cin filename order,
         * zero duplicates, zero BlendedMixed/simplex entries, and single-row active matching. */
        {
            static const char *expected_keys[12] = {
                "",
                "ReverseLookup-Generic-NewYale-cin",
                "ReverseLookup-Cantonese-Yale",
                "ReverseLookup-Cantonese-SidneyLau",
                "ReverseLookup-Cantonese-EduHK",
                "ReverseLookup-Generic-Relaxhk-cin",
                "ReverseLookup-Generic-cj-cin",
                "ReverseLookup-Generic-cj5-hk-cin",
                "ReverseLookup-Generic-stroke5-cin",
                "ReverseLookup-Mandarin-bpmf-cin",
                "ReverseLookup-Mandarin-bpmf-cin-HanyuPinyin",
                "ReverseLookup-Cantonese-Jyutping",
            };
            char rev_user[64] = "/tmp/keykey-rev-XXXXXX";
            if (!mkdtemp(rev_user)) {
                fprintf(stderr, "parity-selftest: cannot create temp rev user dir\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            char dt_dir[256];
            char rev_dir[256];
            char z_path[300];
            char a_path[300];
            snprintf(dt_dir, sizeof(dt_dir), "%s/DataTables", rev_user);
            snprintf(rev_dir, sizeof(rev_dir), "%s/DataTables/Generic", rev_user);
            mkdir(dt_dir, 0755);
            mkdir(rev_dir, 0755);
            snprintf(z_path, sizeof(z_path), "%s/Zebra.cin", rev_dir);
            snprintf(a_path, sizeof(a_path), "%s/alpha.cin", rev_dir);
            FILE *fz = fopen(z_path, "wb");
            if (fz) {
                fputs("%ename Zebra\n%tcname 斑馬\n%scname 斑马\n%chardef begin\na 甲\n%chardef end\n", fz);
                fclose(fz);
            }
            FILE *fa = fopen(a_path, "wb");
            if (fa) {
                fputs("%ename Alpha\n%tcname 字母\n%scname 字母\n%chardef begin\na 乙\n%chardef end\n", fa);
                fclose(fa);
            }
            KkLinuxSession rev_sess;
            if (kk_linux_session_open(&rev_sess, sess.data_dir, rev_user) != 0) {
                fprintf(stderr, "parity-selftest: cannot open isolated rev session\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            KkReverseLookupOption *opts = NULL;
            int opt_n = kk_linux_list_reverse_lookups(&rev_sess, "zh-HK", &opts);
            if (opt_n != 14) {
                fprintf(stderr, "parity-selftest: expected 14 reverse-lookup options (Off+11+2 custom), got %d\n", opt_n);
                kk_linux_reverse_lookups_free(opts);
                kk_linux_session_close(&rev_sess);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            for (int i = 0; i < 12; i++) {
                if (strcmp(opts[i].key, expected_keys[i]) != 0) {
                    fprintf(stderr, "parity-selftest: reverse-lookup[%d] key=%s want=%s\n",
                            i, opts[i].key, expected_keys[i]);
                    kk_linux_reverse_lookups_free(opts);
                    kk_linux_session_close(&rev_sess);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
            }
            if (strcmp(opts[12].key, "ReverseLookup-Generic-alpha-cin") != 0 ||
                strcmp(opts[13].key, "ReverseLookup-Generic-Zebra-cin") != 0 ||
                strcmp(opts[12].menu_label, "字母") != 0 ||
                strcmp(opts[13].menu_label, "斑馬") != 0) {
                fprintf(stderr, "parity-selftest: custom reverse-lookup order/label mismatch: [12]=%s(%s) [13]=%s(%s)\n",
                        opts[12].key, opts[12].menu_label, opts[13].key, opts[13].menu_label);
                kk_linux_reverse_lookups_free(opts);
                kk_linux_session_close(&rev_sess);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            for (int i = 0; i < opt_n; i++) {
                if (strstr(opts[i].key, "simplex") || strstr(opts[i].key, "BlendedMixed")) {
                    fprintf(stderr, "parity-selftest: disallowed reverse-lookup entry %s\n", opts[i].key);
                    kk_linux_reverse_lookups_free(opts);
                    kk_linux_session_close(&rev_sess);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
                for (int j = i + 1; j < opt_n; j++) {
                    if (strcmp(opts[i].key, opts[j].key) == 0) {
                        fprintf(stderr, "parity-selftest: duplicate reverse-lookup key %s\n", opts[i].key);
                        kk_linux_reverse_lookups_free(opts);
                        kk_linux_session_close(&rev_sess);
                        kk_snapshot_free(&snap);
                        kk_linux_session_close(&sess);
                        return 1;
                    }
                }
            }
            int match_jyut = 0, match_bare = 0, match_yale_cin = 0;
            for (int i = 0; i < opt_n; i++) {
                if (kk_linux_reverse_lookup_matches("ReverseLookup-Cantonese-Jyutping", opts[i].key)) match_jyut++;
                if (kk_linux_reverse_lookup_matches("Cantonese-Jyutping", opts[i].key)) match_bare++;
                if (kk_linux_reverse_lookup_matches("ReverseLookup-Generic-NewYale-cin", opts[i].key)) match_yale_cin++;
            }
            if (match_jyut != 1 || match_bare != 1 || match_yale_cin != 1) {
                fprintf(stderr, "parity-selftest: reverse-lookup match count must be 1 (got jyut=%d bare=%d newyale=%d)\n",
                        match_jyut, match_bare, match_yale_cin);
                kk_linux_reverse_lookups_free(opts);
                kk_linux_session_close(&rev_sess);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_reverse_lookups_free(opts);
            KkReverseLookupOption *en_opts = NULL;
            int en_n = kk_linux_list_reverse_lookups(&rev_sess, "en", &en_opts);
            if (en_n != 14 || strcmp(en_opts[0].menu_label, "Off") != 0 ||
                strcmp(en_opts[0].prefs_label, "Disabled") != 0 ||
                strcmp(en_opts[12].menu_label, "Alpha") != 0 ||
                strcmp(en_opts[13].menu_label, "Zebra") != 0) {
                fprintf(stderr, "parity-selftest: English reverse-lookup labels mismatch\n");
                kk_linux_reverse_lookups_free(en_opts);
                kk_linux_session_close(&rev_sess);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_reverse_lookups_free(en_opts);
            kk_linux_session_close(&rev_sess);
            unlink(z_path);
            unlink(a_path);
            rmdir(rev_dir);
            rmdir(dt_dir);
        }
        /* v1.1.1 OVIMGeneric RelaxHK prefix-gap continuity & dead-key beep preservation */
        {
            KkPlist *en_off = kk_linux_plist_open(&sess, NULL);
            kk_linux_plist_set_bool(en_off, "EnableEnglishTranslation", 0);
            kk_linux_plist_write(en_off);
            kk_linux_plist_close(en_off);
            kk_linux_reload(&sess);
            kk_linux_set_primary_im(&sess, "Generic-Relaxhk-cin");
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            sess.alphanumeric = 0;
            sess.full_width = 0;
            const char *cheung = "cheung";
            for (size_t i = 0; cheung[i]; i++) {
                kk_linux_handle_key(&sess, (uint32_t)(unsigned char)cheung[i], 0, 0, &snap);
                if (i >= 1 && (!snap.candidate_visible || snap.candidate_count == 0)) {
                    fprintf(stderr, "parity-selftest: RelaxHK cheung prefix-gap closed at '%c' (idx=%zu)\n",
                            cheung[i], i);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
            }
            kk_linux_handle_key(&sess, '1', 0, 0, &snap);
            if (!snap.committed_text || !snap.committed_text[0]) {
                fprintf(stderr, "parity-selftest: RelaxHK cheung+1 did not commit\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            const char *jeung = "jeung";
            for (size_t i = 0; jeung[i]; i++) {
                kk_linux_handle_key(&sess, (uint32_t)(unsigned char)jeung[i], 0, 0, &snap);
                if (i >= 1 && (!snap.candidate_visible || snap.candidate_count == 0)) {
                    fprintf(stderr, "parity-selftest: RelaxHK jeung prefix-gap closed at '%c' (idx=%zu)\n",
                            jeung[i], i);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
            }
            kk_session_clear(sess.session);
            const char *dead_keys = "iqrvz";
            for (size_t i = 0; dead_keys[i]; i++) {
                kk_linux_handle_key(&sess, (uint32_t)(unsigned char)dead_keys[i], 0, 0, &snap);
                if (!snap.handled || !snap.beep || kk_session_is_composing(sess.session) ||
                    (snap.composing_text && snap.composing_text[0])) {
                    fprintf(stderr, "parity-selftest: RelaxHK idle dead key '%c' did not beep in place\n",
                            dead_keys[i]);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
            }
            const char *ngo = "ngo";
            for (size_t i = 0; ngo[i]; i++) {
                kk_linux_handle_key(&sess, (uint32_t)(unsigned char)ngo[i], 0, 0, &snap);
            }
            kk_linux_handle_key(&sess, 'q', 0, 0, &snap);
            if (!snap.handled || !snap.beep || !snap.candidate_visible || snap.candidate_count == 0 ||
                !snap.composing_text || strcmp(snap.composing_text, "ngo") != 0) {
                fprintf(stderr, "parity-selftest: RelaxHK ngo+q did not preserve candidate window (beep=%d vis=%d comp=%s)\n",
                        snap.beep, snap.candidate_visible, snap.composing_text ? snap.composing_text : "");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_session_clear(sess.session);
        }
        /* v1.1.1 BlendedMixed TC2SC commit/repeat + post-digit reset + Numpad alphanumeric digit tracking */
        {
            kk_linux_set_primary_im(&sess, "BlendedMixed");
            kk_session_clear(sess.session);
            kk_session_activate(sess.session, sess.runtime);
            if (!kk_linux_is_sc(&sess)) kk_linux_toggle_sc(&sess);
            kk_linux_commit_text(&sess, "\xE6\xA8\x93", &snap); /* 樓 -> 楼 */
            if (!snap.committed_text || strcmp(snap.committed_text, "\xE6\xA5\xBC") != 0) {
                fprintf(stderr, "parity-selftest: BlendedMixed TC2SC commit_text(樓) got %s\n",
                        snap.committed_text ? snap.committed_text : "");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_handle_key(&sess, ' ', 0, 0, &snap);
            kk_linux_repeat_last(&sess, &snap);
            if (!snap.committed_text || strcmp(snap.committed_text, "\xE6\xA5\xBC") != 0) {
                fprintf(stderr, "parity-selftest: BlendedMixed repeat_last after passthrough Space did not keep 楼\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            if (kk_linux_is_sc(&sess)) kk_linux_toggle_sc(&sess);
            kk_linux_handle_key(&sess, '5', 0, 0, &snap);
            kk_linux_commit_text(&sess, "\xEF\xBC\x8C", &snap);
            kk_linux_handle_key(&sess, '.', 0, 0, &snap);
            if (!snap.handled || !snap.committed_text || strcmp(snap.committed_text, "\xE3\x80\x82") != 0) {
                fprintf(stderr, "parity-selftest: commit_text did not reset post-digit '.' to full-width 。\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_handle_key(&sess, '5', 0, 0, &snap);
            kk_linux_repeat_last(&sess, &snap);
            kk_linux_handle_key(&sess, '.', 0, 0, &snap);
            if (!snap.handled || !snap.committed_text || strcmp(snap.committed_text, "\xE3\x80\x82") != 0) {
                fprintf(stderr, "parity-selftest: repeat_last did not reset post-digit '.' to full-width 。\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            /* Alphanumeric Numpad digit (XK_KP_5 = 0xffb5) passthrough tracking */
            sess.alphanumeric = 1;
            kk_linux_handle_key(&sess, 0xffb5, 0, 0, &snap);
            sess.alphanumeric = 0;
            kk_linux_handle_key(&sess, '.', 0, 0, &snap);
            if (snap.handled) {
                fprintf(stderr, "parity-selftest: post-alphanumeric Numpad digit '.' should pass through half-width\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_session_clear(sess.session);
        }
        /* v1.1.1 sibling-session reload deferral & kk_linux_write_atomic SSOT test */
        {
            char defer_dir[64] = "/tmp/keykey-v111-defer-XXXXXX";
            if (!mkdtemp(defer_dir)) {
                fprintf(stderr, "parity-selftest: mkdtemp for v111 defer failed\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            char atomic_target[256];
            snprintf(atomic_target, sizeof(atomic_target), "%s/atomic-sample.txt", defer_dir);
            if (kk_linux_write_atomic(atomic_target, "", 0, 1) == 0) {
                fprintf(stderr, "parity-selftest: kk_linux_write_atomic accepted empty payload with require_non_empty=1\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            if (kk_linux_write_atomic(atomic_target, "first", 5, 1) != 0 ||
                kk_linux_write_atomic(atomic_target, "second", 6, 1) != 0) {
                fprintf(stderr, "parity-selftest: kk_linux_write_atomic roundtrip failed\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            DIR *ad = opendir(defer_dir);
            if (ad) {
                struct dirent *ent;
                while ((ent = readdir(ad)) != NULL) {
                    if (strstr(ent->d_name, ".tmp")) {
                        fprintf(stderr, "parity-selftest: leftover atomic temp file %s\n", ent->d_name);
                        closedir(ad);
                        kk_snapshot_free(&snap);
                        kk_linux_session_close(&sess);
                        return 1;
                    }
                }
                closedir(ad);
            }
            unlink(atomic_target);

            KkLinuxSession sa, sb;
            if (kk_linux_session_open(&sa, sess.data_dir, defer_dir) != 0 ||
                kk_linux_session_open(&sb, sess.data_dir, defer_dir) != 0) {
                fprintf(stderr, "parity-selftest: could not open sibling deferral sessions\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_set_primary_im(&sa, "Generic-Relaxhk-cin");
            kk_session_clear(sa.session);
            kk_session_activate(sa.session, sa.runtime);
            const char *cheu = "cheu";
            for (size_t i = 0; cheu[i]; i++) {
                kk_linux_handle_key(&sa, (uint32_t)(unsigned char)cheu[i], 0, 0, &snap);
            }
            if (!kk_linux_any_session_busy() || !snap.candidate_visible) {
                fprintf(stderr, "parity-selftest: sibling session A not busy after cheu\n");
                kk_linux_session_close(&sb);
                kk_linux_session_close(&sa);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            KkPlist *dp = kk_linux_plist_open(&sb, NULL);
            kk_linux_plist_set_bool(dp, "ShouldUseFloatingInputBuffer", 1);
            kk_linux_plist_write(dp);
            kk_linux_plist_close(dp);
            kk_linux_signal_config_reload(defer_dir);
            kk_linux_check_config_reload(&sb, 0);
            kk_session_activate(sb.session, sb.runtime);
            KkAppearance b_app;
            kk_linux_get_appearance(&sb, &b_app);
            if (b_app.use_floating_input_buffer) {
                fprintf(stderr, "parity-selftest: sibling session B reloaded mid-composition while A was busy\n");
                kk_linux_session_close(&sb);
                kk_linux_session_close(&sa);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_snapshot(&sa, 0, &snap);
            if (!snap.candidate_visible || strcmp(snap.composing_text, "cheu") != 0) {
                fprintf(stderr, "parity-selftest: sibling session A lost composition during B focus-in\n");
                kk_linux_session_close(&sb);
                kk_linux_session_close(&sa);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_session_clear(sa.session);
            if (kk_linux_any_session_busy()) {
                fprintf(stderr, "parity-selftest: session still reported busy after clear\n");
                kk_linux_session_close(&sb);
                kk_linux_session_close(&sa);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_check_config_reload(&sb, 0);
            kk_linux_get_appearance(&sb, &b_app);
            if (!b_app.use_floating_input_buffer) {
                fprintf(stderr, "parity-selftest: deferred reload did not apply once sibling session A cleared\n");
                kk_linux_session_close(&sb);
                kk_linux_session_close(&sa);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            kk_linux_session_close(&sb);
            kk_linux_session_close(&sa);
        }
        /* v1.1.3: Verify BlendedMixed Layer 3.5 post-exact 3..4-key Cangjie prefix tail,
         * post-香 bigram exclusion on `tlw`, Layer 1b 6-item cap on `abc`, and `but -> 但係`. */
        {
            char bm_dir[] = "/tmp/keykey-v113-bm-XXXXXX";
            if (!mkdtemp(bm_dir)) {
                fprintf(stderr, "parity-selftest: cannot create temp dir for v1.1.3 BlendedMixed check\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            KkLinuxSession bm;
            if (kk_linux_session_open(&bm, data_dir, bm_dir) != 0) {
                fprintf(stderr, "parity-selftest: cannot open v1.1.3 BlendedMixed session\n");
                rmdir(bm_dir);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            bm.alphanumeric = 0;
            bm.full_width = 0;
            kk_linux_set_primary_im(&bm, "BlendedMixed");
            KkPlist *bmg = kk_linux_plist_open(&bm, "BlendedMixed");
            kk_linux_plist_set(bmg, "CangjieGeneration", "5");
            kk_linux_plist_write(bmg);
            kk_linux_plist_close(bmg);
            kk_linux_reload(&bm);
            kk_session_clear(bm.session);
            kk_session_activate(bm.session, bm.runtime);

            KkSnapshot bsnap;
            kk_snapshot_init(&bsnap);
            int bm_ok = 1;

            /* 1. `rrr`: #1 品 + all 9 BIG5-HKSCS completions + rrrd (+木) · 倉 + trailing rrr (EN) */
            const char *rrr = "rrr";
            for (const char *p = rrr; *p; p++) kk_linux_handle_key(&bm, (unsigned char)*p, 0, 0, &bsnap);
            if (!bsnap.candidate_visible || bsnap.candidate_count < 2 ||
                strcmp(bsnap.candidates[0], "品") != 0 || bsnap.page_count < 2) {
                fprintf(stderr, "parity-selftest: v1.1.3 BlendedMixed 'rrr' failed #1 品 / pagination check\n");
                bm_ok = 0;
            }
            if (bm_ok) {
                int found_zo_ann = 0;
                const char *want[10] = { "品", "喿", "噪", "𠻝", "嘽", "碞", "㗊", "㗁", "喦", "嵒" };
                int seen[10] = {0};
                int saw_trailing_en = 0;
                for (uint32_t pg = 0; pg < bsnap.page_count; pg++) {
                    if (pg > 0) kk_linux_handle_key(&bm, 0xff56 /* Page_Down */, 0, 0, &bsnap);
                    for (uint32_t i = 0; i < bsnap.candidate_count; i++) {
                        for (int k = 0; k < 10; k++) {
                            if (strcmp(bsnap.candidates[i], want[k]) == 0) seen[k] = 1;
                        }
                        if (strcmp(bsnap.candidates[i], "喿") == 0 &&
                            i < bsnap.candidate_annotation_count && bsnap.candidate_annotations[i] &&
                            strcmp(bsnap.candidate_annotations[i], "rrrd (+木) · 倉") == 0) {
                            found_zo_ann = 1;
                        }
                    }
                    if (pg + 1 == bsnap.page_count && bsnap.candidate_count > 0 &&
                        strcmp(bsnap.candidates[bsnap.candidate_count - 1], "rrr") == 0 &&
                        bsnap.candidate_annotation_count == bsnap.candidate_count &&
                        bsnap.candidate_annotations[bsnap.candidate_count - 1] &&
                        strcmp(bsnap.candidate_annotations[bsnap.candidate_count - 1], "EN") == 0) {
                        saw_trailing_en = 1;
                    }
                }
                for (int k = 0; k < 10; k++) {
                    if (!seen[k]) {
                        fprintf(stderr, "parity-selftest: v1.1.3 BlendedMixed 'rrr' missing completion %s\n", want[k]);
                        bm_ok = 0;
                    }
                }
                if (!found_zo_ann || !saw_trailing_en) {
                    fprintf(stderr, "parity-selftest: v1.1.3 BlendedMixed 'rrr' annotation/EN check failed (zo=%d en=%d)\n",
                            found_zo_ann, saw_trailing_en);
                    bm_ok = 0;
                }
            }
            kk_linux_handle_key(&bm, 0xff1b /* Escape */, 0, 0, &bsnap);
            if (bm_ok) {
                for (const char *p = rrr; *p; p++) kk_linux_handle_key(&bm, (unsigned char)*p, 0, 0, &bsnap);
                kk_linux_handle_key(&bm, 0xff0d /* Return */, 0, 0, &bsnap);
                if (!bsnap.committed_text || strcmp(bsnap.committed_text, "rrr") != 0) {
                    fprintf(stderr, "parity-selftest: v1.1.3 BlendedMixed 'rrr'+Enter did not commit 'rrr'\n");
                    bm_ok = 0;
                }
            }
            if (bm_ok) {
                for (const char *p = rrr; *p; p++) kk_linux_handle_key(&bm, (unsigned char)*p, 0, 0, &bsnap);
                kk_linux_handle_key(&bm, ' ', 0, 0, &bsnap);
                if (!bsnap.candidate_visible || bsnap.current_page != 1) {
                    fprintf(stderr, "parity-selftest: v1.2.1 BlendedMixed 'rrr'+Space default did not flip page (vis=%d page=%u)\n",
                            bsnap.candidate_visible, bsnap.current_page);
                    bm_ok = 0;
                }
                kk_linux_handle_key(&bm, 0xff1b, 0, 0, &bsnap);
                if (bm_ok) {
                    for (const char *p = rrr; *p; p++) kk_linux_handle_key(&bm, (unsigned char)*p, 0, 0, &bsnap);
                    kk_linux_handle_key(&bm, '1', 0, 0, &bsnap);
                    if (!bsnap.committed_text || strcmp(bsnap.committed_text, "品") != 0) {
                        fprintf(stderr, "parity-selftest: v1.2.1 BlendedMixed 'rrr'+1 did not commit '品'\n");
                        bm_ok = 0;
                    }
                }
            }

            /* 2. `tlw`: #1 苖, #2 銅鑼灣 ahead of Layer 3.5 tail even after committing `香` (`hda1`). */
            if (bm_ok) {
                const char *heung = "hda1";
                for (const char *p = heung; *p; p++) kk_linux_handle_key(&bm, (unsigned char)*p, 0, 0, &bsnap);
                const char *tlw = "tlw";
                for (const char *p = tlw; *p; p++) kk_linux_handle_key(&bm, (unsigned char)*p, 0, 0, &bsnap);
                if (!bsnap.candidate_visible || bsnap.candidate_count < 2 ||
                    strcmp(bsnap.candidates[0], "苖") != 0 ||
                    strcmp(bsnap.candidates[1], "銅鑼灣") != 0) {
                    fprintf(stderr, "parity-selftest: v1.1.3 BlendedMixed 'tlw' order mismatch (#1=%s #2=%s)\n",
                            bsnap.candidate_count > 0 ? bsnap.candidates[0] : "",
                            bsnap.candidate_count > 1 ? bsnap.candidates[1] : "");
                    bm_ok = 0;
                }
                kk_linux_handle_key(&bm, 0xff1b, 0, 0, &bsnap);
            }

            /* 3. `tmb` (`cj_exact_count == 0` in real lexicon): Layer 1b stays capped at 6 ` · 倉` items. */
            if (bm_ok) {
                const char *tmb = "tmb";
                for (const char *p = tmb; *p; p++) kk_linux_handle_key(&bm, (unsigned char)*p, 0, 0, &bsnap);
                int cj_pref_cnt = 0;
                for (uint32_t pg = 0; pg < bsnap.page_count; pg++) {
                    if (pg > 0) kk_linux_handle_key(&bm, 0xff56, 0, 0, &bsnap);
                    for (uint32_t i = 0; i < bsnap.candidate_annotation_count; i++) {
                        if (bsnap.candidate_annotations[i] &&
                            strstr(bsnap.candidate_annotations[i], " · 倉") != NULL) {
                            cj_pref_cnt++;
                        }
                    }
                }
                if (cj_pref_cnt != 6) {
                    fprintf(stderr, "parity-selftest: v1.1.3 BlendedMixed 'tmb' expected 6 CJ prefix hits, got %d\n",
                            cj_pref_cnt);
                    bm_ok = 0;
                }
                kk_linux_handle_key(&bm, 0xff1b, 0, 0, &bsnap);
            }

            /* 4. `but`: BIG5-HKSCS default surfaces `但係` (`but · 英譯`) on Page 1 right after 6 Layer 1b CJ hits. */
            if (bm_ok) {
                const char *but = "but";
                for (const char *p = but; *p; p++) kk_linux_handle_key(&bm, (unsigned char)*p, 0, 0, &bsnap);
                int found_but = 0;
                if (bsnap.candidate_visible && bsnap.candidate_count >= 7 &&
                    bsnap.candidate_annotation_count == bsnap.candidate_count &&
                    strcmp(bsnap.candidates[6], "但係") == 0 &&
                    bsnap.candidate_annotations[6] &&
                    strcmp(bsnap.candidate_annotations[6], "but · 英譯") == 0) {
                    found_but = 1;
                    for (uint32_t i = 0; i < 6; i++) {
                        if (!bsnap.candidate_annotations[i] ||
                            strstr(bsnap.candidate_annotations[i], " · 倉") == NULL) {
                            found_but = 0;
                            break;
                        }
                    }
                }
                if (!found_but) {
                    fprintf(stderr, "parity-selftest: v1.1.3 BlendedMixed 'but' did not surface 但係 (but · 英譯) at #7 after 6 CJ hits\n");
                    bm_ok = 0;
                }
                kk_linux_handle_key(&bm, 0xff1b, 0, 0, &bsnap);
            }

            kk_snapshot_free(&bsnap);
            kk_linux_session_close(&bm);
            {
                char p[320];
                snprintf(p, sizeof(p), "%s/com.keykeywin.KeyKey.plist", bm_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/com.keykeywin.KeyKey.BlendedMixed.plist", bm_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/KeyKeyUser.db", bm_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/KeyKeyUser.db-wal", bm_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/KeyKeyUser.db-shm", bm_dir); unlink(p);
                rmdir(bm_dir);
            }
            if (!bm_ok) {
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        /* v1.1.4: Verify ShowCantonesePronunciation (default false, true with 香港/阿爸阿媽/homograph 行/extra_en,
         * clean committed text) and AssociatedPhraseSpacePages (default false, true multi-page wrap, true single-page passthrough). */
        {
            char v114_dir[] = "/tmp/keykey-v114-XXXXXX";
            if (!mkdtemp(v114_dir)) {
                fprintf(stderr, "parity-selftest: cannot create temp dir for v1.1.4 check\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            KkLinuxSession s4;
            if (kk_linux_session_open(&s4, data_dir, v114_dir) != 0) {
                fprintf(stderr, "parity-selftest: cannot open v1.1.4 session\n");
                rmdir(v114_dir);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            int v114_ok = 1;
            KkSnapshot s4snap;
            kk_snapshot_init(&s4snap);
            kk_linux_set_primary_im(&s4, "SmartCantonese");

            /* 1. ShowCantonesePronunciation default=false -> empty annotations on hoenggong. */
            for (const char *p = "hoenggong"; *p; p++) kk_linux_handle_key(&s4, (unsigned char)*p, 0, 0, &s4snap);
            if (!s4snap.candidate_visible || s4snap.candidate_count < 1) {
                fprintf(stderr, "parity-selftest: v1.1.4 hoenggong default produced no candidates\n");
                v114_ok = 0;
            } else {
                for (uint32_t i = 0; i < s4snap.candidate_annotation_count; i++) {
                    if (s4snap.candidate_annotations[i] && s4snap.candidate_annotations[i][0]) {
                        fprintf(stderr, "parity-selftest: v1.1.4 ShowCantonesePronunciation default=false leaked annotation '%s'\n",
                                s4snap.candidate_annotations[i]);
                        v114_ok = 0;
                        break;
                    }
                }
            }
            kk_linux_handle_key(&s4, 0xff1b, 0, 0, &s4snap);

            /* 2. Enable ShowCantonesePronunciation=true + EnableEnglishTranslation=true. */
            if (v114_ok) {
                KkPlist *c = kk_linux_plist_open(&s4, "SmartCantonese");
                kk_linux_plist_set(c, "RomanizationScheme", "Jyutping");
                kk_linux_plist_set_bool(c, "ShowCantonesePronunciation", 1);
                kk_linux_plist_write(c);
                kk_linux_plist_close(c);
                KkPlist *g = kk_linux_plist_open(&s4, NULL);
                kk_linux_plist_set_bool(g, "EnableEnglishTranslation", 1);
                kk_linux_plist_write(g);
                kk_linux_plist_close(g);
                {
                    char en_file[320];
                    snprintf(en_file, sizeof(en_file), "%s/CustomEnglishTranslation.txt", v114_dir);
                    const char *custom_en = "hong\t香港公司\n";
                    if (kk_linux_write_atomic(en_file, custom_en, strlen(custom_en), 1) != 0) {
                        fprintf(stderr, "parity-selftest: v1.1.4 could not write CustomEnglishTranslation.txt\n");
                        v114_ok = 0;
                    }
                }
                kk_linux_reload(&s4);

                /* 2a. hoenggong -> 香港 annotated hoeng1 gong2, commit stays clean 香港. */
                for (const char *p = "hoenggong"; *p; p++) kk_linux_handle_key(&s4, (unsigned char)*p, 0, 0, &s4snap);
                int found_hk = 0;
                for (uint32_t i = 0; i < s4snap.candidate_count; i++) {
                    if (!strcmp(s4snap.candidates[i], "香港") &&
                        i < s4snap.candidate_annotation_count && s4snap.candidate_annotations[i] &&
                        !strcmp(s4snap.candidate_annotations[i], "hoeng1 gong2")) {
                        found_hk = 1;
                        break;
                    }
                }
                if (!found_hk) {
                    fprintf(stderr, "parity-selftest: v1.1.4 hoenggong did not annotate 香港 -> hoeng1 gong2\n");
                    v114_ok = 0;
                } else {
                    kk_linux_handle_key(&s4, '1', 0, 0, &s4snap);
                    if (!s4snap.committed_text || strcmp(s4snap.committed_text, "香港") != 0) {
                        fprintf(stderr, "parity-selftest: v1.1.4 hoenggong commit corrupted: '%s'\n",
                                s4snap.committed_text ? s4snap.committed_text : "");
                        v114_ok = 0;
                    }
                }
            }

            /* 2b. Compound pinjam: aabaaaamaa -> 阿爸阿媽 annotated aa3 baa4 aa3 maa1. */
            if (v114_ok) {
                for (const char *p = "aabaaaamaa"; *p; p++) kk_linux_handle_key(&s4, (unsigned char)*p, 0, 0, &s4snap);
                int found_abam = 0;
                for (uint32_t i = 0; i < s4snap.candidate_count; i++) {
                    if (!strcmp(s4snap.candidates[i], "阿爸阿媽") &&
                        i < s4snap.candidate_annotation_count && s4snap.candidate_annotations[i] &&
                        !strcmp(s4snap.candidate_annotations[i], "aa3 baa4 aa3 maa1")) {
                        found_abam = 1;
                        break;
                    }
                }
                if (!found_abam) {
                    fprintf(stderr, "parity-selftest: v1.1.4 aabaaaamaa did not annotate 阿爸阿媽 -> aa3 baa4 aa3 maa1\n");
                    v114_ok = 0;
                }
                kk_linux_handle_key(&s4, 0xff1b, 0, 0, &s4snap);
            }

            /* 2c. Homograph 行 (haang -> haang4, hong -> hong4 + extra_en coexistence). */
            if (v114_ok) {
                for (const char *p = "haang"; *p; p++) kk_linux_handle_key(&s4, (unsigned char)*p, 0, 0, &s4snap);
                int found_haang = 0;
                for (uint32_t i = 0; i < s4snap.candidate_count; i++) {
                    if (!strcmp(s4snap.candidates[i], "行") &&
                        i < s4snap.candidate_annotation_count && s4snap.candidate_annotations[i] &&
                        !strcmp(s4snap.candidate_annotations[i], "haang4")) {
                        found_haang = 1;
                        break;
                    }
                }
                if (!found_haang) {
                    fprintf(stderr, "parity-selftest: v1.1.4 haang did not annotate 行 -> haang4\n");
                    v114_ok = 0;
                }
                kk_linux_handle_key(&s4, 0xff1b, 0, 0, &s4snap);
            }
            if (v114_ok) {
                for (const char *p = "hong"; *p; p++) kk_linux_handle_key(&s4, (unsigned char)*p, 0, 0, &s4snap);
                int found_hong_char = 0;
                int found_hong_en = 0;
                int pages_aligned = 1;
                uint32_t total_pages = s4snap.page_count ? s4snap.page_count : 1;
                for (uint32_t pg = 0; pg < total_pages; pg++) {
                    if (s4snap.candidate_annotation_count != s4snap.candidate_count) {
                        pages_aligned = 0;
                    }
                    for (uint32_t i = 0; i < s4snap.candidate_count; i++) {
                        if (!strcmp(s4snap.candidates[i], "行") &&
                            i < s4snap.candidate_annotation_count && s4snap.candidate_annotations[i] &&
                            !strcmp(s4snap.candidate_annotations[i], "hong4")) {
                            found_hong_char = 1;
                        }
                        if (!strcmp(s4snap.candidates[i], "香港公司") &&
                            i < s4snap.candidate_annotation_count && s4snap.candidate_annotations[i] &&
                            !strcmp(s4snap.candidate_annotations[i], "hong · 英譯")) {
                            found_hong_en = 1;
                        }
                    }
                    if (pg + 1 < total_pages) {
                        kk_linux_change_page(&s4, 1, &s4snap);
                    }
                }
                if (!pages_aligned || !found_hong_char || !found_hong_en) {
                    fprintf(stderr, "parity-selftest: v1.1.4 hong failed homograph/extra_en coexistence (aligned=%d char=%d en=%d pages=%u)\n",
                            pages_aligned, found_hong_char, found_hong_en, total_pages);
                    v114_ok = 0;
                }
                kk_linux_handle_key(&s4, 0xff1b, 0, 0, &s4snap);
            }

            /* 3. AssociatedPhraseSpacePages: false vs true multi-page wrap vs true single-page passthrough. */
            if (v114_ok) {
                char assoc_file[320];
                snprintf(assoc_file, sizeof(assoc_file), "%s/CustomAssociatedPhrases.txt", v114_dir);
                const char *custom_assoc =
                    "日\t本,記,子,常,期,曆,出,落,光,報,語,文\n"
                    "曰\t子,語\n";
                if (kk_linux_write_atomic(assoc_file, custom_assoc, strlen(custom_assoc), 1) != 0) {
                    fprintf(stderr, "parity-selftest: v1.1.4 could not write CustomAssociatedPhrases.txt\n");
                    v114_ok = 0;
                }
                char *around_assoc[1] = { "AssociatedPhrase" };
                KkPlist *g = kk_linux_plist_open(&s4, NULL);
                kk_linux_plist_set(g, "PrimaryInputMethod", "Generic-cj5-hk-cin");
                kk_linux_plist_set_array(g, "ActivatedAroundFilters", around_assoc, 1);
                kk_linux_plist_set_bool(g, "AssociatedPhraseSpacePages", 0);
                kk_linux_plist_write(g);
                kk_linux_plist_close(g);
                kk_linux_reload(&s4);

                /* 3a. AssociatedPhraseSpacePages=false: bare Space dismisses multi-page popup & passes through. */
                kk_linux_handle_key(&s4, 'a', 0, 0, &s4snap);
                kk_linux_handle_key(&s4, ' ', 0, 0, &s4snap);
                kk_linux_handle_key(&s4, '1', 0, 0, &s4snap);
                if (!s4snap.committed_text || strcmp(s4snap.committed_text, "日") != 0 ||
                    !s4snap.candidate_visible || s4snap.page_count < 2) {
                    fprintf(stderr, "parity-selftest: v1.1.4 multi-page associated popup did not open for 日 (commit='%s' vis=%d pages=%u)\n",
                            s4snap.committed_text ? s4snap.committed_text : "", s4snap.candidate_visible, s4snap.page_count);
                    v114_ok = 0;
                } else {
                    kk_linux_handle_key(&s4, ' ', 0, 0, &s4snap);
                    if (s4snap.handled || s4snap.candidate_visible) {
                        fprintf(stderr, "parity-selftest: v1.1.4 AssociatedPhraseSpacePages=false did not dismiss+passthrough Space (handled=%d vis=%d)\n",
                                s4snap.handled, s4snap.candidate_visible);
                        v114_ok = 0;
                    }
                }

                /* 3b. AssociatedPhraseSpacePages=true: bare Space cycles multi-page 0 -> 1 -> ... -> 0 wrap, and Shift+1 commits 本. */
                if (v114_ok) {
                    KkPlist *g2 = kk_linux_plist_open(&s4, NULL);
                    kk_linux_plist_set_bool(g2, "AssociatedPhraseSpacePages", 1);
                    kk_linux_plist_write(g2);
                    kk_linux_plist_close(g2);
                    kk_linux_reload(&s4);

                    kk_linux_handle_key(&s4, 'a', 0, 0, &s4snap);
                    kk_linux_handle_key(&s4, ' ', 0, 0, &s4snap);
                    kk_linux_handle_key(&s4, '1', 0, 0, &s4snap);
                    uint32_t assoc_pages = s4snap.page_count;
                    if (!s4snap.candidate_visible || s4snap.current_page != 0 || assoc_pages < 2) {
                        fprintf(stderr, "parity-selftest: v1.1.4 multi-page associated popup mismatch (vis=%d page=%u/%u)\n",
                                s4snap.candidate_visible, s4snap.current_page, assoc_pages);
                        v114_ok = 0;
                    }
                    if (v114_ok) {
                        for (uint32_t step = 1; step <= assoc_pages; step++) {
                            uint32_t want_page = step % assoc_pages;
                            kk_linux_handle_key(&s4, ' ', 0, 0, &s4snap);
                            if (!s4snap.handled || !s4snap.candidate_visible || s4snap.current_page != want_page) {
                                fprintf(stderr, "parity-selftest: v1.1.4 bare Space did not cycle associated page to %u/%u (handled=%d vis=%d page=%u)\n",
                                        want_page, assoc_pages, s4snap.handled, s4snap.candidate_visible, s4snap.current_page);
                                v114_ok = 0;
                                break;
                            }
                        }
                    }
                    if (v114_ok) {
                        kk_linux_handle_key(&s4, '!', 1 /* Shift */, 0, &s4snap);
                        if (!s4snap.handled || !s4snap.committed_text || strcmp(s4snap.committed_text, "本") != 0) {
                            fprintf(stderr, "parity-selftest: v1.1.4 Shift+1 after Space wrap did not commit 本 ('%s')\n",
                                    s4snap.committed_text ? s4snap.committed_text : "");
                            v114_ok = 0;
                        }
                    }
                    kk_linux_handle_key(&s4, 0xff1b, 0, 0, &s4snap);

                    /* 3c. AssociatedPhraseSpacePages=true + single-page 曰 -> bare Space dismisses & passes through. */
                    if (v114_ok) {
                        kk_linux_handle_key(&s4, 'a', 0, 0, &s4snap);
                        kk_linux_handle_key(&s4, ' ', 0, 0, &s4snap);
                        kk_linux_handle_key(&s4, '2', 0, 0, &s4snap);
                        if (!s4snap.committed_text || strcmp(s4snap.committed_text, "曰") != 0 ||
                            !s4snap.candidate_visible || s4snap.page_count != 1) {
                            fprintf(stderr, "parity-selftest: v1.1.4 single-page associated popup did not open for 曰 (commit='%s' vis=%d pages=%u)\n",
                                    s4snap.committed_text ? s4snap.committed_text : "", s4snap.candidate_visible, s4snap.page_count);
                            v114_ok = 0;
                        } else {
                            kk_linux_handle_key(&s4, ' ', 0, 0, &s4snap);
                            if (s4snap.handled || s4snap.candidate_visible) {
                                fprintf(stderr, "parity-selftest: v1.1.4 single-page associated popup trapped bare Space (handled=%d vis=%d)\n",
                                        s4snap.handled, s4snap.candidate_visible);
                                v114_ok = 0;
                            }
                        }
                    }
                }
            }

            kk_snapshot_free(&s4snap);
            kk_linux_session_close(&s4);
            {
                char p[320];
                snprintf(p, sizeof(p), "%s/com.keykeywin.KeyKey.plist", v114_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/com.keykeywin.KeyKey.SmartCantonese.plist", v114_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/CustomAssociatedPhrases.txt", v114_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/CustomEnglishTranslation.txt", v114_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/SmartMandarinUserData.db", v114_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/SmartMandarinUserData.db-wal", v114_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/SmartMandarinUserData.db-shm", v114_dir); unlink(p);
                rmdir(v114_dir);
            }
            if (!v114_ok) {
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        /* Philosophy alignment regressions (P0-1, P0-3, P0-4, P1-2, P1-3, P1-4). */
        {
            /* 1. Missing data_dir populates non-empty runtime_error (P0-3). */
            KkLinuxSession bad_sess;
            if (kk_linux_session_open(&bad_sess, "/tmp/keykey-nonexistent-data-dir-999999", sess.user_dir) == 0 ||
                !bad_sess.runtime_error[0]) {
                fprintf(stderr, "parity-selftest: missing data_dir did not fail with non-empty runtime_error\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            /* 2. UI language SSOT & single-line plist boot loader (P1-2, P1-3). */
            char lang_norm[16];
            kk_linux_normalize_ui_lang("en_US:zh_HK", lang_norm, sizeof(lang_norm));
            if (strcmp(lang_norm, "en") != 0) {
                fprintf(stderr, "parity-selftest: normalize_ui_lang(en_US:zh_HK) got '%s'\n", lang_norm);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            if (strcmp(kk_linux_pick_ui_lang("zh-SG", "hk", "cn", "en"), "cn") != 0) {
                fprintf(stderr, "parity-selftest: pick_ui_lang(zh-SG) did not select zh-CN\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            char boot_dir[] = "/tmp/keykey-bootlang-XXXXXX";
            if (!mkdtemp(boot_dir)) {
                fprintf(stderr, "parity-selftest: mkdtemp boot_dir failed\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            char boot_plist[256];
            snprintf(boot_plist, sizeof(boot_plist), "%s/com.keykeywin.KeyKey.plist", boot_dir);
            const char *single_line_en =
                "<?xml version=\"1.0\" encoding=\"UTF-8\"?><plist version=\"1.0\"><dict>"
                "<key>UiLanguage</key><string>en</string></dict></plist>\n";
            const char *single_line_sg =
                "<?xml version=\"1.0\" encoding=\"UTF-8\"?><plist version=\"1.0\"><dict>"
                "<key>UiLanguage</key><string>zh-SG</string></dict></plist>\n";
            char boot_en[16] = {0}, boot_sg[16] = {0};
            kk_linux_write_atomic(boot_plist, single_line_en, strlen(single_line_en), 1);
            kk_linux_boot_ui_language(boot_dir, boot_en, sizeof(boot_en));
            kk_linux_write_atomic(boot_plist, single_line_sg, strlen(single_line_sg), 1);
            kk_linux_boot_ui_language(boot_dir, boot_sg, sizeof(boot_sg));
            unlink(boot_plist);
            rmdir(boot_dir);
            if (strcmp(boot_en, "en") != 0 || strcmp(boot_sg, "zh-CN") != 0) {
                fprintf(stderr, "parity-selftest: boot_ui_language single-line plist failed (en='%s' sg='%s')\n",
                        boot_en, boot_sg);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            /* 3. Unified IM display names: runtime vs prefs & live re-localization (P1-3). */
            char im_rt[128] = "鬆馳耶魯", im_pr[128] = "鬆馳耶魯";
            kk_linux_localize_im_name("Generic-Relaxhk-cin", im_rt, "en", im_rt, sizeof(im_rt));
            kk_linux_prefs_im_name(&sess, "Generic-Relaxhk-cin", im_pr, "en", im_pr, sizeof(im_pr));
            if (strcmp(im_rt, "RelaxHK") != 0 || strcmp(im_pr, "RelaxHK Cantonese (鬆馳耶魯)") != 0) {
                fprintf(stderr, "parity-selftest: IM name SSOT mismatch (rt='%s' pr='%s')\n", im_rt, im_pr);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            /* 4. Per-user_dir shared mode isolation (P1-4). */
            char dir_a[] = "/tmp/keykey-isoA-XXXXXX";
            char dir_b[] = "/tmp/keykey-isoB-XXXXXX";
            if (!mkdtemp(dir_a) || !mkdtemp(dir_b)) {
                fprintf(stderr, "parity-selftest: mkdtemp isolation dirs failed\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            int iso_ok = 0;
            KkLinuxSession sa1, sb1, sa2;
            if (kk_linux_session_open(&sa1, data_dir, dir_a) == 0) {
                sa1.alphanumeric = 1;
                sa1.full_width = 1;
                kk_linux_share_input_mode(&sa1);
                if (kk_linux_session_open(&sb1, data_dir, dir_b) == 0) {
                    int b_clean = (sb1.alphanumeric == 0 && sb1.full_width == 0);
                    kk_linux_session_close(&sb1);
                    if (kk_linux_session_open(&sa2, data_dir, dir_a) == 0) {
                        int a_shared = (sa2.alphanumeric == 1 && sa2.full_width == 1);
                        kk_linux_session_close(&sa2);
                        iso_ok = b_clean && a_shared;
                    }
                }
                kk_linux_session_close(&sa1);
            }
            rmdir(dir_a);
            rmdir(dir_b);
            if (!iso_ok) {
                fprintf(stderr, "parity-selftest: per-user_dir shared mode isolation failed\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            /* 5. CUSTOM_EN_MAX_CANDS == 36 & custom_assoc physical line numbers after blank lines (P1-2). */
            char en36[2048];
            size_t epos = (size_t)snprintf(en36, sizeof(en36), "test\t");
            for (int i = 1; i <= 36; i++) {
                epos += (size_t)snprintf(en36 + epos, sizeof(en36) - epos, "%s詞%d", i > 1 ? "," : "", i);
            }
            en36[epos++] = '\n';
            en36[epos] = '\0';
            char *en36_norm = NULL;
            int w36 = 0, c36 = 0;
            char p_err[256] = {0};
            if (kk_linux_parse_custom_english((const unsigned char *)en36, epos, &en36_norm, &w36, &c36, p_err, sizeof(p_err)) != 0 ||
                w36 != 1 || c36 != 36) {
                fprintf(stderr, "parity-selftest: custom_english 36-candidate parity failed (w=%d c=%d err=%s)\n", w36, c36, p_err);
                free(en36_norm);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            free(en36_norm);

            const char *blank_assoc = "\n\n唔\t,,,\n";
            p_err[0] = '\0';
            if (kk_linux_parse_custom_assoc((const unsigned char *)blank_assoc, strlen(blank_assoc),
                                            NULL, NULL, NULL, p_err, sizeof(p_err)) == 0 ||
                !strstr(p_err, "Line 3 ")) {
                fprintf(stderr, "parity-selftest: custom_assoc blank-line numbering failed: '%s'\n", p_err);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }

            /* 6. Phrase import/export boolean return + real phrase count (P0-1). */
            if (kk_linux_phrase_import(&sess, "/tmp/keykey-nonexistent-phrases-999999.txt") != 0 ||
                kk_linux_phrase_export(&sess, sess.user_dir) != 0) {
                fprintf(stderr, "parity-selftest: phrase import/export did not return 0 on invalid path\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            char ph_exp[4200];
            snprintf(ph_exp, sizeof(ph_exp), "%s/export-check.txt", sess.user_dir);
            if (!kk_linux_phrase_add(&sess, "香港加油", "newyale:heung,gong,ga,yau") ||
                !kk_linux_phrase_export(&sess, ph_exp) ||
                kk_linux_phrase_count(&sess) < 1) {
                fprintf(stderr, "parity-selftest: phrase add/export/count check failed\n");
                unlink(ph_exp);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            unlink(ph_exp);

            /* 7. Explicit KEYKEY_DATA_DIR fail-fast (no silent fallback) & dynamic full-width conversion (P0-3, P0-4). */
            {
                const char *prev_dd = getenv("KEYKEY_DATA_DIR");
                char saved_dd[4096] = {0};
                if (prev_dd) snprintf(saved_dd, sizeof(saved_dd), "%s", prev_dd);
                setenv("KEYKEY_DATA_DIR", "/tmp/keykey-explicit-missing-data-dir-999999", 1);
                char resolved_dd[4096] = {0};
                int dd_rc = kk_resolve_data_dir(resolved_dd, sizeof(resolved_dd));
                if (prev_dd) setenv("KEYKEY_DATA_DIR", saved_dd, 1);
                else unsetenv("KEYKEY_DATA_DIR");
                if (dd_rc == 0) {
                    fprintf(stderr, "parity-selftest: kk_resolve_data_dir silently fell back to '%s' despite invalid KEYKEY_DATA_DIR\n",
                            resolved_dd);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
            }
            {
                /* Direct boundary tests of kk_linux_alloc_fullwidth_ascii: n=1, mixed UTF-8, and n=1500 (>4096B). */
                char *fw1 = kk_linux_alloc_fullwidth_ascii("a");
                char *fwm = kk_linux_alloc_fullwidth_ascii("a中 ");
                char src1500[1501];
                memset(src1500, 'x', 1499);
                src1500[1499] = ' ';
                src1500[1500] = '\0';
                char *fw1500 = kk_linux_alloc_fullwidth_ascii(src1500);
                size_t len1 = fw1 ? strlen(fw1) : 0;
                size_t len1500 = fw1500 ? strlen(fw1500) : 0;
                int direct_ok = fw1 && strcmp(fw1, "ａ") == 0 &&
                                fwm && strcmp(fwm, "ａ中　") == 0 &&
                                fw1500 && len1500 == 1500 * 3 &&
                                memcmp(fw1500, "\xEF\xBD\x98", 3) == 0 &&
                                memcmp(fw1500 + 1499 * 3, "\xE3\x80\x80", 3) == 0;
                if (!direct_ok) {
                    fprintf(stderr, "parity-selftest: kk_linux_alloc_fullwidth_ascii failed (len1=%zu got1='%s' len1500=%zu expected=4500)\n",
                            len1, fw1 ? fw1 : "(null)", len1500);
                    free(fw1);
                    free(fwm);
                    free(fw1500);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
                free(fw1);
                free(fwm);
                free(fw1500);
            }
            {
                /* End-to-end built-in BlendedMixed full-width ASCII token commit via handle_key_ex_inner. */
                char fw_dir[] = "/tmp/keykey-fwbm-XXXXXX";
                if (!mkdtemp(fw_dir)) {
                    fprintf(stderr, "parity-selftest: mkdtemp fw_dir failed\n");
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
                KkLinuxSession sfw;
                int fw_ok = 0;
                char got_fw[128] = {0};
                if (kk_linux_session_open(&sfw, data_dir, fw_dir) == 0) {
                    kk_linux_set_primary_im(&sfw, "BlendedMixed");
                    kk_session_clear(sfw.session);
                    kk_session_activate(sfw.session, sfw.runtime);
                    sfw.alphanumeric = 0;
                    sfw.full_width = 1;
                    KkSnapshot fwsnap;
                    kk_snapshot_init(&fwsnap);
                    const char *url = "www.gov.hk";
                    for (const char *p = url; *p; p++) {
                        kk_linux_handle_key(&sfw, (unsigned char)*p, 0, 0, &fwsnap);
                    }
                    kk_linux_handle_key(&sfw, 0xff0d, 0, 0, &fwsnap);
                    if (fwsnap.committed_text) {
                        snprintf(got_fw, sizeof(got_fw), "%s", fwsnap.committed_text);
                    }
                    fw_ok = strcmp(got_fw, "ｗｗｗ．ｇｏｖ．ｈｋ") == 0;
                    kk_snapshot_free(&fwsnap);
                    kk_linux_session_close(&sfw);
                }
                {
                    char p[320];
                    snprintf(p, sizeof(p), "%s/com.keykeywin.KeyKey.plist", fw_dir); unlink(p);
                    snprintf(p, sizeof(p), "%s/DataTables/Generic", fw_dir); rmdir(p);
                    snprintf(p, sizeof(p), "%s/DataTables", fw_dir); rmdir(p);
                    snprintf(p, sizeof(p), "%s/OVIMMandarinPackage", fw_dir); rmdir(p);
                    rmdir(fw_dir);
                }
                if (!fw_ok) {
                    fprintf(stderr, "parity-selftest: BlendedMixed full-width commit mismatch (got='%s' len=%zu expected='ｗｗｗ．ｇｏｖ．ｈｋ' len=30)\n",
                            got_fw, strlen(got_fw));
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
            }
            /* Verify kk_linux_import_cin fails closed and rolls back both brand-new and
             * pre-existing 0-byte .cin files when com.keykeywin.KeyKey.plist is a directory. */
            {
                char rb_dir[] = "/tmp/kk-cin-rb-XXXXXX";
                if (!mkdtemp(rb_dir)) {
                    fprintf(stderr, "parity-selftest: mkdtemp failed for import_cin rollback test\n");
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
                char src_dir[320], src_new[360], src_zero[360];
                char gplist[360], dt_dir[340], gen_dir[360], dest_new[400], dest_zero[400];
                snprintf(src_dir, sizeof(src_dir), "%s/src", rb_dir);
                snprintf(src_new, sizeof(src_new), "%s/rbnew.cin", src_dir);
                snprintf(src_zero, sizeof(src_zero), "%s/rbzero.cin", src_dir);
                snprintf(gplist, sizeof(gplist), "%s/com.keykeywin.KeyKey.plist", rb_dir);
                snprintf(dt_dir, sizeof(dt_dir), "%s/DataTables", rb_dir);
                snprintf(gen_dir, sizeof(gen_dir), "%s/Generic", dt_dir);
                snprintf(dest_new, sizeof(dest_new), "%s/rbnew.cin", gen_dir);
                snprintf(dest_zero, sizeof(dest_zero), "%s/rbzero.cin", gen_dir);
                mkdir(src_dir, 0755);
                const char *valid_cin =
                    "%ename RollbackTest\n"
                    "%cname 回滾測試\n"
                    "%keyname begin\n"
                    "a 日\n"
                    "%keyname end\n"
                    "%chardef begin\n"
                    "a 日\n"
                    "%chardef end\n";
                int rb_setup_ok =
                    (kk_linux_write_atomic(src_new, valid_cin, strlen(valid_cin), 1) == 0) &&
                    (kk_linux_write_atomic(src_zero, valid_cin, strlen(valid_cin), 1) == 0);
                KkLinuxSession srb;
                int rb_open_ok = rb_setup_ok && (kk_linux_session_open(&srb, data_dir, rb_dir) == 0);
                int rb_new_ok = 0;
                int rb_zero_ok = 0;
                if (rb_open_ok) {
                    unlink(gplist);
                    mkdir(gplist, 0755);
                    mkdir(dt_dir, 0755);
                    mkdir(gen_dir, 0755);

                    char rerr[256] = {0};
                    int rc_new = kk_linux_import_cin(&srb, src_new, rerr, sizeof(rerr));
                    rb_new_ok = (rc_new != 0) &&
                                (strstr(rerr, "Unable to persist .cin module configuration.") != NULL) &&
                                (access(dest_new, F_OK) != 0);

                    FILE *zf = fopen(dest_zero, "wb");
                    if (zf) fclose(zf);
                    rerr[0] = '\0';
                    int rc_zero = kk_linux_import_cin(&srb, src_zero, rerr, sizeof(rerr));
                    struct stat zst;
                    rb_zero_ok = (rc_zero != 0) &&
                                 (strstr(rerr, "Unable to persist .cin module configuration.") != NULL) &&
                                 (stat(dest_zero, &zst) == 0) &&
                                 S_ISREG(zst.st_mode) &&
                                 (zst.st_size == 0);

                    kk_linux_session_close(&srb);
                }
                unlink(dest_new);
                unlink(dest_zero);
                rmdir(gen_dir);
                rmdir(dt_dir);
                rmdir(gplist);
                unlink(src_new);
                unlink(src_zero);
                rmdir(src_dir);
                {
                    char p[360];
                    snprintf(p, sizeof(p), "%s/OVIMMandarinPackage", rb_dir);
                    rmdir(p);
                }
                rmdir(rb_dir);
                if (!rb_open_ok || !rb_new_ok || !rb_zero_ok) {
                    fprintf(stderr, "parity-selftest: kk_linux_import_cin rollback failed (open=%d new=%d zero=%d)\n",
                            rb_open_ok, rb_new_ok, rb_zero_ok);
                    kk_snapshot_free(&snap);
                    kk_linux_session_close(&sess);
                    return 1;
                }
            }
        }
        /* v1.2.1 parity: spoken HK Cantonese sentence bigrams, @E:gas -> 煤氣, canonical 12-item order + NewYale default suppression,
         * Cantonese-first Space=NextPage defaults vs single-page commit, 3 SmartCantonese flags default ON + explicit false override,
         * and collision guards (tlw, ngo, gam, hqi, rrr). */
        {
            char v121_dir[] = "/tmp/keykey-v121-XXXXXX";
            if (!mkdtemp(v121_dir)) {
                fprintf(stderr, "parity-selftest: cannot create temp dir for v1.2.1 check\n");
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            int v121_ok = 1;
            KkLinuxSession s121;
            if (kk_linux_session_open(&s121, data_dir, v121_dir) != 0) {
                fprintf(stderr, "parity-selftest: cannot open v1.2.1 fresh session\n");
                rmdir(v121_dir);
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
            KkSnapshot s121snap;
            kk_snapshot_init(&s121snap);

            /* 1. Fresh profile canonical 12-item IM order + absent-key NewYale suppression + localized labels. */
            {
                KkImInfo *all = NULL, *vis = NULL;
                int n_all = kk_linux_list_ims_all(&s121, 1, &all);
                int n_vis = kk_linux_list_ims_all(&s121, 0, &vis);
                if (n_all != 12 || n_vis != 11 ||
                    strcmp(all[0].identifier, "SmartCantonese") != 0 ||
                    strcmp(all[1].identifier, "BlendedMixed") != 0 ||
                    strcmp(all[2].identifier, "Generic-NewYale-cin") != 0 ||
                    !all[2].suppressed ||
                    strcmp(all[3].identifier, "Generic-Relaxhk-cin") != 0) {
                    fprintf(stderr, "parity-selftest: v1.2.1 fresh IM order/suppression mismatch (all=%d vis=%d #3=%s supp=%d)\n",
                            n_all, n_vis, n_all > 2 ? all[2].identifier : "", n_all > 2 ? all[2].suppressed : -1);
                    v121_ok = 0;
                }
                kk_linux_ims_free(all);
                kk_linux_ims_free(vis);

                char ny_hk[128] = {0}, ny_cn[128] = {0}, ny_en[128] = {0};
                kk_linux_localize_im_name("Generic-NewYale-cin", "", "zh-HK", ny_hk, sizeof(ny_hk));
                kk_linux_localize_im_name("Generic-NewYale-cin", "", "zh-CN", ny_cn, sizeof(ny_cn));
                kk_linux_localize_im_name("Generic-NewYale-cin", "", "en", ny_en, sizeof(ny_en));
                if (strcmp(ny_hk, "新耶魯（單字碼表）") != 0 ||
                    strcmp(ny_cn, "新耶鲁（单字码表）") != 0 ||
                    strcmp(ny_en, "NewYale (Single-Char Table)") != 0) {
                    fprintf(stderr, "parity-selftest: v1.2.1 NewYale localized names mismatch (hk='%s' cn='%s' en='%s')\n",
                            ny_hk, ny_cn, ny_en);
                    v121_ok = 0;
                }
            }

            /* 2. Spoken HK Cantonese sentence bigrams (v1.2.0 recooked KLM). */
            if (v121_ok) {
                static const struct { const char *keys; const char *want; } k_canto_sents[] = {
                    { "ngogokdak", "我覺得" },
                    { "keoiwaa", "佢話" },
                    { "yatgo", "一個" },
                    { "mji", "唔知" },
                };
                for (size_t k = 0; k < sizeof(k_canto_sents) / sizeof(k_canto_sents[0]) && v121_ok; k++) {
                    for (const char *p = k_canto_sents[k].keys; *p; p++) {
                        kk_linux_handle_key(&s121, (unsigned char)*p, 0, 0, &s121snap);
                    }
                    if (!s121snap.candidate_visible || s121snap.candidate_count < 1 ||
                        strcmp(s121snap.candidates[0], k_canto_sents[k].want) != 0) {
                        fprintf(stderr, "parity-selftest: v1.2.1 spoken Cantonese '%s' expected #1 '%s', got '%s'\n",
                                k_canto_sents[k].keys, k_canto_sents[k].want,
                                s121snap.candidate_count > 0 ? s121snap.candidates[0] : "");
                        v121_ok = 0;
                    }
                    kk_session_clear(s121.session);
                    kk_session_activate(s121.session, s121.runtime);
                }
            }

            /* 3. SmartCantonese 3 helpers default ON (mgs -> 唔該晒, dunglc -> 凍檸茶, lei -> 你) + collision guards (ngo, gam). */
            if (v121_ok) {
                static const struct { const char *keys; const char *want; int must_be_first; } k_helpers[] = {
                    { "mgs", "唔該晒", 0 },
                    { "dunglc", "凍檸茶", 0 },
                    { "lei", "你", 0 },
                    { "ngo", "我", 1 },
                    { "gam", "今", 0 },
                };
                for (size_t k = 0; k < sizeof(k_helpers) / sizeof(k_helpers[0]) && v121_ok; k++) {
                    for (const char *p = k_helpers[k].keys; *p; p++) {
                        kk_linux_handle_key(&s121, (unsigned char)*p, 0, 0, &s121snap);
                    }
                    int found = 0;
                    if (k_helpers[k].must_be_first) {
                        found = (s121snap.candidate_count > 0 && strcmp(s121snap.candidates[0], k_helpers[k].want) == 0);
                    } else {
                        for (uint32_t i = 0; i < s121snap.candidate_count; i++) {
                            if (strcmp(s121snap.candidates[i], k_helpers[k].want) == 0) { found = 1; break; }
                        }
                    }
                    if (!found) {
                        fprintf(stderr, "parity-selftest: v1.2.1 SmartCantonese '%s' missing '%s' (first='%s')\n",
                                k_helpers[k].keys, k_helpers[k].want,
                                s121snap.candidate_count > 0 ? s121snap.candidates[0] : "");
                        v121_ok = 0;
                    }
                    kk_session_clear(s121.session);
                    kk_session_activate(s121.session, s121.runtime);
                }
            }

            /* 4. Space = NextPage default on SmartCantonese, BlendedMixed, HanyuPinyin + single-page Space commit on BlendedMixed hqi & Cangjie 3 hqi + @E:gas -> 煤氣. */
            if (v121_ok) {
                /* 4a. SmartCantonese default Space=NextPage vs explicit true commit. */
                for (const char *p = "mgoi "; *p; p++) kk_linux_handle_key(&s121, (unsigned char)*p, 0, 0, &s121snap);
                if (!s121snap.candidate_visible || s121snap.current_page != 1) {
                    fprintf(stderr, "parity-selftest: v1.2.1 SmartCantonese default Space did not flip page\n");
                    v121_ok = 0;
                }
                kk_session_clear(s121.session);
                kk_session_activate(s121.session, s121.runtime);

                /* 4b. Explicit false override for 3 SmartCantonese flags & explicit true Space commit respected (seed-missing-only). */
                if (v121_ok) {
                    KkPlist *sc = kk_linux_plist_open(&s121, "SmartCantonese");
                    kk_linux_plist_set_bool(sc, "FuzzyLazySounds", 0);
                    kk_linux_plist_set_bool(sc, "EnablePhonologicalAbbreviations", 0);
                    kk_linux_plist_set_bool(sc, "EnableMixedPhonologicalAbbreviations", 0);
                    kk_linux_plist_set_bool(sc, "UseSpaceAsFirstCandidateSelectionKey", 1);
                    kk_linux_plist_write(sc);
                    kk_linux_plist_close(sc);
                    kk_linux_reload(&s121);
                    for (const char *p = "mgoi "; *p; p++) kk_linux_handle_key(&s121, (unsigned char)*p, 0, 0, &s121snap);
                    if (!s121snap.committed_text || strcmp(s121snap.committed_text, "唔該") != 0) {
                        fprintf(stderr, "parity-selftest: v1.2.1 explicit SmartCantonese Space=commit override failed\n");
                        v121_ok = 0;
                    }
                    for (const char *p = "mgs"; *p; p++) kk_linux_handle_key(&s121, (unsigned char)*p, 0, 0, &s121snap);
                    int mgs_leaked = 0;
                    for (uint32_t i = 0; i < s121snap.candidate_count; i++) {
                        if (strcmp(s121snap.candidates[i], "唔該晒") == 0) mgs_leaked = 1;
                    }
                    if (mgs_leaked) {
                        fprintf(stderr, "parity-selftest: v1.2.1 explicit EnablePhonologicalAbbreviations=false was ignored\n");
                        v121_ok = 0;
                    }
                    kk_session_clear(s121.session);
                    kk_session_activate(s121.session, s121.runtime);
                }

                /* 4c. BlendedMixed: @E:gas -> 煤氣 (· 英譯), single-page hqi + Space -> 我, multi-page rrr + Space -> page 1, opt-in Space=commit -> 品. */
                if (v121_ok) {
                    kk_linux_set_primary_im(&s121, "BlendedMixed");
                    kk_session_clear(s121.session);
                    kk_session_activate(s121.session, s121.runtime);
                    for (const char *p = "gas"; *p; p++) kk_linux_handle_key(&s121, (unsigned char)*p, 0, 0, &s121snap);
                    int found_gas = 0;
                    for (uint32_t i = 0; i < s121snap.candidate_count; i++) {
                        if (strcmp(s121snap.candidates[i], "煤氣") == 0 &&
                            i < s121snap.candidate_annotation_count && s121snap.candidate_annotations[i] &&
                            strstr(s121snap.candidate_annotations[i], "英譯") != NULL) {
                            found_gas = 1;
                            break;
                        }
                    }
                    if (!found_gas) {
                        fprintf(stderr, "parity-selftest: v1.2.1 BlendedMixed 'gas' missing 煤氣 (· 英譯)\n");
                        v121_ok = 0;
                    }
                    kk_linux_handle_key(&s121, 0xff1b, 0, 0, &s121snap);

                    for (const char *p = "hqi "; *p; p++) kk_linux_handle_key(&s121, (unsigned char)*p, 0, 0, &s121snap);
                    if (!s121snap.committed_text || strcmp(s121snap.committed_text, "我") != 0) {
                        fprintf(stderr, "parity-selftest: v1.2.1 BlendedMixed single-page hqi + Space did not commit 我 (got='%s')\n",
                                s121snap.committed_text ? s121snap.committed_text : "");
                        v121_ok = 0;
                    }

                    KkPlist *bmp = kk_linux_plist_open(&s121, "BlendedMixed");
                    kk_linux_plist_set_bool(bmp, "UseSpaceAsFirstCandidateSelectionKey", 1);
                    kk_linux_plist_write(bmp);
                    kk_linux_plist_close(bmp);
                    kk_linux_reload(&s121);
                    for (const char *p = "rrr "; *p; p++) kk_linux_handle_key(&s121, (unsigned char)*p, 0, 0, &s121snap);
                    if (!s121snap.committed_text || strcmp(s121snap.committed_text, "品") != 0) {
                        fprintf(stderr, "parity-selftest: v1.2.1 BlendedMixed explicit Space=commit did not commit 品\n");
                        v121_ok = 0;
                    }
                }

                /* 4d. Pure Cangjie 3 keeps classic single-page Space commit (`hqi ` -> `我`). */
                if (v121_ok) {
                    kk_linux_set_primary_im(&s121, "Generic-cj-cin");
                    kk_session_clear(s121.session);
                    kk_session_activate(s121.session, s121.runtime);
                    for (const char *p = "hqi "; *p; p++) kk_linux_handle_key(&s121, (unsigned char)*p, 0, 0, &s121snap);
                    if (!s121snap.committed_text || strcmp(s121snap.committed_text, "我") != 0) {
                        fprintf(stderr, "parity-selftest: v1.2.1 pure Cangjie 3 hqi + Space did not commit 我\n");
                        v121_ok = 0;
                    }
                }

                /* 4e. PrimaryInputMethod == Generic-NewYale-cin keeps NewYale unsuppressed (12 visible). */
                if (v121_ok) {
                    kk_linux_set_primary_im(&s121, "Generic-NewYale-cin");
                    KkImInfo *vis2 = NULL;
                    int n_vis2 = kk_linux_list_ims_all(&s121, 0, &vis2);
                    kk_linux_ims_free(vis2);
                    if (n_vis2 != 12) {
                        fprintf(stderr, "parity-selftest: v1.2.1 NewYale suppressed even when PrimaryInputMethod=Generic-NewYale-cin (vis=%d)\n", n_vis2);
                        v121_ok = 0;
                    }
                }
            }

            kk_snapshot_free(&s121snap);
            kk_linux_session_close(&s121);
            {
                char p[320];
                snprintf(p, sizeof(p), "%s/com.keykeywin.KeyKey.plist", v121_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/com.keykeywin.KeyKey.SmartCantonese.plist", v121_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/com.keykeywin.KeyKey.BlendedMixed.plist", v121_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/SmartMandarinUserData.db", v121_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/SmartMandarinUserData.db-wal", v121_dir); unlink(p);
                snprintf(p, sizeof(p), "%s/SmartMandarinUserData.db-shm", v121_dir); unlink(p);
                rmdir(v121_dir);
            }
            if (!v121_ok) {
                kk_snapshot_free(&snap);
                kk_linux_session_close(&sess);
                return 1;
            }
        }
        printf("parity-selftest OK\n");
        kk_snapshot_free(&snap);
        kk_linux_session_close(&sess);
        return 0;
    }

    if (list_ims) {
        KkImInfo *ims = NULL;
        int n = kk_linux_list_ims_all(&sess, 0, &ims);
        for (int i = 0; i < n; i++) {
            printf("%s\t%s\n", ims[i].identifier, ims[i].localized_name);
        }
        kk_linux_ims_free(ims);
        kk_linux_session_close(&sess);
        return 0;
    }

    if (!keys) {
        usage(stderr);
        kk_linux_session_close(&sess);
        return 2;
    }

    char committed[8192] = {0};
    KkSnapshot snap;
    kk_snapshot_init(&snap);
    for (const unsigned char *p = (const unsigned char *)keys; *p; p++) {
        uint32_t keyval = *p;
        if (*p == '\n') {
            keyval = 0xff0d;
        } else if (*p == '\t') {
            keyval = 0xff09;
        } else if (*p == 0x1b) {
            keyval = 0xff1b;
        } else if (*p == 0x08) {
            keyval = 0xff08;
        }
        kk_linux_handle_key(&sess, keyval, 0, 0, &snap);
        if (snap.committed_text && snap.committed_text[0]) {
            strncat(committed, snap.committed_text, sizeof(committed) - strlen(committed) - 1);
        }
    }

    printf("committed=%s\n", committed);
    printf("composing=%s\n", snap.composing_text ? snap.composing_text : "");
    printf("candidates=");
    for (uint32_t i = 0; i < snap.candidate_count; i++) {
        if (i) {
            printf("|");
        }
        printf("%s", snap.candidates[i]);
    }
    printf("\n");
    if (snap.candidate_annotation_count > 0 && snap.candidate_annotations) {
        printf("annotations=");
        for (uint32_t i = 0; i < snap.candidate_annotation_count; i++) {
            if (i) {
                printf("|");
            }
            printf("%s", snap.candidate_annotations[i] ? snap.candidate_annotations[i] : "");
        }
        printf("\n");
    }
    printf("handled=%d visible=%d\n", snap.handled, snap.candidate_visible);

    kk_snapshot_free(&snap);
    kk_linux_session_close(&sess);
    return 0;
}
