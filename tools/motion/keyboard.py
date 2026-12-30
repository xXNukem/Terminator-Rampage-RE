"""Measure one unobstructed keyboard cycle in the local DOS snapshot."""
from itertools import product
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tr006/table"))
from dos import DATA, DOS


def measure():
    dos = DOS()
    # In the isolated copy only, return the requested AX/BX unchanged
    # at collision entry. Keep both calls, including the lateral one.
    dos.cpu.mem_write(0x10138, b"\xc3")
    assert dos.cpu.mem_read(DATA + 0x6d87, 4) == b"KMHP"
    checksum = 2166136261
    count = 0
    for run, forward, right in product(range(2), range(-1, 2), range(-1, 2)):
        if not (forward or right):
            continue
        keys = bytearray(128)
        keys[0x1d] = run
        keys[0x38] = 1
        keys[0x48] = forward > 0
        keys[0x50] = forward < 0
        keys[0x4b] = right < 0
        keys[0x4d] = right > 0
        dos.cpu.mem_write(DATA + 0x6a49, bytes(keys))
        for heading in range(512):
            dos.write(0x4d2a, 160 + right)
            dos.write(0x81ec, heading)
            dos.write(0x81e2, 2048, 60, 2048)
            dos.run(0x1920, 0x19d3)
            delta = [dos.read(pos) - 2048 for pos in (0x81e2, 0x81e6)]
            if heading == 128:
                print(run, forward, right, *delta)
            for value in delta:
                checksum = ((checksum ^ (value & 255)) * 16777619) & 0xffffffff
            count += 1
    print(count, f"{checksum:08x}")
    assert (count, checksum) == (8192, 0x5f7881fd)


if __name__ == "__main__":
    measure()
