# Regal

<!-- links:start -->
[![Support me on Ko-fi](https://malura.de/assets/badge/kofi.svg)](https://malura.de/go/kofi?ref=regal)
[![Check out my page](https://malura.de/assets/badge/malura.svg)](https://malura.de/go/site?ref=regal)
<!-- links:end -->

Project page: [malura.de/projekte/regal](https://malura.de/projekte/regal)

A game launcher for retro Windows XP PCs. It collects the game shortcuts on the desktop and shows every game as a real 3D box (front, back and spine from LaunchBox) in a coverflow row. Scroll with the mouse wheel, click the middle box to take it out and turn it around, double click to play. Regal quits as soon as the game starts.

The program speaks German for now. Reference machine: Pentium 4, GeForce 7800 GTX, Windows XP SP3.

## Parts

| Part | Runs on | What |
|---|---|---|
| `src/` | the XP machine | `regal.exe`, C99, Win32, OpenGL 1.x, one file, about 140 KB |
| `indexer/` | any machine with Python 3.12 and uv | matches shortcut names against the LaunchBox database, builds one 1024x512 atlas per game, copies everything to the XP machine via [xpctl](https://github.com/maluramichael/xpctl) |

## Build the exe

Needs MinGW-w64 for 32 bit with the win32 thread model, for example in WSL Ubuntu: `apt install gcc-mingw-w64-i686 make`.

    make            # build/regal.exe
    make test       # unit tests, built as Windows exes
    make check-imports   # every import must exist in the real XP DLLs in _xpdll/

`_xpdll/` is not in the repo. Copy the DLLs from the XP machine once, for example `xpctl get C:/WINDOWS/system32/kernel32.dll _xpdll/` for kernel32, msvcrt, user32, gdi32, opengl32, shell32, ole32 and advapi32.

## Build the boxes

    cd indexer
    export REGAL_XPCTL=/path/to/xpctl.py XPCTL_HOST=192.168.2.20
    uv run regal-index fetch-db     # LaunchBox Metadata.zip into _lbdb/
    uv run regal-index report       # what matched, what needs a line in korrektur.txt
    uv run regal-index build        # indexer/out/boxes/*.jpg + index.txt
    uv run regal-index push         # copies changed files to C:\Games\Launcher\regal\boxes\

Shortcuts are read from the group folders on the All Users desktop (folder name = group), the folder `Tools` and loose shortcuts are skipped. `indexer/korrektur.txt` maps shortcut names the indexer cannot match on its own to a LaunchBox id or an image file.

## Options for testing

`regal.exe --window 1600x900 --desktop DIR --boxes DIR --select NAME --pick --shot out.bmp --bench --nostart`

`--shot` renders until the visible boxes are loaded, saves a BMP and exits. `--bench` scrolls through all games once and writes frame times to `regal.log` next to the exe. `--nostart` only logs which shortcut would be started. `--window` never takes the focus.

## License

MIT, see `LICENSE`. `third_party/stb_image.h` is public domain / MIT. The DejaVu font in the indexer has its own free license (`indexer/src/regal_index/fonts/DejaVu-LICENSE`). Box art comes from the LaunchBox games database and is not part of this repository.
