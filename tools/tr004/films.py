"""Verify DOS ZMBV against every 320x200 FLC frame decoded independently by FFmpeg."""
from collections import defaultdict
from hashlib import blake2b
from pathlib import Path
import subprocess
import sys
import numpy as np
from imageio_ffmpeg import get_ffmpeg_exe

ROOT = Path(__file__).resolve().parents[2] / "research"
LAB = ROOT / "tr004"
GROUPS = {"au3/w5": "METDEATH RUNELEV SEQ GETCAR CTEST TUNNEL CYBOR ENDFLC HANDWIN",
          "au3/d10": "PCDEATH NUKE1 NUKE2 NUKTED NUKT800", "tr3/quiet4": "VTEC"}


GROUPS["au3/w13"] = GROUPS["au3/w5"]


def frames(file, movie=False):
    cmd = [get_ffmpeg_exe(), "-loglevel", "error", "-i", str(file), "-an"]
    if not movie:
        cmd += ["-vf", "scale=640:400:flags=neighbor"]
    cmd += ["-f", "rawvideo", "-pix_fmt", "rgb24", "-"]
    scale = 1 if movie else 2
    with subprocess.Popen(cmd, stdout=subprocess.PIPE) as process:
        while True:
            data = process.stdout.read(64000 * 3 * scale**2)
            if not data:
                break
            pixels = np.frombuffer(data, np.uint8).reshape((200 * scale, 320 * scale, 3))
            if movie:
                pixels = (pixels >> 2) * 4 + (pixels >> 6)
            yield [blake2b(pixels[::step, ::step].tobytes(), digest_size=16).digest()
                   for step in (scale, 2 * scale)]
        if process.wait():
            raise RuntimeError(file)


def compare(tag):
    positions = defaultdict(list)
    for i, hashes in enumerate(frames(ROOT / tag / "shots/rampage_001.avi")):
        for h in hashes:
            positions[h].append(i)
    for n, size in enumerate(("320x200", "160x100")):
        previous = -1
        total = count = 0
        for name in GROUPS[tag].split():
            path = LAB / "original" / (name + ".FLC")
            expected = int.from_bytes(path.read_bytes()[6:8], "little")
            native = LAB / "dump" / (name + ".rgb")
            if "--native" in sys.argv:
                images = np.fromfile(native, dtype=np.uint8).reshape((-1, 200, 320, 3))
                refs = [[blake2b(pic[::s, ::s].tobytes(), digest_size=16).digest()
                         for s in (1, 2)] for pic in images]
            else:
                refs = list(frames(path, True))
            assert len(refs) >= expected
            matches = []
            for hashes in refs[:expected]:
                pos = next((p for p in positions[hashes[n]] if p > previous), None)
                if pos is not None:
                    previous = pos
                matches.append(pos)
            valid = [p for p in matches if p is not None]
            print(tag, size, name, len(valid), expected, valid[:1], valid[-1:], flush=True)
            total += expected
            count += len(valid)
            (LAB / f"{Path(tag).name}-{name}-{size}.txt").write_text(" ".join(map(str, matches)))
        print(tag, size, "matched", count, "of", total, flush=True)
        if (n == 1 or "--native" in sys.argv) and count != total:
            raise RuntimeError(f"Unmatched DOS signatures in {tag}")


if __name__ == "__main__":
    for group in [a for a in sys.argv[1:] if a != "--native"] or GROUPS:
        compare(group)
