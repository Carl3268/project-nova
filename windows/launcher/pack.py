# SPDX-License-Identifier: MIT
"""Build the Win32 RCDATA payload. No git checkout, network or pip packages needed."""
import argparse
import csv
from pathlib import Path
import re
import zlib

ROOT = Path(__file__).resolve().parents[2]
DLLS = ("opencv_world4110", "openvino", "openvino_intel_cpu_plugin",
        "openvino_tensorflow_lite_frontend", "openvino_ir_frontend", "tbb12", "tbbbind_2_5")
TEMPLATE = ("NOVA.txt", ".vscode/tasks.json", ".vscode/extensions.json")


def collect(runtime):
    # Only explicitly selected code, resources and attributed samples. Never scan
    # the user's Pictures, session exports, old installers or build directories.
    files = {}

    def add(name, base=ROOT, src=None, run=False):
        src = src or name
        for path in (src, name):
            if (not re.fullmatch(r'[a-zA-Z0-9_+./-]+', path)
                    or any(x in ('', '.', '..') for x in path.split('/'))):
                raise ValueError(f"Unsafe path: {path}")
        source = base / src
        if not source.resolve().is_relative_to(base.resolve()) or not source.is_file():
            raise FileNotFoundError(source)
        if name in files:
            raise ValueError(f"Duplicate path: {name}")
        files[name] = (source, run)

    for name in ('LICENSE', 'NOTICE.md', 'README.md', 'CMakeLists.txt', '.gitignore',
                 'PhanLoaiRac.tm', 'windows.cmd', 'Tai-NOVA.cmd', 'du-lieu/nguon.csv',
                 'windows/VERSION', 'engine/CMakeLists.txt',
                 'windows/launcher/CMakeLists.txt', 'windows/launcher/app.rc',
                 'windows/launcher/app.manifest', 'windows/build.py',
                 'model/tfjs/metadata.json', 'model/tfjs/model.json', 'model/tfjs/weights.bin'):
        add(name)
    for pattern in ['src/*.cpp', 'src/*.hpp', 'engine/*.cpp', 'engine/*.hpp',
                    'tests/*.cpp', 'tests/*.cmake', 'windows/launcher/*.cpp',
                    'windows/launcher/*.py', 'windows/*.cmake', 'licenses/*.txt',
                    'training/*.py', 'training/*.csv', 'training/*.md']:
        for path in ROOT.glob(pattern):
            add(path.relative_to(ROOT).as_posix())
    for name in ('HUONG-DAN.md', 'NHAT-KY.md', 'DONG-GOI.md', 'giao-dien.png',
                 'so-sanh.csv', 'validation-1.3.csv'):
        add('docs/' + name)
    for name in TEMPLATE:
        add(name, src='windows/template/' + name)
        add('windows/template/' + name)
    for name in ('Chay.cmd', 'BAT-DAU.txt'):
        add(name, src='windows/' + name)
        add('windows/' + name)
    for name in ('bins.txt', 'labels.txt', 'demo.txt', 'model_unquant.tflite',
                 'school.bin', 'dinov2.xml', *(f'dinov2.bin.0{i}' for i in range(5))):
        add('model/' + name, run=True)
    with (ROOT / 'du-lieu/nguon.csv').open(encoding='utf-8-sig', newline='') as data:
        for row in csv.DictReader(data):
            path = row['file']
            if not re.fullmatch(r'(train|test|test-moi|test-la)/[\w-]+/[\w.-]+\.jpg', path):
                raise ValueError(f"Unexpected sample: {path}")
            add('du-lieu/' + path, run=not path.startswith('train/'))
    for line in (ROOT / 'model/demo.txt').read_text(encoding='utf-8').splitlines():
        if not line.startswith('../') or not files[line[3:]][1]:
            raise ValueError(f"Demo missing runtime input: {line}")
    for name in ('phanloairac.exe', *(lib + '.dll' for lib in DLLS)):
        add('bin/' + name, runtime, run=True)
    for lib in ('OpenCV', 'OpenVINO'):
        base = runtime / 'licenses' / lib
        if not (base / 'LICENSE').is_file():
            raise FileNotFoundError(base / 'LICENSE')
        for path in base.rglob('*'):
            if path.is_file():
                add(path.relative_to(runtime).as_posix(), runtime)
    return files


def pack(runtime, out):
    files = collect(runtime)
    out.mkdir(parents=True, exist_ok=True)
    records = []
    with (out / 'payload.bin').open('wb') as payload:
        for name, (file, run) in sorted(files.items()):
            data = file.read_bytes()
            block = zlib.compress(data, 6)
            if payload.tell() + len(block) >= 2**31 or len(data) >= 2**31:
                raise ValueError("Bundle exceeds supported resource size")
            records.append(f'    {{ L"{name}", {payload.tell()}, {len(block)}, '
                           f'{len(data)}, {str(run).lower()} }},')
            payload.write(block)
    (out / 'files.inc').write_text('\n'.join(records) + '\n', encoding='ascii')
    print(f"Packed {len(files)} files, {sum(run for _, run in files.values())} at runtime")


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('runtime', type=Path, help='Folder containing bin/ and licenses/')
    parser.add_argument('out', type=Path, help='Output for payload.bin and files.inc')
    args = parser.parse_args()
    pack(args.runtime.resolve(), args.out.resolve())
