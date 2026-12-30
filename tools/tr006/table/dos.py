"""Private, bounded checks of DOS light selection in the isolated 16-bit image."""
import itertools
from pathlib import Path
import struct
import subprocess
import sys
from unicorn import Uc, UC_ARCH_X86, UC_MODE_16
from unicorn.x86_const import (UC_X86_REG_AX as AX, UC_X86_REG_BX as BX, UC_X86_REG_CX as CX,
                               UC_X86_REG_DX as DX, UC_X86_REG_SI as SI, UC_X86_REG_DI as DI,
                               UC_X86_REG_CS as CS, UC_X86_REG_DS as DS, UC_X86_REG_ES as ES,
                               UC_X86_REG_FS as FS, UC_X86_REG_SS as SS, UC_X86_REG_SP as SP,
                               UC_X86_REG_IP as IP, UC_X86_REG_EFLAGS as FLAGS)

CODE, DATA = 0xe70, 0x1ed70
RANGES = (300, 320, 480, 500, 640, 800, 1000, 1100, 1500)


class DOS:
    def __init__(self):
        # The archive snapshot provides the game's mutable defaults and the
        # segment constants. All case-specific operands are assigned below.
        self.cpu = c = Uc(UC_ARCH_X86, UC_MODE_16)
        c.mem_map(0, 0x100000)
        c.mem_write(0, Path('research/run1/GAME.RAW').read_bytes())
        ds = Path('research/tr005/ai/dos2/dos/READ.RAW').read_bytes()[2:65537]
        c.mem_write(DATA, ds)
        c.reg_write(CS, CODE >> 4)
        c.reg_write(SS, 0x8000)
        self.write(0x81aa, 0)
        self.write(0x7914, 8)
        self.write(0x896b, 0)
        assert [self.read(x) for x in (0x86f9, 0x86fb, 0x86fd, 0x7898, 0x8ae4, 0x8afe)] == [
            13, 12, 14, 320, 0xf010, 0xfd10]

    def read(self, address):
        return int.from_bytes(self.cpu.mem_read(DATA + address, 2), 'little')

    def write(self, address, *values):
        self.cpu.mem_write(DATA + address, struct.pack('<' + 'H'*len(values), *(k & 65535 for k in values)))

    def run(self, start, stop=CODE+0xdead, regs=()):
        c = self.cpu
        c.reg_write(DS, DATA >> 4)
        c.reg_write(ES, DATA >> 4)
        c.reg_write(SP, 0xfffc)
        c.reg_write(FLAGS, 2)
        c.mem_write(0x8fffc, struct.pack('<H', 0xdead))
        for reg, value in regs:
            c.reg_write(reg, value & 65535)
        c.emu_start(start, stop, count=5000)
        assert c.reg_read(IP) + CODE == stop, hex(c.reg_read(IP) + CODE)
        return c.reg_read(AX)

    def lamps(self, fixed, mobile=()):
        self.write(0x81ee, len(fixed), *itertools.chain.from_iterable(fixed))
        self.write(0x7a9e, len(mobile))
        if mobile:
            self.write(0x79de, *itertools.chain.from_iterable(mobile))


def source(d, radius):
    half = radius // 2
    if d < half:
        return 0
    q = 1 + (d-half) // max(1, half//13)
    return 14 if d > radius or q >= 13 else q


def table_copy(dos):
    # Distinguish untouched storage from an explicit fill. Read the
    # relocated source in the lab only, as an independent control.
    c = dos.cpu
    source = bytes(c.mem_read(0x16070, 13 * 256))
    c.mem_write(DATA - len(source), source)
    sample = Path('research/tr005/turn/1/dos/SHOT01.RAW').read_bytes()[67368:71464]
    assert sample[:len(source)] == source
    for mode, value in ((16, 112), (0, 147)):
        dos.write(0x26e3, mode)
        dos.run(0x111d, 0x113c)
        assert dos.read(0x81d8) & 255 == value
        c.mem_write(0x50000, bytes([42])*4096)
        dos.run(0xb798, 0xb7fa, ((DX, 0x5000),))
        target = source + (bytes(16)+bytes([value])*240)*2 + bytes([42])*256
        assert c.mem_read(0x50000, 4096) == target
        if mode:
            assert target[:-256] == sample[:-256] and sample[-256:] == bytes(256)
        dos.run(0xbe64, regs=((ES, 0x6000),))
        assert c.mem_read(0x6f000, 4096) == source + bytes([value])*768
    print('B798h and BE64h in both lighting modes')


def radial(dos):
    cases = []
    for radius in RANGES:
        dos.lamps([(2000, 2000, radius)])
        for d in range(radius+2):
            row = dos.run(0xc467, regs=((AX, d), (CX, radius)))
            assert row == source(d, radius), (d, radius, row)
            dos.run(0xea75, regs=((SI, 2000+d), (DI, 2000)))
            plane = max(0, min(13, (d-radius//2)*13 // (radius//2)))
            assert dos.read(0x65ca) == 0xf010 + plane*256
            cases.append(f'{radius} {d} {row} {plane}\n')
    print(len(cases), 'C467h samples,', len(cases), 'EA75h samples')
    if len(sys.argv) > 1:
        subprocess.run([sys.argv[1], '--radial'], text=True, input=''.join(cases), check=True)


def walls(dos):
    cases = differences = 0
    anchor = 0x3000
    for face, kind in ((0, 0), (1, 0), (2, 0), (3, 0), (-1, 0), (1, 13)):
        # DS:955C has one record per cardinal edge. DF6A selects a
        # different segment table on a diagonal or a two-sided wall.
        a, b = (3904, 3904), (4032, 4032)
        if face >= 0 and not kind:
            points = [3904+dos.read(0x955c+8*face+2*i) for i in range(4)]
            a, b = (points[0], points[2]), (points[1], points[3])
        mx, my = (a[0]+b[0])//2, (a[1]+b[1])//2
        dos.write(0x8b0a, face)
        dos.write(0x8949, kind)
        dos.write(anchor+20, a[1], b[1], a[0], b[0])
        for cost, dx, dy in itertools.product((2, 8), (-300, -1, 0, 1, 300), (-300, -1, 0, 1, 300)):
            lamps = [(mx+dx, my+dy, 500), (mx+300, my-360, 800), (mx-dx, my-dy, 320)]
            mask = [not kind and face >= 0 and (y >= my, x < mx, y < my, x >= mx)[face]
                    for x, y, _ in lamps]
            dos.write(0x7914, cost)
            dos.lamps(lamps[:2], lamps[2:])
            delta = dos.run(0xc339, regs=((SI, anchor),))
            assert list(dos.cpu.mem_read(DATA+0x87a9, len(lamps))) == mask, (face, kind, mask)
            actual = dos.read(0x65f2) // 256
            expected = []
            for px, py in (a, b):
                values = []
                for i, (x, y, r) in enumerate(lamps):
                    nx, ny = sorted((abs(x-px), abs(y-py)))
                    values.append(source(ny + nx//4, r) + cost*mask[i])
                expected.append(min(12, *values))
            assert actual == expected[0] and delta == (expected[1]-actual) & 65535
            cases += 1
            differences += bool(delta)
    print(cases, 'C339h edges,', differences, 'different endpoint pairs')


def compare_walls(dos, executable):
    # Face selection in BAFDh depends on the side of the eye. Include
    # equality and moving lights on both sides, including the diagonals.
    anchor = 0x3000
    dos.write(0x7914, 8)
    samples = []
    for face in range(6):
        dos.write(0x8b0a, face % 4)
        dos.write(0x8949, 0 if face < 4 else 13)
        a = (3840, 3840)
        b = (3968, 3968)
        if face < 4:
            p = [3840+dos.read(0x955c+8*face+2*i) for i in range(4)]
            a, b = (p[0], p[2]), (p[1], p[3])
        elif face == 5:
            a, b = (3840, 3968), (3968, 3840)
        mx, my = (a[0]+b[0])//2, (a[1]+b[1])//2
        dos.write(anchor+20, a[1], b[1], a[0], b[0])
        for side, dx, dy in itertools.product((0, 1, 551, 730, 1500),
                                              (-310, -1, 0, 1, 310), (-310, -1, 0, 1, 310)):
            delta = (-side, side+1)
            x = mx + (delta[face == 1] if face in (1, 3) else 0)
            y = my + (delta[face == 2] if face not in (1, 3) else 0)
            lx, ly = mx+dx, my+dy
            dos.lamps([(x, y, 1100)], [(lx, ly, 500)])
            difference = dos.run(0xc339, regs=((SI, anchor),))
            first = dos.read(0x65f2) // 256
            samples.append((*a, *b, x, y, lx, ly, first, (first+difference) & 65535))
    lines = ''.join(' '.join(map(str, row)) + '\n' for row in samples)
    subprocess.run([executable, '--walls'], text=True, input=lines, check=True)


def flat_flags(dos):
    dos.write(0x81a0, 0)
    dos.write(0x81ac, 0)
    for f in range(64):
        dos.write(0x6600, 1)
        dos.cpu.mem_write(DATA+0x2000, f'SAMPLE.IMG F:{f}\r\n'.encode())
        dos.run(0xfeed, 0xffa6, ((SI, 0x2500), (DI, 0x2000)))
        assert dos.read(0x8bb8) & 255 == f
        for flags in (0, 0x20, 0x200, 0x220):
            dos.write(0x300c, 1)
            dos.write(0x300f, flags)
            dos.run(0xcde1, 0xce60, ((BX, 0x3000),))
            actual = dos.read(0x8ba9)
            assert bool(actual & 2) == bool((f & 8) or (flags & 0x200))
            assert bool(actual & 0x20) == bool((f & 16) or (flags & 0x20))
    print('64 FEEDh fields and 256 CDE1h flag variants')


def interpolation(dos):
    dos.write(0x7906, 0xf000)
    for a, b, span in itertools.product(range(13), range(13), (1, 2, 7, 48, 320)):
        dos.write(0x78aa, b-a)
        dos.write(0x78c2, span)
        dos.run(0xcab5, 0xcad7)
        increment = int((b-a)*256 / (span+2))
        assert dos.read(0x65f4) == increment & 65535
        for column in (0, span//2, span-1):
            q = a*256 + column*increment
            dos.write(0x65f2, q)
            dos.run(0xcaf2, 0xcb20)
            assert dos.read(0x78f8) == 0xf000 + (q & 0xff00)
            assert dos.read(0x78fa) == 0xf000 + min((q+320) & 0xff00, 0xd00)
    print('845 CAC1h steps and 2535 CAF2h translation pairs')


def far_walls(dos):
    anchor, edge = 0x3000, 0x3100
    for z, mirror in itertools.product((499, 500, 501), (0, 1)):
        dos.write(anchor, 40+mirror, 0, 41-mirror)
        dos.write(edge, 0, 0, 600 if mirror else z, 0, 0, z if mirror else 600)
        dos.run(0xba39, 0xba72, ((SI, anchor), (DI, edge), (BX, 6)))
        assert dos.read(0x78d8) == z
        dos.run(0xb8d2, 0xb8da if z <= 500 else 0xb8df)
    dos.write(0x66a8, 0)
    dos.write(0x66ac, 319)
    dos.write(0x7906, 0xf000)
    dos.write(0x7891, 1)
    columns = 0
    for a, b, span in ((0, 12, 12), (12, 0, 12), (11, 12, 3), (7, 12, 15), (12, 7, 30)):
        dos.write(anchor, 90, 120, 90+span, 120, 0, 180, 0, 180)
        dos.write(0x790e, 0x1000, 0, 0xffff)
        dos.write(0x78fe, 0)
        dos.write(0x65f2, a*256)
        dos.run(0xbcc6, regs=((SI, anchor), (DX, b-a)))
        step = int((b-a)*256/span)
        expected = [((a*256 + step*(i+1)) & 65535) >> 8 for i in range(span+1)]
        actual = []
        for _ in range(span+2):
            dos.run(0xbb49)
            if dos.cpu.reg_read(FLAGS) & 1:
                break
            assert dos.read(0x78f8) == dos.read(0x78fa)
            actual.append((dos.read(0x78f8) >> 8) - 0xf0)
        assert actual == [q for q in expected if q < 14]
        columns += len(actual)
    print('6 B8D2h thresholds,', columns, 'BB49h columns')


def sprites(dos):
    # One source in the normal list and one in the mobile list. The flag
    # bytes in 87A9h are deliberately nonzero on entry to test the reset.
    dos.lamps([(2000, 2000, 500)], [(2800, 2000, 500)])
    dos.write(0x7914, 8)
    cases = 0
    for begin, end in ((0xd0cf, 0xd113), (0xd341, 0xd39b), (0xd51e, 0xd566)):
        for mode, flags, x, stale in itertools.product((0, 0x8000), (0, 2, 0x20, 0x22),
                                                      (2000, 2300, 2500, 2800, 3900), (0, 1)):
            dos.write(0x81aa, mode)
            dos.write(0x8ba9, flags)
            dos.write(0x65d0, x, 2000)
            dos.write(0x87a9, 1 + 256*stale)
            value = dos.run(begin, end)
            segment = dos.cpu.reg_read(FS)
            if flags & 2 or mode:
                assert value == segment == 0
            elif begin == 0xd341 and flags & 0x20:
                assert value == 0 and segment == dos.read(0x8ad4) + 16
            else:
                fixed = source(abs(x-2000), 500)
                mobile = source(abs(x-2800), 500) + 8*stale
                assert value == min(12, fixed, mobile)*256 and segment == dos.read(0x8ad4)
                assert dos.read(0x87a9) == 256 * stale
            cases += 1
    print(cases, 'sprite variants')
    dos.write(0x81aa, 0)


def columns(dos):
    # Synthetic texels and tables make the effect of zero on the
    # alternating pair of XLAT operations directly observable.
    c = dos.cpu
    dos.write(0x7906, 0xf000)
    dos.write(0x4dc8, 0x6000)
    dos.write(0x6694, 0x5000)
    dos.write(0x66aa, 0)
    dos.write(0x66ae, 199)
    c.mem_write(CODE + 0xa91e, struct.pack('<HH', 64, 0))
    c.mem_write(0x6f000, bytes([10])*256 + bytes([20])*256)
    source_bytes = bytes([0, 1, 2, 3, 0, 0, 0, 4])*8
    c.mem_write(0x60000, source_bytes)
    for x, y, masked in itertools.product((40, 41), (32, 33), (0, 1)):
        c.mem_write(0x50000, bytes([9])*64000)
        dos.write(0x78fa, 0xf100)
        dos.write(0x7891, masked)
        dos.run(0xc525, regs=((AX, x), (BX, y), (CX, y+64), (DX, 0xf000), (SI, 0)))
        actual = c.mem_read(0x50000+320*y+x, 64*320)[::320]
        expected = []
        phase = (x ^ y) & 1
        for texel in source_bytes:
            if masked and not texel:
                expected.append(9)
            else:
                expected.append((10, 20)[phase])
            phase ^= 1
        assert list(actual) == expected, (x, y, masked, list(actual[:8]), expected[:8])
    print('512 C525h pixel decisions')


if __name__ == '__main__':
    d = DOS()
    table_copy(d)
    radial(d)
    walls(d)
    if len(sys.argv) > 1:
        compare_walls(d, sys.argv[1])
    flat_flags(d)
    sprites(d)
    interpolation(d)
    far_walls(d)
    columns(d)
