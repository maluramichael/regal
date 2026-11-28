#ifndef REGAL_TEXCACHE_H
#define REGAL_TEXCACHE_H
#include "games.h"

void tc_init(const GameList *g, const wchar_t *boxes_dir);
void tc_want(const int *idx, int n, int center);   /* Mitte ±12 anfordern, nach Abstand */
void tc_pump(void);                                /* Haupt-Thread: max. 2 Uploads pro Bild */
unsigned tc_get(int game);                         /* 0 = noch nicht da oder kaputt */
int tc_loaded(void);                               /* Anzahl hochgeladener Texturen */
void tc_shutdown(void);

#endif
