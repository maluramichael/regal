#ifndef REGAL_PICK_H
#define REGAL_PICK_H
#include "gfx.h"

enum { PICK_NONE, PICK_PLAY, PICK_CLOSE };

void pick_open(int game);
int pick_active(void);
int pick_game(void);
void pick_close(void);
void pick_flip(void);
int pick_settled(void);                                   /* Einflug fertig (für --shot) */
void pick_update(float dt);
void pick_draw(int w, int h, BoxDims b, unsigned tex, Rgb group, const wchar_t *title);
int pick_mouse(UINT msg, int x, int y);                   /* PICK_PLAY, PICK_CLOSE oder PICK_NONE */
int pick_on_button(int x, int y);
int pick_on_box(int x, int y, int w, int h, BoxDims b);   /* grob: Rechteck der herausgenommenen Box */

#endif
