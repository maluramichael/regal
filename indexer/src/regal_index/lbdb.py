"""LaunchBox-Datenbank (Metadata.xml) lesen, nur PC-Spiele."""
import xml.etree.ElementTree as ET
from dataclasses import dataclass, field
from pathlib import Path

PLATFORMS = {"Windows", "MS-DOS"}
IMAGE_TYPES = {"Box - Front", "Box - Back", "Box - Spine"}


@dataclass
class Image:
    type: str
    region: str
    file: str


@dataclass
class Game:
    id: str
    name: str
    year: int | None
    alt_names: list[str] = field(default_factory=list)
    images: list[Image] = field(default_factory=list)


def load_db(xml: Path) -> dict[str, Game]:
    """Einmal durch die Datei (500 MB). In Metadata.xml stehen alle <Game> vor
    <GameAlternateName> und <GameImage>, daher reicht ein Durchgang."""
    games: dict[str, Game] = {}
    for _, el in ET.iterparse(xml, events=("end",)):
        tag = el.tag
        if tag == "Game":
            if el.findtext("Platform") in PLATFORMS:
                gid = el.findtext("DatabaseID") or ""
                date = el.findtext("ReleaseDate") or ""
                year = int(date[:4]) if date[:4].isdigit() else None
                games[gid] = Game(gid, el.findtext("Name") or "", year)
            el.clear()
        elif tag == "GameAlternateName":
            g = games.get(el.findtext("DatabaseID") or "")
            if g:
                g.alt_names.append(el.findtext("AlternateName") or "")
            el.clear()
        elif tag == "GameImage":
            t = el.findtext("Type")
            g = games.get(el.findtext("DatabaseID") or "") if t in IMAGE_TYPES else None
            if g:
                g.images.append(Image(t, el.findtext("Region") or "", el.findtext("FileName") or ""))
            el.clear()
    return games
