"""Align DOS activation and each subsequent cycle with six native simulation steps."""
from pathlib import Path
import struct
import subprocess
import sys

BASE = Path('research/tr004/ai')
MULTIPLIER = 0x6d002d
SELECTOR = {'e': 1, 'o': 0, 'h': 3}
FIELDS = ['x', 'y', 'height', 'goalX', 'goalY', 'angle', 'alive', 'voice', 'burst', 'frame',
          'timer', 'recovery', 'rng', 'hp'] + [f'zone{n}' for n in range(10)]


def read(tag):
    data = (BASE / tag / 'dos/READ.RAW').read_bytes()
    trace = list(struct.iter_unpack('<13h6B24H', data[:8800]))[16:]
    queue = struct.unpack_from('<512H', data, 8800)
    state = trace[0][23] | trace[0][24] << 16
    seed = state * pow(MULTIPLIER, -512, 2**32) % 2**32
    states = [seed]
    for value in queue:
        states.append(states[-1] * MULTIPLIER % 2**32)
        assert states[-1] >> 16 == value
    first = next(i for i, row in enumerate(trace) if row[12] & 16)
    assert trace[0][20] == 2 and trace[first][16] == int(tag[0])
    assert all(row[19] == SELECTOR[tag[1]] for row in trace)
    rows = []
    for row in trace[first::2]:
        timer = row[13]
        rows.append([row[2], row[4], -row[3], row[5], row[6], row[10], int(not (row[12] & 1)),
                     int(bool(row[12] & 2)), int(bool(row[12] & 1024)), row[18], timer, row[14],
                     states[row[20] // 2], row[1], *row[-10:]])
    return states[1], rows


def paired(tags):
    """Compare every captured byte except the difficulty selector."""
    reference = None
    for tag in tags:
        buf = bytearray((BASE / tag / 'dos/READ.RAW').read_bytes())
        assert len(buf) == 9888
        assert set(buf[32:8800:80]) == {SELECTOR[tag[1]]}
        buf[32:8800:80] = bytes(110)
        if reference is not None:
            assert buf[8800:9824] == reference[8800:9824], 'BIOS seeds differ. Repeat the three probes together.'
            assert buf == reference, 'Encounter state diverged across difficulty settings'
        reference = buf
    print('Paired selectors 1/0/3 equal over 110 samples, 512 words and 64 cells')


def replay(test, snapshot=0):
    native = subprocess.check_output([BASE / 'replay', BASE.parent / 'original'],
                                     input=f'{test} {snapshot}\n', text=True)
    return [list(map(int, row.split())) for row in native.splitlines()]


def actor_values(row):
    # DOS leaves the previous target Y unchanged when X is zero.
    return [row[14], row[0], row[2], row[3], row[4] if row[3] else 0,
            int(bool(row[10] & 2)), row[8], row[16], row[11], int(bool(row[10] & 1024))]


def compare_group(tag, test):
    data = (BASE / tag / 'dos/READ.RAW').read_bytes()
    actors = list(struct.iter_unpack('<11h6B', data[9888:]))
    anchor = int(tag[7:] or 868)
    for t in (0, 1):
        dos = {}
        for i, row in enumerate(actors[t*100:t*100+100]):
            if row[10] & 16:
                dos[i] = actor_values(row)
        cycle = (anchor - 866) // 2 + t
        native = {r[0]: r[1:] for r in replay(test, cycle)}
        ids = sorted(set(dos) | set(native))
        unmatched = [i for i in ids if dos.get(i) != native.get(i)]
        print(' cycle', cycle, 'matching active records', len(ids)-len(unmatched), '/', len(ids))
        for i in unmatched:
            print(' actor', i, 'DOS', dos.get(i), 'RE', native.get(i))


def compare_watch(tag, test):
    data = (BASE / tag / 'dos/READ.RAW').read_bytes()
    actors = list(struct.iter_unpack('<11h6B', data[9888:]))
    assert len(actors) == 94
    inputs = ''.join(f'{test} {cycle}\n' for cycle in range(1, 47))
    result = subprocess.check_output([BASE / 'replay', BASE.parent / 'original'], input=inputs, text=True)
    records = [list(map(int, row.split())) for row in result.splitlines()]
    with (BASE / tag / 'watch.csv').open('w') as stream:
        print('source,cycle,id,kind,x,y,goalX,goalY,voice,angle,frame,timer,burst', file=stream)
        for offset, index in enumerate((14, 16)):
            native = [row[1:] for row in records if row[0] == index]
            assert len(native) == 46
            diffs = []
            for cycle, actual in enumerate(native, 1):
                expected = actor_values(actors[cycle * 2 + offset])
                print('DOS', cycle, index, *expected, file=stream, sep=',')
                print('RE', cycle, index, *actual, file=stream, sep=',')
                if expected != actual:
                    diffs.append((cycle, expected, actual))
            print(' actor', index, 'cycles', 46-len(diffs), '/ 46, first differences', diffs[:2])


def compare(tag):
    seed, dos = read(tag)
    kind, floor, _, x, y, ax, ay, _ = Path('research/tr3/targets.txt').read_text().splitlines()[int(tag[0])].split()
    solo = int(tag.endswith('solo'))
    test = f'{kind} {floor} {x} {y} {ax} {ay} {solo} {seed} {"eoh".index(tag[1])}'
    records = replay(test)
    assert len(records) >= len(dos)
    correct = sum(a == b for a, b in zip(dos, records))
    print(tag, hex(seed), 'matching cycles', correct, '/', len(dos))
    for f, name in enumerate(FIELDS):
        diffs = [(i, a[f], b[f]) for i, (a, b) in enumerate(zip(dos, records), 1) if a[f] != b[f]]
        if diffs:
            print(f' {name} {len(diffs)} mismatches, first (cycle, DOS, RE) {diffs[0]}')
    with (BASE / tag / 'compare.csv').open('w') as stream:
        print('source,cycle,' + ','.join(FIELDS), file=stream)
        for i, (a, b) in enumerate(zip(dos, records), 1):
            print('DOS', i, *a, file=stream, sep=',')
            print('RE', i, *b, file=stream, sep=',')
    if solo:
        assert dos == records[:len(dos)], tag
    if tag[2:].startswith('group'):
        compare_group(tag, test)
    if tag[2:] == 'watch':
        compare_watch(tag, test)


if __name__ == '__main__':
    pair = ['6epair', '6opair', '6hpair']
    if set(pair) <= set(sys.argv[1:]):
        paired(pair)
    for tag in sys.argv[1:]:
        compare(tag)
