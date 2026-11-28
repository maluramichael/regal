from regal_index.names import norm, main_title, atlas_key


def test_norm_cases():
    assert norm("Caesar™ 3") == norm("Caesar III")
    assert norm("Aufstieg des Hexenkönigs™") == "aufstieg des hexenkonigs"
    assert norm("Baldur's Gate - The Original Saga (German)") == "baldurs gate the original saga"
    assert norm("Deus Ex GOTY") == norm("Deus Ex: Game of the Year Edition") == "deus ex"
    assert norm("Gothic 2 Gold") == norm("Gothic II")
    assert norm("The Settlers III") == norm("Settlers 3")
    assert norm("Unreal Tournament 2004") == "unreal tournament 2004"
    assert norm("Civilization IV - Warlords") == "civilization 4 warlords"
    assert norm("X-COM: UFO Defense") == "x com ufo defense"


def test_main_title():
    assert main_title("Age of Empires II: The Age of Kings") == norm("Age of Empires II")
    assert main_title("Anno 1602 - Creation of a New World") == "anno 1602"


def test_atlas_key_stable():
    assert atlas_key("Caesar™ 3") == atlas_key("Caesar™ 3")
    k = atlas_key("Caesar™ 3")
    assert len(k) == 12 and k.isalnum()
    assert atlas_key("Caesar III") != k
