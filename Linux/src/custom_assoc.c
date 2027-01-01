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

typedef struct {
    AssocHead *items;
    int count;
    int cap;
    int *slots;
    int slot_cap;
} AssocTable;

static uint32_t fnv1a_str(const char *s);

static void assoc_table_free(AssocTable *tbl) {
    free(tbl->items);
    free(tbl->slots);
    memset(tbl, 0, sizeof(*tbl));
}

static int assoc_table_rehash(AssocTable *tbl, int next_cap) {
    int *next_slots = (int *)malloc((size_t)next_cap * sizeof(int));
    if (!next_slots) return -1;
    for (int i = 0; i < next_cap; i++) next_slots[i] = -1;
    uint32_t mask = (uint32_t)(next_cap - 1);
    for (int i = 0; i < tbl->count; i++) {
        uint32_t idx = fnv1a_str(tbl->items[i].head) & mask;
        while (next_slots[idx] >= 0) {
            idx = (idx + 1u) & mask;
        }
        next_slots[idx] = i;
    }
    free(tbl->slots);
    tbl->slots = next_slots;
    tbl->slot_cap = next_cap;
    return 0;
}

static int is_trim_ws(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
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

static int is_nbsp_utf8(const char *s) {
    return starts_with_utf8(s, "\xC2\xA0");
}

static int is_fullwidth_space(const char *s) {
    return starts_with_utf8(s, "\xE3\x80\x80");
}

static int trim_ws_prefix_len(const char *s) {
    if (!s || !*s) return 0;
    if (is_trim_ws((unsigned char)*s)) return 1;
    if (is_nbsp_utf8(s)) return 2;
    if (is_fullwidth_space(s)) return 3;
    return 0;
}

static int trim_ws_suffix_len(const char *start, const char *end) {
    if (!start || !end || end <= start) return 0;
    if (is_trim_ws((unsigned char)end[-1])) return 1;
    if (end - start >= 2 && (unsigned char)end[-2] == 0xC2 && (unsigned char)end[-1] == 0xA0) return 2;
    if (end - start >= 3 && is_fullwidth_space(end - 3)) return 3;
    return 0;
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
    if (is_nbsp_utf8(s)) return 2;
    if (is_fullwidth_space(s) || is_fullwidth_colon(s) || is_fullwidth_comma(s) || is_ideo_comma(s)) return 3;
    return 0;
}

static int tail_sep_len(const char *s) {
    unsigned char c = (unsigned char)*s;
    if (!c) return 0;
    if (c == ',' || c == '\t' || c == ' ') return 1;
    if (is_nbsp_utf8(s)) return 2;
    if (is_fullwidth_space(s) || is_fullwidth_comma(s) || is_ideo_comma(s)) return 3;
    return 0;
}


static AssocHead *find_head(AssocTable *tbl, const char *head) {
    if (tbl->slot_cap == 0) {
        if (assoc_table_rehash(tbl, 128) != 0) return NULL;
    }
    uint32_t mask = (uint32_t)(tbl->slot_cap - 1);
    uint32_t idx = fnv1a_str(head) & mask;
    while (tbl->slots[idx] >= 0) {
        int pos = tbl->slots[idx];
        if (!strcmp(tbl->items[pos].head, head)) return &tbl->items[pos];
        idx = (idx + 1u) & mask;
    }
    if ((tbl->count + 1) * 2 > tbl->slot_cap) {
        int next_cap = tbl->slot_cap * 2;
        if (next_cap <= tbl->slot_cap || assoc_table_rehash(tbl, next_cap) != 0) {
            return NULL;
        }
        mask = (uint32_t)(tbl->slot_cap - 1);
        idx = fnv1a_str(head) & mask;
        while (tbl->slots[idx] >= 0) {
            idx = (idx + 1u) & mask;
        }
    }
    if (tbl->count >= tbl->cap) {
        int next = tbl->cap ? tbl->cap * 2 : 64;
        AssocHead *grown = (AssocHead *)realloc(tbl->items, (size_t)next * sizeof(AssocHead));
        if (!grown) return NULL;
        tbl->items = grown;
        tbl->cap = next;
    }
    int pos = tbl->count++;
    AssocHead *h = &tbl->items[pos];
    memset(h, 0, sizeof(*h));
    snprintf(h->head, sizeof(h->head), "%s", head);
    tbl->slots[idx] = pos;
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

    AssocTable table;
    memset(&table, 0, sizeof(table));
    int line_no = 0;
    char *cur = text;
    while (cur) {
        char *nl = strchr(cur, '\n');
        if (nl) *nl = 0;
        line_no++;
        char *start = cur;
        int ws_step = 0;
        while ((ws_step = trim_ws_prefix_len(start)) > 0) {
            start += ws_step;
        }
        char *end = start + strlen(start);
        while ((ws_step = trim_ws_suffix_len(start, end)) > 0) {
            end -= ws_step;
        }
        *end = 0;
        if (!start[0] || start[0] == '#' || start[0] == ';' || (start[0] == '/' && start[1] == '/')) {
            cur = nl ? (nl + 1) : NULL;
            continue;
        }
        if (((unsigned char)start[0] <= 0x1f) || (unsigned char)start[0] == 0x7f ||
            ((unsigned char)start[0] == 0xc2 && (unsigned char)start[1] >= 0x80 && (unsigned char)start[1] <= 0x9f)) {
            snprintf(err, err_len, "Line %d contains an invalid control character.", line_no);
            assoc_table_free(&table);
            free(text);
            return -1;
        }

        int head_len = utf8_len((unsigned char)start[0]);
        if (head_len <= 0 || (int)strlen(start) <= head_len) {
            snprintf(err, err_len, "Line %d is incomplete (expected a 2+ character phrase or 'head<TAB>tail1,tail2').", line_no);
            assoc_table_free(&table);
            free(text);
            return -1;
        }
        char head[8] = {0};
        memcpy(head, start, (size_t)head_len);
        AssocHead *h = find_head(&table, head);
        if (!h) {
            snprintf(err, err_len, "Out of memory.");
            assoc_table_free(&table);
            free(text);
            return -1;
        }
        const char *after = start + head_len;
        int dlen = delim_len(after);
        if (dlen > 0) {
            while (*after && delim_len(after)) after += delim_len(after);
            if (!*after) {
                snprintf(err, err_len, "Line %d has no continuation tails after the delimiter.", line_no);
                assoc_table_free(&table);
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
                        assoc_table_free(&table);
                        free(text);
                        return -1;
                    }
                    p += len;
                }
                char buf[68];
                size_t tlen = (size_t)(p - tok);
                if (tlen >= sizeof(buf)) {
                    snprintf(err, err_len, "Line %d contains an invalid or overly long tail (>16 characters).", line_no);
                    assoc_table_free(&table);
                    free(text);
                    return -1;
                }
                memcpy(buf, tok, tlen);
                buf[tlen] = 0;
                if (add_tail(h, buf, err, err_len, line_no) != 0) {
                    assoc_table_free(&table);
                    free(text);
                    return -1;
                }
            }
            if (!saw_tail) {
                snprintf(err, err_len, "Line %d has no valid continuation tails.", line_no);
                assoc_table_free(&table);
                free(text);
                return -1;
            }
        } else {
            for (const char *p = after; *p; ) {
                if (tail_sep_len(p) || trim_ws_prefix_len(p) > 0) {
                    snprintf(err, err_len, "Line %d contains unexpected whitespace or delimiter inside a phrase.", line_no);
                    assoc_table_free(&table);
                    free(text);
                    return -1;
                }
                int len = utf8_len((unsigned char)*p);
                if (len <= 0) {
                    snprintf(err, err_len, "Line %d contains an invalid control character.", line_no);
                    assoc_table_free(&table);
                    free(text);
                    return -1;
                }
                p += len;
            }
            if (add_tail(h, after, err, err_len, line_no) != 0) {
                snprintf(err, err_len, "Line %d contains an invalid or overly long phrase (>17 characters).", line_no);
                assoc_table_free(&table);
                free(text);
                return -1;
            }
        }
        cur = nl ? (nl + 1) : NULL;
    }

    size_t cap = 64;
    for (int i = 0; i < table.count; i++) {
        cap += strlen(table.items[i].head) + 4;
        for (int t = 0; t < table.items[i].tail_count; t++) cap += strlen(table.items[i].tails[t]) + 2;
    }
    char *out = (char *)malloc(cap);
    if (!out) {
        assoc_table_free(&table);
        free(text);
        snprintf(err, err_len, "Out of memory.");
        return -1;
    }
    size_t used = 0;
    int total_heads = 0, total_tails = 0;
    for (int i = 0; i < table.count; i++) {
        if (table.items[i].tail_count == 0) continue;
        total_heads++;
        total_tails += table.items[i].tail_count;
        size_t hlen = strlen(table.items[i].head);
        memcpy(out + used, table.items[i].head, hlen);
        used += hlen;
        out[used++] = '\t';
        for (int t = 0; t < table.items[i].tail_count; t++) {
            if (t) out[used++] = ',';
            size_t tlen = strlen(table.items[i].tails[t]);
            memcpy(out + used, table.items[i].tails[t], tlen);
            used += tlen;
        }
        out[used++] = '\n';
    }
    out[used] = 0;
    assoc_table_free(&table);
    free(text);
    if (total_heads == 0 || total_tails == 0) {
        free(out);
        snprintf(err, err_len, "No valid associated-phrase entries were found in the file.");
        return -1;
    }
    if (used > ASSOC_MAX_BYTES) {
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

#define CUSTOM_EN_MAX_CANDS 36
#define CUSTOM_EN_MAX_SCALARS 24

typedef struct {
    char word[32];
    char cands[CUSTOM_EN_MAX_CANDS][104];
    int cand_count;
} CustomEnWord;

typedef struct {
    CustomEnWord *items;
    int count;
    int cap;
    int *slots;
    int slot_cap;
} CustomEnTable;

static int is_en_key_delim_len(const char *s) {
    unsigned char c = (unsigned char)*s;
    if (!c) return 0;
    if (c == '\t' || c == ' ' || c == '=' || c == ':') return 1;
    if (is_nbsp_utf8(s)) return 2;
    if (is_fullwidth_space(s) || is_fullwidth_colon(s)) return 3;
    return 0;
}

static int is_en_cand_sep_len(const char *s) {
    unsigned char c = (unsigned char)*s;
    if (!c) return 0;
    if (c == ',' || c == ';' || c == '\t' || c == '/' || c == '|' || c == ' ') return 1;
    if (is_nbsp_utf8(s)) return 2;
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

static uint32_t fnv1a_str(const char *s) {
    uint32_t h = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        h ^= *p;
        h *= 16777619u;
    }
    return h;
}

static void custom_en_table_free(CustomEnTable *tbl) {
    free(tbl->items);
    free(tbl->slots);
    memset(tbl, 0, sizeof(*tbl));
}

static int custom_en_table_rehash(CustomEnTable *tbl, int next_cap) {
    int *next_slots = (int *)malloc((size_t)next_cap * sizeof(int));
    if (!next_slots) return -1;
    for (int i = 0; i < next_cap; i++) next_slots[i] = -1;
    uint32_t mask = (uint32_t)(next_cap - 1);
    for (int i = 0; i < tbl->count; i++) {
        uint32_t idx = fnv1a_str(tbl->items[i].word) & mask;
        while (next_slots[idx] >= 0) {
            idx = (idx + 1u) & mask;
        }
        next_slots[idx] = i;
    }
    free(tbl->slots);
    tbl->slots = next_slots;
    tbl->slot_cap = next_cap;
    return 0;
}

static CustomEnWord *find_en_word(CustomEnTable *tbl, const char *word) {
    if (tbl->slot_cap == 0) {
        if (custom_en_table_rehash(tbl, 128) != 0) return NULL;
    }
    uint32_t mask = (uint32_t)(tbl->slot_cap - 1);
    uint32_t idx = fnv1a_str(word) & mask;
    while (tbl->slots[idx] >= 0) {
        int pos = tbl->slots[idx];
        if (!strcmp(tbl->items[pos].word, word)) {
            return &tbl->items[pos];
        }
        idx = (idx + 1u) & mask;
    }
    if ((tbl->count + 1) * 2 > tbl->slot_cap) {
        int next_cap = tbl->slot_cap * 2;
        if (next_cap <= tbl->slot_cap || custom_en_table_rehash(tbl, next_cap) != 0) {
            return NULL;
        }
        mask = (uint32_t)(tbl->slot_cap - 1);
        idx = fnv1a_str(word) & mask;
        while (tbl->slots[idx] >= 0) {
            idx = (idx + 1u) & mask;
        }
    }
    if (tbl->count >= tbl->cap) {
        int next = tbl->cap ? tbl->cap * 2 : 64;
        CustomEnWord *grown = (CustomEnWord *)realloc(tbl->items, (size_t)next * sizeof(CustomEnWord));
        if (!grown) return NULL;
        tbl->items = grown;
        tbl->cap = next;
    }
    int pos = tbl->count++;
    CustomEnWord *entry = &tbl->items[pos];
    memset(entry, 0, sizeof(*entry));
    snprintf(entry->word, sizeof(entry->word), "%s", word);
    tbl->slots[idx] = pos;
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

    CustomEnTable table;
    memset(&table, 0, sizeof(table));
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
        int ws_step = 0;
        while ((ws_step = trim_ws_prefix_len(start)) > 0) {
            start += ws_step;
        }
        char *end = start + strlen(start);
        while ((ws_step = trim_ws_suffix_len(start, end)) > 0) {
            end -= ws_step;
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
                custom_en_table_free(&table);
                free(text);
                return -1;
            }
            char key[32];
            for (size_t i = 0; i < key_len; i++) {
                unsigned char ch = (unsigned char)start[i];
                if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'))) {
                    snprintf(err, err_len, "Line %d English key must contain only ASCII letters A-Z.", line_no);
                    custom_en_table_free(&table);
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
                custom_en_table_free(&table);
                free(text);
                return -1;
            }
            CustomEnWord *entry = find_en_word(&table, key);
            if (!entry) {
                snprintf(err, err_len, "Out of memory.");
                custom_en_table_free(&table);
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
                        custom_en_table_free(&table);
                        free(text);
                        return -1;
                    }
                    p += clen;
                }
                const char *t_end = p;
                while (tok < t_end && (ws_step = trim_ws_prefix_len(tok)) > 0 && tok + ws_step <= t_end) {
                    tok += ws_step;
                }
                while ((ws_step = trim_ws_suffix_len(tok, t_end)) > 0) {
                    t_end -= ws_step;
                }
                size_t tlen = (size_t)(t_end - tok);
                if (tlen == 0) continue;
                if (tok[0] == '=' || tok[0] == ':' || starts_with_utf8(tok, "\xEF\xBC\x9A")) {
                    snprintf(err, err_len, "Line %d translation candidate cannot start with '=', ':', or '：'.", line_no);
                    custom_en_table_free(&table);
                    free(text);
                    return -1;
                }
                char buf[104];
                if (tlen >= sizeof(buf)) {
                    snprintf(err, err_len, "Line %d contains an invalid or overly long translation (>24 characters).", line_no);
                    custom_en_table_free(&table);
                    free(text);
                    return -1;
                }
                memcpy(buf, tok, tlen);
                buf[tlen] = 0;
                int ctrl = 0;
                int scalars = utf8_scalars(buf, &ctrl);
                if (scalars <= 0 || scalars > CUSTOM_EN_MAX_SCALARS || ctrl || is_c1_control_utf8(buf)) {
                    snprintf(err, err_len, "Line %d contains an invalid or overly long translation (>24 characters).", line_no);
                    custom_en_table_free(&table);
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
                custom_en_table_free(&table);
                free(text);
                return -1;
            }
        }
        cur = nl ? (nl + 1) : NULL;
    }

    size_t cap = 64;
    for (int i = 0; i < table.count; i++) {
        cap += strlen(table.items[i].word) + 4;
        for (int c = 0; c < table.items[i].cand_count; c++) cap += strlen(table.items[i].cands[c]) + 2;
    }
    char *out = (char *)malloc(cap);
    if (!out) {
        custom_en_table_free(&table);
        free(text);
        snprintf(err, err_len, "Out of memory.");
        return -1;
    }
    size_t used = 0;
    int total_words = 0, total_cands = 0;
    for (int i = 0; i < table.count; i++) {
        if (table.items[i].cand_count == 0) continue;
        total_words++;
        total_cands += table.items[i].cand_count;
        size_t wlen = strlen(table.items[i].word);
        memcpy(out + used, table.items[i].word, wlen);
        used += wlen;
        out[used++] = '\t';
        for (int c = 0; c < table.items[i].cand_count; c++) {
            if (c) out[used++] = ',';
            size_t clen = strlen(table.items[i].cands[c]);
            memcpy(out + used, table.items[i].cands[c], clen);
            used += clen;
        }
        out[used++] = '\n';
    }
    out[used] = 0;
    custom_en_table_free(&table);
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
