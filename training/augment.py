# SPDX-License-Identifier: MIT
"""Create training-only variants on separate background photos. Never use evaluation photos here."""

import random

from PIL import Image, ImageDraw, ImageEnhance, ImageFilter, ImageOps

rng = random.Random(170)


def color(low=20, high=210):
    return tuple(rng.randint(low, high) for _ in range(3))


def pen():
    w = rng.randint(14, 34)
    im = Image.new("RGBA", (385, w + 12))
    d = ImageDraw.Draw(im)
    c = rng.choice(
        [
            color(0, 115),
            color(),
            (186, 182, 169),
            (235, 237, 239),
            (30, 34, 48),
            (36, 80, 160),
        ]
    )
    d.rounded_rectangle((35, 7, 365, w + 7), radius=3, fill=c, outline=color(25, 92))
    d.polygon(
        [(3, w // 2 + 7), (39, 7), (39, w + 7)],
        fill=rng.choice([c, (150, 150, 145)]),
        outline="#343436",
    )
    d.line((0, 7 + w // 2, 8, 7 + w // 2), fill="#232221", width=3)
    d.rectangle((365, 10, 381, w + 4), fill=color(75, 195))
    if rng.random() < 0.65:
        d.rounded_rectangle(
            (223, 4, 368, w + 10), 5, fill=rng.choice([c, color()]), outline="#333333"
        )
        d.line((247, 2, 353, 2, 358, 7), fill=color(105, 225), width=4)
    else:
        d.rectangle((71, 6, 83, w + 8), fill=color(65, 205))
    d.line((40, 11, 351, 11), fill=tuple(min(255, u + 55) for u in c), width=2)
    return im


def page(book):
    w = rng.randint(238, 308)
    h = 380
    c = rng.randint(158, 251)
    paper = (c + rng.randint(-6, 4), c, c + rng.randint(-10, 4))
    im = Image.new("RGBA", (w, h))
    d = ImageDraw.Draw(im)
    if book:
        d.rounded_rectangle(
            (9, 6, w - 1, h - 1), 8, fill="#dcdbd4", outline="#505055", width=3
        )
        d.rounded_rectangle(
            (6, 0, w - 4, h - 9), 6, fill=color(), outline="#363636", width=2
        )
        d.line((26, 2, 26, h - 10), fill="#424347", width=2)
        if rng.random() < 0.75:
            y = rng.randint(24, 89)
            d.rectangle(
                (w // 2 - 50, y, w // 2 + 68, y + 63),
                fill=paper,
                outline="#383838",
                width=2,
            )
            for j in range(4):
                d.line(
                    (w // 2 - 41, y + 12 * j + 13, w // 2 + 61, y + 12 * j + 13),
                    fill="#8a8993",
                )
        if rng.random() < 0.52:
            for y in range(8, h - 14, 12):
                d.ellipse((12, y - 2, 21, y + 6), fill="#202120")
                d.rounded_rectangle(
                    (0, y, 16, y + 4), 2, fill="#959591", outline="#2f3030"
                )
    else:
        d.rectangle(
            (0, 0, w - 1, h - 1), fill=paper, outline=tuple(u - 26 for u in paper)
        )
        if rng.random() < 0.52:
            for j in range(24, rng.randint(50, h - 25), rng.randint(8, 14)):
                pos = 20
                for word in range(rng.randint(4, 10)):
                    if pos >= w - 46:
                        break
                    length = rng.randint(12, 32)
                    d.line(
                        (pos, j, pos + length, j),
                        fill=color(44, 135),
                        width=rng.randint(1, 3),
                    )
                    pos += length + 6
    return im


def composite(bg, kind):
    a = ImageOps.fit(bg, (448, 448)).filter(ImageFilter.GaussianBlur(rng.uniform(0, 3)))
    obj = pen() if kind == "but" else page(kind == "vo")
    length = rng.randint(133 if kind == "but" else 157, 400)
    obj.thumbnail((length, length), Image.Resampling.LANCZOS)
    degree = (
        rng.choice([rng.randint(-30, 30), rng.randint(50, 130)])
        if kind == "but"
        else rng.randrange(-32, 33)
    )
    obj = obj.rotate(degree, Image.Resampling.BICUBIC, expand=True)
    x = (448 - obj.width) // 2 + rng.randint(-52, 52)
    y = (448 - obj.height) // 2 + rng.randint(-46, 46)
    a.paste(obj, (x, y), obj)
    a = ImageEnhance.Brightness(a).enhance(rng.uniform(0.68, 1.25))
    return a.filter(ImageFilter.GaussianBlur(rng.uniform(0.2, 1.7)))
