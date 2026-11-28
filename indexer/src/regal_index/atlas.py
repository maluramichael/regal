"""Atlas pro Spiel: 1024x512, Front | Rückseite | Rücken. Fehlende Teile werden mit Namen eingebacken."""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

W, H = 1024, 512
FRONT = (0, 448)
BACK = (448, 896)
SPINE = (896, 1024)

GROUP_COLORS = {
    "Shooter": "#8a2d2d", "Action": "#2d4f8a", "Strategie": "#6a4a1e", "Aufbau": "#2f6b3a",
    "Wirtschaft": "#7a6a1a", "Rollenspiele": "#4a2d6a", "Rennen": "#1e6a6a", "Kleinspiele": "#a0507a",
}
DEFAULT_COLOR = "#555566"
BACK_COLOR = "#2a313b"
FRONT_DARK = "#1c222b"
SPINE_DARK = "#151a21"


def _rgb(hexcol: str) -> tuple[int, int, int]:
    h = hexcol.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def _gradient(size: tuple[int, int], a: str, b: str, horizontal: bool) -> Image.Image:
    w, h = size
    ca, cb = _rgb(a), _rgb(b)
    steps = w if horizontal else h
    line = Image.new("RGB", (steps, 1))
    line.putdata([tuple(round(ca[k] + (cb[k] - ca[k]) * i / max(steps - 1, 1)) for k in range(3)) for i in range(steps)])
    if horizontal:
        return line.resize((w, h), Image.NEAREST)
    return line.resize((h, 1), Image.NEAREST).rotate(-90, expand=True).resize((w, h), Image.NEAREST)


FONT = Path(__file__).parent / "fonts" / "DejaVuSans-Bold.ttf"  # Pillow-Standardschrift hat kein ä/ö/ü


def _font(size: int) -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(str(FONT), size)


def _wrap(draw: ImageDraw.ImageDraw, text: str, font, width: int) -> list[str]:
    lines, cur = [], ""
    for word in text.split():
        trial = f"{cur} {word}".strip()
        if draw.textlength(trial, font=font) <= width or not cur:
            cur = trial
        else:
            lines.append(cur)
            cur = word
    if cur:
        lines.append(cur)
    return lines


def _centered_text(img: Image.Image, text: str, size: int, small: str | None = None) -> None:
    d = ImageDraw.Draw(img)
    font = _font(size)
    lines = _wrap(d, text, font, img.width - 48)
    lh = size * 1.2
    total = lh * len(lines) + (size if small else 0)
    y = (img.height - total) / 2
    for ln in lines:
        x = (img.width - d.textlength(ln, font=font)) / 2
        d.text((x + 1, y + 2), ln, font=font, fill=(0, 0, 0))
        d.text((x, y), ln, font=font, fill=(255, 255, 255))
        y += lh
    if small:
        sf = _font(size // 2)
        x = (img.width - d.textlength(small, font=sf)) / 2
        d.text((x, y + size * 0.3), small, font=sf, fill=(220, 220, 220))


def _placeholder_front(name: str, group: str) -> Image.Image:
    img = _gradient((FRONT[1] - FRONT[0], H), GROUP_COLORS.get(group, DEFAULT_COLOR), FRONT_DARK, horizontal=False)
    _centered_text(img, name, 44, group)
    return img


def _placeholder_back(name: str) -> Image.Image:
    img = Image.new("RGB", (BACK[1] - BACK[0], H), _rgb(BACK_COLOR))
    _centered_text(img, name, 36)
    return img


def _placeholder_spine(name: str, group: str) -> Image.Image:
    w = SPINE[1] - SPINE[0]
    img = _gradient((w, H), GROUP_COLORS.get(group, DEFAULT_COLOR), SPINE_DARK, horizontal=True)
    # Text waagerecht auf einem liegenden Streifen zeichnen, dann so drehen, dass er von unten nach oben liest.
    strip = Image.new("RGBA", (H, w), (0, 0, 0, 0))
    d = ImageDraw.Draw(strip)
    size = 40
    font = _font(size)
    while d.textlength(name, font=font) > H - 24 and size > 14:
        size -= 2
        font = _font(size)
    x = (H - d.textlength(name, font=font)) / 2
    d.text((x, (w - size) / 2), name, font=font, fill=(255, 255, 255, 255))
    rotated = strip.rotate(90, expand=True)
    img.paste(rotated, (0, 0), rotated)
    return img


def _load(p: Path | None) -> Image.Image | None:
    if p is None:
        return None
    im = Image.open(p)
    if im.mode in ("RGBA", "LA", "P"):
        im = im.convert("RGBA")
        bg = Image.new("RGBA", im.size, (40, 40, 40, 255))
        bg.alpha_composite(im)
        im = bg
    return im.convert("RGB")


def build_atlas(front: Path | None, back: Path | None, spine: Path | None,
                name: str, group: str) -> tuple[Image.Image, float, float]:
    f, b, s = _load(front), _load(back), _load(spine)
    if s and s.width > s.height:   # liegend gescannter Rücken: hochkant drehen, Text liest von unten nach oben
        s = s.rotate(90, expand=True)
    if s and s.width / s.height > 0.35:   # kein Rücken (eher Seite oder Foto): Platzhalter-Rücken
        s = None
    fa = round(f.width / f.height, 3) if f else 0.0
    sa = round(s.width / s.height, 3) if s else 0.0
    atlas = Image.new("RGB", (W, H))
    fw, bw, sw = FRONT[1] - FRONT[0], BACK[1] - BACK[0], SPINE[1] - SPINE[0]
    atlas.paste(f.resize((fw, H), Image.LANCZOS) if f else _placeholder_front(name, group), (FRONT[0], 0))
    atlas.paste(b.resize((bw, H), Image.LANCZOS) if b else _placeholder_back(name), (BACK[0], 0))
    atlas.paste(s.resize((sw, H), Image.LANCZOS) if s else _placeholder_spine(name, group), (SPINE[0], 0))
    return atlas, fa, sa
