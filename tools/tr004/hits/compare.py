"""Audit the private TR-003 and TR-004 DOSBox-X traces without loading any game code."""
from pathlib import Path
import struct

OLD = Path('research/tr3')
HERE = Path('research/tr004/hits')
# Family, ordinal of the front slot, actor pointer (DOS data segment)
TYPES = {2: ('T800', 22, 0x134A), 3: ('CSM101', 8, 0x111A), 4: ('MBORG', 8, 0x155E),
         5: ('MGUARD', 16, 0x11C2), 6: ('MNODE', 16, 0x157A)}


def dimensions():
    data = (HERE.parent / 'original/GLOBAL.BSA').read_bytes()
    entries, = struct.unpack_from('<H', data)
    offset = 2
    sizes = {}
    for name, length in struct.iter_unpack('<14sI', data[-18 * entries:]):
        name = name.split(b'\0')[0].decode('ascii').upper()
        if name.endswith('.CFA'):
            sizes[name[:-4]] = struct.unpack_from('<2H', data, offset)
        offset += length
    assert offset + 18 * entries == len(data)
    return sizes


def records(path):
    data = (path / 'dos/READ.RAW').read_bytes()
    assert len(data) == 110 * 32
    return list(struct.iter_unpack('<16H', data))[16:]


def cfa(kind, frame):
    family, front, _ = TYPES[kind]
    return family + str((frame & 255) - front + 1), frame >> 8


class Projector:
    def __init__(self):
        # Loaded image retained locally since TR-001. No floating-point trig.
        self.sine = struct.unpack_from('<640h', Path('research/run1/GAME.RAW').read_bytes(),
                                      0x16D70 + 0x6DD0)
        self.sizes = dimensions()

    def rectangle(self, kind, frame, angle, dx, dy):
        file, _ = cfa(kind, frame)
        w, h = self.sizes[file]
        if kind == 6:
            w, h = w * 3 // 2, h * 3 // 2
        if kind in (2, 3):
            h = h * 3 // 4
        offset = 14 if file == 'T8006' else 9 if kind == 5 and file != 'MGUARD6' else 0
        sx, sy = self.sine[angle], self.sine[angle + 128]
        depth = dx * sx // 32768 + dy * sy // 32768
        side = dx * sy // 32768 + dy * min(-sx, 32767) // 32768

        def project(value):
            return (-1 if value < 0 else 1) * (abs(value) * 160 // depth)

        return (159 + project(side) - project(w) // 2, 99 + project(60 + offset - h),
                project(w), project(h))


def audit(project):
    old_rows = [row.split() for row in (OLD / 'aim2.log').read_text().splitlines()]
    poses = [row.split() for row in (HERE / 'baseline.log').read_text().splitlines()]
    assert len(old_rows) == len(poses) == 470 and [p[:6] for p in poses] == old_rows
    mismatches = 0
    for kind, (family, _, pointer) in TYPES.items():
        rows = records(OLD / f'sweep{kind}')
        first = 3 if kind <= 3 else 2
        for j, r in enumerate(rows):
            native = poses[(kind - 2) * 94 + j]
            assert list(map(int, native[:2])) == [kind, j]
            dos = r[12] == pointer
            re = tuple(map(float, native[4:6])) == r[2:4]
            if dos == re:
                continue
            mismatches += 1
            draw = j - (j - first) % 2
            target, previous = rows[draw], rows[draw - 1]
            x, y = previous[14:16]
            file, frame = cfa(kind, target[10])
            l, _, w, _ = project.rectangle(kind, target[10], previous[11], r[2] - x, r[3] - y)
            assert dos == (l < 160 < l + w)
            assert (r[12] == 0) == re and (native[3] == '0') == dos
            print(f'| {kind}/{j} | {r[11]}→{previous[11]} | {x},{y} | {target[5]}/{target[6]} | '
                  f'{file}·{frame} | {native[6][:-4]}·{native[7]} | {l}–{l+w} | '
                  f'{family if dos else "∅"}/{family if re else "∅"} |')
    assert mismatches == 20


def measurements(project):
    for path in sorted(HERE.glob('rerun*_*')):
        kind = int(path.name[5])
        rows = records(path)
        fields = [0] * 4
        count = 0
        for j, row in enumerate(rows):
            if not row[8] or j and row[8] == rows[j - 1][8]:
                continue
            angle, x, y, center, left, top, width, height, _, tx, ty, frame = row[:12]
            assert center == 159 and row[15] == 1
            projected = project.rectangle(kind, frame, angle, tx - x, ty - y)
            for i, (dos, calculated) in enumerate(zip((left, top, width, height), projected)):
                fields[i] += dos == calculated
            count += 1
        assert count == 46 and fields == [count] * 4
        print(path.name, 'left top width height', *fields, '/', count)


def crossings():
    for tag in ('guard1_6_-56', 'guard6_-56'):
        rows = records(HERE / tag)
        state = rows[0][14] | (rows[0][15] << 16)
        assert rows[0][13] == 2
        initial = state * pow(0x6D002D, -511, 2 ** 32) % 2 ** 32
        transitions = [(i, hex(row[0])) for i, row in enumerate(rows)
                       if not i or rows[i - 1][0] != row[0]]
        print(tag, 'first state', hex(initial), transitions)
    for tag in ('cross1_6_0', 'cross2_6_0'):
        rows = records(HERE / tag)
        assert rows[0][0:2] == (6592, 6976)
        for cycle, row in enumerate(rows[:73:2]):
            assert row[:2] == (max(5952, 6592 - cycle * 18), 6976)
            assert row[4:6] == (6464, 6976) and row[12:14] == (6208, 6976)
        print(tag, '36/36 positions match')


def effects():
    # Complete blocks only. The two diagnostic processes stopped later
    # while changing weapon, before the HK-95 could be logged.
    for trace, guns in (('flash', (3, 4)), ('flash4', (1, 2))):
        for gun in guns:
            data = (HERE / f'{trace}/dos/READ{gun}.RAW').read_bytes()
            rows = list(struct.iter_unpack('<28H', data))
            assert len(rows) == 84 and rows[-1][3] == 1 << gun
            found = [i for i, row in enumerate(rows)
                     if row[17:21] == (0x20A2, 0x134A, 3, 0x1C42) and row[1] == 0]
            assert found
            print(trace, gun, 'spark over actor, height 3, no selection', found)


def damage():
    for index in range(8):
        data = (HERE / f'shot7/dos/READ{index}.RAW').read_bytes()
        rows = list(struct.iter_unpack('<28H', data))
        assert len(rows) == 84
        for j, (prev, r) in enumerate(zip(rows, rows[1:]), 1):
            if not (prev[3] == r[3] == 1 << index and prev[14] < r[14]):
                continue
            assert r[8:10] == (7488, 4416)
            print(index, 'pulse', j, hex(r[1]), 'shot', r[14], 'hits', r[15],
                  'HP lost', prev[10] - r[10], 'RNG', prev[16])


if __name__ == '__main__':
    projector = Projector()
    audit(projector)
    measurements(projector)
    crossings()
    effects()
    damage()
