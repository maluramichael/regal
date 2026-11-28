/* Spieleliste: Verknüpfungen plus Daten aus boxes\index.txt. Ohne windows.h (testbar). */
#ifndef REGAL_GAMES_H
#define REGAL_GAMES_H
#include <wchar.h>

typedef struct {
    wchar_t name[128], group[64], lnk[260];
    char atlas[32];        /* Dateiname in boxes\, leer = kein Atlas (Platzhalter) */
    float fa, sa;          /* Seitenverhältnis Front/Rücken, 0 = fehlt */
} Game;
typedef struct { Game *items; int n, cap; } GameList;

void games_add(GameList *l, const wchar_t *group, const wchar_t *name, const wchar_t *lnk);
int  games_apply_index(GameList *l, const char *utf8_text);   /* Anzahl zugeordneter Zeilen */
void games_sort(GameList *l);                                 /* nach Name, Groß/klein egal */
int  games_filter(const GameList *l, const wchar_t *group, int *out_idx);  /* group NULL = Alle */
int  games_jump(const GameList *l, const int *idx, int n, wchar_t ch);     /* Position in idx oder -1 */
void games_free(GameList *l);

#endif
