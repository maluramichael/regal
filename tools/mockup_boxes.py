"""Spike: holt Front/Rücken/Rückseite/3D-Box für ein paar Spiele aus der LaunchBox-DB (nur fürs HTML-Mockup)."""
import json, re, sys, unicodedata, urllib.request, pathlib
import xml.etree.ElementTree as ET

db, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
WANT = ["Gothic II", "Diablo II", "Age of Empires II: The Age of Kings", "Warcraft III: Reign of Chaos", "StarCraft",
        "Max Payne", "Grand Theft Auto: Vice City", "Far Cry", "Doom 3", "Anno 1602", "The Settlers III",
        "RollerCoaster Tycoon 2", "Black & White", "Theme Hospital", "Dungeon Keeper 2", "Quake III Arena",
        "Unreal Tournament 2004", "Mafia", "Star Wars: Knights of the Old Republic", "Sacred",
        "Need for Speed: Underground 2", "Baldur's Gate", "Deus Ex", "Thief II: The Metal Age"]
PLAT = {"Windows", "MS-DOS"}
def norm(s):
    s = unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode().lower()
    return re.sub(r"[^a-z0-9]", "", s)
want = {norm(w): w for w in WANT}
ids, imgs = {}, {}
for ev, el in ET.iterparse(db, events=("end",)):
    if el.tag == "Game":
        if el.findtext("Platform") in PLAT:
            n = norm(el.findtext("Name") or "")
            if n in want and want[n] not in ids:
                ids[want[n]] = el.findtext("DatabaseID")
        el.clear()
    elif el.tag == "GameImage":
        imgs.setdefault(el.findtext("DatabaseID"), []).append((el.findtext("Type"), el.findtext("Region") or "", el.findtext("FileName")))
        el.clear()
RANK = {"Germany": 0, "Europe": 1, "": 2, "North America": 3, "United States": 3}
res = []
out.mkdir(parents=True, exist_ok=True)
for name in WANT:
    gid = ids.get(name)
    if not gid: print("fehlt:", name); continue
    entry = {"name": name, "id": gid}
    for t, key in (("Box - Front", "front"), ("Box - Back", "back"), ("Box - Spine", "spine"), ("Box - 3D", "box3d")):
        c = sorted([i for i in imgs.get(gid, []) if i[0] == t], key=lambda i: RANK.get(i[1], 2))
        if not c: continue
        fn = c[0][2]; dst = out / f"{gid}-{key}{pathlib.Path(fn).suffix}"
        if not dst.exists():
            req = urllib.request.Request("https://images.launchbox-app.com/" + fn, headers={"User-Agent": "Mozilla/5.0"})
            dst.write_bytes(urllib.request.urlopen(req, timeout=60).read())
        entry[key] = dst.name; entry[key + "_region"] = c[0][1]
    res.append(entry); print(name, gid, {k: entry[k] for k in entry if k.endswith("region")})
(out / "boxes.json").write_text(json.dumps(res, ensure_ascii=False, indent=1))
