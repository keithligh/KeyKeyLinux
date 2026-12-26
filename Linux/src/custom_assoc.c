/* Custom associated-phrase table parser for KeyKey. */
#include "keykey_linux.h"

#include <ctype.h>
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
    /* KeyKey associated-phrase import decodes with CinHelper first. */
    char *text = kk_linux_decode_traditional_text(bytes, n, err, err_len);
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

#define CUSTOM_EN_MAX_CANDS 24
#define CUSTOM_EN_MAX_SCALARS 24

typedef struct {
    char word[32];
    char cands[CUSTOM_EN_MAX_CANDS][104];
    int cand_count;
} CustomEnWord;

static int is_en_key_delim_len(const char *s) {
    unsigned char c = (unsigned char)*s;
    if (!c) return 0;
    if (c == '\t' || c == ' ' || c == '=' || c == ':') return 1;
    if (is_fullwidth_space(s) || is_fullwidth_colon(s)) return 3;
    return 0;
}

static int is_en_cand_sep_len(const char *s) {
    unsigned char c = (unsigned char)*s;
    if (!c) return 0;
    if (c == ',' || c == ';' || c == '\t' || c == '/' || c == '|' || c == ' ') return 1;
    if (is_fullwidth_space(s) || is_fullwidth_comma(s) || is_ideo_comma(s) ||
        starts_with_utf8(s, "\xEF\xBC\x9B")) return 3;
    return 0;
}

static int is_c1_control_utf8(const char *s) {
    const unsigned char *u = (const unsigned char *)s;
    while (*u) {
        if (*u < 0x20 || *u == 0x7F) return 1;
        if (*u == 0xC2 && u[1] >= 0x80 && u[1] <= 0x9F) return 1;
        int len = utf8_len(*u);
        if (len <= 0) return 1;
        u += len;
    }
    return 0;
}

static CustomEnWord *find_en_word(CustomEnWord **list, int *count, int *cap, const char *word) {
    for (int i = 0; i < *count; i++) {
        if (!strcmp((*list)[i].word, word)) return &(*list)[i];
    }
    if (*count >= *cap) {
        int next = *cap ? *cap * 2 : 64;
        CustomEnWord *grown = (CustomEnWord *)realloc(*list, (size_t)next * sizeof(CustomEnWord));
        if (!grown) return NULL;
        *list = grown;
        *cap = next;
    }
    CustomEnWord *entry = &(*list)[(*count)++];
    memset(entry, 0, sizeof(*entry));
    snprintf(entry->word, sizeof(entry->word), "%s", word);
    return entry;
}

int kk_linux_parse_custom_english(const unsigned char *bytes, size_t n,
                                  char **normalized, int *words, int *cands,
                                  char *err, size_t err_len) {
    if (normalized) *normalized = NULL;
    if (words) *words = 0;
    if (cands) *cands = 0;
    if (!bytes || n == 0) {
        snprintf(err, err_len, "The custom English translation file is empty.");
        return -1;
    }
    if (n > ASSOC_MAX_BYTES) {
        snprintf(err, err_len, "The custom English translation file exceeds the 4 MiB size limit.");
        return -1;
    }
    char *text = kk_linux_decode_traditional_text(bytes, n, err, err_len);
    if (!text) return -1;

    CustomEnWord *table = NULL;
    int word_count = 0;
    int word_cap = 0;
    int line_no = 0;
    char *cur = text;
    while (cur) {
        char *nl = strchr(cur, '\n');
        if (nl) *nl = 0;
        line_no++;
        char *start = cur;
        if (line_no == 1 && starts_with_utf8(start, "\xEF\xBB\xBF")) {
            start += 3;
        }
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
        if (start[0] && start[0] != '#' && start[0] != ';' && !(start[0] == '/' && start[1] == '/')) {
            char *delim = start;
            while (*delim && !is_en_key_delim_len(delim)) {
                delim++;
            }
            size_t key_len = (size_t)(delim - start);
            if (!*delim || key_len == 0 || key_len > 24) {
                snprintf(err, err_len, "Line %d must start with a 1-24 letter English word followed by TAB, '=', or space.", line_no);
                free(table);
                free(text);
                return -1;
            }
            char key[32];
            for (size_t i = 0; i < key_len; i++) {
                unsigned char ch = (unsigned char)start[i];
                if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'))) {
                    snprintf(err, err_len, "Line %d English key must contain only ASCII letters A-Z.", line_no);
                    free(table);
                    free(text);
                    return -1;
                }
                key[i] = (char)((ch >= 'A' && ch <= 'Z') ? (ch - 'A' + 'a') : ch);
            }
            key[key_len] = 0;

            const char *val = delim;
            while (*val && is_en_key_delim_len(val)) {
                val += is_en_key_delim_len(val);
            }
            if (!*val) {
                snprintf(err, err_len, "Line %d has no translations after the English word.", line_no);
                free(table);
                free(text);
                return -1;
            }
            CustomEnWord *entry = find_en_word(&table, &word_count, &word_cap, key);
            if (!entry) {
                snprintf(err, err_len, "Out of memory.");
                free(table);
                free(text);
                return -1;
            }

            const char *p = val;
            int found_any = 0;
            while (*p) {
                int slen = is_en_cand_sep_len(p);
                while (*p && slen > 0) {
                    p += slen;
                    slen = is_en_cand_sep_len(p);
                }
                if (!*p) break;
                const char *tok = p;
                while (*p && !is_en_cand_sep_len(p)) {
                    int clen = utf8_len((unsigned char)*p);
                    if (clen <= 0) {
                        snprintf(err, err_len, "Line %d contains an invalid or overly long translation (>24 characters).", line_no);
                        free(table);
                        free(text);
                        return -1;
                    }
                    p += clen;
                }
                const char *t_end = p;
                while (tok < t_end && (is_trim_ws((unsigned char)*tok) || is_fullwidth_space(tok))) {
                    tok += is_fullwidth_space(tok) ? 3 : 1;
                }
                while (t_end > tok) {
                    if (is_trim_ws((unsigned char)t_end[-1])) {
                        t_end--;
                        continue;
                    }
                    if (t_end - tok >= 3 && is_fullwidth_space(t_end - 3)) {
                        t_end -= 3;
                        continue;
                    }
                    break;
                }
                size_t tlen = (size_t)(t_end - tok);
                if (tlen == 0) continue;
                if (tok[0] == '=' || tok[0] == ':' || starts_with_utf8(tok, "\xEF\xBC\x9A")) {
                    snprintf(err, err_len, "Line %d translation candidate cannot start with '=', ':', or '：'.", line_no);
                    free(table);
                    free(text);
                    return -1;
                }
                char buf[104];
                if (tlen >= sizeof(buf)) {
                    snprintf(err, err_len, "Line %d contains an invalid or overly long translation (>24 characters).", line_no);
                    free(table);
                    free(text);
                    return -1;
                }
                memcpy(buf, tok, tlen);
                buf[tlen] = 0;
                int ctrl = 0;
                int scalars = utf8_scalars(buf, &ctrl);
                if (scalars <= 0 || scalars > CUSTOM_EN_MAX_SCALARS || ctrl || is_c1_control_utf8(buf)) {
                    snprintf(err, err_len, "Line %d contains an invalid or overly long translation (>24 characters).", line_no);
                    free(table);
                    free(text);
                    return -1;
                }
                found_any = 1;
                int dup = 0;
                for (int i = 0; i < entry->cand_count; i++) {
                    if (!strcmp(entry->cands[i], buf)) {
                        dup = 1;
                        break;
                    }
                }
                if (!dup && entry->cand_count < CUSTOM_EN_MAX_CANDS) {
                    snprintf(entry->cands[entry->cand_count++], sizeof(entry->cands[0]), "%s", buf);
                }
            }
            if (!found_any) {
                snprintf(err, err_len, "Line %d has no valid translation candidates.", line_no);
                free(table);
                free(text);
                return -1;
            }
        }
        cur = nl ? (nl + 1) : NULL;
    }

    size_t cap = 64;
    for (int i = 0; i < word_count; i++) {
        cap += strlen(table[i].word) + 4;
        for (int c = 0; c < table[i].cand_count; c++) cap += strlen(table[i].cands[c]) + 2;
    }
    char *out = (char *)malloc(cap);
    if (!out) {
        free(table);
        free(text);
        snprintf(err, err_len, "Out of memory.");
        return -1;
    }
    size_t used = 0;
    int total_words = 0, total_cands = 0;
    for (int i = 0; i < word_count; i++) {
        if (table[i].cand_count == 0) continue;
        total_words++;
        total_cands += table[i].cand_count;
        size_t wlen = strlen(table[i].word);
        memcpy(out + used, table[i].word, wlen);
        used += wlen;
        out[used++] = '\t';
        for (int c = 0; c < table[i].cand_count; c++) {
            if (c) out[used++] = ',';
            size_t clen = strlen(table[i].cands[c]);
            memcpy(out + used, table[i].cands[c], clen);
            used += clen;
        }
        out[used++] = '\n';
    }
    out[used] = 0;
    free(table);
    free(text);
    if (total_words == 0 || total_cands == 0) {
        free(out);
        snprintf(err, err_len, "No valid English translation entries were found in the file.");
        return -1;
    }
    if (used > ASSOC_MAX_BYTES) {
        free(out);
        snprintf(err, err_len, "The custom English translation file exceeds the 4 MiB normalized UTF-8 size limit.");
        return -1;
    }
    if (normalized) *normalized = out;
    else free(out);
    if (words) *words = total_words;
    if (cands) *cands = total_cands;
    return 0;
}
