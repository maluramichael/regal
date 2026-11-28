#include <windows.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdlib.h>
#include "texcache.h"
#include "stb_image.h"

#define WINDOW 12
#define MAX_TEX 40
#define UPLOADS_PER_FRAME 2

enum { T_NONE, T_LOADING, T_READY, T_UPLOADED, T_BROKEN };
typedef struct { int state, want, w, h; unsigned tex; unsigned char *px; } Slot;

static Slot *S;
static const GameList *G;
static wchar_t dir[MAX_PATH];
static CRITICAL_SECTION cs;
static HANDLE ev, th;
static volatile LONG quit;
static int mipmaps;

static unsigned char *load_file(const char *atlas, int *w, int *h) {
    wchar_t path[MAX_PATH], wa[32];
    MultiByteToWideChar(CP_ACP, 0, atlas, -1, wa, 32);
    _snwprintf(path, MAX_PATH, L"%ls\\%ls", dir, wa);
    path[MAX_PATH - 1] = 0;
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    DWORD size = GetFileSize(f, NULL), got = 0;
    unsigned char *buf = size && size != INVALID_FILE_SIZE ? malloc(size) : NULL;
    BOOL ok = buf && ReadFile(f, buf, size, &got, NULL) && got == size;
    CloseHandle(f);
    unsigned char *px = NULL;
    int comp;
    if (ok) px = stbi_load_from_memory(buf, (int)size, w, h, &comp, 3);
    free(buf);
    return px;
}

static DWORD WINAPI worker(LPVOID arg) {
    (void)arg;
    while (!quit) {
        int best = -1;
        EnterCriticalSection(&cs);
        for (int i = 0; i < G->n; i++)
            if (S[i].state == T_NONE && S[i].want > 0 && G->items[i].atlas[0] && (best < 0 || S[i].want > S[best].want))
                best = i;
        if (best >= 0) S[best].state = T_LOADING;
        LeaveCriticalSection(&cs);
        if (best < 0) {
            WaitForSingleObject(ev, 500);
            continue;
        }
        int w = 0, h = 0;
        unsigned char *px = load_file(G->items[best].atlas, &w, &h);
        EnterCriticalSection(&cs);
        if (px) {
            S[best].px = px;
            S[best].w = w;
            S[best].h = h;
            S[best].state = T_READY;
        } else {
            S[best].state = T_BROKEN;   /* kaputte Datei: Platzhalter bleibt, kein neuer Versuch */
        }
        LeaveCriticalSection(&cs);
    }
    return 0;
}

void tc_init(const GameList *g, const wchar_t *boxes_dir) {
    G = g;
    S = calloc((size_t)(g->n ? g->n : 1), sizeof *S);
    wcsncpy(dir, boxes_dir, MAX_PATH - 1);
    const char *v = (const char *)glGetString(GL_VERSION);
    mipmaps = v && (v[0] > '1' || (v[0] == '1' && v[2] >= '4'));   /* GL_GENERATE_MIPMAP ab 1.4 */
    InitializeCriticalSection(&cs);
    ev = CreateEventW(NULL, FALSE, FALSE, NULL);
    th = CreateThread(NULL, 0, worker, NULL, 0, NULL);
}

void tc_want(const int *idx, int n, int center) {
    EnterCriticalSection(&cs);
    for (int i = 0; i < G->n; i++) S[i].want = 0;
    for (int k = -WINDOW; k <= WINDOW; k++) {
        int p = center + k;
        if (p >= 0 && p < n) S[idx[p]].want = WINDOW + 1 - abs(k);
    }
    LeaveCriticalSection(&cs);
    SetEvent(ev);
}

void tc_pump(void) {
    int up = 0, loaded = 0;
    EnterCriticalSection(&cs);
    for (int i = 0; i < G->n; i++) {
        Slot *s = &S[i];
        if (s->state == T_READY && up < UPLOADS_PER_FRAME) {
            glGenTextures(1, &s->tex);
            glBindTexture(GL_TEXTURE_2D, s->tex);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
            if (mipmaps) glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, s->w, s->h, 0, GL_RGB, GL_UNSIGNED_BYTE, s->px);
            stbi_image_free(s->px);
            s->px = NULL;
            s->state = T_UPLOADED;
            up++;
        }
        if (s->state == T_UPLOADED) loaded++;
    }
    /* Zu viele Texturen: die mit dem kleinsten Wunsch (am weitesten weg) zuerst freigeben. */
    while (loaded > MAX_TEX) {
        int worst = -1;
        for (int i = 0; i < G->n; i++)
            if (S[i].state == T_UPLOADED && (worst < 0 || S[i].want < S[worst].want)) worst = i;
        glDeleteTextures(1, &S[worst].tex);
        S[worst].tex = 0;
        S[worst].state = T_NONE;
        loaded--;
    }
    LeaveCriticalSection(&cs);
}

unsigned tc_get(int game) { return S[game].state == T_UPLOADED ? S[game].tex : 0; }

int tc_loaded(void) {
    int n = 0;
    for (int i = 0; i < G->n; i++) n += S[i].state == T_UPLOADED;
    return n;
}

void tc_shutdown(void) {
    InterlockedExchange(&quit, 1);
    SetEvent(ev);
    WaitForSingleObject(th, 2000);
}
