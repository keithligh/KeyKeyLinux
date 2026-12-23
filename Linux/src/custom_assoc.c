/* Custom associated-phrase table parser matching KeyKeyMac PlistStore. */
#include "keykey_linux.h"

#include <ctype.h>
#include <iconv.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ASSOC_MAX_BYTES (4 * 1024 * 1024)
#define ASSOC_MAX_TAILS 72
#define ASSOC_MAX_TAIL_SCALARS 16

typedef struct {
    char head[8];
    char tails[ASSOC_MAX_TAILS][68];
    int tail_count;
} AssocHead;

static int is_trim_ws(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == 0xA0;
}

static int is_head_delim_ascii(unsigned char c) {
    return c == ' ' || c == '\t' || c == '=' || c == ':' || c == ',';
}

static int utf8_len(unsigned char c) {
    if (c < 0x80) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 0;
}

static int utf8_scalars(const char *s, int *control) {
    int n = 0;
    *control = 0;
    while (*s) {
        unsigned char c = (unsigned char)*s;
        int len = utf8_len(c);
        if (len <= 0) return -1;
        for (int i = 1; i < len; i++) {
            if (((unsigned char)s[i] & 0xC0) != 0x80) return -1;
        }
        if (len == 1 && (c < 0x20 || c == 0x7F)) {
            *control = 1;
            return -1;
        }
        s += len;
        n++;
    }
    return n;
}

static int starts_with_utf8(const char *s, const char *prefix) {
    return strncmp(s, prefix, strlen(prefix)) == 0;
}

static int is_fullwidth_space(const char *s) {
    return starts_with_utf8(s, "\xE3\x80\x80");
}

static int is_fullwidth_colon(const char *s) {
    return starts_with_utf8(s, "\xEF\xBC\x9A");
}

static int is_fullwidth_comma(const char *s) {
    return starts_with_utf8(s, "\xEF\xBC\x8C");
}

static int is_ideo_comma(const char *s) {
    return starts_with_utf8(s, "\xE3\x80\x81");
}

static int delim_len(const char *s) {
    unsigned char c = (unsigned char)*s;
    if (!c) return 0;
    if (is_head_delim_ascii(c) || is_trim_ws(c)) return 1;
    if (is_fullwidth_space(s) || is_fullwidth_colon(s) || is_fullwidth_comma(s) || is_ideo_comma(s)) return 3;
    return 0;
}

static int tail_sep_len(const char *s) {
    unsigned char c = (unsigned char)*s;
    if (!c) return 0;
    if (c == ',' || c == '\t' || c == ' ' || c == 0xA0) return 1;
    if (is_fullwidth_space(s) || is_fullwidth_comma(s) || is_ideo_comma(s)) return 3;
    return 0;
}

static char *decode_bytes(const unsigned char *bytes, size_t n, char *err, size_t err_len) {
    if (n >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) {
        bytes += 3;
        n -= 3;
    }
    if (n >= 2 && ((bytes[0] == 0xFF && bytes[1] == 0xFE) || (bytes[0] == 0xFE && bytes[1] == 0xFF))) {
        const char *from = (bytes[0] == 0xFF) ? "UTF-16LE" : "UTF-16BE";
        iconv_t cd = iconv_open("UTF-8", from);
        if (cd == (iconv_t)-1) {
            snprintf(err, err_len, bytes[0] == 0xFF ? "Invalid UTF-16LE encoding." : "Invalid UTF-16BE encoding.");
            return NULL;
        }
        size_t inleft = n - 2;
        char *inbuf = (char *)(bytes + 2);
        size_t outcap = n * 2 + 8;
        char *out = (char *)malloc(outcap);
        char *outbuf = out;
        size_t outleft = outcap - 1;
        if (!out || iconv(cd, &inbuf, &inleft, &outbuf, &outleft) == (size_t)-1) {
            iconv_close(cd);
            free(out);
            snprintf(err, err_len, bytes[0] == 0xFF ? "Invalid UTF-16LE encoding." : "Invalid UTF-16BE encoding.");
            return NULL;
        }
        iconv_close(cd);
        *outbuf = 0;
        return out;
    }

    int utf8_ok = 1;
    for (size_t i = 0; i < n; ) {
        int len = utf8_len(bytes[i]);
        if (len <= 0 || i + (size_t)len > n) {
            utf8_ok = 0;
            break;
        }
        for (int k = 1; k < len; k++) {
            if ((bytes[i + (size_t)k] & 0xC0) != 0x80) {
                utf8_ok = 0;
                break;
            }
        }
        if (!utf8_ok) break;
        i += (size_t)len;
    }
    if (memchr(bytes, 0, n)) {
        snprintf(err, err_len, "Binary NUL character detected in custom associated-phrase file.");
        return NULL;
    }
    if (utf8_ok) {
        char *out = (char *)malloc(n + 1);
        if (!out) return NULL;
        memcpy(out, bytes, n);
        out[n] = 0;
        return out;
    }

    iconv_t cd = iconv_open("UTF-8", "BIG5-HKSCS");
    if (cd == (iconv_t)-1) cd = iconv_open("UTF-8", "CP950");
    if (cd == (iconv_t)-1) {
        snprintf(err, err_len, "Unsupported or corrupt text encoding (expected UTF-8, UTF-16, or Big5/CP950).");
        return NULL;
    }
    size_t inleft = n;
    char *inbuf = (char *)bytes;
    size_t outcap = n * 3 + 8;
    char *out = (char *)malloc(outcap);
    char *outbuf = out;
    size_t outleft = outcap - 1;
    if (!out || iconv(cd, &inbuf, &inleft, &outbuf, &outleft) == (size_t)-1) {
        iconv_close(cd);
        free(out);
        snprintf(err, err_len, "Unsupported or corrupt text encoding (expected UTF-8, UTF-16, or Big5/CP950).");
        return NULL;
    }
    iconv_close(cd);
    *outbuf = 0;
    return out;
}

static AssocHead *find_head(AssocHead **heads, int *count, int *cap, const char *head) {
    for (int i = 0; i < *count; i++) {
        if (!strcmp((*heads)[i].head, head)) return &(*heads)[i];
    }
    if (*count >= *cap) {
        int next = *cap ? *cap * 2 : 64;
        AssocHead *grown = (AssocHead *)realloc(*heads, (size_t)next * sizeof(AssocHead));
        if (!grown) return NULL;
        *heads = grown;
        *cap = next;
    }
    AssocHead *h = &(*heads)[(*count)++];
    memset(h, 0, sizeof(*h));
    snprintf(h->head, sizeof(h->head), "%s", head);
    return h;
}

static int add_tail(AssocHead *h, const char *tok, char *err, size_t err_len, int line) {
    int control = 0;
    int scalars = utf8_scalars(tok, &control);
    if (scalars <= 0 || scalars > ASSOC_MAX_TAIL_SCALARS) {
        snprintf(err, err_len, "Line %d contains an invalid or overly long tail (>16 characters).", line);
        return -1;
    }
    for (int i = 0; i < h->tail_count; i++) {
        if (!strcmp(h->tails[i], tok)) return 0;
    }
    if (h->tail_count >= ASSOC_MAX_TAILS) return 0;
    snprintf(h->tails[h->tail_count++], sizeof(h->tails[0]), "%s", tok);
    return 0;
}

int kk_linux_parse_custom_assoc(const unsigned char *bytes, size_t n,
                                char **normalized, int *heads, int *tails,
                                char *err, size_t err_len) {
    if (normalized) *normalized = NULL;
    if (heads) *heads = 0;
    if (tails) *tails = 0;
    if (!bytes || n == 0) {
        snprintf(err, err_len, "The custom associated-phrase file is empty.");
        return -1;
    }
    if (n > ASSOC_MAX_BYTES) {
        snprintf(err, err_len, "The custom associated-phrase file exceeds the 4 MiB size limit.");
        return -1;
    }
    char *text = decode_bytes(bytes, n, err, err_len);
    if (!text) return -1;

    AssocHead *table = NULL;
    int head_count = 0;
    int head_cap = 0;
    int line_no = 0;
    char *save = NULL;
    for (char *line = strtok_r(text, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        line_no++;
        char *start = line;
        while (*start && (is_trim_ws((unsigned char)*start) || is_fullwidth_space(start))) {
            start += is_fullwidth_space(start) ? 3 : 1;
        }
        char *end = start + strlen(start);
        while (end > start) {
            if (is_trim_ws((unsigned char)end[-1])) {
                end--;
                continue;
            }
            if (end - start >= 3 && is_fullwidth_space(end - 3)) {
                end -= 3;
                continue;
            }
            break;
        }
        *end = 0;
        if (!start[0]) continue;
        if (start[0] == '#' || start[0] == ';' || (start[0] == '/' && start[1] == '/')) continue;
        if (((unsigned char)start[0] <= 0x1f) || (unsigned char)start[0] == 0x7f ||
            ((unsigned char)start[0] == 0xc2 && (unsigned char)start[1] >= 0x80 && (unsigned char)start[1] <= 0x9f)) {
            snprintf(err, err_len, "Line %d contains an invalid control character.", line_no);
            free(table);
            free(text);
            return -1;
        }

        int head_len = utf8_len((unsigned char)start[0]);
        if (head_len <= 0 || (int)strlen(start) <= head_len) {
            snprintf(err, err_len, "Line %d is incomplete (expected a 2+ character phrase or 'head<TAB>tail1,tail2').", line_no);
            free(table);
            free(text);
            return -1;
        }
        char head[8] = {0};
        memcpy(head, start, (size_t)head_len);
        AssocHead *h = find_head(&table, &head_count, &head_cap, head);
        if (!h) {
            snprintf(err, err_len, "Out of memory.");
            free(table);
            free(text);
            return -1;
        }
        const char *after = start + head_len;
        int dlen = delim_len(after);
        if (dlen > 0) {
            while (*after && delim_len(after)) after += delim_len(after);
            if (!*after) {
                snprintf(err, err_len, "Line %d has no continuation tails after the delimiter.", line_no);
                free(table);
                free(text);
                return -1;
            }
            const char *p = after;
            int saw_tail = 0;
            while (*p) {
                while (*p && tail_sep_len(p)) p += tail_sep_len(p);
                if (!*p) break;
                saw_tail = 1;
                const char *tok = p;
                while (*p && !tail_sep_len(p)) {
                    int len = utf8_len((unsigned char)*p);
                    if (len <= 0) {
                        snprintf(err, err_len, "Line %d contains an invalid control character.", line_no);
                        free(table);
                        free(text);
                        return -1;
                    }
                    p += len;
                }
                char buf[68];
                size_t tlen = (size_t)(p - tok);
                if (tlen >= sizeof(buf)) {
                    snprintf(err, err_len, "Line %d contains an invalid or overly long tail (>16 characters).", line_no);
                    free(table);
                    free(text);
                    return -1;
                }
                memcpy(buf, tok, tlen);
                buf[tlen] = 0;
                if (add_tail(h, buf, err, err_len, line_no) != 0) {
                    free(table);
                    free(text);
                    return -1;
                }
            }
            if (!saw_tail) {
                snprintf(err, err_len, "Line %d has no valid continuation tails.", line_no);
                free(table);
                free(text);
                return -1;
            }
        } else {
            for (const char *p = after; *p; ) {
                if (tail_sep_len(p) || is_trim_ws((unsigned char)*p)) {
                    snprintf(err, err_len, "Line %d contains unexpected whitespace or delimiter inside a phrase.", line_no);
                    free(table);
                    free(text);
                    return -1;
                }
                int len = utf8_len((unsigned char)*p);
                if (len <= 0) {
                    snprintf(err, err_len, "Line %d contains an invalid control character.", line_no);
                    free(table);
                    free(text);
                    return -1;
                }
                p += len;
            }
            if (add_tail(h, after, err, err_len, line_no) != 0) {
                snprintf(err, err_len, "Line %d contains an invalid or overly long phrase (>17 characters).", line_no);
                free(table);
                free(text);
                return -1;
            }
        }
    }

    size_t cap = 64;
    for (int i = 0; i < head_count; i++) {
        cap += strlen(table[i].head) + 4;
        for (int t = 0; t < table[i].tail_count; t++) cap += strlen(table[i].tails[t]) + 2;
    }
    char *out = (char *)malloc(cap);
    if (!out) {
        free(table);
        free(text);
        snprintf(err, err_len, "Out of memory.");
        return -1;
    }
    out[0] = 0;
    int total_heads = 0, total_tails = 0;
    for (int i = 0; i < head_count; i++) {
        if (table[i].tail_count == 0) continue;
        total_heads++;
        total_tails += table[i].tail_count;
        strcat(out, table[i].head);
        strcat(out, "\t");
        for (int t = 0; t < table[i].tail_count; t++) {
            if (t) strcat(out, ",");
            strcat(out, table[i].tails[t]);
        }
        strcat(out, "\n");
    }
    free(table);
    free(text);
    if (total_heads == 0 || total_tails == 0) {
        free(out);
        snprintf(err, err_len, "No valid associated-phrase entries were found in the file.");
        return -1;
    }
    if (strlen(out) > ASSOC_MAX_BYTES) {
        free(out);
        snprintf(err, err_len, "The custom associated-phrase file exceeds the 4 MiB normalized UTF-8 size limit.");
        return -1;
    }
    if (normalized) *normalized = out;
    else free(out);
    if (heads) *heads = total_heads;
    if (tails) *tails = total_tails;
    return 0;
}
