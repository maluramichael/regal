from regal_index.cli import read_korrektur
from regal_index.usagi import parse_desk_list

SAMPLE = r"""Kleinspiele | 3D Ultra MiniGolf Deluxe | C:\Games\x.exe,0
Tools | 3DMark03 | C:\Program Files\y.exe,0
(Desktop) | Fraps | C:\Fraps\fraps.exe,0
Strategie | Aufstieg des Hexenkönigs™ | C:\Games\z.exe,0
Summe: 4
"""


def test_parse_desk_list():
    assert parse_desk_list(SAMPLE) == [("Kleinspiele", "3D Ultra MiniGolf Deluxe"),
                                       ("Strategie", "Aufstieg des Hexenkönigs™")]


def test_read_korrektur(tmp_path):
    p = tmp_path / "k.txt"
    p.write_text("# Kommentar\nBF2 jetzt online spielen! = 4242\nBlobby Volley = blobby.jpg  # eigenes Bild\n", encoding="utf-8")
    assert read_korrektur(p) == {"BF2 jetzt online spielen!": "4242", "Blobby Volley": "blobby.jpg"}
