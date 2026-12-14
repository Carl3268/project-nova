# SPDX-License-Identifier: MIT
"""Build, test and package N.O.V.A. on Windows x64 with VS 2022."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
WIN = ROOT / 'windows'
CV_URL = 'https://github.com/opencv/opencv/releases/download/4.11.0/opencv-4.11.0-windows.exe'
CV_HASH = '7c9d1c0b70db1b1952cc815252fced9a07f51267563cf3eaa1674d734c49b8e4'
OV_HASH = 'ab7b52a8798a3e6c9dead7d15e1e569935936d4cd4fc976a398dfd11e0ee60b6'
GENERATOR = ['-G', 'Visual Studio 17 2022', '-A', 'x64']


def run(*args, **kwargs):
    subprocess.run(list(map(str, args)), check=True, cwd=ROOT, **kwargs)


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def verify(path, sha):
    if digest(path) != sha:
        raise RuntimeError(f"SHA-256 mismatch: {path}")


def download(work):
    cv = work / 'opencv.exe'
    with urllib.request.urlopen(CV_URL, timeout=120) as response, cv.open('wb') as out:
        shutil.copyfileobj(response, out)
    verify(cv, CV_HASH)
    run('7z', 'x', '-y', '-o' + str(work), cv, 'opencv/build/*', 'opencv/sources/3rdparty/zlib/*')
    run(sys.executable, '-m', 'pip', 'download', '--only-binary=:all:', '--no-deps',
        '--dest', work, 'openvino==2025.4.0')
    wheel = next(work.glob('openvino-2025.4.0-*-cp312-cp312-win_amd64.whl'))
    verify(wheel, OV_HASH)
    with zipfile.ZipFile(wheel) as package:
        package.extractall(work / 'ov')
    return work / 'opencv', work / 'ov'


def build(work, cv, ov, out):
    cv_bin = cv / 'build/x64/vc16/bin'
    ov_bin = ov / 'openvino/libs'
    build_dir = work / 'build'
    run('cmake', '-S', ROOT, '-B', build_dir, *GENERATOR,
        f'-DOpenCV_DIR={cv}/build/x64/vc16/lib', f'-DOpenVINO_DIR={ov}/openvino/cmake')
    run('cmake', '--build', build_dir, '--config', 'Release', '--parallel')
    test_env = dict(os.environ)
    test_env['PATH'] = os.pathsep.join([str(cv_bin), str(ov_bin), test_env['PATH']])
    run('ctest', '--test-dir', build_dir, '-C', 'Release', '--output-on-failure', env=test_env)
    version = (WIN / 'VERSION').read_text().strip()
    app = build_dir / 'Release' / 'phanloairac.exe'
    actual = subprocess.check_output([str(app), '--version'], env=test_env, text=True)
    if actual.strip() != f'N.O.V.A. {version} Final':
        raise RuntimeError('C++ executable and release version do not match')
    runtime = work / 'runtime'
    run('cmake', f'-DAPP={build_dir}/Release/phanloairac.exe',
        f'-DCV_DLL={cv_bin}/opencv_world4110.dll', f'-DCV_LICENSES={cv}/build/etc/licenses',
        f'-DOV_BIN={ov_bin}', f'-DOV_LICENSES={ov}/openvino-2025.4.0.dist-info/licenses',
        f'-DDEST={runtime}', '-P', WIN / 'dong-goi.cmake')
    payload = work / 'package'
    run(sys.executable, WIN / 'launcher/pack.py', runtime, payload)
    launcher = work / 'launcher'
    run('cmake', '-S', WIN / 'launcher', '-B', launcher, *GENERATOR,
        f'-DPAYLOAD={payload}', f'-DZLIB_SRC={cv}/sources/3rdparty/zlib')
    run('cmake', '--build', launcher, '--config', 'Release', '--parallel')
    exe = launcher / 'Release/NOVA.exe'
    run(sys.executable, WIN / 'launcher/verify.py', exe, payload, runtime)
    run(exe, '--self-test', timeout=120)
    out.mkdir(parents=True, exist_ok=True)
    with exe.open('rb') as src, (out / 'NOVA.exe').open('xb') as dest:
        shutil.copyfileobj(src, dest)
    checksum = digest(out / 'NOVA.exe')
    with (out / 'NOVA.exe.sha256').open('x', encoding='ascii', newline='\n') as f:
        f.write(checksum + '  NOVA.exe\n')
    print(out / 'NOVA.exe', checksum)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--download', action='store_true', help='Fetch and check OpenCV and OpenVINO')
    parser.add_argument('--opencv', type=Path, help='OpenCV 4.11 root with build/ and sources/')
    parser.add_argument('--openvino', type=Path, help='Extracted Windows x64 OpenVINO 2025.4.0 wheel')
    parser.add_argument('--out', type=Path, default=ROOT / 'dist')
    args = parser.parse_args()
    if args.download and (args.opencv or args.openvino):
        parser.error('Use --download or local SDK paths, not both')
    if not args.download and not (args.opencv and args.openvino):
        parser.error('Supply --opencv and --openvino or specify --download')
    if any((args.out / name).exists() for name in ('NOVA.exe', 'NOVA.exe.sha256')):
        parser.error('Choose a new --out directory to preserve previous builds')
    with tempfile.TemporaryDirectory(prefix='nova-') as temp:
        work = Path(temp)
        cv, ov = download(work) if args.download else (args.opencv.resolve(), args.openvino.resolve())
        build(work, cv, ov, args.out.resolve())
