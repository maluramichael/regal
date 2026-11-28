"""Zeichnet das Programm-Icon (res/regal.ico): drei Spieleboxen im Coverflow, in der Mitte ein "R".

Groß gezeichnet und heruntergerechnet; Einträge als BMP mit Alpha, weil XP keine PNG-Icons liest.
Aufruf: cd indexer && uv run python ../tools/make_icon.py
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

S = 1024
ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "res"
FONT = ROOT / "indexer" / "src" / "regal_index" / "fonts" / "DejaVuSans-Bold.ttf"
FLOOR = 800   # Unterkante der mittleren Box


def grad(size, top, bottom):
    w, h = size
    g = Image.new("RGBA", (1, h))
    for y in range(h):
        t = y / max(h - 1, 1)
        g.putpixel((0, y), tuple(round(top[i] + (bottom[i] - top[i]) * t) for i in range(4)))
    return g.resize((w, h))


def poly(img, pts, top, bottom):
    xs, ys = [round(p[0]) for p in pts], [round(p[1]) for p in pts]
    box = (min(xs), min(ys), max(xs), max(ys))
    mask = Image.new("L", img.size, 0)
    ImageDraw.Draw(mask).polygon(pts, fill=255)
    layer = Image.new("RGBA", img.size, (0, 0, 0, 0))
    layer.paste(grad((box[2] - box[0] or 1, box[3] - box[1] or 1), top, bottom), box[:2])
    img.alpha_composite(Image.composite(layer, Image.new("RGBA", img.size, (0, 0, 0, 0)), mask))


def boxes(img, mirror=False):
    def P(pts):
        return [(x, 2 * FLOOR - y) for x, y in pts] if mirror else pts

    # Seitenboxen schräg nach hinten: rot links, grün rechts, Rücken als dunkler Streifen innen
    for side, light, dark in ((-1, (196, 70, 70), (96, 24, 24)), (1, (70, 170, 96), (22, 78, 40))):
        inner, spine, outer = 512 + side * 182, 512 + side * 236, 512 + side * 500
        poly(img, P([(spine, 150), (outer, 235), (outer, 705), (spine, 770)]), (*light, 255), (*dark, 255))
        poly(img, P([(inner, 135), (spine, 150), (spine, 770), (inner, 785)]), (44, 48, 58, 255), (18, 20, 26, 255))
    # Mittlere Box frontal in Regal-Blau, Rücken links, Glanz oben
    poly(img, P([(318, 70), (706, 70), (706, FLOOR), (318, FLOOR)]), (102, 208, 255, 255), (16, 86, 150, 255))
    poly(img, P([(318, 70), (360, 70), (360, FLOOR), (318, FLOOR)]), (12, 58, 100, 255), (6, 30, 56, 255))
    if not mirror:
        poly(img, [(372, 86), (690, 86), (690, 150), (372, 150)], (255, 255, 255, 110), (255, 255, 255, 0))
        d = ImageDraw.Draw(img)
        font = ImageFont.truetype(str(FONT), 420)
        x0, y0, x1, y1 = d.textbbox((0, 0), "R", font=font)
        x, y = 533 - (x1 - x0) / 2 - x0, 450 - (y1 - y0) / 2 - y0
        shadow = Image.new("RGBA", img.size, (0, 0, 0, 0))
        ImageDraw.Draw(shadow).text((x + 10, y + 14), "R", font=font, fill=(0, 30, 60, 150))
        img.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(8)))
        d.text((x, y), "R", font=font, fill=(255, 255, 255, 255))


def big_icon():
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    refl = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    boxes(refl, mirror=True)
    fade = Image.new("L", (1, S))
    for y in range(S):
        fade.putpixel((0, y), 0 if y < FLOOR else max(0, round(90 * (1 - (y - FLOOR) / 200))))
    refl.putalpha(Image.composite(refl.getchannel("A"), Image.new("L", (S, S), 0), fade.resize((S, S))))
    img.alpha_composite(refl)
    boxes(img)
    return img


def small_icon():
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    boxes(img)
    return img


def fit(img, size, pad=0.03):
    """Auf den Inhalt zuschneiden, quadratisch zentrieren, verkleinern."""
    x0, y0, x1, y1 = img.getchannel("A").getbbox()
    side = round(max(x1 - x0, y1 - y0) * (1 + 2 * pad))
    sq = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    sq.alpha_composite(img.crop((x0, y0, x1, y1)), ((side - (x1 - x0)) // 2, (side - (y1 - y0)) // 2))
    return sq.resize((size, size), Image.LANCZOS)


def main():
    OUT.mkdir(exist_ok=True)
    big, small = big_icon(), small_icon()
    fit(big, 256).save(OUT / "regal-256.png")
    icons = [fit(big, 48), fit(big, 32), fit(small, 24, 0.0), fit(small, 16, 0.0)]
    icons[0].save(OUT / "regal.ico", format="ICO", bitmap_format="bmp", append_images=icons[1:],
                  sizes=[(i.width, i.height) for i in icons])
    print("ok", OUT / "regal.ico")


if __name__ == "__main__":
    main()
