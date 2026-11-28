#include <stdlib.h>
#include <string.h>
#include <wctype.h>
#include "games.h"

void games_add(GameList *l, const wchar_t *group, const wchar_t *name, const wchar_t *lnk) {
    if (l->n == l->cap) {
        int cap = l->cap ? l->cap * 2 : 64;
        Game *p = realloc(l->items, (size_t)cap * sizeof *p);
        if (!p) return;
        l->items = p;
        l->cap = cap;
    }
    Game *g = &l->items[l->n++];
    memset(g, 0, sizeof *g);
    wcsncpy(g->group, group, 63);
    wcsncpy(g->name, name, 127);
    wcsncpy(g->lnk, lnk, 259);
}

/* UTF-8 nach UTF-16, nur BMP (reicht für Spielenamen); kaputte Bytes werden zu '?'. */
static void utf8_to_w(const char *s, size_t len, wchar_t *out, size_t cap) {
    size_t o = 0;
    for (size_t i = 0; i < len && o + 1 < cap;) {
        unsigned char c = (unsigned char)s[i];
        unsigned cp = '?';
        int extra = c < 0x80 ? 0 : (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : (c >> 3) == 30 ? 3 : -1;
        if (extra < 0 || i + (size_t)extra >= len + (extra == 0)) { i++; out[o++] = '?'; continue; }
        cp = extra == 0 ? c : extra == 1 ? (c & 0x1Fu) : extra == 2 ? (c & 0x0Fu) : (c & 0x07u);
        for (int k = 1; k <= extra; k++) cp = (cp << 6) | ((unsigned char)s[i + k] & 0x3Fu);
        i += (size_t)extra + 1;
        out[o++] = cp > 0xFFFF ? L'?' : (wchar_t)cp;
    }
    out[o] = 0;
}

int games_apply_index(GameList *l, const char *text) {
    int hits = 0;
    while (*text) {
        const char *end = strchr(text, '\n');
        size_t len = end ? (size_t)(end - text) : strlen(text);
        size_t n = len;
        if (n && text[n - 1] == '\r') n--;
        const char *bar1 = memchr(text, '|', n);
        if (bar1) {
            const char *rest = bar1 + 1;
            const char *bar2 = memchr(rest, '|', n - (size_t)(rest - text));
            wchar_t name[128];
            utf8_to_w(text, (size_t)(bar1 - text), name, 128);
            for (int i = 0; bar2 && i < l->n; i++) {
                Game *g = &l->items[i];
                if (wcscmp(g->name, name) != 0) continue;
                size_t al = (size_t)(bar2 - rest);
                if (al >= sizeof g->atlas) break;
                memcpy(g->atlas, rest, al);
                g->atlas[al] = 0;
                char *after;
                g->fa = strtof(bar2 + 1, &after);
                g->sa = *after == '|' ? strtof(after + 1, NULL) : 0.0f;
                hits++;
                break;
            }
        }
        text += len + (end ? 1 : 0);
    }
    return hits;
}

static int cmp_name(const void *a, const void *b) {
    const wchar_t *x = ((const Game *)a)->name, *y = ((const Game *)b)->name;
    for (; *x && *y; x++, y++) {
        wint_t cx = towlower(*x), cy = towlower(*y);
        if (cx != cy) return cx < cy ? -1 : 1;
    }
    return *x ? 1 : (*y ? -1 : 0);
}

void games_sort(GameList *l) { qsort(l->items, (size_t)l->n, sizeof *l->items, cmp_name); }

int games_filter(const GameList *l, const wchar_t *group, int *out) {
    int n = 0;
    for (int i = 0; i < l->n; i++)
        if (!group || wcscmp(l->items[i].group, group) == 0) out[n++] = i;
    return n;
}

int games_jump(const GameList *l, const int *idx, int n, wchar_t ch) {
    wint_t c = towlower(ch);
    for (int i = 0; i < n; i++)
        if (towlower(l->items[idx[i]].name[0]) == c) return i;
    return -1;
}

void games_free(GameList *l) {
    free(l->items);
    l->items = NULL;
    l->n = l->cap = 0;
}
