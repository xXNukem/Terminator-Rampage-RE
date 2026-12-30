"""Log D39Fh/D56Ah before clipping, on private copies of the VGA control views."""
from concurrent.futures import ThreadPoolExecutor
import csv
from pathlib import Path
import struct
import sys

root = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(root / "tools/tr006/uv"))
import vectors
from vectors import probe, world4

probe.LAB = root / "research/tr007"
targets = {"1-2": (3264, 320), "25-3": (3776, 832), "26-2": (10304, 1344),
           "31-2": (7872, 320), "26-0": (9920, 1472)}
if "--phase" in sys.argv:
    targets = {"16-2": (12096, 4672), "1-2": (3264, 320), "21-2": (5184, 9664),
               "22-2": (10176, 8512), "30-1": (8384, 1216), "19-1": (7232, 7232)}
if "--clip" in sys.argv:
    targets = {"30-1": (8384, 1216), "19-1": (7232, 7232),
               "26-2": (10304, 1344), "31-2": (7872, 320)}
with (probe.LAB / "scene6/views.csv").open() as stream:
    views = {record["id"]: record for record in csv.DictReader(stream)}


def trace(key):
    row = views[key]
    level = int(key.split("-")[0])
    target_x, target_y = targets[key]
    x, y, angle = (int(row[name]) for name in ("pivotX", "pivotY", "yaw"))
    commands = world4.descend(level) if level > 1 else ""
    commands += probe.at(860, "install", """
 cmp word ptr fs:[0x8b6e],0
 jne install
 mov word ptr fs:[0x8b6c],offset observe-start+256
 mov word ptr fs:[0x8b6e],cs""")
    if key.endswith("-0"):
        commands += probe.at(875, "pose", world4.set_pose(x, y, angle))
        commands += probe.at(888, "map", "or word ptr fs:[0x1018],0x100\n mov word ptr fs:[0x101c],8")
    else:
        commands += vectors.pose(878, 0, (x, y, angle))

    fields = (0x81e2, 0x81e6, 0x81ec, 0x81e4, 0x791c, 0x8ace)
    sample = (0x81e2, 0x81e6, 0x81ec, 0x65d0, 0x65d2, 0x65ca, 0x65cc, 0x65d8, 0x65e0, 0x8ba9)
    if "--clip" in sys.argv:
        sample += (0x66a8, 0x66aa, 0x66ac, 0x66ae, 0x8b14, 0x961e, 0x8ad4)
    phase = "--phase" in sys.argv
    if phase:
        sample += (0x8ace, 0x65ce)
    count = len(sample) + (4 if phase else 1)
    extra = """
 mov bx,[0x8b14]
 mov ax,[bx+0xd]
 stosw
 mov ax,[bx+2]
 stosw
 mov ax,[bx+0xf]
 stosw
""" if phase else ""
    observe = f"""
observe:
 pushf
 pusha
 push es
 cmp word ptr [0x65d0],{target_x}
 jne observed
 cmp word ptr [0x65d2],{target_y}
 jne observed
 push cs
 pop es
 cld
 mov di,3584
 stosw
""" + "".join(f" mov ax,[{addr}]\n stosw\n" for addr in sample) + extra + """
observed:
 pop es
 popa
 popf
 .byte 0xcb
"""
    end = 1002 if phase else 940 if key.endswith("-0") else 972
    record = probe.record(commands, fields + (0,) * count, 790, end,
                          extra=f" sub di,{2 * count}\n mov si,3584\n mov cx,{count}\n rep movsw")
    folder = ("sprites/phase-" if phase else "sprites/trace-") + key
    if key == "26-0":
        folder += "-static"
    if "--clip" in sys.argv:
        folder += "-clip"
    path = probe.LAB / folder / "dos/READ.RAW"
    data = path.read_bytes() if "--read" in sys.argv else probe.run(folder, record + observe, end)
    rows = list(struct.iter_unpack(f"<{len(fields) + count}h", data))
    eye = (int(row["eyeX"]), int(row["eyeY"]), angle)
    records = sorted({entry[len(fields):] for entry in rows
                      if entry[4] % 256 == level - 1 and entry[:4] == (*eye, 60)
                      and entry[len(fields) + 1:len(fields) + 4] == eye})
    if not records:
        raise RuntimeError(f"No matching DOS projection for {key}")
    if phase:
        count = {"1-2": 9, "16-2": 14, "21-2": 14, "22-2": 14}.get(key)
        if count:
            for record in records:
                draw, frame, packed, offset, flags = record[-5:]
                assert (packed >> 8) & 127 == count
                assert (draw & 255) % count == frame == (packed & 255)
        print(key, "draws", len(records), "verified period", count, "last", rows[-1], flush=True)
    else:
        print(key, "observed", records, "last", rows[-1], flush=True)


if __name__ == "__main__":
    keys = [k for k in sys.argv[1:] if k in targets] or list(targets)
    with ThreadPoolExecutor(2) as pool:
        list(pool.map(trace, keys))
