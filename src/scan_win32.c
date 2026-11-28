#include <windows.h>
#include <shlobj.h>
#include <wchar.h>
#include "scan.h"

/* Gruppenordner auf dem Desktop durchgehen; lose Verknüpfungen und der Ordner "Tools" zählen nicht. */
int scan_desktop(GameList *l, const wchar_t *dir) {
    wchar_t base[MAX_PATH], pat[MAX_PATH], sub[MAX_PATH];
    if (dir) {
        wcsncpy(base, dir, MAX_PATH - 1);
        base[MAX_PATH - 1] = 0;
    } else if (FAILED(SHGetFolderPathW(NULL, CSIDL_COMMON_DESKTOPDIRECTORY, NULL, 0, base))) {
        return 0;
    }
    int before = l->n;
    WIN32_FIND_DATAW fd, fl;
    _snwprintf(pat, MAX_PATH, L"%ls\\*", base);
    HANDLE h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.' ||
            _wcsicmp(fd.cFileName, L"Tools") == 0)
            continue;
        _snwprintf(pat, MAX_PATH, L"%ls\\%ls\\*.lnk", base, fd.cFileName);
        HANDLE hl = FindFirstFileW(pat, &fl);
        if (hl == INVALID_HANDLE_VALUE) continue;
        do {
            wchar_t name[128];
            wcsncpy(name, fl.cFileName, 127);
            name[127] = 0;
            wchar_t *dot = wcsrchr(name, L'.');
            if (dot) *dot = 0;
            _snwprintf(sub, MAX_PATH, L"%ls\\%ls\\%ls", base, fd.cFileName, fl.cFileName);
            sub[MAX_PATH - 1] = 0;
            games_add(l, fd.cFileName, name, sub);
        } while (FindNextFileW(hl, &fl));
        FindClose(hl);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return l->n - before;
}
