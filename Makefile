# Bauen in WSL (Ubuntu 24.04, Paket gcc-mingw-w64-i686): make
# Tests werden ebenfalls als Windows-Exe gebaut (wchar_t ist dort 16 Bit) und über WSL-Interop gestartet.
CC      = i686-w64-mingw32-gcc-win32
OBJDUMP = i686-w64-mingw32-objdump
CFLAGS  = -std=c99 -O2 -Wall -Wextra -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -DUNICODE -D_UNICODE
LDXP    = -static-libgcc -Wl,--major-os-version,5,--minor-os-version,1,--major-subsystem-version,5,--minor-subsystem-version,1
BUILD   = build

PURE    = src/flow.c src/games.c
TESTS   = $(BUILD)/test_flow.exe $(BUILD)/test_games.exe

.PHONY: all test clean
all: $(BUILD)/regal.exe

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/test_%.exe: tests/test_%.c $(PURE) src/*.h | $(BUILD)
	$(CC) $(CFLAGS) -o $@ $< $(PURE) $(LDXP) -lm

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

clean:
	rm -rf $(BUILD)
