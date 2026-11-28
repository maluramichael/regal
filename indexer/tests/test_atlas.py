from PIL import Image

from regal_index.atlas import build_atlas


def _solid(tmp_path, name, size, color):
    p = tmp_path / name
    Image.new("RGB", size, color).save(p)
    return p


def _near(px, rgb, tol=8):
    return all(abs(a - b) <= tol for a, b in zip(px, rgb))


def _dist(px, rgb):
    return sum((a - b) ** 2 for a, b in zip(px, rgb))


def _roundtrip(img, tmp_path):
    p = tmp_path / "a.jpg"
    img.save(p, quality=88)
    return Image.open(p).convert("RGB")


def test_atlas_with_front_and_spine(tmp_path):
    front = _solid(tmp_path, "f.png", (200, 280), (0, 0, 255))
    spine = _solid(tmp_path, "s.png", (40, 280), (255, 0, 0))
    img, fa, sa = build_atlas(front, None, spine, "Aufstieg des Hexenkönigs™", "Shooter")
    assert img.size == (1024, 512)
    assert fa == round(200 / 280, 3) and sa == round(40 / 280, 3)
    rt = _roundtrip(img, tmp_path)
    assert _near(rt.getpixel((224, 256)), (0, 0, 255))
    assert _near(rt.getpixel((960, 256)), (255, 0, 0))
    assert _near(rt.getpixel((600, 40)), (0x2A, 0x31, 0x3B))


def test_atlas_placeholder(tmp_path):
    img, fa, sa = build_atlas(None, None, None, "Aufstieg des Hexenkönigs™", "Shooter")
    assert (fa, sa) == (0.0, 0.0)
    px = img.convert("RGB").getpixel((224, 40))
    assert _dist(px, (0x8A, 0x2D, 0x2D)) < _dist(px, (0x1C, 0x22, 0x2B))


def test_landscape_spine_is_rotated(tmp_path):
    front = _solid(tmp_path, "f.png", (200, 280), (0, 0, 255))
    spine = _solid(tmp_path, "s.png", (280, 40), (255, 0, 0))
    _, fa, sa = build_atlas(front, None, spine, "X", "Shooter")
    assert sa == round(40 / 280, 3)


def test_square_spine_is_dropped(tmp_path):
    spine = _solid(tmp_path, "s.png", (280, 270), (255, 0, 0))
    img, _, sa = build_atlas(None, None, spine, "X", "Shooter")
    assert sa == 0.0
    px = img.convert("RGB").getpixel((960, 256))
    assert px != (255, 0, 0)
