"""Log VGA and light tables after a diagnostic landing. Input and menu timing from geo3/arrival4."""
from concurrent.futures import ThreadPoolExecutor
from probe import at, hold, record, run
import struct
import sys

fields = (0x81e2, 0x81e6, 0x81ec, 0x81e4, 0x791c, 0x8ace, 0x7aa0,
          0x81ee, 0x7a9e, 0x81ac, 0x81f4, 0x8ab6, 0x8ab8, 0x81a8)
snapshot = """
 mov dx,offset fname-start+256
 mov ah,0x3c
 xor cx,cx
 int 0x21
 jc done
 mov bx,ax
 push ds
 mov ax,0xa000
 mov ds,ax
 xor dx,dx
 mov cx,64000
 mov ah,0x40
 int 0x21
 push fs
 pop ds
 mov dx,0x79de
 mov cx,0xd28
 mov ah,0x40
 int 0x21
 pop ds
 mov ah,0x3e
 int 0x21
"""


def set_pose(x, y, angle):
    return f"""mov word ptr fs:[0x7874],{x}
 mov word ptr fs:[0x7878],{y}
 mov word ptr fs:[0x81e2],{x}
 mov word ptr fs:[0x81e6],{y}
 mov word ptr fs:[0x81ec],{angle}
"""


def descend(level):
    choose = "mov word ptr fs:[0x4d2a],100\n mov word ptr fs:[0x4d2c],187"
    return (at(795, "lift", set_pose(12476, 7752, 128) + f" mov byte ptr fs:[0x791c],{level-2}")
            + " and word ptr fs:[0x81ac],0xfeff\n" + hold(796, 806, 0x48)
            + at(817, "press", "mov word ptr fs:[0x6dbc],0x9008\n " + choose)
            + at(819, "mouse", choose)
            + at(822, "click", choose + "\n mov word ptr fs:[0x6a44],0x1c0d")
            + at(837, "release", "mov word ptr fs:[0x6dbc],0x8f18\n mov word ptr fs:[0x6a44],0")
            + hold(822, 833, 0x1c) + hold(822, 833, 0x39))


starts = [(2112, 3648), (5056, 12480), (1216, 8896), (10560, 1344), (576, 5440), (9536, 2624), (192, 10304), (9280, 11328), (704, 12096), (9280, 12608), (9536, 5312), (6336, 2496), (12608, 5952), (5952, 9152), (2496, 8512), (10176, 5696), (3136, 6720), (6720, 12608), (192, 8640), (12608, 4544), (3520, 12096), (7872, 12608), (192, 320), (192, 8256), (5056, 192), (9792, 192), (9792, 12608), (192, 4800), (6208, 11328), (1472, 5440), (11456, 12608), (1856, 10048)]

def capture(level):
    heading = (level * 41) % 512
    commands = descend(level) if level > 1 else ""
    commands += at(875, "pose", set_pose(*starts[level-1], heading))
    if level == 21:
        commands += at(878, "door", set_pose(27 * 128 + 64, 94 * 128 + 64, heading))
    commands += at(888, "map", "or word ptr fs:[0x1018],0x100\n mov word ptr fs:[0x101c],8")
    name = f"worldB/{level}"
    data = run(name, record(commands, fields, 790, 940, save=snapshot, chunk=75), 940)
    row = struct.unpack_from("<14H", data, len(data)-28)
    print(level, row, flush=True)
    if row[4] % 256 + 1 != level or row[3] < 60 or row[5] == 0:
        raise ValueError(f"Unverified level {level}")


if __name__ == "__main__":
    def attempt(level):
        try:
            capture(level)
        except Exception as e:
            print("FAILED", level, e, flush=True)
            return level
    with ThreadPoolExecutor(4) as pool:
        failures = list(filter(None, pool.map(attempt, map(int, sys.argv[1:]) if sys.argv[1:] else range(1, 33))))
    if failures:
        sys.exit(f"Repeat unverified levels: {failures}")
