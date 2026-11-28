#ifndef REGAL_SCAN_H
#define REGAL_SCAN_H
#include "games.h"

/* dir NULL = All-Users-Desktop. Liefert die Anzahl gefundener Verknüpfungen. */
int scan_desktop(GameList *l, const wchar_t *dir);

#endif
