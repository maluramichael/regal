"""Namens-Normalisierung: Verknüpfungsnamen und LaunchBox-Titel auf eine gemeinsame Form bringen."""
import hashlib
import re
import unicodedata

_EDITION = re.compile(
    r"\b(game of the year( edition)?|goty|gold|deluxe|anthology|collection|"
    r"(complete|special|black|platinum|ultimate|collectors?|definitive|classic) edition|edition)\b"
)
_ROMAN = {
    "ii": 2, "iii": 3, "iv": 4, "v": 5, "vi": 6, "vii": 7, "viii": 8, "ix": 9, "xi": 11,
    "xii": 12, "xiii": 13, "xiv": 14, "xv": 15, "xvi": 16, "xvii": 17, "xviii": 18, "xix": 19, "xx": 20,
}
_ARTICLE = re.compile(r"^(the|der|die|das) ")


def _ascii(s: str) -> str:
    s = s.replace("™", " ").replace("®", " ").replace("©", " ")
    s = unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode()
    return s.lower()


def norm(name: str) -> str:
    s = _ascii(name)
    s = re.sub(r"\(.*?\)|\[.*?\]", " ", s)
    s = re.sub(r"['`´’]", "", s)
    s = _EDITION.sub(" ", s)
    s = re.sub(r"[^a-z0-9]+", " ", s)
    s = " ".join(str(_ROMAN.get(w, w)) for w in s.split())
    s = _ARTICLE.sub("", s)
    return s.strip()


def main_title(name: str) -> str:
    """Titel ohne Untertitel: Teil vor dem ersten ' - ' oder ':'."""
    head = re.split(r" - |:", name, maxsplit=1)[0]
    return norm(head)


def atlas_key(lnk_name: str) -> str:
    return hashlib.sha1(lnk_name.encode("utf-8")).hexdigest()[:12]
