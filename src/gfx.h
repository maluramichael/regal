#ifndef REGAL_GFX_H
#define REGAL_GFX_H
#include <windows.h>
#include "flow.h"

typedef struct { float r, g, b; } Rgb;

void gfx_init(HDC dc, int w, int h);           /* Schriften, GL-Zustand */
void gfx_scene(int w, int h);                  /* Hintergrund + Perspektive für die Reihe */
void gfx_perspective(int w, int h, float extra_y);   /* nur Perspektive, Ursprung extra_y tiefer */
/* Box mit Atlas-Textur (tex 0 = Platzhalter in Gruppenfarbe). bright tönt alles ab. */
void gfx_box(BoxDims b, unsigned tex, Rgb group, float bright);
/* Spiegelung der Front auf dem Boden, Deckkraft alpha unten, nach oben 0. */
void gfx_reflection(BoxDims b, unsigned tex, Rgb group, float alpha);
void gfx_overlay(int w, int h);                /* Pixelkoordinaten, y nach unten */
void gfx_rect(float x, float y, float w, float h, Rgb c, float alpha);
void text_draw(float x, float y, const wchar_t *s, int big, Rgb c);   /* y = Grundlinie */
float text_width(const wchar_t *s, int big);
Rgb rgb_hex(unsigned hex);

#endif
