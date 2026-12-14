# SPDX-License-Identifier: MIT
"""Check the PE resources against the actual source and the Windows runtime."""
import argparse
from pathlib import Path
import re
import struct
import zlib
from pack import collect


def check(ok, message):
    if not ok:
        raise ValueError(message)


def resources(data):
    def u16(i):
        return struct.unpack_from('<H', data, i)[0]

    def u32(i):
        return struct.unpack_from('<I', data, i)[0]

    pe = u32(60)
    check(data[pe:pe+4] == b'PE\0\0' and u16(pe+4) == 0x8664 and u16(pe+24) == 0x20b, 'Expected AMD64 PE')
    sections = pe + 24 + u16(pe+20)

    def offset(rva):
        for s in range(sections, sections + 40 * u16(pe+6), 40):
            if u32(s+12) <= rva < u32(s+12) + u32(s+8):
                return rva - u32(s+12) + u32(s+20)
        raise ValueError('Invalid resource section')

    base = offset(u32(pe+24+112+16))

    def read(kind, resource_id):
        table = base
        for key in (kind, resource_id, None):
            count = u16(table+12) + u16(table+14)
            entries = {u32(i): u32(i+4) for i in range(table+16, table+16+8*count, 8)}
            if key is None:
                key = next(iter(entries))
            table = base + (entries[key] & 0x7fffffff)
        pos = offset(u32(table))
        return data[pos:pos+u32(table+4)]
    return read


def verify(exe, package, runtime):
    resource = resources(exe.read_bytes())
    check(b'asInvoker' in resource(24, 1), 'Manifest')
    version = (Path(__file__).resolve().parents[1] / "VERSION").read_text().strip()
    check(f'version="{version}.0"'.encode() in resource(24, 1), 'Manifest version')
    check((version + ' Final').encode('utf-16le') in resource(16, 1), 'Product version')
    caption = version.rsplit('.', 1)[0] + ' Final'
    for name in ('Mở nhật ký', 'Chọn ảnh', 'Mở webcam', caption):
        check(name.encode('utf-16le') in resource(5, 100), 'Missing Unicode dialog control')
    payload = resource(10, 10)
    check(payload == (package / 'payload.bin').read_bytes(), 'Embedded data mismatch')
    files = collect(runtime)
    check(not any(n.startswith(('du-lieu/train/', 'model/tfjs/')) or n == 'PhanLoaiRac.tm'
                  for n in files), 'Training assets in the runtime package')
    check(sum(n.startswith('du-lieu/test') and n.endswith('.jpg') for n in files) == 161,
          'Missing evaluation files')
    cursor = 0
    for row in (package / 'files.inc').read_text(encoding='ascii').splitlines():
        match = re.fullmatch(r'    \{ L"([^"]+)", (\d+), (\d+), (\d+), (true|false) \},', row)
        check(match, 'Malformed index')
        name, start, size, length, flag = match.groups()
        path, run = files.pop(name)
        check((flag == 'true') == run and cursor == int(start), name)
        raw = zlib.decompress(payload[cursor:cursor+int(size)])
        check(len(raw) == int(length) and raw == path.read_bytes(), name)
        cursor += int(size)
    check(not files and cursor == len(payload), 'Incomplete package')
    print('Verified payload, manifest, dialog and source files')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('exe', 'package', 'runtime'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    verify(args.exe, args.package, args.runtime)
