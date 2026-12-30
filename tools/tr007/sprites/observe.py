"""Check actual source and destination indices before and after the DOS IMG draw."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import csv
import struct
import sys

root = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(root / "tools/tr006/uv"))
import vectors
from vectors import probe, world4

probe.LAB = root / "research/tr007"
with (probe.LAB / "scene6/views.csv").open() as stream:
    views = {record["id"]: record for record in csv.DictReader(stream)}
# Fixed anchor, destination pixel, source texel and image width.
params = {"30-1": (8384, 1216, 161, 31, 23, 23, 41),
          "19-1": (7232, 7232, 156, 47, 0, 8, 19),
          "26-2": (10304, 1344, 81, 103, 16, 26, 43),
          "31-2": (7872, 320, 160, 61, 37, 10, 72)}


def run(k):
    tx, ty, px, py, u, v, wide = params[k]
    row = views[k]
    x, y, a = (int(row[name]) for name in ("pivotX", "pivotY", "yaw"))
    level = int(k.split("-")[0])
    commands = world4.descend(level)
    commands += vectors.pose(878, 0, (x, y, a))
    # 8B6C is free. Chain the existing 8B50 and 81BA callbacks, preserving
    # flags, registers and caller stack. Samples live only in the probe.
    commands += probe.at(904, 'install', '''
 cmp word ptr fs:[0x8b6e],0
 jne install
 mov word ptr fs:[0x8b6c],offset before-start+256
 mov word ptr fs:[0x8b6e],cs
 mov eax,fs:[0x8b50]
 mov [oldafter-start+256],eax
 mov word ptr fs:[0x8b50],offset after-start+256
 mov word ptr fs:[0x8b52],cs
 mov eax,fs:[0x8b78]
 mov [oldfloor-start+256],eax
 mov word ptr fs:[0x8b78],offset floormark-start+256
 mov word ptr fs:[0x8b7a],cs
 mov eax,fs:[0x81ba]
 mov [oldworld-start+256],eax
 mov word ptr fs:[0x81ba],offset worldmark-start+256
 mov word ptr fs:[0x81bc],cs
''')
    observe = f'''
oldfloor: .long 0
floormark:
 pushf
 pusha
 push es
 mov es,[0x6694]
 movzx ax,byte ptr es:[{320*py+px}]
 mov cs:[3610],ax
 inc word ptr cs:[3612]
 pop es
 popa
 cmp word ptr cs:[oldfloor-start+258],0
 je empty
 popf
 .byte 0x2e,0xff,0x2e
 .word oldfloor-start+256
oldworld: .long 0
worldmark:
 pushf
 pusha
 push es
 mov es,[0x6694]
 movzx ax,byte ptr es:[{320*py+px}]
 mov cs:[3606],ax
 inc word ptr cs:[3608]
 pop es
 popa
 cmp word ptr cs:[oldworld-start+258],0
 je empty
 popf
 .byte 0x2e,0xff,0x2e
 .word oldworld-start+256
oldafter: .long 0
before:
 pushf
 pusha
 push es
 cmp word ptr [0x65d0],{tx}
 jne outpre
 cmp word ptr [0x65d2],{ty}
 jne outpre
 mov cs:[3584],ax
 mov bp,sp
 mov si,ss:[bp+28]
 mov ax,es:[si+4]
 mov cs:[3586],ax
 mov ax,es:[si+6]
 mov cs:[3588],ax
 movzx ax,byte ptr es:[si+{12+v*wide+u}]
 mov cs:[3590],ax
 mov es,[0x6694]
 movzx ax,byte ptr es:[{320*py+px}]
 mov cs:[3592],ax
 mov ax,fs
 mov cs:[3598],ax
 mov ax,[0x643a+{2*py}]
 mov cs:[3600],ax
 inc word ptr cs:[3602]
outpre:
 pop es
 popa
 popf
 .byte 0xcb
after:
 pushf
 pusha
 push es
 cmp word ptr [0x65d0],{tx}
 jne outpost
 cmp word ptr [0x65d2],{ty}
 jne outpost
 mov es,[0x6694]
 movzx ax,byte ptr es:[{320*py+px}]
 mov cs:[3594],ax
 mov ax,0xa000
 mov es,ax
 movzx ax,byte ptr es:[{320*py+px}]
 mov cs:[3596],ax
 movzx ax,byte ptr [0x785d]
 mov cs:[3614],ax
 mov ax,[0x81aa]
 mov cs:[3616],ax
 movzx bx,byte ptr [0x95fc]
 imul bx,bx,5
 movsx ax,byte ptr [bx-0x7450]
 mov cs:[3618],ax
 inc word ptr cs:[3604]
outpost:
 pop es
 popa
 cmp word ptr cs:[oldafter-start+258],0
 je empty
 popf
 .byte 0x2e,0xff,0x2e
 .word oldafter-start+256
empty:
 popf
 .byte 0xcb
'''

    count = 18
    fields = (0x81e2, 0x81e6, 0x81ec, 0x81e4, 0x791c, 0x8ace, 0x6694, 0x8ad4)
    end = 984
    extra = f" sub di,{2 * count}\n mov si,3584\n mov cx,{count}\n rep movsw"
    code = probe.record(commands, fields + (0,) * count, 790, end, extra=extra)
    tag = "sprites/ordered-" + k
    path = probe.LAB / tag / "dos/READ.RAW"
    data = path.read_bytes() if "--read" in sys.argv else probe.run(tag, code + observe, end)
    rows = list(struct.iter_unpack(f"<{len(fields) + count}H", data))
    eye = (int(row["eyeX"]), int(row["eyeY"]), a, 60)
    final = rows[-1]
    assert final[:4] == eye and final[4] % 256 == level - 1
    assert final[9] == wide and final[16] == py * 320 and final[17] == final[18]
    assert final[17] > 0 and final[20] > 0
    assert final[7] == final[15]
    original = root / "research/tr005/turn" / str(level) / "dos" / f"SHOT0{k[-1]}.RAW"
    assert original.read_bytes()[py * 320 + px] == final[14] == final[19]
    print(k, "floor", final[21], "visits", final[22], "stage", final[23],
          "mode", final[24], "Y", final[25], flush=True)
    assert final[23] == 3 and not (final[24] & 0x20) and 0 < final[25] < 128
    # B038h is between the two plane passes. A later wall can replace
    # the floor pixel before B0EFh. Preserve the observed intermediate
    # value independently of the final reference.
    assert final[21] == {'19-1': 234, '26-2': 112, '30-1': 112, '31-2': 51}[k]
    # Optional independent source labels from tools/tr007/diagnostics.py.
    for backend in ("cpu", "metal"):
        labels = probe.LAB / "color/history" / f"{k}.{backend}"
        if labels.exists():
            start = (py * 320 + px) * 3
            assert labels.read_bytes()[start] == final[19]
    print(k, "source", final[11], "row", final[8] // 256, "before", final[12],
          "after", final[13], "VGA", final[14], "81BA", final[19],
          "calls", final[17], final[18], final[20], flush=True)


if __name__ == "__main__":
    with ThreadPoolExecutor(2) as pool:
        list(pool.map(run, [k for k in params if k in sys.argv] or list(params)))
