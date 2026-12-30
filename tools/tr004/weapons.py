"""Collect weapon timer, input and inventory at every BIOS pulse."""
from probe import LAB, at, hold, key, record, run
import csv
import struct
import sys

fields = dict(cycle=0x8ace, timer=0x151, flags=0x81ac, gun=0xf90, owned=0xf92,
              pending=0x1004, phase=0x1018, frame=0x101a, queue=0x6a44, parts=0xf98,
              shells=0xf9a, bullets=0xf9c, g0=0xf9e, g1=0xfa0, g2=0xfa2, power=0xfa4,
              light=0x81f4, buttons=0x6d8d)
start, end = 790, 1590
commands = at(800, "stock", "mov word ptr fs:[0xf92],255\n mov word ptr fs:[0xf98],0x3fff")
for i in range(8):
    t = 810 + i * 96
    commands += key(t, 0x83 + i)
    commands += key(t+29, 0x64) + hold(t+29, t+33, 0x20)
    commands += key(t+35, 0x44) + hold(t+35, t+39, 0x20)
    commands += hold(t+43, t+49, 0x1c) + hold(t+50, t+64, 0x1c)
    commands += key(t+45, 0x64) + hold(t+45, t+48, 0x20)
if __name__ == "__main__":
    tag = "weapons" + (sys.argv[1] if len(sys.argv) > 1 else "")
    if "--read" in sys.argv:
        data = (LAB / tag / "dos/READ.RAW").read_bytes()
    else:
        data = run(tag, record(commands, fields.values(), start, end, chunk=80), end)
    with (LAB / tag / "state.csv").open("w") as out:
        writer = csv.writer(out)
        writer.writerow(["pulse", *fields])
        for pulse, row in enumerate(struct.iter_unpack(f"<{len(fields)}H", data), start):
            writer.writerow([pulse, *row])
            if pulse == start or row[3:16] != prev[3:16]:
                print(pulse, *row)
            prev = row
    rows=list(struct.iter_unpack(f"<{len(fields)}H",data))
    for gun in range(8):
        for offset in (29,35,45):
            pulse=810+96*gun+offset
            before,after=rows[pulse-start],rows[pulse+3-start]
            assert before[3]==after[3]==1<<gun
            assert before[4]==after[4]==255 and before[9]==after[9]==0x3fff
    print("24 d/D probes preserved the active gun and inventory masks")
