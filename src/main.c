/* Regal: Spiele vom Desktop als 3D-Boxen im Coverflow, Klick startet das Spiel.
   Parameter (zum Testen ohne Zielrechner): --window WxH --desktop DIR --boxes DIR
   --select NAME --pick --shot DATEI.bmp --bench --nostart */
#include <windows.h>
#include <shellapi.h>
#include <GL/gl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "flow.h"
#include "games.h"
#include "scan.h"
#include "gfx.h"
#include "texcache.h"
#include "pick.h"

static const wchar_t *GROUP_ORDER[] = {L"Shooter", L"Action", L"Strategie", L"Aufbau", L"Wirtschaft",
                                       L"Rollenspiele", L"Rennen", L"Kleinspiele"};
static const unsigned GROUP_COLOR[] = {0x8a2d2d, 0x2d4f8a, 0x6a4a1e, 0x2f6b3a, 0x7a6a1a, 0x4a2d6a, 0x1e6a6a, 0xa0507a};
#define NGROUP_ORDER 8
#define MAX_GROUPS 32

static GameList games;
static int *idx, nidx;                     /* gefilterte, sortierte Indizes */
static const wchar_t *groups[MAX_GROUPS];  /* [0] = NULL = Alle */
static int ngroups = 1, group_sel;
static struct { float x, y, w, h; } group_btn[MAX_GROUPS];
static float pos;
static int target;
static int W = 0, H = 0, windowed;
static HWND hwnd;
static HDC hdc;
static HGLRC glrc;
static wchar_t exe_dir[MAX_PATH], log_path[MAX_PATH];
static int want_exit, no_start;

static void logf_(const char *fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof buf - 2, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    if (n > (int)sizeof buf - 3) n = (int)sizeof buf - 3;
    buf[n++] = '\r';
    buf[n++] = '\n';
    HANDLE f = CreateFileW(log_path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    DWORD wr;
    WriteFile(f, buf, (DWORD)n, &wr, NULL);
    CloseHandle(f);
}

static Rgb group_color(const wchar_t *g) {
    for (int i = 0; i < NGROUP_ORDER; i++)
        if (wcscmp(g, GROUP_ORDER[i]) == 0) return rgb_hex(GROUP_COLOR[i]);
    return rgb_hex(0x555566);
}

static void collect_groups(void) {
    for (int i = 0; i < NGROUP_ORDER; i++)
        for (int k = 0; k < games.n; k++)
            if (wcscmp(games.items[k].group, GROUP_ORDER[i]) == 0) { groups[ngroups++] = GROUP_ORDER[i]; break; }
    for (int k = 0; k < games.n && ngroups < MAX_GROUPS; k++) {   /* unbekannte Gruppen in Namensreihenfolge */
        int known = 0;
        for (int i = 1; i < ngroups; i++) known |= wcscmp(groups[i], games.items[k].group) == 0;
        if (!known) groups[ngroups++] = games.items[k].group;
    }
}

static void apply_filter(void) {
    nidx = games_filter(&games, groups[group_sel], idx);
    target = flow_clamp_target(target, nidx);
    if (pos > (float)target + 9 || pos < (float)target - 9) pos = (float)target;
}

static int center(void) { return flow_clamp_target((int)(pos + 0.5f), nidx); }

static char *read_text(const wchar_t *path) {
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    DWORD size = GetFileSize(f, NULL), got = 0;
    char *buf = size != INVALID_FILE_SIZE ? malloc(size + 1) : NULL;
    if (buf && ReadFile(f, buf, size, &got, NULL)) {
        buf[got] = 0;
    } else {
        free(buf);
        buf = NULL;
    }
    CloseHandle(f);
    return buf;
}

/* ---------- Zeichnen ---------- */

static void draw_bar(float s) {
    Rgb ink = rgb_hex(0x2b3440), accent = rgb_hex(0x36a6e0), white = {1, 1, 1};
    float pad = 14 * s, bh = 30 * s, gap = 4 * s, total = 0;
    for (int i = 0; i < ngroups; i++) total += text_width(groups[i] ? groups[i] : L"Alle", 0) + 2 * pad + gap;
    float x = (W - total) / 2, y = 18 * s;
    gfx_rect(x - 5 * s, y - 5 * s, total + 6 * s, bh + 10 * s, white, 0.95f);
    for (int i = 0; i < ngroups; i++) {
        const wchar_t *label = groups[i] ? groups[i] : L"Alle";
        float bw = text_width(label, 0) + 2 * pad;
        group_btn[i].x = x; group_btn[i].y = y; group_btn[i].w = bw; group_btn[i].h = bh;
        if (i == group_sel) gfx_rect(x, y, bw, bh, accent, 1);
        text_draw(x + pad, y + bh * 0.5f + 5 * s, label, 0, i == group_sel ? white : ink);
        x += bw + gap;
    }
}

static void draw(void) {
    float s = (float)H / FLOW_VIEW_H;
    glViewport(0, 0, W, H);
    glClearColor(0.85f, 0.87f, 0.89f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    gfx_scene(W, H);

    /* von außen nach innen, damit die Spiegelungen richtig überblenden */
    int c = center();
    for (int pass = 0; pass < 2; pass++) {
        for (int k = 9; k >= 0; k--) {
            for (int side = -1; side <= 1; side += 2) {
                if (k == 0 && side == 1) continue;
                int i = c + k * side;
                if (i < 0 || i >= nidx) continue;
                FlowSlot sl = flow_slot((float)i - pos);
                if (!sl.visible) continue;
                Game *g = &games.items[idx[i]];
                BoxDims b = box_dims(g->fa, g->sa);
                unsigned tex = tc_get(idx[i]);
                glPushMatrix();
                glTranslatef(sl.x, -sl.y, sl.z);
                glRotatef(sl.ry, 0, 1, 0);
                if (pass == 0) gfx_reflection(b, tex, group_color(g->group), 0.28f * sl.bright);
                else gfx_box(b, tex, group_color(g->group), sl.bright);
                glPopMatrix();
            }
        }
    }

    gfx_overlay(W, H);
    draw_bar(s);
    Rgb ink = rgb_hex(0x2b3440), grey = rgb_hex(0x7a828c);
    if (nidx) {
        Game *g = &games.items[idx[c]];
        text_draw((W - text_width(g->name, 1)) / 2, H - 158 * s, g->name, 1, ink);
        wchar_t sub[128];
        _snwprintf(sub, 128, L"%ls · %d von %d", g->group, c + 1, nidx);
        sub[127] = 0;
        text_draw((W - text_width(sub, 0)) / 2, H - 130 * s, sub, 0, grey);
    }
    const wchar_t *hint = L"Mausrad / Pfeiltasten: blättern · Klick: Box herausnehmen und zurücklegen · "
                          L"Gedrückt halten: drehen · Doppelklick: spielen · Buchstabe: springen · Esc: beenden";
    text_draw((W - text_width(hint, 0)) / 2, H - 22 * s, hint, 0, grey);

    if (pick_active()) {
        Game *g = &games.items[pick_game()];
        pick_draw(W, H, box_dims(g->fa, g->sa), tc_get(pick_game()), group_color(g->group), g->name);
    }
}

static void save_bmp(const wchar_t *path) {
    int stride = (W * 3 + 3) & ~3;
    unsigned char *px = malloc((size_t)stride * H);
    if (!px) return;
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, W, H, GL_BGR_EXT, GL_UNSIGNED_BYTE, px);
    BITMAPFILEHEADER fh = {0};
    BITMAPINFOHEADER ih = {0};
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof fh + sizeof ih;
    fh.bfSize = fh.bfOffBits + (DWORD)(stride * H);
    ih.biSize = sizeof ih;
    ih.biWidth = W;
    ih.biHeight = H;   /* von unten nach oben, wie glReadPixels liefert */
    ih.biPlanes = 1;
    ih.biBitCount = 24;
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        DWORD wr;
        WriteFile(f, &fh, sizeof fh, &wr, NULL);
        WriteFile(f, &ih, sizeof ih, &wr, NULL);
        WriteFile(f, px, (DWORD)(stride * H), &wr, NULL);
        CloseHandle(f);
    }
    free(px);
}

/* ---------- Spiel starten ---------- */

static void launch(int game) {
    const wchar_t *lnk = games.items[game].lnk;
    tc_shutdown();
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(glrc);
    DestroyWindow(hwnd);   /* GL und Fenster weg, bevor das Spiel startet */
    /* COM und SEE_MASK_NOASYNC, weil Regal direkt danach endet (Empfehlung von Microsoft für ShellExecuteEx). */
    CoInitialize(NULL);
    SHELLEXECUTEINFOW sei = {0};
    sei.cbSize = sizeof sei;
    sei.fMask = SEE_MASK_NOASYNC;
    sei.lpVerb = L"open";
    sei.lpFile = lnk;
    sei.nShow = SW_SHOWNORMAL;
    char name[400];
    if (!WideCharToMultiByte(CP_UTF8, 0, lnk, -1, name, sizeof name, NULL, NULL)) name[0] = 0;
    if (no_start) {   /* --nostart: nur protokollieren (Tests) */
        logf_("start %s -> nicht ausgeführt (--nostart)", name);
        ExitProcess(0);
    }
    BOOL ok = ShellExecuteExW(&sei);
    logf_("start %s -> %s (%lu)", name, ok ? "ok" : "fehler", ok ? 0UL : GetLastError());
    ExitProcess(0);
}

/* ---------- Eingabe ---------- */

static int box_at(int mx, int my) {
    int best = -1;
    float best_o = 99;
    for (int i = 0; i < nidx; i++) {
        float o = (float)i - pos;
        if (o < -9.5f || o > 9.5f) continue;
        FlowSlot sl = flow_slot(o);
        Game *g = &games.items[idx[i]];
        float cx, cy, hw, hh;
        flow_project(sl, box_dims(g->fa, g->sa), W, H, &cx, &cy, &hw, &hh);
        if (mx >= cx - hw && mx <= cx + hw && my >= cy - hh && my <= cy + hh && (o < 0 ? -o : o) < best_o) {
            best = i;
            best_o = o < 0 ? -o : o;
        }
    }
    return best;
}

static LRESULT CALLBACK wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    int mx = (short)LOWORD(lp), my = (short)HIWORD(lp);
    switch (msg) {
    case WM_CLOSE:
        want_exit = 1;
        return 0;
    case WM_MOUSEWHEEL:
        if (!pick_active()) target = flow_clamp_target(target + ((short)HIWORD(wp) < 0 ? 1 : -1), nidx);
        return 0;
    case WM_LBUTTONDBLCLK:
        /* Ablauf bei CS_DBLCLKS: DOWN, UP, DBLCLK, UP. Lag die Box im Regal, hat das erste DOWN sie
           herausgenommen; war sie draußen, hat das erste UP sie zurückgelegt. Beides endet hier im Start. */
        if (pick_active()) {
            Game *g = &games.items[pick_game()];
            if (pick_on_box(mx, my, W, H, box_dims(g->fa, g->sa))) launch(pick_game());
        } else if (nidx && box_at(mx, my) == center()) {
            launch(idx[center()]);
        }
        return 0;
    case WM_LBUTTONDOWN:
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
        if (msg == WM_LBUTTONUP && GetCapture() == h) ReleaseCapture();
        if (pick_active()) {
            if (msg == WM_LBUTTONDOWN) SetCapture(h);
            if (pick_mouse(msg, mx, my) == PICK_CLOSE) logf_("box zurück");   /* Klick legt zurück, Ziehen dreht */
            return 0;
        }
        if (msg != WM_LBUTTONDOWN) return 0;
        for (int i = 0; i < ngroups; i++)
            if (mx >= group_btn[i].x && mx < group_btn[i].x + group_btn[i].w && my >= group_btn[i].y &&
                my < group_btn[i].y + group_btn[i].h) {
                group_sel = i;
                target = 0;
                pos = 0;
                apply_filter();
                return 0;
            }
        {
            int b = box_at(mx, my);
            if (b >= 0 && b == center()) {
                pick_open(idx[b]);
                logf_("box heraus");
            } else if (b >= 0) {
                target = b;
            }
        }
        return 0;
    case WM_KEYDOWN:
        if (pick_active()) {
            if (wp == VK_ESCAPE) pick_close();
            else if (wp == VK_SPACE) pick_flip();
            else if (wp == VK_RETURN) launch(pick_game());
            return 0;
        }
        if (wp == VK_ESCAPE) want_exit = 1;
        else if (wp == VK_RIGHT) target = flow_clamp_target(target + 1, nidx);
        else if (wp == VK_LEFT) target = flow_clamp_target(target - 1, nidx);
        else if (wp == VK_HOME) target = 0;
        else if (wp == VK_END) target = flow_clamp_target(nidx - 1, nidx);
        else if (wp == VK_RETURN && nidx) pick_open(idx[center()]);
        return 0;
    case WM_CHAR:
        if (!pick_active() && ((wp >= L'0' && wp <= L'9') || IsCharAlphaW((WCHAR)wp))) {
            int j = games_jump(&games, idx, nidx, (wchar_t)wp);
            if (j >= 0) target = j;
        }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) { SetCursor(LoadCursor(NULL, IDC_ARROW)); return TRUE; }
        break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

/* ---------- Start ---------- */

typedef BOOL(WINAPI *SwapIntervalFn)(int);

static void setup_gl(void) {
    PIXELFORMATDESCRIPTOR pfd = {0};
    pfd.nSize = sizeof pfd;
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    hdc = GetDC(hwnd);
    SetPixelFormat(hdc, ChoosePixelFormat(hdc, &pfd), &pfd);
    glrc = wglCreateContext(hdc);
    wglMakeCurrent(hdc, glrc);
    SwapIntervalFn swap = (SwapIntervalFn)(void (*)(void))wglGetProcAddress("wglSwapIntervalEXT");
    if (swap) swap(1);
}

static double now_ms(void) {
    static LARGE_INTEGER f;
    LARGE_INTEGER c;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
}

static double ms_since_process_start(void) {
    FILETIME cr, ex, k, u, now;
    GetProcessTimes(GetCurrentProcess(), &cr, &ex, &k, &u);
    GetSystemTimeAsFileTime(&now);
    ULARGE_INTEGER a, b;
    a.LowPart = cr.dwLowDateTime; a.HighPart = cr.dwHighDateTime;
    b.LowPart = now.dwLowDateTime; b.HighPart = now.dwHighDateTime;
    return (double)(b.QuadPart - a.QuadPart) / 10000.0;
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show) {
    (void)prev; (void)cmd; (void)show;
    double t0 = now_ms();
    GetModuleFileNameW(NULL, exe_dir, MAX_PATH);
    wchar_t *slash = wcsrchr(exe_dir, L'\\');
    if (slash) *slash = 0;
    _snwprintf(log_path, MAX_PATH, L"%ls\\regal.log", exe_dir);
    DeleteFileW(log_path);

    wchar_t boxes[MAX_PATH], shot[MAX_PATH] = L"";
    const wchar_t *desktop = NULL, *select = NULL;
    int bench = 0, open_pick = 0;
    _snwprintf(boxes, MAX_PATH, L"%ls\\boxes", exe_dir);
    int argc;
    wchar_t **argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; argv && i < argc; i++) {
        int more = i + 1 < argc;
        if (!wcscmp(argv[i], L"--window") && more) { swscanf(argv[++i], L"%dx%d", &W, &H); windowed = 1; }
        else if (!wcscmp(argv[i], L"--desktop") && more) desktop = argv[++i];
        else if (!wcscmp(argv[i], L"--boxes") && more) wcsncpy(boxes, argv[++i], MAX_PATH - 1);
        else if (!wcscmp(argv[i], L"--select") && more) select = argv[++i];
        else if (!wcscmp(argv[i], L"--shot") && more) wcsncpy(shot, argv[++i], MAX_PATH - 1);
        else if (!wcscmp(argv[i], L"--pick")) open_pick = 1;
        else if (!wcscmp(argv[i], L"--bench")) bench = 1;
        else if (!wcscmp(argv[i], L"--nostart")) no_start = 1;
    }

    int found = scan_desktop(&games, desktop);
    games_sort(&games);
    wchar_t ipath[MAX_PATH];
    _snwprintf(ipath, MAX_PATH, L"%ls\\index.txt", boxes);
    char *itext = read_text(ipath);
    int mapped = itext ? games_apply_index(&games, itext) : 0;
    free(itext);
    idx = malloc(sizeof *idx * (size_t)(games.n ? games.n : 1));
    collect_groups();
    apply_filter();
    target = nidx / 2;
    if (select)
        for (int i = 0; i < nidx; i++)
            if (!_wcsnicmp(games.items[idx[i]].name, select, wcslen(select))) { target = i; break; }
    pos = (float)target;
    if (open_pick && nidx) pick_open(idx[target]);
    if (select) {
        char sel[200];
        WideCharToMultiByte(CP_UTF8, 0, select, -1, sel, sizeof sel, NULL, NULL);
        logf_("auswahl '%s' -> %d", sel, target);
    }

    if (!windowed) { W = GetSystemMetrics(SM_CXSCREEN); H = GetSystemMetrics(SM_CYSCREEN); }
    WNDCLASSW wc = {0};
    wc.style = CS_OWNDC | CS_DBLCLKS;
    wc.lpfnWndProc = wndproc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));   /* res/regal.rc */
    wc.lpszClassName = L"Regal";
    RegisterClassW(&wc);
    DWORD style = windowed ? WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX : WS_POPUP;
    RECT r = {0, 0, W, H};
    AdjustWindowRect(&r, style, FALSE);
    /* Vollbild immer über der Taskleiste (auf XP sonst unten ein Streifen); vor dem Spielstart wird das Fenster abgebaut. */
    hwnd = CreateWindowExW(windowed ? 0 : WS_EX_TOPMOST, L"Regal", L"Regal", style, windowed ? CW_USEDEFAULT : 0,
                         windowed ? CW_USEDEFAULT : 0, r.right - r.left, r.bottom - r.top, NULL, NULL, inst, NULL);
    /* Testläufe (--window, --shot, --bench) nehmen keinen Fokus, sonst landen Tastendrücke am Rechner in Regal. */
    int quiet = windowed || shot[0] || bench;
    ShowWindow(hwnd, quiet ? SW_SHOWNOACTIVATE : SW_SHOW);
    if (!quiet) SetForegroundWindow(hwnd);
    double t_scan = now_ms();
    setup_gl();
    double t_gl = now_ms();
    gfx_init(hdc, W, H);
    double t_font = now_ms();
    tc_init(&games, boxes);
    logf_("zeiten: liste %.0f ms, fenster+gl %.0f ms, schriften %.0f ms", t_scan - t0, t_gl - t_scan, t_font - t_gl);
    logf_("gl %s | %s", (const char *)glGetString(GL_RENDERER), (const char *)glGetString(GL_VERSION));
    logf_("Verknüpfungen %d, mit Atlas %d, Auflösung %dx%d", found, mapped, W, H);

    int frames = 0, bench_step = 0;
    double last = now_ms(), ft_min = 1e9, ft_max = 0, ft_sum = 0;
    int ft_n = 0;
    double prof[4] = {0};   /* --bench: Upload, Zeichnen, Swap (Summen), Upload-Maximum */
    while (!want_exit) {
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) want_exit = 1;
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        double t = now_ms();
        float dt = (float)(t - last) / 1000.0f;
        if (frames > 0 && bench) {
            double ft = t - last;
            if (ft < ft_min) ft_min = ft;
            if (ft > ft_max) ft_max = ft;
            ft_sum += ft;
            ft_n++;
        }
        last = t;
        if (bench && ++bench_step % 10 == 0) {
            if (target + 1 >= nidx) want_exit = 1;
            target = flow_clamp_target(target + 1, nidx);
        }
        pos = flow_step(pos, (float)target);
        pick_update(dt > 0.1f ? 0.1f : dt);
        tc_want(idx, nidx, center());
        double tp0 = now_ms();
        tc_pump();
        double tp1 = now_ms();
        draw();
        double tp2 = now_ms();
        if (bench) { prof[0] += tp1 - tp0; prof[1] += tp2 - tp1; if (tp1 - tp0 > prof[3]) prof[3] = tp1 - tp0; }
        if (shot[0] && frames > 30 && (!pick_active() || pick_settled()) && (frames > 300 || tc_loaded() >= (nidx < 19 ? nidx : 19))) {
            save_bmp(shot);
            want_exit = 1;
        }
        double ts = now_ms();
        SwapBuffers(hdc);
        if (bench) prof[2] += now_ms() - ts;
        if (++frames == 1)
            logf_("erstes bild nach %.0f ms (WinMain %.0f ms)", ms_since_process_start(), now_ms() - t0);
    }
    if (bench && ft_n) {
        logf_("bench %d bilder: min %.1f ms, mittel %.1f ms, max %.1f ms", ft_n, ft_min, ft_sum / ft_n, ft_max);
        logf_("bench mittel: upload %.2f ms (max %.1f), zeichnen %.2f ms, swap %.2f ms", prof[0] / frames, prof[3],
              prof[1] / frames, prof[2] / frames);
    }
    tc_shutdown();
    return 0;
}
