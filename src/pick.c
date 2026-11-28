#include <GL/gl.h>
#include "pick.h"

/* Werte aus dem Mockup: Faktor 1,55, rotX -8°, rotY 24° (Rücken sichtbar), Einflug von unten
   aus Faktor 0,4 und rotY 70° über 0,6 s, Ziehen 0,5° pro Pixel, Umdrehen +180°. */
static int active, game, flipped, dragging, drag_x;
static float t, rot_y, cur_y, drag_rot;
static struct { float x, y, w, h; } btn[3];
static const wchar_t *labels[3] = {L"Umdrehen", L"Spielen", L"Zurück ins Regal"};

void pick_open(int g) {
    active = 1;
    game = g;
    flipped = 0;
    t = 0;
    rot_y = 24;
    cur_y = 70;
}

int pick_active(void) { return active; }
int pick_game(void) { return game; }
void pick_close(void) { active = dragging = 0; }
void pick_flip(void) { flipped = !flipped; }
int pick_settled(void) { return t >= 1 && (cur_y - (rot_y + flipped * 180)) * (cur_y - (rot_y + flipped * 180)) < 0.25f; }

void pick_update(float dt) {
    if (!active) return;
    t = t + dt / 0.6f > 1 ? 1 : t + dt / 0.6f;
    float goal = rot_y + (flipped ? 180.0f : 0.0f);
    float k = dt * 8 > 1 ? 1 : dt * 8;
    cur_y += (goal - cur_y) * (dragging ? 1 : k);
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
    Rgb white = {1, 1, 1}, ink = rgb_hex(0x223344), accent = rgb_hex(0x36a6e0);
    text_draw((w - text_width(title, 1)) / 2, 90 * s, title, 1, white);
    float bw[3], total = 0, pad = 28 * s, gap = 12 * s, bh = 44 * s;
    for (int i = 0; i < 3; i++) total += bw[i] = text_width(labels[i], 0) + 2 * pad;
    float x = (w - total - 2 * gap) / 2, y = h - 60 * s - bh;
    for (int i = 0; i < 3; i++) {
        btn[i].x = x; btn[i].y = y; btn[i].w = bw[i]; btn[i].h = bh;
        gfx_rect(x, y, bw[i], bh, i == 1 ? accent : white, 1);
        text_draw(x + pad, y + bh * 0.5f + 5 * s, labels[i], 0, i == 1 ? white : ink);
        x += bw[i] + gap;
    }
}

static int hit(int i, int x, int y) {
    return x >= btn[i].x && x < btn[i].x + btn[i].w && y >= btn[i].y && y < btn[i].y + btn[i].h;
}

int pick_on_button(int x, int y) { return hit(0, x, y) || hit(1, x, y) || hit(2, x, y); }

int pick_on_box(int x, int y, int w, int h, BoxDims b) {
    float k = (float)h / FLOW_VIEW_H * 1.55f, hw = b.w * 0.5f * k, hh = b.h * 0.5f * k;
    return x >= w * 0.5f - hw && x <= w * 0.5f + hw && y >= h * 0.5f - hh && y <= h * 0.5f + hh;
}

int pick_mouse(UINT msg, int x, int y) {
    if (msg == WM_LBUTTONDOWN) {
        if (hit(0, x, y)) { pick_flip(); return PICK_NONE; }
        if (hit(1, x, y)) return PICK_PLAY;
        if (hit(2, x, y)) { pick_close(); return PICK_CLOSE; }
        dragging = 1;
        drag_x = x;
        drag_rot = rot_y;
    } else if (msg == WM_MOUSEMOVE && dragging) {
        rot_y = drag_rot + (float)(x - drag_x) * 0.5f;
    } else if (msg == WM_LBUTTONUP) {
        dragging = 0;
    }
    return PICK_NONE;
}
