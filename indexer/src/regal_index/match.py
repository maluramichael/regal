"""Verknüpfungsnamen gegen LaunchBox matchen und Boxbilder wählen."""
import difflib
from dataclasses import dataclass

from .lbdb import Game, Image
from .names import main_title, norm

FUZZY_MIN = 0.88
REGION_RANK = {"Germany": 0, "Europe": 1, "": 2, "North America": 3, "United States": 3}


@dataclass
class Match:
    game: Game | None
    sure: bool
    why: str


@dataclass
class Index:
    full: dict[str, list[Game]]
    main: dict[str, list[Game]]


def build_index(games: dict[str, Game]) -> Index:
    full: dict[str, list[Game]] = {}
    main: dict[str, list[Game]] = {}
    for g in games.values():
        for n in [g.name, *g.alt_names]:
            for key, d in ((norm(n), full), (main_title(n), main)):
                if key and g not in d.setdefault(key, []):
                    d[key].append(g)
    return Index(full, main)


def _best(cands: list[Game]) -> Game:
    """Mit Frontbild vor ohne, dann ältestes Jahr (Grundspiel vor Add-on)."""
    def key(g: Game):
        has_front = any(i.type == "Box - Front" for i in g.images)
        return (not has_front, g.year or 9999, int(g.id) if g.id.isdigit() else 0)
    return min(cands, key=key)


def match(lnk_name: str, ix: Index) -> Match:
    n, m = norm(lnk_name), main_title(lnk_name)
    if n in ix.full:
        return Match(_best(ix.full[n]), True, "name")
    if n in ix.main:
        return Match(_best(ix.main[n]), True, "haupttitel")
    if m in ix.main:
        return Match(_best(ix.main[m]), True, "haupttitel beidseitig")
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
        return Match(_best(best_dict[best_key]), False, f"unscharf {best_ratio:.2f} '{best_key}'")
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
