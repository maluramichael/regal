#include <GL/gl.h>
#include <stdlib.h>
#include "pick.h"

/* Werte aus dem Mockup: Faktor 1,55, rotX -8°, rotY 24° (Rücken sichtbar), Einflug von unten
   aus Faktor 0,4 und rotY 70° über 0,6 s, Ziehen 0,5° pro Pixel.
   Bedienung nur mit der Maus: Klick legt die Box zurück, gedrückt halten und ziehen dreht sie. */
#define CLICK_SLOP 4   /* Pixel: weniger Bewegung zwischen Drücken und Loslassen gilt als Klick */

static int active, game, flipped, pressed, moved, press_x;
static float t, rot_y, cur_y, drag_rot;

void pick_open(int g) {
    active = 1;
    game = g;
    flipped = 0;
    t = 0;
    rot_y = 24;
    cur_y = 70;
    pressed = 0;
}

int pick_active(void) { return active; }
int pick_game(void) { return game; }
void pick_close(void) { active = pressed = 0; }
void pick_flip(void) { flipped = !flipped; }
int pick_settled(void) { return t >= 1 && (cur_y - (rot_y + flipped * 180)) * (cur_y - (rot_y + flipped * 180)) < 0.25f; }

void pick_update(float dt) {
    if (!active) return;
    t = t + dt / 0.6f > 1 ? 1 : t + dt / 0.6f;
    float goal = rot_y + (flipped ? 180.0f : 0.0f);
    float k = dt * 8 > 1 ? 1 : dt * 8;
    cur_y += (goal - cur_y) * (moved ? 1 : k);
}

void pick_draw(int w, int h, BoxDims b, unsigned tex, Rgb group, const wchar_t *title) {
    float s = (float)h / FLOW_VIEW_H, e = 1 - (1 - t) * (1 - t) * (1 - t);   /* ease-out */
    gfx_overlay(w, h);
    gfx_rect(0, 0, (float)w, (float)h, rgb_hex(0x141a22), 0.55f);

    gfx_perspective(w, h, (0.5f - 0.46f) * FLOW_VIEW_H);   /* Box in der Bildmitte */
    float scale = 1.55f * (0.4f + 0.6f * e);
    glTranslatef(0, -260 * (1 - e), 0);
    glRotatef(-8, 1, 0, 0);
    glRotatef(cur_y, 0, 1, 0);
    glScalef(scale, scale, scale);
    gfx_box(b, tex, group, 1);

    gfx_overlay(w, h);
    Rgb white = {1, 1, 1};
    text_draw((w - text_width(title, 1)) / 2, 90 * s, title, 1, white);
}

int pick_on_box(int x, int y, int w, int h, BoxDims b) {
    float k = (float)h / FLOW_VIEW_H * 1.55f, hw = b.w * 0.5f * k, hh = b.h * 0.5f * k;
    return x >= w * 0.5f - hw && x <= w * 0.5f + hw && y >= h * 0.5f - hh && y <= h * 0.5f + hh;
}

int pick_mouse(UINT msg, int x, int y) {
    (void)y;
    if (msg == WM_LBUTTONDOWN) {
        pressed = 1;
        moved = 0;
        press_x = x;
        drag_rot = rot_y;
    } else if (msg == WM_MOUSEMOVE && pressed) {
        if (abs(x - press_x) > CLICK_SLOP) moved = 1;
        if (moved) rot_y = drag_rot + (float)(x - press_x) * 0.5f;
    } else if (msg == WM_LBUTTONUP && pressed) {
        pressed = 0;
        if (!moved) {   /* Klick ohne Ziehen: Box zurück ins Regal */
            pick_close();
            return PICK_CLOSE;
        }
        moved = 0;
    }
    return PICK_NONE;
}
