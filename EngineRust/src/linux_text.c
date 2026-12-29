/* Linux text helpers for KeyKey: GLib NFC + glibc iconv CP950 / Big5-HKSCS.
 * Zero extra Cargo crates; links system libglib-2.0 (stable SONAME across
 * Ubuntu and Fedora releases) and glibc iconv.
 */

#include <errno.h>
#include <glib.h>
#include <iconv.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int iconv_convert(const char *tocode, const char *fromcode,
                         const char *inbuf_src, size_t inleft_src,
                         char **out_owned, size_t *out_len) {
    iconv_t cd = iconv_open(tocode, fromcode);
    if (cd == (iconv_t)-1) {
        return -1;
    }

    size_t cap = inleft_src * 4 + 16;
    char *out = (char *)malloc(cap);
    if (!out) {
        iconv_close(cd);
        return -1;
    }

    char *inbuf = (char *)inbuf_src;
    size_t inleft = inleft_src;
    char *outptr = out;
    size_t outleft = cap;

    while (inleft > 0) {
        size_t rc = iconv(cd, &inbuf, &inleft, &outptr, &outleft);
        if (rc != (size_t)-1) {
            break;
        }
        if (errno == E2BIG) {
            size_t used = (size_t)(outptr - out);
            size_t new_cap = cap * 2 + 16;
            char *grown = (char *)realloc(out, new_cap);
            if (!grown) {
                free(out);
                iconv_close(cd);
                return -1;
            }
            out = grown;
            cap = new_cap;
            outptr = out + used;
            outleft = cap - used;
            continue;
        }
        free(out);
        iconv_close(cd);
        return -1;
    }

    /* Flush shift state. */
    if (iconv(cd, NULL, NULL, &outptr, &outleft) == (size_t)-1) {
        free(out);
        iconv_close(cd);
        return -1;
    }

    iconv_close(cd);
    *out_len = (size_t)(outptr - out);
    *out_owned = out;
    return 0;
}

int kk_linux_normalize_nfc(const char *utf8, size_t utf8_len, char **out_utf8, size_t *out_len) {
    if (!utf8 || !out_utf8 || !out_len) {
        return -1;
    }
    if (utf8_len == 0) {
        *out_utf8 = NULL;
        *out_len = 0;
        return 0;
    }

    if (memchr(utf8, '\0', utf8_len) == NULL) {
        if (!g_utf8_validate(utf8, (gssize)utf8_len, NULL)) {
            return -1;
        }
        gchar *norm = g_utf8_normalize(utf8, (gssize)utf8_len, G_NORMALIZE_NFC);
        if (!norm) {
            return -1;
        }
        size_t nlen = strlen(norm);
        char *owned = (char *)malloc(nlen + 1);
        if (!owned) {
            g_free(norm);
            return -1;
        }
        memcpy(owned, norm, nlen + 1);
        g_free(norm);
        *out_utf8 = owned;
        *out_len = nlen;
        return 0;
    }

    /* Handle interior NUL bytes losslessly by normalizing each NUL-delimited slice. */
    size_t cap = utf8_len + 16;
    size_t used = 0;
    char *owned = (char *)malloc(cap);
    if (!owned) {
        return -1;
    }

    size_t pos = 0;
    while (pos < utf8_len) {
        const char *nul = (const char *)memchr(utf8 + pos, '\0', utf8_len - pos);
        size_t seg_len = nul ? (size_t)(nul - (utf8 + pos)) : (utf8_len - pos);
        if (seg_len > 0) {
            if (!g_utf8_validate(utf8 + pos, (gssize)seg_len, NULL)) {
                free(owned);
                return -1;
            }
            gchar *norm = g_utf8_normalize(utf8 + pos, (gssize)seg_len, G_NORMALIZE_NFC);
            if (!norm) {
                free(owned);
                return -1;
            }
            size_t nlen = strlen(norm);
            size_t need = used + nlen + (nul ? 1 : 0) + 1;
            if (need > cap) {
                size_t next_cap = cap * 2 + need;
                char *grown = (char *)realloc(owned, next_cap);
                if (!grown) {
                    g_free(norm);
                    free(owned);
                    return -1;
                }
                owned = grown;
                cap = next_cap;
            }
            memcpy(owned + used, norm, nlen);
            used += nlen;
            g_free(norm);
        }
        if (nul) {
            if (used + 2 > cap) {
                size_t next_cap = cap * 2 + 16;
                char *grown = (char *)realloc(owned, next_cap);
                if (!grown) {
                    free(owned);
                    return -1;
                }
                owned = grown;
                cap = next_cap;
            }
            owned[used++] = '\0';
            pos += seg_len + 1;
        } else {
            pos += seg_len;
        }
    }

    owned[used] = '\0';
    *out_utf8 = owned;
    *out_len = used;
    return 0;
}

int kk_linux_is_cp950_encodable(const char *utf8, size_t utf8_len) {
    if (!utf8) {
        return 0;
    }
    if (utf8_len == 0) {
        return 1;
    }
    char *encoded = NULL;
    size_t encoded_len = 0;
    if (iconv_convert("CP950", "UTF-8", utf8, utf8_len, &encoded, &encoded_len) != 0) {
        return 0;
    }
    /* Round-trip to reject silent substitutions. */
    char *round = NULL;
    size_t round_len = 0;
    int ok = 0;
    if (iconv_convert("UTF-8", "CP950", encoded, encoded_len, &round, &round_len) == 0) {
        ok = (round_len == utf8_len && memcmp(round, utf8, utf8_len) == 0);
    }
    free(encoded);
    free(round);
    return ok;
}

int kk_linux_decode_cp950_strict(const uint8_t *bytes, size_t len, char **out_utf8, size_t *out_len) {
    if (!out_utf8 || !out_len) {
        return -1;
    }
    if (!bytes || len == 0) {
        *out_utf8 = NULL;
        *out_len = 0;
        return 0;
    }
    if (iconv_convert("UTF-8", "CP950", (const char *)bytes, len, out_utf8, out_len) == 0) {
        return 0;
    }
    if (iconv_convert("UTF-8", "BIG5-HKSCS", (const char *)bytes, len, out_utf8, out_len) == 0) {
        return 0;
    }
    return -1;
}

void kk_linux_free(void *p) {
    free(p);
}
