"""Private multi-camera fixtures. Each floor uses its own DOSBox-X process and files."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import csv
import importlib.util
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
LAB = ROOT / "research/tr005"
sys.path.insert(0, str(ROOT / "tools/tr004"))
import probe
probe.LAB = LAB
spec = importlib.util.spec_from_file_location("world4", ROOT / "tools/tr004/world.py")
world4 = importlib.util.module_from_spec(spec)
spec.loader.exec_module(world4)

# Store VGA, original raw and active light tables, then shading translations,
# the DAC, and the complete enemy table. Only DAC read position changes.
save = world4.snapshot.replace(" pop ds\n mov ah,0x3e", """ mov ax,fs:[0x8ad4]
 mov ds,ax
 xor dx,dx
 mov cx,4096
 mov ah,0x40
 int 0x21
 push fs
 pop ds
 mov dx,0x1012
 mov cx,2812
 mov ah,0x40
 int 0x21
 pop ds
 push es
 push cs
 pop es
 mov di,3000
 mov dx,0x3c7
 xor al,al
 out dx,al
 mov dx,0x3c9
 mov cx,768
 rep insb
 pop es
 mov dx,3000
 mov cx,768
 mov ah,0x40
 int 0x21
 inc byte ptr [fname-start+261]
 mov ah,0x3e""")
fields = world4.fields + (0x4f88,0x4f8c,0x4f90,0x4f92,0x1012,0x8ad4,0x7874,0x7878)
first, chunk, end = 790, 72, 1078


def turn(x, y, angle):
    # 1920h consumes a displacement of one pointer unit. 1A0Ch must
    # recompute the plane vectors at E77Eh after changing the yaw.
    return world4.set_pose(x, y, (angle-2)&511) + """ mov byte ptr fs:[0x6dce],0
 mov byte ptr fs:[0x6d87],0x54
 mov word ptr fs:[0x4d2a],161
 mov byte ptr fs:[0x6a9d],1
"""


def release(t, label, angle):
    return f""" cmp dx,{t+1}
 jb {label}
 cmp dx,{t+6}
 jae {label}
 cmp word ptr fs:[0x81ec],{angle}
 jne {label}
 mov byte ptr fs:[0x6a9d],0
{label}:
"""


def collect(level, retry):
    with (LAB/"views.csv").open() as fh:
        views = [r for r in csv.reader(fh) if int(r[0]) == level]
    commands = world4.descend(level) if level > 1 else ""
    for n, (_, _, x, y, angle, _, _) in enumerate(views):
        # Exclude mobile enemies for the three new material references.
        # Force the active sector invalid until DOS has committed the new eye.
        t = first + (n+1)*chunk + 16
        commands += probe.at(t, f"pose{n}", turn(int(x),int(y),int(angle)) +
            """ mov word ptr fs:[0x1012],0
 or word ptr fs:[0x1018],0x100
 mov word ptr fs:[0x101c],8
 mov word ptr fs:[0x86ff],0xffff""")
        commands += release(t,f"released{n}",angle)
        commands += probe.at(t+6, f"reset{n}", "mov byte ptr fs:[0x6a9d],0\n mov word ptr fs:[0x86ff],0xffff")
    name = f"turn/{level}"
    path = LAB/name/"dos"
    if not retry:
        data = probe.run(name,probe.record(commands,fields,first,end,save=save,chunk=chunk),end)
    else:
        data = (path/"READ.RAW").read_bytes()
    assert len(data) == 2*len(fields)*(end-first), len(data)
    for n, (_, _, x, y, angle, kind, _) in enumerate(views):
        row = struct.unpack_from(f"<{len(fields)}H",data,2*len(fields)*((n+2)*chunk-1))
        assert row[4]%256+1 == level and row[3] == 60 and row[5] > 0 and row[18] == 0, row
        assert row[2] == int(angle) and abs(row[0]-int(x)) <= 15 and abs(row[1]-int(y)) <= 15, row
        assert (path/f"SHOT0{n+1}.RAW").stat().st_size == 75044
        print(level,n,kind,*row,flush=True)


def attempt(level):
    try:
        collect(level, "--read" in sys.argv)
    except Exception as e:
        print("FAILED",level,repr(e),flush=True)
        return level


if __name__ == "__main__":
    levels = [int(a) for a in sys.argv[1:] if a.isdigit()] or range(1,33)
    with ThreadPoolExecutor(3) as pool:
        failed = list(filter(None,pool.map(attempt,levels)))
    if failed:
        sys.exit(f"Unverified floors {failed}")
