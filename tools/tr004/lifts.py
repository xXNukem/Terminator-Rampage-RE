"""1->2->1->2. Ammo pickup by movement. Seed one open door, one removed sofa,
one killed actor and one damaged actor independently of the transition."""
from world import set_pose, descend
from probe import LAB, at, hold, record, run
import csv
import struct
import sys

fields = dict(level=0x791c, record=0xf79, x=0x81e2, y=0x81e6, heading=0x81ec,
              cycle=0x8ace, ammo=0xf9c, owned=0xf92, parts=0xf98, enemies=0x1012,
              first=0x1032, second=0x104e, hp=0x1044, dead=0x2415, map=0x9618,
              pickup=0, door=0, sofa=0)
extra = """ sub di,6
 push ds
 mov ds,fs:[0x9618]
 mov ax,[0x1e20]
 stosw
 mov ax,[0x1c26]
 stosw
 mov ax,[0x852]
 stosw
 pop ds"""
commands = at(802, "ammo", set_pose(2112, 3904, 0))
# In the second fixture the door is still in motion on departure.
late = "--late" in sys.argv
commands += at(838 if late else 820, "clear", """push ds
 mov ds,fs:[0x9618]
 mov word ptr [0x852],0
 or word ptr [0x1c26],0xf00
 pop ds
 or word ptr fs:[0x1032],1
 mov word ptr fs:[0x1044],7""")
transition = descend(2)
for t in range(839, 790, -1):
    transition = transition.replace(str(t), str(t+45))
commands += transition
for t in (944, 1034):
    commands += at(t, f"turn{t}", "mov word ptr fs:[0x81ec],128") + hold(t+2, t+10, 0x48)
start, end = 790, 1110
if __name__ == "__main__":
    name = "liftsLate" if late else "lifts"
    path = LAB / name
    data = (path/"dos/READ.RAW").read_bytes() if "--read" in sys.argv else run(
        name, record(commands, fields.values(), start, end, extra=extra, chunk=80), end)
    with (path / "state.csv").open("w") as out:
        writer = csv.writer(out)
        writer.writerow(["pulse", *fields])
        for pulse, row in enumerate(struct.iter_unpack(f"<{len(fields)}H", data), start):
            writer.writerow([pulse, *row])
            if pulse in (801, 818, 830, 840, 849, 915, 943, 960, 1020, 1050, 1109) or pulse > start and row[0] != prev:
                print(pulse, *row[:10], *(hex(a) for a in row[10:]))
            prev = row[0]
    rows = list(struct.iter_unpack(f"<{len(fields)}H", data))
    transitions = [i for i in range(1,len(rows)) if rows[i-1][0] != rows[i][0]]
    assert [rows[i][0] & 255 for i in transitions] == [1, 0, 1]
    outgoing, restored = rows[transitions[0]-1], rows[transitions[1]+12]
    assert (outgoing[16] & 0xf00 != 0) == late
    assert outgoing[15] == outgoing[17] == 0 and outgoing[12] == 7
    assert outgoing[6] == restored[6] == rows[-1][6] and restored[6] > rows[0][6]
    assert restored[15:] == rows[0][15:]
    assert restored[10] & 1 and restored[12] == rows[0][12]
    print("Door", hex(outgoing[16]), "->", hex(restored[16]), "on return")
