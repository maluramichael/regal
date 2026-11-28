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


def test_norm_abbreviations_and_joiners():
    assert norm("Anno 1503 AD") == norm("Anno 1503 A.D.")
    assert norm("Future Cop LAPD") == norm("Future Cop: L.A.P.D.")
    assert norm("Aliens vs Predator Classic 2000") == norm("Aliens versus Predator Classic 2000")
    assert norm("DOOM II with Master Levels") == norm("DOOM II + Master Levels")
    assert norm("Zeus and Poseidon") == norm("Zeus + Poseidon")
    assert norm("Black & White") == "black white"
    assert norm("Civilization IV - Warlords") == norm("Sid Meier's Civilization IV: Warlords")
    assert norm("NFS Underground") == norm("Need for Speed: Underground")


def test_sub_title():
    from regal_index.names import sub_title
    assert sub_title("Age of Empires II: The Conquerors") == norm("The Conquerors")
    assert sub_title("Oddworld: Abe's Oddysee") == norm("Abe's Oddysee")
    assert sub_title("Diablo II") == ""
