"""Original V-TEC display and keyboard queue while carrying a partial set."""
from probe import LAB, at, hold, key, record, run
import csv
import struct
import sys

fields = dict(cycle=0x8ace, key=0x6a44, scan=0x6a69, gun=0xf90, owned=0xf92,
              parts=0xf98, card=0xf79, bullets=0xf9c, phase=0x1018, kind=0xfa6)
commands = at(805, "stock", """mov word ptr fs:[0xf92],127
 mov word ptr fs:[0xf98],0x143
 or byte ptr fs:[0xf79],0x80""")
commands += key(815, 0x76)
for t in (840, 857, 889, 930):
    commands += key(t, 0x64 if t in (840, 889) else 0x44) + hold(t, t+4, 0x20)
commands += key(900, 0x89)
start, end = 790, 970
if __name__ == "__main__":
    path = LAB / "drop"
    data = (path/"dos/READ.RAW").read_bytes() if "--read" in sys.argv else run(
        "drop", record(commands, fields.values(), start, end), end)
    with (path / "state.csv").open("w") as out:
        writer = csv.writer(out)
        writer.writerow(["pulse", *fields])
        for pulse, row in enumerate(struct.iter_unpack(f"<{len(fields)}H", data), start):
            writer.writerow([pulse, *row])
            if pulse in (805, 814, 815, 821, 839, 840, 847, 857, 862, 884, 889, 897, 900, 927, 930, 936, 962):
                print(pulse, *row)
            if pulse > 805:
                assert row[4:6] == (127, 0x143) and row[6] & 0x80 and row[7] == 643
