"""Read A0 endpoints, cardinal rejection flags and sliding-door pages in isolated DOS."""
from pathlib import Path
import struct
import sys

from unicorn.x86_const import UC_X86_REG_BP as BP

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tr006/table"))
from dos import DI, DOS, ES, FLAGS, SI


def orientations(dos):
    # Material 16 of one synthetic A0 cell at (2,2). Stop as soon as the
    # renderer has emitted both endpoints, before projection or translation.
    dos.write(0x81ac, 0)
    dos.write(0x81aa, 0x20)
    dos.write(0x8678, 0)
    for cell_y in (1, 3):
        for side in range(4):
            dos.write(0x65de, 2)
            dos.write(0x65e2, 2)
            dos.write(0x8ab8, cell_y)
            dos.write(0x8ab6, 1)
            dos.write(0x7891, 0)
            dos.write(0x8b0a, 0)
            dos.cpu.mem_write(0x51000, struct.pack("<H", 0xa000 + side * 64 + 16))
            dos.run(0xd810, 0xe028, ((DI, 0x1000), (ES, 0x5000), (BP, 0xd0fa)))
            points = [dos.read(k) - 256 for k in (0x95bc, 0x95c0, 0x95c2, 0x95c6)]
            assert all(p in (0, 128) for p in points)
            print("A0 eyeY", cell_y, "edge", side, "endpoints", [p // 128 for p in points])


def rejection(dos):
    # At BAFDh carry means reject. Cross the plane of each edge in DOS
    # units. Include exact equality to expose the asymmetric comparisons.
    checks = 0
    for side in range(4):
        x0, x1, y0, y1 = [256 + dos.read(0x955c + 8 * side + 2 * k) for k in range(4)]
        mx, my = (x0 + x1) // 2, (y0 + y1) // 2
        dos.write(0x3000, x0, 0, y0, x1, 0, y1)
        for kind, face in ((9, side), (13, side), (9, -1)):
            dos.write(0x8b0a, face)
            dos.write(0x8949, kind)
            for delta in (-1, 0, 1):
                x, y = mx + delta, my + delta
                dos.write(0x81e2, x, 0, y)
                dos.run(0xbafd, regs=((DI, 0x3000),))
                rejected = bool(dos.cpu.reg_read(FLAGS) & 1)
                expect = face >= 0 and kind != 13 and (y > my, x <= mx, y <= my, x > mx)[side]
                assert rejected == expect, (kind, face, delta, rejected)
                checks += 1
    print(checks, "BAFDh checks")


def sliding(dos):
    # E034h keeps the full face for each of the three translations. C7E3h
    # moves the source texels in column-major order and clears the gap.
    endpoints = (256, 0, 384, 384, 0, 384)
    page = bytes(1 + i % 251 for i in range(4096))
    dos.cpu.mem_write(0x60000, page)
    dos.write(0x4dc8, 0x6000)
    dos.write(0x7866, 0, 0x5000)
    dos.write(0x3010, 0)
    for kind in (1, 2, 3):
        dos.write(0x894a, kind)
        for phase in range(8):
            dos.write(0x95bc, *endpoints)
            dos.write(0x8ad6, phase)
            dos.run(0xe034)
            assert tuple(dos.read(0x95bc + 2*i) for i in range(6)) == endpoints
            dos.cpu.mem_write(0x50000, bytes([255]) * 4096)
            dos.run(0xc7e3, regs=((SI, 0x3000),))
            offset = 8 * phase
            if kind == 1:
                target = page[offset*64:] + bytes(offset*64)
            elif kind == 2:
                target = b''.join(page[i+offset:i+64] + bytes(offset) for i in range(0, 4096, 64))
            else:
                target = page[offset*32:2048] + bytes(offset*64) + page[2048:4096-offset*32]
            assert dos.cpu.mem_read(0x50000, 4096) == target, (kind, phase)
    print("24 E034h segments and C7E3h pages")


if __name__ == "__main__":
    machine = DOS()
    orientations(machine)
    rejection(machine)
    sliding(machine)
