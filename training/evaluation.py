# SPDX-License-Identifier: MIT
"""Create local evaluation folders from the separate Open Images sources."""

import argparse
import csv
import random
import shutil
from pathlib import Path

import school

from PIL import Image, ImageDraw, ImageFilter, ImageOps


def insert(a, b, degree, length, ox, oy):
    b.thumbnail((length, length), Image.Resampling.LANCZOS)
    b = b.rotate(degree, Image.Resampling.BICUBIC, expand=True)
    orig = tuple(int(x + o - w / 2) for x, o, w in zip([224, 224], [ox, oy], b.size))
    a.paste(b, orig, b)


def create(i, rng):
    if i == 0:
        obj = Image.new("RGBA", (400, 40))
        d = ImageDraw.Draw(obj)
        color = rng.choice(
            ["#222222", "#282949", "#6e5b58", "#134388", "#328Ab4", "#365274"]
        )
        d.rounded_rectangle(
            (24, 6, 391, 34), radius=9, fill=color, outline="#191B21", width=2
        )
        d.polygon([(3, 20), (28, 6), (28, 34)], fill="#b6adaa", outline="#282321")
        d.rectangle((140, 6, 150, 34), fill="#bcbabb")
        d.rectangle((314, 4, 326, 35), fill="#bcbabb")
        d.line((32, 13, 383, 13), fill=(230, 228, 222, 115), width=2)
        d.rounded_rectangle((260, 1, 367, 7), 3, fill="#99989c", outline="#44464f")
    elif i == 1:
        obj = Image.new(
            "RGBA",
            (280, 395),
            (rng.randint(200, 255), rng.randint(205, 255), rng.randint(209, 255), 255),
        )
        d = ImageDraw.Draw(obj)
        if rng.random() < 0.5:
            for y in range(40, rng.randint(120, 360), 10):
                for x in range(23, rng.randint(160, 245), 23):
                    d.line((x, y, x + rng.randint(9, 20), y), fill="#777878", width=3)
    else:
        obj = Image.new("RGBA", (295, 386))
        d = ImageDraw.Draw(obj)
        d.rounded_rectangle(
            (15, 1, 294, 385), 10, fill="#dddedd", outline="#454649", width=4
        )
        d.rounded_rectangle(
            (12, 0, 290, 376),
            9,
            fill=rng.choice(["#aa3444", "#343854", "#75878d", "#5897ac"]),
            outline="#191919",
            width=3,
        )
        d.rectangle((105, 42, 225, 110), fill="#e7e5db", outline="#333387", width=3)
        for y in range(56, 110, 16):
            d.line((115, y, 212, y), fill="#aaa89c", width=1)
        for y in range(12, 370, 16):
            d.ellipse((23, y - 3, 32, y + 6), fill="#141518")
            d.rounded_rectangle((1, y, 30, y + 4), 2, fill="#c8c9c9", outline="#333338")
    return obj


def prepare(folder, root):
    with Path(__file__).with_name("openimages.csv").open(newline="") as f:
        rows = list(csv.DictReader(f))
    root.mkdir()
    for _ in school.prepare(folder, root / "school", "holdout"):
        pass
    p = root / "stress"
    for k in ["but", "giay", "vo", "nen_trong"]:
        (p / k).mkdir(parents=True)
    bg = []
    for r in rows:
        path = folder / (r["image_id"] + ".jpg")
        if r["use"] == "stress":
            bg.append(path)
        if r["use"] == "holdout":
            target = (
                root / "holdout" / ("nen_trong" if r["label"] == "room" else r["label"])
            )
            target.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(path, target / path.name)
    rng = random.Random(128)
    for i, f in enumerate(bg):
        a = ImageOps.fit(Image.open(f), (448, 448)).filter(
            ImageFilter.GaussianBlur(1.3)
        )
        a.save(p / "nen_trong" / f"{i}.jpg", quality=90)
        for j, k in enumerate(["but", "giay", "vo"]):
            obj = create(j, rng)
            for m, n in enumerate([0.37, 0.58, 0.80]):
                im = a.copy()
                insert(
                    im,
                    obj.copy(),
                    rng.randrange(0, 165) if j == 0 else rng.randrange(-30, 30),
                    round(n * 448),
                    rng.randint(-23, 23),
                    rng.randint(-25, 25),
                )
                im = im.filter(ImageFilter.GaussianBlur(0.9))
                im.save(p / k / f"{i}-{m}.jpg", quality=90)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "folder", type=Path, help="Directory of preprocessed 600px JPEGs"
    )
    parser.add_argument("out", type=Path, help="A new directory for --eval")
    args = parser.parse_args()
    prepare(args.folder, args.out)
