#!/usr/bin/env python3
"""Run the emulator through the scripts in test/ui and save screenshots.

  ui-shots.py run <emulator binary> <output dir> [script name ...]
  ui-shots.py compare <old dir> <new dir>

Runs on Linux, with no display needed. See "UI screenshots" in the README.
"""
import os
import pathlib
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from concurrent.futures import ThreadPoolExecutor

ROOT = pathlib.Path(__file__).resolve().parent.parent
TIMEOUT_S = 90

# Fixed settings, so that two runs of the same build look the same.
# Autoscan is off, otherwise the emulator starts by scanning for channels.
SETTINGS = """[settings]
file_version=1
[autoscan]
status=2
[wifi]
clientid=00000000000000
"""


def bmp_to_png(src, dst):
    data = src.read_bytes()
    offset, = struct.unpack_from('<I', data, 10)
    width, height, _, bpp = struct.unpack_from('<iiHH', data, 18)
    size = bpp // 8
    stride = (width * size + 3) & ~3
    rows = bytearray()
    for y in range(abs(height)):
        line = y if height < 0 else height - 1 - y
        row = data[offset + line * stride:][:width * size]
        rgb = bytearray(width * 3)
        rgb[0::3], rgb[1::3], rgb[2::3] = row[2::size], row[1::size], row[0::size]
        rows += b'\0' + rgb

    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))

    header = struct.pack('>IIBBBBB', width, abs(height), 8, 2, 0, 0, 0)
    dst.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header) +
                    chunk(b'IDAT', zlib.compress(bytes(rows), 6)) + chunk(b'IEND', b''))


def pixels(path):
    data = path.read_bytes()
    pos, idat, size = 8, b'', None
    while pos < len(data):
        length, = struct.unpack_from('>I', data, pos)
        kind, body = data[pos + 4:pos + 8], data[pos + 8:pos + 8 + length]
        if kind == b'IHDR':
            size = struct.unpack_from('>II', body)
        elif kind == b'IDAT':
            idat += body
        pos += length + 12
    return size, zlib.decompress(idat)


def run_script(binary, script, out):
    expected = [l.split()[1] for l in script.read_text().splitlines() if l.startswith(('shot ', 'snap '))]
    with tempfile.TemporaryDirectory() as tmp:
        tmp = pathlib.Path(tmp)
        (tmp / 'setting.ini').write_text(SETTINGS)
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', HDZ_EMU_SCRIPT=str(script))
        with open(tmp / 'log.txt', 'wb') as log:
            try:
                code = subprocess.run([str(binary)], cwd=tmp, env=env, stdout=log,
                                      stderr=log, timeout=TIMEOUT_S).returncode
            except subprocess.TimeoutExpired:
                code = 'timeout'
        dest = out / script.stem
        dest.mkdir(parents=True, exist_ok=True)
        shutil.copy(tmp / 'log.txt', dest / 'log.txt')
        missing = []
        for name in expected:
            bmp = tmp / (name + '.bmp')
            if bmp.exists():
                bmp_to_png(bmp, dest / (name + '.png'))
            else:
                missing.append(name)
    ok = code == 0 and not missing
    print(f'{"ok  " if ok else "FAIL"} {script.stem}: {len(expected) - len(missing)}/{len(expected)} shots, exit {code}',
          flush=True)
    return ok


def run(binary, out, names):
    scripts = sorted((ROOT / 'test/ui').glob('*.txt'))
    if names:
        scripts = [s for s in scripts if s.stem in names]
    if not scripts:
        sys.exit('no matching scripts')
    binary, out = pathlib.Path(binary).resolve(), pathlib.Path(out).resolve()
    with ThreadPoolExecutor(max_workers=6) as pool:
        return all(list(pool.map(lambda s: run_script(binary, s, out), scripts)))


def compare(old, new):
    old, new = pathlib.Path(old), pathlib.Path(new)
    names = sorted({p.relative_to(d) for d in (old, new) for p in d.rglob('*.png')})
    same = 0
    for name in names:
        if not (old / name).exists() or not (new / name).exists():
            print(f'{"added  " if (new / name).exists() else "removed"} {name}')
        elif pixels(old / name) != pixels(new / name):
            print(f'changed {name}')
        else:
            same += 1
    print(f'{same} of {len(names)} identical')
    return bool(names) and same == len(names)


if __name__ == '__main__':
    args = sys.argv[1:]
    if len(args) >= 3 and args[0] == 'run':
        sys.exit(0 if run(args[1], args[2], args[3:]) else 1)
    if len(args) == 3 and args[0] == 'compare':
        sys.exit(0 if compare(args[1], args[2]) else 1)
    sys.exit(__doc__)
