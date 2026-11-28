# Bauen in WSL (Ubuntu 24.04, Paket gcc-mingw-w64-i686): make
# Tests werden ebenfalls als Windows-Exe gebaut (wchar_t ist dort 16 Bit) und über WSL-Interop gestartet.
CC      = i686-w64-mingw32-gcc-win32
OBJDUMP = i686-w64-mingw32-objdump
CFLAGS  = -std=c99 -O2 -Wall -Wextra -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -DUNICODE -D_UNICODE
LDXP    = -static-libgcc -Wl,--major-os-version,5,--minor-os-version,1,--major-subsystem-version,5,--minor-subsystem-version,1
BUILD   = build

PURE    = src/flow.c src/games.c
TESTS   = $(BUILD)/test_flow.exe $(BUILD)/test_games.exe

APP     = src/main.c src/gfx.c src/pick.c src/texcache.c src/scan_win32.c src/stb_impl.c $(PURE)

.PHONY: all test clean check-imports
all: $(BUILD)/regal.exe

$(BUILD)/res.o: res/regal.rc res/regal.ico | $(BUILD)
	i686-w64-mingw32-windres -i $< -o $@

$(BUILD)/regal.exe: $(APP) src/*.h $(BUILD)/res.o | $(BUILD)
	$(CC) $(CFLAGS) -Ithird_party -mwindows -o $@ $(APP) $(BUILD)/res.o $(LDXP) -s -lopengl32 -lgdi32 -lshell32 -lole32 -lm

# XP-Prüfung gegen die echten DLLs von usagi (xpctl get C:/WINDOWS/system32/<dll> _xpdll/)
check-imports: $(BUILD)/regal.exe
	python3 tools/check_imports.py $< _xpdll

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_%.exe: tests/test_%.c $(PURE) src/*.h | $(BUILD)
	$(CC) $(CFLAGS) -o $@ $< $(PURE) $(LDXP) -lm

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

clean:
	rm -rf $(BUILD)
