"""Builds the game folder from an installed AirXonix (Italian edition, Rondomedia / Microforum), without an installer.

Usage: python tools/build.py [--src AirXonix] [--out game]

The source is the folder of an installed copy (AirXonix.exe, program.exe 1.35g with PE time stamp 0x3afe8c82,
music\\*.mus). Left out: the uninstaller (unins000.*), the previous owner's settings (setup.bin: options dialog,
gameinf.bin: in-game options and keys) and the start-up log (initlog.txt); the game writes them again.
The port's own files (ddraw.dll, AirXonixRevived.ini) are copied by build.bat / tools/make_dist.ps1.
"""
import argparse
import hashlib
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE = 'program.exe'
LEFT_OUT = {'unins000.exe', 'unins000.dat', 'setup.bin', 'gameinf.bin', 'hscore.bin', 'initlog.txt'}
NEEDED = ['AirXonix.exe', 'program.exe', 'music/00.mus', 'music/29.mus']


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--src', type=Path, default=ROOT / 'AirXonix')
    ap.add_argument('--out', type=Path, default=ROOT / 'game')
    a = ap.parse_args()

    src, out = a.src.resolve(), a.out.resolve()
    for n in NEEDED:
        if not (src / n).is_file():
            sys.exit(f'{src}: {n} missing: not an installed AirXonix')
    data = (src / EXE).read_bytes()
    stamp = int.from_bytes(data[int.from_bytes(data[0x3c:0x40], 'little') + 8:][:4], 'little')
    if stamp != 0x3afe8c82:
        print(f'warning: {EXE} has time stamp {stamp:08x}, not 3afe8c82: the port will not patch it')
    print(f'{EXE}: MD5 {hashlib.md5(data).hexdigest()}')

    out.mkdir(parents=True, exist_ok=True)
    n = 0
    for f in sorted(src.rglob('*')):
        rel = f.relative_to(src)
        if f.is_dir() or rel.as_posix().lower() in LEFT_OUT:
            continue
        dst = out / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(f, dst)
        n += 1
    print(f'{n} files copied to {out}')


if __name__ == '__main__':
    main()
