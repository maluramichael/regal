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
_PREFIX = re.compile(r"^(sid meiers|tom clancys|american mcgees|clive barkers) ")
_WORDS = {"vs": "versus", "nfs": "need for speed", "with": "", "and": "", "und": ""}
_DOTTED = re.compile(r"\b([a-z])\.(?=[a-z]\b|[a-z]\.)")   # A.D. -> ad, L.A.P.D. -> lapd


def _ascii(s: str) -> str:
    s = s.replace("™", " ").replace("®", " ").replace("©", " ")
    s = unicodedata.normalize("NFKD", s).encode("ascii", "ignore").decode()
    return s.lower()


def norm(name: str) -> str:
    s = _ascii(name)
    s = re.sub(r"\(.*?\)|\[.*?\]", " ", s)
    s = re.sub(r"['`´’]", "", s)
    s = _DOTTED.sub(r"\1", s)
    s = _EDITION.sub(" ", s)
    s = re.sub(r"[^a-z0-9]+", " ", s)
    s = " ".join(str(_ROMAN.get(w, _WORDS.get(w, w))) for w in s.split())
    s = " ".join(s.split())
    s = _ARTICLE.sub("", s)
    s = _PREFIX.sub("", s)
    return s.strip()


def exact(name: str) -> str:
    """Nur Schreibweise angleichen (Zeichen, Groß/klein, römische Zahlen), nichts streichen."""
    s = re.sub(r"['`´’]", "", _ascii(name))
    s = _DOTTED.sub(r"\1", s)
    return " ".join(str(_ROMAN.get(w, w)) for w in re.sub(r"[^a-z0-9]+", " ", s).split())


def main_title(name: str) -> str:
    """Titel ohne Untertitel: Teil vor dem ersten ' - ' oder ':'."""
    head = re.split(r" - |:", name, maxsplit=1)[0]
    return norm(head)


def sub_title(name: str) -> str:
    """Untertitel: Teil nach dem ersten ' - ' oder ':', leer ohne Untertitel."""
    parts = re.split(r" - |:", name, maxsplit=1)
    return norm(parts[1]) if len(parts) == 2 else ""


def tails(name: str) -> list[str]:
    """Alle Namensteile ab dem zweiten, einzeln normalisiert ("A: B: C" -> ["b c", "c"])."""
    parts = re.split(r" - |:", name)
    return [t for t in (norm(" ".join(parts[i:])) for i in range(1, len(parts))) if t]


def atlas_key(lnk_name: str) -> str:
    return hashlib.sha1(lnk_name.encode("utf-8")).hexdigest()[:12]
