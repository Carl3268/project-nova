# SPDX-License-Identifier: MIT
"""Exercise book covers for augmentation. No webcam files or personal text."""

import argparse
import csv
import random
import tempfile
from pathlib import Path

import numpy as np
import train
from PIL import Image, ImageDraw, ImageEnhance, ImageFilter, ImageFont, ImageOps
from sklearn.svm import LinearSVC


def cover(rng, variant):
    color = rng.choice(
        [
            "#233a82",
            "#1b2e58",
            "#356da5",
            "#372f76",
            "#653d6e",
            "#327067",
            "#903644",
            "#185297",
            "#26538b",
        ]
    )
    obj = Image.new("RGBA", (270, 380), color)
    draw = ImageDraw.Draw(obj)
    light = rng.randint(176, 248)
    white = (light, light, light - 3)
    ink = "#585768"
    bright = rng.choice(["#db622f", "#36b8bc", "#8397c8", "#e7b748"])
    # Printed graphics or plain back, with a contrast band and a label.
    if variant % 3 != 0:
        for i in range(rng.randint(4, 13)):
            x, y = rng.randint(27, 231), rng.randint(52, 205)
            size = rng.randrange(8, 51)
            draw.ellipse(
                (x - size, y - size, x + size, y + size),
                fill=rng.choice([bright, "#71a9ac", "#7f97c0", "#537087", color]),
            )
        draw.text(
            (135, 25),
            rng.choice(["STUDY", "NOTEBOOK", "SCHOOL", "NOTES"]),
            font=ImageFont.load_default(size=rng.randrange(10, 24)),
            fill=white,
            anchor="mm",
        )
    y = rng.randint(211, 304)
    slope = rng.choice([-1, 1]) * rng.randint(20, 90)
    for dy, c in [(-10, bright), (0, white)]:
        draw.polygon([(0, y + dy), (270, y + dy + slope), (270, 380), (0, 380)], fill=c)
    x = 25 if slope > 0 else 125
    if variant % 3 == 0:
        for row in range(5):
            draw.line(
                (x, 324 + row * 6, x + rng.randint(66, 112), 324 + row * 6),
                ink,
                width=2,
            )
    else:
        for row in range(4):
            draw.line((x, 301 + row * 17, x + 102, 301 + row * 17), ink)
        draw.polygon([(244, 335), (229, 313), (212, 335)], outline=ink, width=3)
    draw.line((6, 0, 6, 379), ink, width=2)
    return obj


def graphic_cover(rng, variant):
    color = rng.choice(
        [
            "#17356a",
            "#102756",
            "#193555",
            "#262651",
            "#1e3878",
            "#1b4372",
            "#0b3b5c",
            "#1b346a",
            "#133569",
            "#153365",
        ]
    )
    obj = Image.new("RGBA", (270, 380), color)
    d = ImageDraw.Draw(obj)
    light = rng.randint(176, 243)
    white = (light, light, light - 3)
    ink = "#424253"
    bright = rng.choice(["#c94236", "#b14c36", "#be5e47", "#9a453f"])
    # Decorative graphic and lettering on the front, plain back.
    if variant % 3:
        for i in range(rng.randint(1, 4)):
            x, y = rng.randint(115, 160), rng.randint(109, 146)
            for j in range(5):
                size = rng.randrange(14, 100)
                shade = rng.choice(
                    ["#33679b", "#2b7399", "#699daa", "#637d93", "#2d5c7c"]
                )
                d.polygon(
                    [
                        (x - 42, y + 42),
                        (x - size, y - size),
                        (x + 40, y - 40),
                        (x + size, y + size),
                    ],
                    fill=shade,
                )
        for s, c in [(48, "#aecac4"), (45, "#779a9f"), (38, "#556e92")]:
            d.ellipse((x - s, y - s, x + s, y + s), fill=c)
        for i in range(37):
            u, v = x + rng.randint(-34, 34), y + rng.randint(-30, 30)
            r = rng.randrange(4, 12)
            d.ellipse(
                (u - r, v - r, u + r, v + r),
                fill=rng.choice(
                    [bright, ink, "#668799", "#93af71", "#958f7e", "#323147"]
                ),
            )
        d.text(
            (135, 28),
            rng.choice(["EXERCISE BOOK", "SCHOOL NOTEBOOK", "STUDENT NOTES"]),
            font=ImageFont.load_default(size=rng.randrange(9, 16)),
            fill=white,
            anchor="mm",
        )
    y = rng.randint(212, 258)
    side = 1 if variant % 3 else -1
    drop = rng.randint(53, 97)
    for dy, c in [(-7, "#3674ad"), (0, white)]:
        d.polygon(
            [
                (0, y + dy + drop * (side > 0)),
                (270, y + dy + drop * (side < 0)),
                (270, 380),
                (0, 380),
            ],
            fill=c,
        )

    def quad(points):
        return [(x if side > 0 else 270 - x, y) for x, y in points]

    d.polygon(
        quad(
            [
                (178, y + drop // 3 - 10),
                (270, y - 15),
                (270, y),
                (194, y + drop // 3 - 4),
            ]
        ),
        fill=bright,
    )
    d.polygon(quad([(194, 327), (215, 285), (235, 327)]), outline=ink, width=4)
    d.line(quad([(190, 335), (238, 335)]), ink, width=2)
    for row in range(4):
        if side < 0:
            d.line(
                quad([(30, 320 + row * 9), (rng.randint(104, 155), 320 + row * 9)]),
                ink,
                width=3,
            )
        else:
            d.line([(26, 306 + row * 17), (143, 306 + row * 17)], ink)
    return obj


def examples(backgrounds, temp, graphic):
    rng = random.Random(1111 if graphic else 1110)
    root = temp / ("graphic" if graphic else "plain")
    root.mkdir()
    for i, path in enumerate(backgrounds):
        bg = ImageOps.fit(Image.open(path).convert("RGB"), (448, 448))
        for j in range(6):
            blur = (0.3, 1.8) if graphic else (0.5, 2)
            scene = bg.filter(ImageFilter.GaussianBlur(rng.uniform(*blur)))
            obj = graphic_cover(rng, j) if graphic else cover(rng, j)
            height = rng.randrange(265, 369) if graphic else rng.randrange(252, 392)
            ratio = rng.uniform(0.64, 0.734) if graphic else rng.uniform(0.62, 0.78)
            obj = obj.resize((round(height * ratio), height))
            tilt, offset = (12, 18) if graphic else (14, 28)
            angle = rng.uniform(-tilt, tilt) + (rng.choice([-90, 90]) if j >= 4 else 0)
            obj = obj.rotate(angle, Image.Resampling.BICUBIC, expand=True)
            p = tuple((448 - n) // 2 + rng.randint(-offset, offset) for n in obj.size)
            scene.paste(obj, p, obj)
            contrast = (0.59, 1.03) if graphic else (0.62, 1.1)
            bright = (0.75, 1.12) if graphic else (0.68, 1.17)
            scene = ImageEnhance.Contrast(scene).enhance(rng.uniform(*contrast))
            scene = ImageEnhance.Brightness(scene).enhance(rng.uniform(*bright))
            target = root / f"cover-{i:02d}-{j}.jpg"
            sigma = rng.uniform(0.3, 1.7) if graphic else rng.uniform(0.2, 1.8)
            scene.filter(ImageFilter.GaussianBlur(sigma)).save(
                target, quality=88 if graphic else 90
            )
            yield target, "vo", 1


def fit(folder, out):
    with (train.HERE / "openimages.csv").open(newline="") as f:
        backgrounds = [
            folder / (r["image_id"] + ".jpg")
            for r in csv.DictReader(f)
            if r["use"] == "augment"
        ]
    with tempfile.TemporaryDirectory() as work:
        temp = Path(work)
        negatives = [
            s for s in train.examples(folder, temp) if s[1] in ("giay", "sach")
        ]
        positives = list(examples(backgrounds, temp, False)) + list(
            examples(backgrounds, temp, True)
        )
        x = train.extract(negatives + positives, temp)
    y = np.r_[np.zeros(len(negatives)), np.ones(len(positives))]
    scale = np.repeat([0.7, 0.6, 0.6, 1.3], [1280, 384, 384, 384])
    model = LinearSVC(
        C=10,
        class_weight="balanced",
        dual=True,
        tol=1e-6,
        random_state=111,
        max_iter=10000,
    ).fit(x * scale, y)
    weights = np.r_[model.intercept_, model.coef_[0] * scale].astype("<f4")
    if len(weights) != 2433 or not np.isfinite(weights).all():
        raise ValueError("Invalid cover weights")
    with out.open("xb") as f:
        f.write(weights.tobytes())
    print(f"{len(positives)} covers, {len(negatives)} sheets and books -> {out}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    fit(args.folder, args.out)
