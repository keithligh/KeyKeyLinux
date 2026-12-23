/* Linux text helpers for KeyKey: ICU NFC + iconv CP950 / Big5-HKSCS.
 * Zero extra Cargo crates; links Ubuntu inbox libicu and glibc iconv.
 */

#include <errno.h>
#include <iconv.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unicode/unorm2.h>
#include <unicode/ustring.h>
#include <unicode/utypes.h>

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

    UErrorCode status = U_ZERO_ERROR;
    int32_t u16_cap = (int32_t)utf8_len + 8;
    UChar *u16 = (UChar *)malloc((size_t)u16_cap * sizeof(UChar));
    if (!u16) {
        return -1;
    }
    int32_t u16_len = 0;
    u_strFromUTF8(u16, u16_cap, &u16_len, utf8, (int32_t)utf8_len, &status);
    if (status == U_BUFFER_OVERFLOW_ERROR) {
        free(u16);
        status = U_ZERO_ERROR;
        u16_cap = u16_len + 8;
        u16 = (UChar *)malloc((size_t)u16_cap * sizeof(UChar));
        if (!u16) {
            return -1;
        }
        u_strFromUTF8(u16, u16_cap, &u16_len, utf8, (int32_t)utf8_len, &status);
    }
    if (U_FAILURE(status)) {
        free(u16);
        return -1;
    }

    const UNormalizer2 *nfc = unorm2_getNFCInstance(&status);
    if (U_FAILURE(status) || !nfc) {
        free(u16);
        return -1;
    }

    status = U_ZERO_ERROR;
    int32_t nfc_len = unorm2_normalize(nfc, u16, u16_len, NULL, 0, &status);
    if (status != U_BUFFER_OVERFLOW_ERROR && U_FAILURE(status)) {
        free(u16);
        return -1;
    }
    status = U_ZERO_ERROR;
    UChar *nfc_buf = (UChar *)malloc((size_t)(nfc_len + 8) * sizeof(UChar));
    if (!nfc_buf) {
        free(u16);
        return -1;
    }
    nfc_len = unorm2_normalize(nfc, u16, u16_len, nfc_buf, nfc_len + 8, &status);
    free(u16);
    if (U_FAILURE(status)) {
        free(nfc_buf);
        return -1;
    }

    status = U_ZERO_ERROR;
    int32_t utf8_out_len = 0;
    u_strToUTF8(NULL, 0, &utf8_out_len, nfc_buf, nfc_len, &status);
    if (status != U_BUFFER_OVERFLOW_ERROR && U_FAILURE(status)) {
        free(nfc_buf);
        return -1;
    }
    status = U_ZERO_ERROR;
    char *utf8_out = (char *)malloc((size_t)utf8_out_len + 1);
    if (!utf8_out) {
        free(nfc_buf);
        return -1;
    }
    u_strToUTF8(utf8_out, utf8_out_len + 1, &utf8_out_len, nfc_buf, nfc_len, &status);
    free(nfc_buf);
    if (U_FAILURE(status)) {
        free(utf8_out);
        return -1;
    }
    *out_utf8 = utf8_out;
    *out_len = (size_t)utf8_out_len;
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
