"""Verknüpfungsnamen gegen LaunchBox matchen und Boxbilder wählen."""
import difflib
from dataclasses import dataclass

from .lbdb import Game, Image
from .names import exact, main_title, norm, sub_title, tails

FUZZY_MIN = 0.88
REGION_RANK = {"Germany": 0, "Europe": 1, "": 2, "North America": 3, "United States": 3}


@dataclass
class Match:
    game: Game | None
    sure: bool
    why: str


@dataclass
class Index:
    exact: dict[str, list[Game]]
    full: dict[str, list[Game]]
    main: dict[str, list[Game]]
    sub: dict[str, list[Game]]


def build_index(games: dict[str, Game]) -> Index:
    ex: dict[str, list[Game]] = {}
    full: dict[str, list[Game]] = {}
    main: dict[str, list[Game]] = {}
    sub: dict[str, list[Game]] = {}
    for g in games.values():
        for n in [g.name, *g.alt_names]:
            keys = [(exact(n), ex), (norm(n), full), (main_title(n), main)] + [(t, sub) for t in tails(n)]
            for key, d in keys:
                if key and all(x.id != g.id for x in d.setdefault(key, [])):
                    d[key].append(g)
    return Index(ex, full, main, sub)


def _best(cands: list[Game], lnk_name: str = "") -> Game:
    """Meiste Wörter der Verknüpfung im Namen ("Gothic 2 Gold" -> Gold Edition), dann mit Frontbild,
    dann ältestes Jahr (Grundspiel vor Add-on)."""
    words = set(exact(lnk_name).split())

    def key(g: Game):
        overlap = max(len(words & set(exact(x).split())) for x in [g.name, *g.alt_names])
        has_front = any(i.type == "Box - Front" for i in g.images)
        return (-overlap, not has_front, g.year or 9999, int(g.id) if g.id.isdigit() else 0)
    return min(cands, key=key)


def match(lnk_name: str, ix: Index) -> Match:
    def best(c: list[Game]) -> Game:
        return _best(c, lnk_name)

    e = exact(lnk_name)
    if e in ix.exact:
        return Match(best(ix.exact[e]), True, "exakt")
    n, m = norm(lnk_name), main_title(lnk_name)
    if n in ix.full:
        return Match(best(ix.full[n]), True, "name")
    if n in ix.main:
        return Match(best(ix.main[n]), True, "haupttitel")
    s = sub_title(lnk_name)
    if s:   # Add-on: Untertitel ist Namensteil eines Spiels, dessen Name mit dem Haupttitel beginnt
        addon = [g for g in ix.sub.get(s, []) if any(norm(x).startswith(m) for x in [g.name, *g.alt_names])]
        if addon:
            return Match(best(addon), True, "add-on")
    if m in ix.main:
        cands = ix.main[m]
        if s:   # "Hexen - Deathkings": nur Kandidaten mit passendem Untertitel sind sicher
            fit = [g for g in cands if any(sub_title(x).startswith(s) for x in [g.name, *g.alt_names])]
            if not fit:   # Add-on ohne eigenen Eintrag, z. B. "Medal of Honor - Breakthrough"
                return Match(best(cands), False, "nur grundspiel gefunden")
            cands = fit
        return Match(best(cands), True, "haupttitel beidseitig")
    if n in ix.sub:
        c = ix.sub[n]
        primary = [g for g in c if n in tails(g.name)]   # Treffer im Hauptnamen vor Alternativnamen
        if len(c) == 1 or len(primary) == 1:
            return Match(c[0] if len(c) == 1 else primary[0], True, "untertitel")
        return Match(best(c), False, f"untertitel, {len(c)} kandidaten")
    best_key, best_ratio, best_dict = None, 0.0, None
    sm = difflib.SequenceMatcher(autojunk=False)
    sm.set_seq2(n)
    for d in (ix.full, ix.main):
        for key in d:
            if abs(len(key) - len(n)) > max(4, len(n) // 3):
                continue
            sm.set_seq1(key)
            if sm.real_quick_ratio() < FUZZY_MIN or sm.quick_ratio() < FUZZY_MIN:
                continue
            r = sm.ratio()
            if r > best_ratio:
                best_key, best_ratio, best_dict = key, r, d
    if best_key and best_ratio >= FUZZY_MIN:
        return Match(best(best_dict[best_key]), False, f"unscharf {best_ratio:.2f} '{best_key}'")
    return Match(None, False, "fehlt")


def _rank(i: Image) -> int:
    return REGION_RANK.get(i.region, 4)


def pick_images(game: Game) -> dict[str, Image]:
    by_type: dict[str, list[Image]] = {}
    for i in game.images:
        by_type.setdefault(i.type, []).append(i)
    for lst in by_type.values():
        lst.sort(key=_rank)
    out: dict[str, Image] = {}
    fronts, backs = by_type.get("Box - Front", []), by_type.get("Box - Back", [])
    pairs = [(f, b) for f in fronts for b in backs if f.region == b.region]
    if pairs:
        out["front"], out["back"] = min(pairs, key=lambda p: _rank(p[0]))
    else:
        if fronts:
            out["front"] = fronts[0]
        if backs:
            out["back"] = backs[0]
    if by_type.get("Box - Spine"):
        out["spine"] = by_type["Box - Spine"][0]
    return out
