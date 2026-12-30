"""Log the two projected DOS endpoints without modifying a renderer."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[3]
LAB = ROOT / "research/tr006"
sys.path.insert(0, str(ROOT / "tools/tr005"))
import world
from world import probe, world4

probe.LAB = LAB
# The first three entries reproduce the six-page probes from TR-005 floor 1.
addresses = (0x81e8, 0x81ea, 0x8b06, 0x8b08, 0x66a8, 0x66aa, 0x66ac, 0x66ae,
             0x961e, 0x964e, 0x8976, 0x4dc8, 0x4d40, 0x4d3e, 0x4dca, 0x8702)
views = [(4288, 576, 384), (3136, 192, 128), (8128, 192, 0),
         (8129, 193, 0), (8129, 193, 1), (8129, 193, 40),
         (8129, 193, 471), (8129, 193, 511)]
fields = world.fields + addresses
# After the 75044 bytes of TR-005 store the far pointer lists of screen-edge
# coordinates at DS:8B90 (ceiling) and DS:8B94 (floor), 100 rows per list.
payload = """
 push ds
 mov dx,fs:[0x8b90]
 mov ds,fs:[0x8b92]
 mov cx,800
 mov ah,0x40
 int 0x21
 mov dx,fs:[0x8b94]
 mov ds,fs:[0x8b96]
 mov cx,800
 mov ah,0x40
 int 0x21
 pop ds
"""
save = world.save.replace(' inc byte ptr [fname', payload + ' inc byte ptr [fname')


def pose(t, index, coords):
    x, y, angle = coords
    return (probe.at(t, f"pose{index}", world.turn(x, y, angle) + """
 mov word ptr fs:[0x1012],0
 or word ptr fs:[0x1018],0x100
 mov word ptr fs:[0x101c],8
 mov word ptr fs:[0x86ff],0xffff""")
        + world.release(t, f"released{index}", angle)
        + probe.at(t+6, f"reset{index}", "mov byte ptr fs:[0x6a9d],0\n mov word ptr fs:[0x86ff],0xffff"))


def capture():
    name = "uv/vectors"
    folder = LAB / name / "dos"
    if "--read" not in sys.argv:
        commands = "".join(pose(878 + 72 * i, i, v) for i, v in enumerate(views))
        end = 790 + (len(views) + 1) * 72
        probe.run(name, probe.record(commands, fields, 790, end, save=save, chunk=72), end)
    for i, coords in enumerate(views):
        state = (folder / "READ.RAW").read_bytes()
        off = 2 * len(fields) * ((i+2)*72-1)
        row = struct.unpack_from(f"<{len(fields)}H", state, off)
        assert row[2:4] == (coords[2], 60) and row[20:22] == coords[:2] and row[18] == 0, row
        raw = (folder / f"SHOT0{i+1}.RAW").read_bytes()
        assert len(raw) == 76644
        print(i, row[:6], row[-len(addresses):], struct.unpack_from("<4h", raw, 75044+78*8),
              struct.unpack_from("<4h", raw, 75844+41*8))


if __name__ == "__main__":
    capture()
