from pathlib import Path

import pytest

from regal_index.lbdb import load_db
from regal_index.match import build_index, match, pick_images

FIX = Path(__file__).parent / "fixtures" / "mini.xml"


@pytest.fixture(scope="module")
def db():
    return load_db(FIX)


@pytest.fixture(scope="module")
def ix(db):
    return build_index(db)


def test_load_only_pc(db):
    assert "900" not in db
    assert db["5556"].alt_names == ["Die Siedler III"]
    assert db["749"].year == 1999


def test_exact_and_alt(ix):
    m = match("Die Siedler III", ix)
    assert m.sure and m.game.id == "5556"


def test_main_title_prefers_oldest(ix):
    m = match("Age of Empires II", ix)
    assert m.sure and m.game.id == "749"


def test_duplicate_prefers_with_front(ix):
    assert match("Caesar", ix).game.id == "101"


def test_fuzzy_is_unsure(ix):
    m = match("Age of Empire 2", ix)
    assert m.game is not None and not m.sure


def test_no_console_platforms(ix):
    assert match("Crash Bandicoot", ix).game is None


def test_pick_images_same_region(db):
    imgs = pick_images(db["759"])
    assert imgs["front"].region == imgs["back"].region == "Germany"
    assert imgs["spine"].file == "d5.png"


def test_pick_images_missing(db):
    imgs = pick_images(db["5556"])
    assert imgs == {}


def test_subtitle_unique_is_sure(ix):
    m = match("The Conquerors", ix)
    assert m.sure and m.game.id == "750"


def test_last_name_part_is_sure(ix):
    m = match("Aufstieg des Hexenkönigs™", ix)
    assert m.sure and m.game.id == "995"


def test_main_title_prefers_matching_subtitle(ix):
    assert match("Hexen - Deathkings", ix).game.id == "5243"
    assert match("Hexen", ix).game.id == "5242"


def test_addon_without_own_entry_is_unsure(ix):
    m = match("Medal of Honor - Breakthrough", ix)
    assert m.game.id == "3149" and not m.sure


def test_addon_found_by_name_part(ix):
    m = match("Medal of Honor - Spearhead", ix)
    assert m.sure and m.game.id == "3150"
    m = match("Quake - Dissolution of Eternity", ix)
    assert m.sure and m.game.id == "778"


def test_subtitle_prefers_primary_name(ix):
    m = match("Abe's Oddysee", ix)
    assert m.sure and m.game.id == "8834"


def test_exact_name_beats_prefix_stripping(ix):
    m = match("Sid Meier's Pirates!", ix)
    assert m.sure and m.game.id == "602"


def test_edition_prefers_candidate_with_more_words(ix):
    assert match("Gothic 2 Gold", ix).game.id == "612"
    assert match("Gothic II", ix).game.id == "611"


def test_gold_as_first_word_stays(ix):
    assert match("Gold Rush", ix).game.id == "621"
