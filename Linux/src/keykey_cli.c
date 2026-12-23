/* Headless KeyKey CLI for Ubuntu smoke tests and scripting. */
#include "keykey_linux.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(void) {
    fprintf(stderr,
            "Usage: keykey-cli [--data-dir DIR] [--user-dir DIR] [--im ID] --keys STRING\n"
            "       keykey-cli --list-ims\n");
}

int main(int argc, char **argv) {
    const char *data_dir = NULL;
    const char *user_dir = NULL;
    const char *im = NULL;
    const char *keys = NULL;
    int list_ims = 0;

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
        } else if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            usage();
            return 0;
        } else {
            usage();
            return 2;
        }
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

    if (list_ims) {
        KkImInfo ims[32];
        int n = kk_linux_available_ims(&sess, ims, 32);
        for (int i = 0; i < n; i++) {
            printf("%s\t%s\n", ims[i].identifier, ims[i].localized_name);
        }
        kk_linux_session_close(&sess);
        return 0;
    }

    if (!keys) {
        usage();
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
    printf("handled=%d visible=%d\n", snap.handled, snap.candidate_visible);

    kk_snapshot_free(&snap);
    kk_linux_session_close(&sess);
    return 0;
}
