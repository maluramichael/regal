#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "../src/games.h"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void) {
    GameList l = {0};
    games_add(&l, L"Strategie", L"Aufstieg des Hexenk\u00f6nigs\u2122", L"C:/x/a.lnk");
    games_add(&l, L"Aufbau", L"caesar III", L"C:/x/c.lnk");
    games_add(&l, L"Aufbau", L"Anno 1602", L"C:/x/b.lnk");
    games_add(&l, L"Shooter", L"Blood", L"C:/x/d.lnk");
    CHECK(l.n == 4);

    /* UTF-8 wie vom Indexer, CRLF wie auf Windows geschrieben, eine unbekannte Zeile */
    const char *idx = "Aufstieg des Hexenk\xc3\xb6nigs\xe2\x84\xa2|a1b2c3d4e5f6.jpg|0.703|0.150\r\n"
                      "Unbekannt|ffffffffffff.jpg|0.700|0.100\r\n"
                      "Blood|0123456789ab.jpg|0.000|0.000\r\n";
    CHECK(games_apply_index(&l, idx) == 2);
    CHECK(strcmp(l.items[0].atlas, "a1b2c3d4e5f6.jpg") == 0);
    CHECK(l.items[0].fa > 0.702f && l.items[0].fa < 0.704f);
    CHECK(l.items[0].sa > 0.149f && l.items[0].sa < 0.151f);
    CHECK(l.items[1].atlas[0] == 0);          /* caesar III ohne Zeile */
    CHECK(strcmp(l.items[3].atlas, "0123456789ab.jpg") == 0);

    games_sort(&l);
    CHECK(wcscmp(l.items[0].name, L"Anno 1602") == 0);
    CHECK(wcscmp(l.items[2].name, L"Blood") == 0);
    CHECK(wcscmp(l.items[3].name, L"caesar III") == 0);   /* Groß/klein egal */

    int out[8];
    CHECK(games_filter(&l, NULL, out) == 4);
    CHECK(games_filter(&l, L"Aufbau", out) == 2 && out[0] == 0 && out[1] == 3);
    CHECK(games_filter(&l, L"Rennen", out) == 0);

    int n = games_filter(&l, NULL, out);
    CHECK(games_jump(&l, out, n, L'C') == 3);
    CHECK(games_jump(&l, out, n, L'b') == 2);
    CHECK(games_jump(&l, out, n, L'z') == -1);
    CHECK(games_jump(&l, out, 0, L'a') == -1);

    games_free(&l);
    if (fails) { printf("%d Fehler\n", fails); return 1; }
    printf("test_games ok\n");
    return 0;
}
