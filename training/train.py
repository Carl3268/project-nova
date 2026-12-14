# SPDX-License-Identifier: MIT
"""Train the 8-way classifier offline using preprocessed Open Images JPEGs."""

import argparse
import csv
import tempfile
from pathlib import Path

import augment
import school
import numpy as np
import openvino as ov
from PIL import Image, ImageOps
from sklearn.linear_model import LogisticRegression

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
MODEL = ROOT / "model"
LABELS = [line.split()[1] for line in (MODEL / "labels.txt").read_text().splitlines()]


def examples(folder, temp):
    with (HERE / "openimages.csv").open(newline="") as f:
        rows = list(csv.DictReader(f))
    if len({r["image_id"] for r in rows}) != len(rows):
        raise ValueError("Overlapping source photos")
    if not (ROOT / "du-lieu/train").is_dir():
        raise FileNotFoundError("Missing du-lieu/train. Use the full GitHub checkout.")
    samples = [
        (p, p.parent.name, 3) for p in sorted((ROOT / "du-lieu/train").glob("*/*.jpg"))
    ]
    augment.rng.seed(170)
    for row in rows:
        if row["use"] != "augment":
            continue
        key = row["image_id"]
        background = Image.open(folder / (key + ".jpg")).convert("RGB")
        for label, n in [("nen_trong", 1), ("but", 4), ("giay", 3), ("vo", 2)]:
            (temp / label).mkdir(exist_ok=True)
            for j in range(n):
                img = (
                    ImageOps.fit(background, (448, 448))
                    if label == "nen_trong"
                    else augment.composite(background, label)
                )
                img.save(temp / label / f"{key}-{j}.jpg", quality=90)
    samples.extend((p, p.parent.name, 1) for p in sorted(temp.glob("*/*.jpg")))
    samples.extend(
        (folder / (r["image_id"] + ".jpg"), r["label"], 2)
        for r in rows
        if r["use"] == "train"
    )
    backgrounds = [folder / (r["image_id"] + ".jpg") for r in rows if r["use"] == "augment"]
    samples.extend(school.additional(folder, temp, backgrounds))
    return samples


def normalize(a):
    return a / np.maximum(np.linalg.norm(a, axis=-1, keepdims=True), 1e-6)


def extract(samples, temp):
    core = ov.Core()
    # Reassemble the packaged OpenVINO IR outside the source tree.
    xml = temp / "dinov2.xml"
    xml.write_bytes((MODEL / "dinov2.xml").read_bytes())
    with xml.with_suffix(".bin").open("wb") as out:
        for i in range(5):
            out.write((MODEL / f"dinov2.bin.0{i}").read_bytes())
    dino = core.compile_model(
        str(xml), "CPU", {"INFERENCE_PRECISION_HINT": "f32", "INFERENCE_NUM_THREADS": 6}
    )
    net = core.read_model(str(MODEL / "model_unquant.tflite"))
    pool = next(x for x in net.get_ordered_ops() if x.friendly_name == "67")
    mobile = core.compile_model(
        ov.Model([pool.output(0), net.output(0)], net.get_parameters()),
        "CPU",
        {"INFERENCE_PRECISION_HINT": "f32", "INFERENCE_NUM_THREADS": 3},
    )
    blocks = []
    for path, _, _ in samples:
        im = ImageOps.fit(
            Image.open(path).convert("RGB"),
            (224, 224),
            method=Image.Resampling.BILINEAR,
        )
        x = np.array(im, dtype="f")[None] / 255.0
        pooled = mobile([x * 2 - 1])[0][0].copy()
        rgb = (
            ((x - [0.485, 0.456, 0.406]) / [0.229, 0.224, 0.225])
            .astype("f")
            .transpose(0, 3, 1, 2)
        )
        y = dino([rgb])[0][0]
        blocks.append(
            [
                pooled,
                y[0].copy(),
                y[1:].mean(0),
                y[1:].reshape(16, 16, 384)[4:12, 4:12].mean((0, 1)),
            ]
        )
    return normalize(
        np.concatenate([normalize(np.stack(part)) for part in zip(*blocks)], axis=1)
    )


def fit(x, y, times):
    # Emphasize the center patch and retain the full image for paper edges.
    # Fold the scaling into the fitted head to keep the runtime unchanged.
    scale = np.repeat([0.7, 1.0, 1.0, 1.25], [1280, 384, 384, 384])
    target = np.repeat(y, times)
    weights = np.ones(len(target))
    weights[target == LABELS.index("vo")] = 2.5
    weights[target == LABELS.index("giay")] = 1.5
    clf = LogisticRegression(C=170, class_weight="balanced", max_iter=500, tol=1e-7)
    clf.fit(np.repeat(x * scale, times, axis=0), target, sample_weight=weights)
    head = np.c_[clf.intercept_, clf.coef_ * scale].astype("<f4")
    if head.shape != (8, 2433) or not np.isfinite(head).all():
        raise ValueError("Unexpected head")
    return head


def validate_sources(x, y, times, stems):
    """Each real photo in school.csv and its derived variants stay in one fold."""
    from sklearn.model_selection import StratifiedKFold

    photos = [r["image_id"] for r in school.sources() if r["use"] == "train"]
    # Originals always precede both edge-padded images and composites.
    original = np.array([stems.index(key) for key in photos])
    groups = np.array([name.split("-")[0] for name in stems])
    if not np.array_equal(groups[original], photos):
        raise ValueError("Missing original photos")
    prediction = np.full(len(original), -1)
    folds = StratifiedKFold(n_splits=4, shuffle=True, random_state=110)
    for _, indices in folds.split(original, y[original]):
        held = original[indices]
        mask = ~np.isin(groups, groups[held])
        head = fit(x[mask], y[mask], times[mask])
        logits = (x[held] @ head[:, 1:].T + head[:, 0]) * 1.6
        scores = np.exp(logits - logits.max(1, keepdims=True))
        scores /= scores.sum(1, keepdims=True)
        prediction[indices] = np.where(scores.max(1) >= 0.85, scores.argmax(1), -1)
    visible = [LABELS.index(k) for k in ("but", "giay", "vo", "sach")]
    for label in sorted(set(y[original])):
        actual = prediction[y[original] == label]
        accepted = np.isin(actual, visible)
        correct = actual == label if label in visible else ~accepted
        print(LABELS[label], int(correct.sum()), "/", len(actual),
              "wrong visible:", int((accepted & ~correct).sum()))


def train(folder, out, validate=False):
    with tempfile.TemporaryDirectory() as work:
        temp = Path(work)
        samples = examples(folder, temp)
        x = extract(samples, temp)
    # Increase the contribution of real notebooks relative to drawn notebooks.
    times = np.array([
        n * 3 if label == "vo" and (n >= 2 or path.parent.name == "padded") else n
        for path, label, n in samples
    ])
    y = np.array([LABELS.index(s[1]) for s in samples])
    head = fit(x, y, times)
    if validate:
        validate_sources(x, y, times, [p.stem for p, _, _ in samples])
    with out.open("xb") as f:
        f.write(head.tobytes())
    print(f"{len(samples)} examples, {sum(times)} weighted rows -> {out}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "folder",
        type=Path,
        help="Directory of 600px RGB JPEG inputs, named by image_id",
    )
    parser.add_argument("out", type=Path, help="New output file, e.g. school-new.bin")
    parser.add_argument("--validate", action="store_true", help="Four-fold photo validation")
    args = parser.parse_args()
    train(args.folder, args.out, args.validate)
