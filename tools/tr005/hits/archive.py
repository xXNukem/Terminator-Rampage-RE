"""Audit a new probe against all preserved independent fields before reading selector statistics."""
from dataclasses import dataclass
from pathlib import Path
import struct
from trace import OLD, ROOT, WORK, POINTER, timer

MULT = 0x6d002d
MOD = 2 ** 32
CASES = [(f'clk{i}', i, 0, 0, f'sweep{i}') for i in range(2, 7)]
CASES += [('clk2shift', 2, 39, -19, 'rerun2_39'), ('clk3shift', 3, 31, -45, 'rerun3_-45'),
          ('clk4low', 4, -113, -19, 'rerun4_-113'), ('clk4shift', 4, -38, -19, 'rerun4_-38'),
          ('clk5shift', 5, 31, 20, 'rerun5_20'), ('clk6shift', 6, 31, -56, 'rerun6_-56'),
          ('clk6back', 6, 31, 67, 'rerun6_67')]


@dataclass
class Draw:
    header: tuple
    saved: bytes
    final: bytes
    sprites: list

    def actor(self, ptr):
        return next((s for s in self.sprites if s[1] == ptr), None)


def read(name):
    folder = WORK / name / 'dos'
    data = (folder / 'READ.RAW').read_bytes()
    rows = list(struct.iter_unpack('<40H', data[:8800]))[16:]
    assert len(rows) == 94 and rows[0][17] == 2, 'missing initial cursor'
    seed = struct.unpack_from('<I', data, 36)[0] * pow(MULT, -512, MOD) % MOD
    initial = struct.unpack_from('<II', data, 9824)
    state = seed
    for value in struct.unpack_from('<512H', data, 8800):
        state = state * MULT % MOD
        assert state >> 16 == value, 'inconsistent random queue'
    draws = {}
    for i in range(12):
        data = (folder / f'SHOT{i:02}.RAW').read_bytes()
        assert len(data) == 4096
        for offset in range(0, 4096, 1024):
            chunk = data[offset:offset+1024]
            header = struct.unpack_from('<16H', chunk)
            if not header[1]:
                continue
            assert header[1] < 12 and header[0] not in draws
            draws[header[0]] = Draw(header, chunk[32:232], chunk[232:432],
                                    [struct.unpack_from('<24H', chunk, 432+48*j) for j in range(header[1])])
    return rows, draws, seed, initial


def reference(tag):
    root = OLD if tag.startswith('sweep') else ROOT.parent / 'tr004/hits'
    return list(struct.iter_unpack('<16H', (root / tag / 'dos/READ.RAW').read_bytes()))[16:]


def compare(name, kind, dx, dy, tag, *, include_selector=True):
    previous = reference(tag)
    rows, draws, seed, initial = read(name)
    assert initial[1] == timer(tag)
    owner = POINTER[kind]
    if tag.startswith('sweep'):
        direct = list(range(16))
        collected = [tuple(row[k] for k in (0, 1, 26, 28, 31, 32, 33, 34, 36, 38, 39, 2, 3, 4, 5, 6))
                     for row in rows]
        selection = 12
        frame = 10
    else:
        direct = [*range(8), *range(9, 12), 14, 15]
        collected = []
        last = [0] * 14
        for j, r in enumerate(rows):
            draw = draws.get(j)
            if draw and draw.actor(owner):
                s = draw.actor(owner)
                last = [draw.header[2], draw.header[3], draw.header[4], 159, *s[9:13], draw.header[6],
                        s[2], s[4], s[5], s[21], s[22]]
            collected.append([*last, r[3], r[12]])
        selection = 14
        frame = 11
    fields = {i: sum(a[i] != b[i] for a, b in zip(previous, collected))
              for i in direct if include_selector or i != selection}
    return fields, selection, frame


def recovered(cases=CASES):
    # Distinguish launch times solely through independent recorded columns.
    # Forbid ambiguity even when two candidates have identical selections.
    for label, kind, dx, dy, tag in cases:
        key = (kind, dx, dy, tag)
        matches = {}
        attempts = [label]
        if label == 'clk4shift':
            attempts += ['clk4follow']
        if label == 'clk6shift':
            attempts += ['clk6follow', 'clk6redo']
        for name in attempts:
            if not (WORK / name / 'dos/READ.RAW').exists():
                continue
            fields, _, _ = compare(name, *key, include_selector=False)
            if not any(fields.values()):
                matches[read(name)[2]] = name
        assert len(matches) == 1, (label, 'no unique corroborated launch', matches)
        yield (next(iter(matches.values())), *key)


def evaluate(name, kind, dx, dy, tag):
    _, draws, seed, initial = read(name)
    fields, selection, frame = compare(name, kind, dx, dy, tag)
    unchanged = sum(n == 0 for n in fields.values()) - int(fields[selection] == 0)
    print(f'{name:11} BIOS={initial[1]} seed={seed:7} draws={len(draws)} '
          f'independent fields {unchanged}/{len(fields)-1} CFA {94-fields[frame]}/94 '
          f'owner {94-fields[selection]}/94 differences', {k: v for k,v in fields.items() if v})
    return fields


if __name__ == '__main__':
    for case in recovered():
        evaluate(*case)
