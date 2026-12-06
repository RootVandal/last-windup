import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "RawAssets", "tex")
ENGINE = sys.argv[1] if len(sys.argv) > 1 else r"E:\UE_5.8"
FONTS = os.path.join(ENGINE, "Engine", "Content", "Slate", "Fonts")
rng = np.random.default_rng(1892)

CARMINE = (158, 43, 48)
HVOYA = (28, 56, 44)
IVORY = (236, 224, 196)
GRAPHITE = (58, 56, 60)


def font(name, size):
    return ImageFont.truetype(os.path.join(FONTS, name), size)


def save(img, name):
    os.makedirs(OUT, exist_ok=True)
    img.save(os.path.join(OUT, name + ".png"))
    print(name, img.size)


def grain():
    n = 512
    white = rng.normal(size=(n, n))
    fy = np.fft.fftfreq(n)[:, None]
    fx = np.fft.fftfreq(n)[None, :]
    streaks = np.exp(-(fx * 90.0) ** 2 - (fy * 9.0) ** 2)
    blotch = np.exp(-(fx * 26.0) ** 2 - (fy * 26.0) ** 2)
    spec = np.fft.fft2(white)
    a = np.real(np.fft.ifft2(spec * streaks))
    b = np.real(np.fft.ifft2(np.fft.fft2(rng.normal(size=(n, n))) * blotch))
    a = (a - a.min()) / (a.max() - a.min())
    b = (b - b.min()) / (b.max() - b.min())
    g = 0.62 + 0.30 * a + 0.08 * b
    img = Image.fromarray(np.clip(g * 255, 0, 255).astype(np.uint8), "L").convert("RGB")
    save(img, "T_Grain")


def clock():
    n = 1024
    img = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    c = n / 2
    d.ellipse((8, 8, n - 8, n - 8), fill=IVORY + (255,))
    d.ellipse((8, 8, n - 8, n - 8), outline=HVOYA + (255,), width=18)
    d.ellipse((70, 70, n - 70, n - 70), outline=CARMINE + (255,), width=6)
    numerals = ["XII", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI"]
    f = font("Roboto-Bold.ttf", 92)
    for i, s in enumerate(numerals):
        ang = math.radians(i * 30 - 90)
        x, y = c + math.cos(ang) * 360, c + math.sin(ang) * 360
        tile = Image.new("RGBA", (300, 140), (0, 0, 0, 0))
        ImageDraw.Draw(tile).text((150, 70), s, font=f, fill=HVOYA + (255,), anchor="mm")
        tile = tile.rotate(-i * 30, resample=Image.BICUBIC, expand=True)
        img.alpha_composite(tile, (int(x - tile.width / 2), int(y - tile.height / 2)))
    for i in range(60):
        ang = math.radians(i * 6)
        r0 = 448 if i % 5 else 430
        d.line((c + math.cos(ang) * r0, c + math.sin(ang) * r0, c + math.cos(ang) * 470, c + math.sin(ang) * 470),
               fill=HVOYA + (255,), width=4 if i % 5 else 8)
    save(img, "T_Clock")


def scribble_line(d, pts, fill, width=5):
    for _ in range(2):
        jittered = [(x + rng.uniform(-2.5, 2.5), y + rng.uniform(-2.5, 2.5)) for x, y in pts]
        d.line(jittered, fill=fill, width=width, joint="curve")


def pencil(name, lines, arrow_up=True):
    w, h = 1024, 512
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    y = 60
    for text, size in lines:
        tile = Image.new("RGBA", (w, 160), (0, 0, 0, 0))
        ImageDraw.Draw(tile).text((30, 80), text, font=font("Roboto-Italic.ttf", size), fill=GRAPHITE + (235,), anchor="lm")
        tile = tile.rotate(rng.uniform(-3.5, 1.5), resample=Image.BICUBIC)
        img.alpha_composite(tile, (0, y - 80))
        y += int(size * 1.25)
    d = ImageDraw.Draw(img)
    if arrow_up:
        x = 880
        scribble_line(d, [(x, 430), (x + 6, 250), (x - 4, 90)], GRAPHITE + (235,))
        scribble_line(d, [(x - 50, 160), (x - 4, 90), (x + 44, 170)], GRAPHITE + (235,))
    scribble_line(d, [(40, y + 6), (300, y - 2), (620, y + 10)], GRAPHITE + (200,), 4)
    a = np.array(img)
    holes = rng.uniform(size=a.shape[:2])
    a[..., 3] = (a[..., 3] * np.where(holes < 0.18, 0.45, 1.0)).astype(np.uint8)
    save(Image.fromarray(a, "RGBA"), name)


def mouse_king():
    w, h = 1024, 1024
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    dark = (14, 22, 20, 255)
    brass = (181, 148, 74, 255)
    d.polygon([(512, 330), (180, 1000), (844, 1000)], fill=dark)
    d.ellipse((300, 420, 724, 900), fill=dark)
    for i in range(7):
        ang = math.radians(-90 + (i - 3) * 27)
        big = 1.0 if i == 3 else 0.78
        nx, ny = 512 + math.cos(ang) * 330, 560 + math.sin(ang) * 330
        d.line((512, 560, nx, ny), fill=dark, width=int(60 * big))
        r = 78 * big
        d.ellipse((nx - r, ny - r, nx + r, ny + r), fill=dark)
        for side in (-1, 1):
            ex = nx + math.cos(ang + side * 0.95) * r * 1.05
            ey = ny + math.sin(ang + side * 0.95) * r * 1.05
            er = r * 0.55
            d.ellipse((ex - er, ey - er, ex + er, ey + er), fill=dark)
        cx, cy = nx + math.cos(ang) * r * 0.95, ny + math.sin(ang) * r * 0.95
        px, py = -math.sin(ang), math.cos(ang)
        pts = []
        for k, lift in ((-1.0, 0.0), (-0.66, 0.55), (-0.33, 0.1), (0.0, 0.7), (0.33, 0.1), (0.66, 0.55), (1.0, 0.0)):
            pts.append((cx + px * k * r * 0.6 + math.cos(ang) * lift * r * 0.7,
                        cy + py * k * r * 0.6 + math.sin(ang) * lift * r * 0.7))
        d.polygon(pts, fill=brass)
        for side in (-1, 1):
            ex = nx + px * side * r * 0.36 - math.cos(ang) * r * 0.05
            ey = ny + py * side * r * 0.36 - math.sin(ang) * r * 0.05
            d.ellipse((ex - 9 * big, ey - 9 * big, ex + 9 * big, ey + 9 * big), fill=CARMINE + (255,))
    save(img, "T_King")


def wear(img, amount=0.2, soft=0.45):
    a = np.array(img)
    holes = rng.uniform(size=a.shape[:2])
    a[..., 3] = (a[..., 3] * np.where(holes < amount, soft, 1.0)).astype(np.uint8)
    return Image.fromarray(a, "RGBA")


def stamp():
    w, h = 1024, 512
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    ink = CARMINE + (235,)
    d.rectangle((24, 24, w - 24, h - 24), outline=ink, width=14)
    d.rectangle((52, 52, w - 52, h - 52), outline=ink, width=4)
    d.text((w / 2, 170), "ҚАРАҒАНДЫ", font=font("Roboto-Black.ttf", 150), fill=ink, anchor="mm")
    d.line((110, 262, w - 110, 262), fill=ink, width=6)
    d.text((w / 2, 320), "ГАСТРОЛИ · ҚЫСҚЫ МАУСЫМ", font=font("Roboto-Bold.ttf", 54), fill=ink, anchor="mm")
    d.text((w / 2, 410), "ЯЩИК № 7 · НЕ КАНТОВАТЬ", font=font("Roboto-Bold.ttf", 54), fill=ink, anchor="mm")
    img = img.rotate(-2.5, resample=Image.BICUBIC)
    save(wear(img, 0.3, 0.3), "T_Stamp")


def tour_poster():
    w, h = 768, 1024
    paper = np.full((h, w, 3), IVORY, dtype=np.float64)
    blotch = np.fft.fft2(rng.normal(size=(h, w)))
    fy = np.fft.fftfreq(h)[:, None]
    fx = np.fft.fftfreq(w)[None, :]
    stain = np.real(np.fft.ifft2(blotch * np.exp(-(fx * 40.0) ** 2 - (fy * 40.0) ** 2)))
    stain = (stain - stain.min()) / (stain.max() - stain.min())
    paper *= (0.82 + 0.18 * stain)[..., None]
    img = Image.fromarray(paper.astype(np.uint8), "RGB").convert("RGBA")
    d = ImageDraw.Draw(img)
    fir = HVOYA + (255,)
    red = CARMINE + (255,)
    d.rectangle((26, 26, w - 26, h - 26), outline=fir, width=8)
    d.rectangle((44, 44, w - 44, h - 44), outline=fir, width=2)
    d.text((w / 2, 112), "КУКОЛЬНЫЙ ТЕАТР НА ГАСТРОЛЯХ", font=font("Roboto-Bold.ttf", 34), fill=fir, anchor="mm")
    d.line((90, 150, w - 90, 150), fill=fir, width=5)
    d.text((w / 2, 250), "ЩЕЛКУНЧИК", font=font("Roboto-Black.ttf", 112), fill=red, anchor="mm")
    d.text((w / 2, 345), "и Мышиный король", font=font("Roboto-Italic.ttf", 46), fill=fir, anchor="mm")
    d.line((90, 410, w - 90, 410), fill=red, width=4)
    d.text((w / 2, 500), "ҚАРАҒАНДЫ", font=font("Roboto-Black.ttf", 104), fill=fir, anchor="mm")
    d.text((w / 2, 600), "Дворец культуры горняков", font=font("Roboto-Bold.ttf", 44), fill=fir, anchor="mm")
    d.text((w / 2, 700), "31 декабря", font=font("Roboto-Black.ttf", 76), fill=red, anchor="mm")
    d.text((w / 2, 780), "начало — ровно в полночь", font=font("Roboto-Italic.ttf", 38), fill=fir, anchor="mm")
    d.line((90, 850, w - 90, 850), fill=fir, width=2)
    d.text((w / 2, 905), "мороз −35° · снег настоящий", font=font("Roboto-Regular.ttf", 32), fill=fir, anchor="mm")
    a = np.array(img)
    for cx, cy, r in ((0, 0, 90), (w, h, 120), (w, 0, 60)):
        yy, xx = np.mgrid[0:h, 0:w]
        edge = np.hypot(xx - cx, yy - cy) + rng.uniform(-14, 14, size=(h, w))
        a[..., 3] = np.where(edge < r, 0, a[..., 3])
    save(Image.fromarray(a, "RGBA"), "T_Tour")


def night_sky():
    w, h = 2048, 800
    top = np.array((14, 24, 58), dtype=np.float64)
    low = np.array((40, 86, 110), dtype=np.float64)
    t = np.linspace(0.0, 1.0, h)[:, None, None] ** 1.6
    sky = top + (low - top) * t
    sky = np.repeat(sky, w, axis=1)
    streaks = np.fft.fft2(rng.normal(size=(h, w)))
    fy = np.fft.fftfreq(h)[:, None]
    fx = np.fft.fftfreq(w)[None, :]
    brush = np.real(np.fft.ifft2(streaks * np.exp(-(fx * 240.0) ** 2 - (fy * 30.0) ** 2)))
    brush = (brush - brush.min()) / (brush.max() - brush.min())
    sky *= (0.8 + 0.4 * brush)[..., None]
    img = Image.fromarray(np.clip(sky, 0, 255).astype(np.uint8), "RGB").convert("RGBA")
    d = ImageDraw.Draw(img)
    for _ in range(420):
        x, y = rng.uniform(0, w), rng.uniform(0, h * 0.78) ** 1.0
        r = rng.choice((1.2, 1.6, 2.2, 3.0), p=(0.5, 0.3, 0.15, 0.05))
        glow = int(rng.uniform(150, 255))
        d.ellipse((x - r, y - r, x + r, y + r), fill=(glow, glow, int(glow * 0.86), 255))
    for _ in range(26):
        x, y = rng.uniform(40, w - 40), rng.uniform(20, h * 0.6)
        r = rng.uniform(7, 13)
        d.line((x - r, y, x + r, y), fill=IVORY + (255,), width=2)
        d.line((x, y - r, x, y + r), fill=IVORY + (255,), width=2)
        d.ellipse((x - 2.5, y - 2.5, x + 2.5, y + 2.5), fill=(255, 250, 235, 255))
    for base, lift, shade in ((h - 46, 110, (70, 96, 118)), (h - 10, 84, (128, 150, 168))):
        phase = rng.uniform(0, 6.28)
        pts = [(0, h)]
        for x in range(0, w + 16, 16):
            y = base - lift * (0.5 + 0.5 * math.sin(x / 190.0 + phase)) * (0.6 + 0.4 * math.sin(x / 67.0 + phase * 2))
            pts.append((x, y))
        pts.append((w, h))
        d.polygon(pts, fill=shade + (255,))
    save(img, "T_Sky")


def chalk(name, strokes, text=None):
    n = 512
    img = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    for pts in strokes:
        for _ in range(3):
            jittered = [(x + rng.uniform(-5, 5), y + rng.uniform(-5, 5)) for x, y in pts]
            d.line(jittered, fill=IVORY + (235,), width=20, joint="curve")
    if text:
        d.text((n / 2, 440), text, font=font("Roboto-Italic.ttf", 80), fill=IVORY + (235,), anchor="mm")
    save(wear(img.filter(ImageFilter.GaussianBlur(1.2)), 0.35, 0.35), name)


def gear():
    n = 1024
    c = n / 2
    img = Image.new("L", (n, n), 0)
    d = ImageDraw.Draw(img)
    d.ellipse((c - 350, c - 350, c + 350, c + 350), fill=255)
    for k in range(8):
        a = math.pi * k / 4
        ax, ay = math.cos(a), math.sin(a)
        px, py = -ay, ax
        tooth = [(c + ax * r + px * w, c + ay * r + py * w) for r, w in ((300, 105), (480, 72), (480, -72), (300, -105))]
        d.polygon(tooth, fill=255)
    d.ellipse((c - 150, c - 150, c + 150, c + 150), fill=0)
    alpha = img.resize((128, 128), Image.LANCZOS)
    icon = Image.new("RGBA", (128, 128), (255, 255, 255, 0))
    icon.putalpha(alpha)
    save(icon, "T_Gear")


if __name__ == "__main__":
    grain()
    clock()
    pencil("T_PencilMoon", [("ЛУНА № 3", 120), ("верх — сюда", 84), ("не красить!", 70)])
    pencil("T_PencilPalace", [("ДВОРЕЦ, лев. пол.", 96), ("распорки 3 шт.", 78), ("акт II — убрать", 70)], arrow_up=False)
    pencil("T_PencilKey", [("ГДЕ КЛЮЧ ОТ ЧАСОВ?", 84), ("— в Караганде!", 104)], arrow_up=False)
    mouse_king()
    stamp()
    tour_poster()
    night_sky()
    chalk("T_ChalkCross", [[(110, 110), (402, 402)], [(402, 110), (110, 402)]])
    chalk("T_ChalkArrow", [[(256, 440), (256, 80)], [(130, 210), (256, 80), (382, 210)]])
    gear()
