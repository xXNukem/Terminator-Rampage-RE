"""Private DOSBox-X fixture. Build a 16-bit INT 1Ch logger with clang, no game code in the probe."""
from pathlib import Path
import math
import os
import re
import shutil
import struct
import subprocess

ROOT = Path(__file__).resolve().parents[2]
LAB = ROOT / "research/tr004"
KEYS = "space , enter , , esc , esc , , space , , enter , n , , t e d , enter , , n"


def at(tick, label, commands):
    return f" cmp dx,{tick}\n jne {label}\n {commands}\n{label}:\n"


def hold(begin, end, scan):
    return (f" cmp dx,{begin}\n jb skip{begin}_{scan}\n cmp dx,{end}\n"
            f" setb byte ptr fs:[{0x6a49 + scan}]\nskip{begin}_{scan}:\n")


def key(tick, value):
    return at(tick, f"k{tick}", f"""mov bx,fs:[0x69dc]
 cmp bx,0x6a44
 jne write{tick}
 mov bx,0x69e0
write{tick}:
 mov byte ptr fs:[bx],{value}
 inc bx
 mov fs:[0x69dc],bx
 inc word ptr fs:[0x6a44]""")


def record(commands, fields, start, end, save="", extra="", chunk=None):
    count = chunk or (end - start)
    assert (end - start) % count == 0
    size = 2 * len(fields) * count
    assert 0 < size < 59000
    fields_code = "".join(f" mov ax,fs:[{a}]\n stosw\n" for a in fields)
    return f""".code16
.intel_syntax noprefix
.org 256
start:
 mov ax,0x351c
 int 0x21
 mov [old-start+256],bx
 mov [old-start+258],es
 mov dx,offset handler-start+256
 mov ax,0x251c
 int 0x21
 mov dx,{(size + 4096 + 15) // 16}
 mov ax,0x3100
 int 0x21
old: .long 0
ticks: .word 0
target: .word 0
index: .word 0
memname: .asciz "READ0.RAW"
fname: .asciz "SHOT00.RAW"
handler:
 pushf
 pusha
 push ds
 push es
 push fs
 push cs
 pop ds
 cld
 mov dx,[ticks-start+256]
 cmp dx,{end}
 jae done
 inc word ptr [ticks-start+256]
 cmp dx,{start}
 jb done
 mov ax,[target-start+256]
 test ax,ax
 jnz found
 mov ax,0x1d00
scan:
 mov fs,ax
 cmp dword ptr fs:[0x3420],0x65726542
 jne nextds
 cmp dword ptr fs:[0x2e3b],0x6d696b53
 jne nextds
 mov [target-start+256],ax
 jmp found
nextds:
 inc ax
 cmp ax,0x3000
 jb scan
 jmp done
found:
 mov fs,ax
{commands}
 mov di,[index-start+256]
 imul di,di,{2 * len(fields)}
 add di,4096
 push ds
 pop es
{fields_code}
{extra}
 inc word ptr [index-start+256]
 cmp word ptr [index-start+256],{count}
 jb done
 mov word ptr [index-start+256],0
{save}
 mov dx,offset memname-start+256
 mov ah,0x3c
 xor cx,cx
 int 0x21
 jc done
 inc byte ptr [memname-start+260]
 mov bx,ax
 mov dx,4096
 mov cx,{size}
 mov ah,0x40
 int 0x21
 mov ah,0x3e
 int 0x21
done:
 pop fs
 pop es
 pop ds
 popa
 popf
 .byte 0x2e,0xff,0x2e
 .word old-start+256
"""


def compile_probe(work, source):
    (work / "probe.s").write_text(source)
    offsets = r"([a-z]+)-start\+(\d+)"
    code = re.sub(offsets, r".L\1_\2", source)
    for k, v in sorted(set(re.findall(offsets, source))):
        code += f"\n.set .L{k}_{v}, {k}-start+{v}\n"
    subprocess.run(["clang", "--target=i386-unknown-linux", "-c", "-x", "assembler",
                    "-", "-o", "probe.o"], cwd=work, input=code.encode(), check=True)
    raw = (work / "probe.o").read_bytes()
    offset = struct.unpack_from("<I", raw, 32)[0]
    for k in range(struct.unpack_from("<H", raw, 48)[0]):
        h = struct.unpack_from("<10I", raw, offset + k * 40)
        if h[1:3] == (1, 6):
            assert 256 < h[5] < 3000
            (work / "dos/PROBE.COM").write_bytes(raw[h[4]+256:h[4]+h[5]])
            return
    raise RuntimeError("Missing .text")


def run(name, source, end, keys=KEYS, cycles=30000):
    work = LAB / name
    work.mkdir(parents=True, exist_ok=True)
    data = LAB / "original"
    shutil.copytree(data if data.exists() else Path.home() / "Desktop/RAMPAGE",
                    work / "dos", dirs_exist_ok=True)
    for pattern in ("READ*.RAW", "SHOT*.RAW"):
        for previous in (work / "dos").glob(pattern):
            previous.unlink()
    compile_probe(work, source)
    (work / "dos.conf").write_text(f"""[sdl]
output=surface
[dosbox]
captures={work}
[joystick]
joysticktype=none
[cpu]
core=normal
cycles=fixed {cycles}
[autoexec]
mount c "{work / 'dos'}"
c:
""")
    limit = math.ceil(end / 18.2) + 4
    with (work / "dosbox.log").open("wb") as stream:
        subprocess.run(["dosbox-x", "-fastlaunch", "-time-limit", str(limit),
                        "-conf", "dos.conf", "-c", "probe",
                        "-c", "autotype -w 3 -p 1 " + keys, "-c", "rampage.com", "-c", "exit"],
                       cwd=work, env=dict(os.environ, HOME=str(work), SDL_VIDEODRIVER="dummy",
                                          SDL_AUDIODRIVER="dummy"),
                       stdout=stream, stderr=stream, timeout=limit + 45)
    files = sorted((work / "dos").glob("READ?.RAW"))
    if not files:
        raise RuntimeError(f"No records in {work}")
    data = b"".join(p.read_bytes() for p in files)
    (work / "dos/READ.RAW").write_bytes(data)
    return data
