#include <math.h>
#include <GL/gl.h>
#include "gfx.h"

/* Schriften: zwei Größen per wglUseFontBitmapsW, Tahoma (auf XP vorhanden, Segoe UI nicht).
   wglUseFontBitmapsW nimmt nur einen zusammenhängenden Bereich, ™ bekommt eine eigene Liste. */
typedef struct { GLuint base, tm; float wid[224], tmw; } Font;
static Font fonts[2];

static void font_make(HDC dc, Font *f, int px, int weight) {
    HFONT hf = CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                           ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Tahoma");
    HGDIOBJ old = SelectObject(dc, hf);
    f->base = glGenLists(224);
    wglUseFontBitmapsW(dc, 32, 224, f->base);
    f->tm = glGenLists(1);
    wglUseFontBitmapsW(dc, 0x2122, 1, f->tm);
    INT w[224], tw = 0;
    GetCharWidth32W(dc, 32, 255, w);
    GetCharWidth32W(dc, 0x2122, 0x2122, &tw);
    for (int i = 0; i < 224; i++) f->wid[i] = (float)w[i];
    f->tmw = (float)tw;
    SelectObject(dc, old);
    DeleteObject(hf);
}

Rgb rgb_hex(unsigned h) {
    Rgb c = {((h >> 16) & 255) / 255.0f, ((h >> 8) & 255) / 255.0f, (h & 255) / 255.0f};
    return c;
}

void gfx_init(HDC dc, int w, int h) {
    (void)w;
    float s = (float)h / FLOW_VIEW_H;
    font_make(dc, &fonts[0], (int)(13 * s + 0.5f), FW_SEMIBOLD);
    font_make(dc, &fonts[1], (int)(30 * s + 0.5f), FW_NORMAL);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
}

static void glyph(const Font *f, wchar_t ch) {
    if (ch >= 32 && ch <= 255) glCallList(f->base + (ch - 32));
    else if (ch == 0x2122) glCallList(f->tm);
    else glCallList(f->base + ('?' - 32));
}

float text_width(const wchar_t *s, int big) {
    const Font *f = &fonts[big ? 1 : 0];
    float w = 0;
    for (; *s; s++) w += (*s >= 32 && *s <= 255) ? f->wid[*s - 32] : (*s == 0x2122 ? f->tmw : f->wid['?' - 32]);
    return w;
}

void text_draw(float x, float y, const wchar_t *s, int big, Rgb c) {
    glDisable(GL_TEXTURE_2D);
    glColor3f(c.r, c.g, c.b);
    glRasterPos2f(x, y);
    for (; *s; s++) glyph(&fonts[big ? 1 : 0], *s);
}

void gfx_overlay(int w, int h) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, w, h, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
}

void gfx_rect(float x, float y, float w, float h, Rgb c, float a) {
    glDisable(GL_TEXTURE_2D);
    glColor4f(c.r, c.g, c.b, a);
    glBegin(GL_QUADS);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

/* Hintergrund wie im Mockup: radialer Verlauf von Weiß (50 %/35 %) nach #d9dee4. */
static void background(int w, int h) {
    Rgb outer = rgb_hex(0xd9dee4), mid = rgb_hex(0xf4f6f8);
    gfx_overlay(w, h);
    gfx_rect(0, 0, (float)w, (float)h, outer, 1);
    float cx = w * 0.5f, cy = h * 0.35f, rx = w * 0.75f, ry = h * 0.85f;
    glBegin(GL_TRIANGLE_FAN);
    glColor3f(1, 1, 1);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 48; i++) {
        float a = (float)i / 48 * 6.2831853f;
        glColor3f(mid.r, mid.g, mid.b);
        glVertex2f(cx + cosf(a) * rx * 0.45f, cy + sinf(a) * ry * 0.45f);
    }
    glEnd();
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= 48; i++) {
        float a = (float)i / 48 * 6.2831853f, ca = cosf(a), sa = sinf(a);
        glColor3f(mid.r, mid.g, mid.b);
        glVertex2f(cx + ca * rx * 0.45f, cy + sa * ry * 0.45f);
        glColor3f(outer.r, outer.g, outer.b);
        glVertex2f(cx + ca * rx, cy + sa * ry);
    }
    glEnd();
}

void gfx_scene(int w, int h) {
    background(w, h);
    gfx_perspective(w, h, 0);
}

void gfx_perspective(int w, int h, float extra_y) {
    /* Frustum mit Fluchtpunkt bei 42 % von oben; Ebene der Reihe bei z = -FLOW_EYE. */
    float n = 10.0f, k = n / FLOW_EYE, aspect = (float)w / (float)h;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-FLOW_VIEW_H * 0.5f * aspect * k, FLOW_VIEW_H * 0.5f * aspect * k,
              -FLOW_VIEW_H * (1 - FLOW_AXIS_Y) * k, FLOW_VIEW_H * FLOW_AXIS_Y * k, n, 6000.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0, -FLOW_ROW_Y - extra_y, -FLOW_EYE);
    glEnable(GL_DEPTH_TEST);
    glClear(GL_DEPTH_BUFFER_BIT);
}

/* Atlas: Front u 0..0.4375, Rückseite 0.4375..0.875, Rücken 0.875..1; Bildzeile 0 = oben = t 0. */
#define U_F0 0.0f
#define U_F1 0.4375f
#define U_B1 0.875f
#define U_S1 1.0f

static void quad(float u0, float u1, const float *a, const float *b, const float *c, const float *d) {
    /* a = links oben, b = rechts oben, c = rechts unten, d = links unten (von außen gesehen) */
    glTexCoord2f(u0, 0); glVertex3fv(a);
    glTexCoord2f(u1, 0); glVertex3fv(b);
    glTexCoord2f(u1, 1); glVertex3fv(c);
    glTexCoord2f(u0, 1); glVertex3fv(d);
}

void gfx_box(BoxDims bd, unsigned tex, Rgb g, float br) {
    float x = bd.w / 2, y = bd.h / 2, z = bd.d / 2;
    float ftl[3] = {-x, y, z}, ftr[3] = {x, y, z}, fbr[3] = {x, -y, z}, fbl[3] = {-x, -y, z};
    float btl[3] = {-x, y, -z}, btr[3] = {x, y, -z}, bbr[3] = {x, -y, -z}, bbl[3] = {-x, -y, -z};
    if (tex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, tex);
        glColor3f(br, br, br);
    } else {
        glDisable(GL_TEXTURE_2D);
        glColor3f(g.r * br, g.g * br, g.b * br);
    }
    glBegin(GL_QUADS);
    quad(U_F0, U_F1, ftl, ftr, fbr, fbl);                    /* Front */
    quad(U_F1, U_B1, btr, btl, bbl, bbr);                    /* Rückseite, von hinten gesehen */
    glColor3f(br * 0.82f, br * 0.82f, br * 0.82f);           /* Rücken etwas dunkler wie im Mockup */
    if (!tex) glColor3f(g.r * br * 0.7f, g.g * br * 0.7f, g.b * br * 0.7f);
    quad(U_B1, U_S1, btl, ftl, fbl, bbl);                    /* Rücken links */
    glEnd();
    glDisable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
    glColor3f(0.165f * br, 0.184f * br, 0.212f * br);        /* rechte Seite #2a2f36 */
    glVertex3fv(ftr); glVertex3fv(btr); glVertex3fv(bbr); glVertex3fv(fbr);
    glColor3f(0.91f * br, 0.91f * br, 0.91f * br);           /* oben/unten #e8e8e8 */
    glVertex3fv(btl); glVertex3fv(btr); glVertex3fv(ftr); glVertex3fv(ftl);
    glVertex3fv(fbl); glVertex3fv(fbr); glVertex3fv(bbr); glVertex3fv(bbl);
    glEnd();
}

void gfx_reflection(BoxDims bd, unsigned tex, Rgb g, float alpha) {
    float x = bd.w / 2, y = bd.h / 2, z = bd.d / 2, gap = 6.0f;
    float top = -y - gap;   /* gespiegelt: Unterkante der Box oben */
    if (tex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, tex);
    } else {
        glDisable(GL_TEXTURE_2D);
    }
    float r = tex ? 1 : g.r, gg = tex ? 1 : g.g, b = tex ? 1 : g.b;
    glDepthMask(GL_FALSE);
    glBegin(GL_QUADS);
    glColor4f(r, gg, b, alpha);
    glTexCoord2f(U_F0, 1); glVertex3f(-x, top, z);
    glTexCoord2f(U_F1, 1); glVertex3f(x, top, z);
    glColor4f(r, gg, b, 0);
    glTexCoord2f(U_F1, 0.45f); glVertex3f(x, top - bd.h * 0.55f, z);
    glTexCoord2f(U_F0, 0.45f); glVertex3f(-x, top - bd.h * 0.55f, z);
    glEnd();
    glDepthMask(GL_TRUE);
    glDisable(GL_TEXTURE_2D);
}
