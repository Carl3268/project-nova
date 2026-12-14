# SPDX-License-Identifier: MIT
"""Prepare additional single-object photos and classroom composites for N.O.V.A."""

import csv
import random
from pathlib import Path

import augment
import numpy as np
from PIL import Image, ImageDraw, ImageEnhance, ImageFilter, ImageOps

HERE = Path(__file__).resolve().parent


def sources():
    with (HERE / "school.csv").open(newline="") as f:
        rows = list(csv.DictReader(f))
    with (HERE / "openimages.csv").open(newline="") as f:
        earlier = list(csv.DictReader(f))
    all_ids = [r["image_id"] for r in earlier + rows]
    if len(set(all_ids)) != len(all_ids):
        raise ValueError("Overlapping source images")
    return rows


def photo(folder, row):
    """Square crop around the chosen object. All four coordinates are normalized."""
    image = Image.open(folder / (row["image_id"] + ".jpg")).convert("RGB")
    x, right, y, bottom = (float(row[k]) for k in ("xmin", "xmax", "ymin", "ymax"))
    w, h = image.size
    length = max((right - x) * w, (bottom - y) * h)
    side = round(min(w, h, length * 1.23))
    left = max(0, min(round((x + right) * w / 2 - side / 2), w - side))
    top = max(0, min(round((y + bottom) * h / 2 - side / 2), h - side))
    return image.crop((left, top, left + side, top + side))


def prepare(folder, root, split):
    for row in sources():
        if row["use"] != split:
            continue
        image = photo(folder, row)
        target = root / row["label"] / (row["image_id"] + ".jpg")
        target.parent.mkdir(exist_ok=True, parents=True)
        image.save(target, quality=94)
        yield target, row["label"], row["view"]


def lined_notebook(rng):
    """Open exercise book with ruled or grid pages and an exposed binding."""
    light = rng.randrange(180, 247)
    obj = Image.new("RGBA", (406, 296), (light, light, light - 2))
    d = ImageDraw.Draw(obj)
    spacing = rng.randint(9, 15)
    line = (light - 40, light - 24, light - 10)
    if rng.random() < 0.4:
        for x in range(6, 406, spacing):
            d.line((x, 3, x, 292), line)
    for y in range(19, 284, spacing):
        d.line((4, y, 401, y), line)
    for x in (28, 230):
        d.line((x, 0, x, 295), "#c89294")
    d.rectangle((0, 0, 405, 295), outline=augment.color(), width=3)
    d.line((203, 0, 203, 295), "#8e8c84", width=3)
    if rng.random() < 0.5:
        for y in range(5, 286, 14):
            d.rounded_rectangle((193, y, 213, y + 5), 2, "#bbbaba", "#343841")
    return obj


def classroom(background, obj, rng, pen):
    scene = ImageOps.fit(background, (448, 448))
    scene = scene.filter(ImageFilter.GaussianBlur(rng.uniform(0, 2.5)))
    length = rng.randint(177 if pen else 225, 409)
    obj.thumbnail((length, length), Image.Resampling.LANCZOS)
    angle = rng.uniform(-93, 93) if pen else rng.uniform(-23, 23)
    obj = obj.rotate(angle, Image.Resampling.BICUBIC, expand=True)
    point = tuple((448 - n) // 2 + rng.randint(-35, 35) for n in obj.size)
    scene.paste(obj, point, obj)
    scene = ImageEnhance.Brightness(scene).enhance(rng.uniform(0.65, 1.2))
    return scene.filter(ImageFilter.GaussianBlur(rng.uniform(0.2, 1.55)))


def additional(folder, temp, backgrounds):
    photos = list(prepare(folder, temp / "photos", "train"))
    samples = [(p, k, 2) for p, k, view in photos if view != "loose"]
    covers = [p for p, label, view in photos if label == "sach" and view == "cover"]
    rng = random.Random(1100)
    augment.rng.seed(1100)
    rng.shuffle(covers)
    for i, path in enumerate(backgrounds):
        bg = Image.open(path).convert("RGB")
        for j, label in enumerate(("sach", "sach", "vo", "vo", "but", "but")):
            if label == "sach":
                # Use only the printed cover, with a visible spine and page edge.
                source = covers[(2 * i + j) % len(covers)]
                cover = Image.open(source)
                obj = Image.new("RGBA", (266, 382), "#dedcd2")
                obj.paste(cover.resize((252, 369)), (5, 0))
                d = ImageDraw.Draw(obj)
                d.rectangle((0, 0, 7, 369), fill=augment.color(10, 130))
                d.line((8, 370, 256, 370), fill="#6e6c61", width=2)
            elif label == "vo":
                obj = lined_notebook(rng) if j == 2 else augment.page(True)
            else:
                obj = augment.pen()
            image = classroom(bg, obj, rng, label == "but")
            prefix = source.stem + "-" if label == "sach" else ""
            target = temp / "classroom" / label / f"{prefix}{i:02d}-{j}.jpg"
            target.parent.mkdir(exist_ok=True, parents=True)
            image.save(target, quality=90)
            samples.append((target, label, 1))
    # Match the aspect-preserving preprocessing of the original school photos.
    # The same transformation is applied to all three additional object groups.
    for row in sources():
        if row["use"] != "train" or row["label"] in ("nen_trong", "giay"):
            continue
        x, right, y, bottom = (float(row[k]) for k in ("xmin", "xmax", "ymin", "ymax"))
        im = Image.open(folder / (row["image_id"] + ".jpg")).convert("RGB")
        w, h = im.size
        l = max(0, round((x - 0.04) * w))
        t = max(0, round((y - 0.04) * h))
        r = min(w, round((right + 0.04) * w))
        b = min(h, round((bottom + 0.04) * h))
        im = ImageOps.contain(im.crop((l, t, r, b)), (224, 224), Image.Resampling.LANCZOS)
        pad_x, pad_y = 224 - im.width, 224 - im.height
        if max(pad_x, pad_y) < 24:
            continue
        pad = ((pad_y // 2, pad_y - pad_y // 2), (pad_x // 2, pad_x - pad_x // 2), (0, 0))
        padded = Image.fromarray(np.pad(np.asarray(im), pad, mode="edge"))
        target = temp / "padded" / (row["image_id"] + ".jpg")
        target.parent.mkdir(exist_ok=True)
        padded.save(target, quality=94)
        samples.append((target, row["label"], 1))
    samples.extend((p, k, 2) for p, k, view in photos if view == "loose")
    samples.extend(spreads(backgrounds, temp))
    return samples


def spread(rng, notebook):
    """Two pages, with a crease, either print columns or a writing surface."""
    if notebook:
        obj = lined_notebook(rng)
        if rng.random() < 0.7:
            d = ImageDraw.Draw(obj)
            # Sparse handwriting and short notes leave the ruling visible.
            for y in range(19, rng.randint(80, 274), 14):
                for offset in (32, 235):
                    if rng.random() < 0.3:
                        continue
                    points = [(offset + x, y + rng.randint(-6, 2)) for x in
                              range(0, rng.randint(48, 148), 3)]
                    d.line(points, fill=augment.color(10, 135), width=rng.randint(1, 2))
        if rng.random() < 0.75:
            pen = augment.pen()
            width = rng.randint(115, 225)
            pen.thumbnail((width, width), Image.Resampling.LANCZOS)
            pen = pen.rotate(rng.uniform(-80, 80), Image.Resampling.BICUBIC, expand=True)
            obj.alpha_composite(pen, (rng.randrange(22, 230), rng.randrange(12, 170)))
        return obj
    obj = Image.new("RGBA", (418, 288))
    d = ImageDraw.Draw(obj)
    d.rounded_rectangle((0, 8, 417, 287), 5, fill=augment.color(10, 120))
    shade = rng.randrange(165, 249)
    music = rng.random() < 0.25
    for offset in (5, 210):
        d.rectangle((offset, 3, offset + 202, 278),
                    fill=(shade, shade - 4, shade - rng.randrange(7, 31)))
        for j in range(4):
            x = offset + 201 - j if offset == 5 else offset + j
            d.line((x, 4, x, 277), fill=(shade - 35, shade - 38, shade - 45))
        ink = augment.color(18, 83)
        if music:
            for y in range(22, 242, 35):
                for k in range(5):
                    d.line((offset + 14, y + 3*k, offset + 189, y + 3*k), ink)
                for x in range(offset + 16, offset + 183, 11):
                    v = rng.randint(y, y + 14)
                    d.ellipse((x, v, x + 4, v + 3), ink)
                    d.line((x + 4, v, x + 4, v - 8), ink)
        else:
            for y in range(23, 255, rng.randint(5, 8)):
                x = offset + 17
                while x < offset + 176:
                    end = x + rng.randint(6, 16)
                    d.line((x, y, end, y), ink, width=rng.randint(1, 2))
                    x = end + 3
    return obj


def spreads(backgrounds, temp):
    rng = random.Random(1101)
    augment.rng.seed(1101)
    for i, path in enumerate(backgrounds):
        bg = Image.open(path).convert("RGB")
        for j, label in enumerate(("sach", "vo", "vo")):
            obj = spread(rng, label == "vo")
            if j == 2:
                image = obj.convert("RGB").filter(ImageFilter.GaussianBlur(0.6))
            else:
                image = classroom(bg, obj, rng, False)
            target = temp / "spreads" / label / f"{i:02d}-{j}.jpg"
            target.parent.mkdir(exist_ok=True, parents=True)
            image.save(target, quality=90)
            yield target, label, 1
