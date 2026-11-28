"""regal-index: Spiele von usagi holen, mit LaunchBox abgleichen, Atlanten bauen und ausliefern."""
import argparse
import os
import sys
import urllib.request
import zipfile
from pathlib import Path

from .atlas import build_atlas
from .lbdb import load_db
from .match import Match, build_index, match, pick_images
from .names import atlas_key
from .usagi import list_shortcuts, push

ROOT = Path(__file__).resolve().parents[3]          # Repo-Wurzel
INDEXER = ROOT / "indexer"
LBDB = ROOT / "_lbdb"
OUT = INDEXER / "out"
BOXES = OUT / "boxes"
KORREKTUR = INDEXER / "korrektur.txt"
KORREKTUR_DIR = INDEXER / "korrektur"
DB_URL = "https://gamesdb.launchbox-app.com/Metadata.zip"
IMG_URL = "https://images.launchbox-app.com/"
DEST = r"C:\Games\Launcher\regal\boxes"
UA = {"User-Agent": "regal-index/0.1"}


def read_korrektur(path: Path) -> dict[str, str]:
    """`Name = <LaunchBox-Id>` oder `Name = datei.jpg`; `#` leitet Kommentare ein."""
    out = {}
    if not path.exists():
        return out
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        if "=" in line:
            k, v = line.rsplit("=", 1)
            out[k.strip()] = v.strip()
    return out


def fetch_db(_args) -> None:
    LBDB.mkdir(exist_ok=True)
    z = LBDB / "Metadata.zip"
    print("lade", DB_URL)
    with urllib.request.urlopen(urllib.request.Request(DB_URL, headers=UA), timeout=600) as r, z.open("wb") as f:
        while chunk := r.read(1 << 20):
            f.write(chunk)
    with zipfile.ZipFile(z) as zf:
        zf.extract("Metadata.xml", LBDB)
    print("ok", LBDB / "Metadata.xml")


def _shortcuts(args) -> list[tuple[str, str]]:
    xp = Path(args.xpctl or os.environ.get("REGAL_XPCTL", ""))
    host = args.host or os.environ.get("XPCTL_HOST", "")
    if not xp.is_file() or not host:
        sys.exit("xpctl fehlt: --xpctl PFAD (oder REGAL_XPCTL) und --host (oder XPCTL_HOST) angeben")
    return list_shortcuts(xp, host)


def _resolve(shortcuts, korr, games, ix) -> list[tuple[str, str, Match | str]]:
    res = []
    for group, name in shortcuts:
        k = korr.get(name)
        if k and k.isdigit() and k in games:
            res.append((group, name, Match(games[k], True, "korrektur")))
        elif k:
            res.append((group, name, k))                 # eigene Bilddatei
        else:
            res.append((group, name, match(name, ix)))
    return res


def _load(args):
    print("lese LaunchBox-Datenbank ...", file=sys.stderr)
    games = load_db(LBDB / "Metadata.xml")
    return games, build_index(games), read_korrektur(KORREKTUR)


def report(args) -> None:
    games, ix, korr = _load(args)
    res = _resolve(_shortcuts(args), korr, games, ix)
    sure = 0
    for group, name, m in res:
        if isinstance(m, str):
            print(f"sicher    {name}  (eigenes Bild {m})")
            sure += 1
        elif m.game and m.sure:
            sure += 1
            if args.all:
                print(f"sicher    {name}  ->  {m.game.name} [{m.game.id}, {m.why}]")
        elif m.game:
            print(f"unsicher  {name}  ->  {m.game.name}  ({m.why})   korrektur: {name} = {m.game.id}")
        else:
            print(f"fehlt     {name}")
    n = len(res)
    print(f"sicher: {sure} von {n} ({100 * sure / max(n, 1):.0f} %)")


def _download(fn: str) -> Path:
    d = LBDB / "img"
    d.mkdir(parents=True, exist_ok=True)
    p = d / fn
    if not p.exists():
        with urllib.request.urlopen(urllib.request.Request(IMG_URL + fn, headers=UA), timeout=120) as r:
            p.write_bytes(r.read())
    return p


def build(args) -> None:
    games, ix, korr = _load(args)
    res = _resolve(_shortcuts(args), korr, games, ix)
    BOXES.mkdir(parents=True, exist_ok=True)
    lines = []
    for group, name, m in res:
        front = back = spine = None
        if isinstance(m, str):
            front = KORREKTUR_DIR / m
        elif m.game and m.sure:
            imgs = pick_images(m.game)
            front, back, spine = (_download(imgs[k].file) if k in imgs else None for k in ("front", "back", "spine"))
        atlas, fa, sa = build_atlas(front, back, spine, name, group)
        key = atlas_key(name) + ".jpg"
        atlas.save(BOXES / key, quality=88)
        lines.append(f"{name}|{key}|{fa:.3f}|{sa:.3f}")
    (BOXES / "index.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"{len(lines)} Atlanten in {BOXES}")


def do_push(args) -> None:
    xp = Path(args.xpctl or os.environ.get("REGAL_XPCTL", ""))
    host = args.host or os.environ.get("XPCTL_HOST", "")
    files = sorted(BOXES.glob("*.jpg")) + [BOXES / "index.txt"]
    n = push(xp, host, files, DEST, OUT / "pushed.json")
    print(f"{n} Dateien nach {DEST}")


def main() -> None:
    ap = argparse.ArgumentParser(prog="regal-index")
    ap.add_argument("--xpctl", help="Pfad zu xpctl.py (sonst REGAL_XPCTL)")
    ap.add_argument("--host", help="XP-Rechner (sonst XPCTL_HOST)")
    sub = ap.add_subparsers(required=True)
    sub.add_parser("fetch-db").set_defaults(fn=fetch_db)
    p = sub.add_parser("report")
    p.add_argument("--all", action="store_true", help="auch sichere Treffer zeigen")
    p.set_defaults(fn=report)
    sub.add_parser("build").set_defaults(fn=build)
    sub.add_parser("push").set_defaults(fn=do_push)
    args = ap.parse_args()
    args.fn(args)
