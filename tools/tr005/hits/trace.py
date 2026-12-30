"""Capture per-draw sprite order, central colour indices and RNG on fresh DOSBox-X copies."""
import argparse
from datetime import datetime
from zoneinfo import ZoneInfo
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import time

ROOT = Path("research/tr005").resolve()
OLD = Path("research/tr3").resolve()
WORK = ROOT / "hits"
ASSEMBLER = Path("research/geo3/arrival4/probe.py").resolve()
KEYS = "space , enter , , esc , esc , , space , , enter , n , , t e d , enter , , n , , , , , , , , , , ,"
POINTER = {2: 0x134A, 3: 0x111A, 4: 0x155E, 5: 0x11C2, 6: 0x157A}
OFFSETS = (0x791C, 0xF7A, 0x81EC, 0x1014, 0x2926, 0x81E2, 0x81E6, 0x81E4,
           0x7874, 0x7878, 0x8ACE, 0x1012, 0xF90, 0xF94, 0xF96, 0x1018, 0x101A,
           0x4F88, 0x4F90, 0x4F92, 0x4F8C, 0x4F8E, 0x1B20, 0x8970, 0x292A, 0x81AC)
# INT 1Ch records 110 x 80 bytes at offset 2048. 512 queue words follow at
# 10848, then the original host timer and the selected start time. Draws at
# 12288 + 1024*n store 16 header words, two 200-byte columns and 12 x 24 words.
START, FIRST, STRIDE, DRAW, SIZE = 2048, 866, 80, 12288, 12288

def timer(tag):
    original = OLD / tag if tag.startswith("sweep") else ROOT.parent / "tr004/hits" / tag
    pref = next((original / "Library/Preferences").glob("DOSBox-X * Preferences"))
    stamp = datetime.fromtimestamp(pref.stat().st_mtime, ZoneInfo("Europe/Madrid"))
    return (stamp.hour * 3600 + stamp.minute * 60 + stamp.second) * 1193182 // 65536


def source(kind, dx, dy, start):
    raw = (OLD / f"sweep{kind}/probe.s").read_text()
    record = (OLD / "targets.txt").read_text().splitlines()[kind].split()
    px, py = map(int, record[3:5])
    raw = raw.replace(f"],{px}\n", f"],{px + dx}\n").replace(f"],{py}\n", f"],{py + dy}\n")
    raw = raw.replace("mov dx,360", "mov dx,1040").replace("mov word ptr [986],0", "nop")
    startcode = """
 push fs
 xor ax,ax
 mov fs,ax
 mov eax,fs:[0x46c]
 mov [11872],eax
"""
    if start is not None:
        startcode += f" mov dword ptr fs:[0x46c],{start}\n"
    startcode += """
 mov eax,fs:[0x46c]
 mov [11876],eax
 pop fs
 push es
 push ds
 pop es
 xor ax,ax
 mov di,12288
 mov cx,2048
 cld
 rep stosw
 pop es
"""
    raw = raw.replace("start:\n", "start:\n" + startcode, 1)
    raw = raw.replace(" cmp dx,866\n", """
 cmp dx,860
 jne installed
 mov ax,fs:[0x8b50]
 cmp ax,0x43e6
 jne installed
 mov [paint-start+256],ax
 mov ax,fs:[0x8b52]
 mov [paint-start+258],ax
 mov word ptr fs:[0x8b50],offset clipped-start+256
 mov word ptr fs:[0x8b52],cs
installed:
 cmp dx,866
""", 1)
    record = raw.split(" imul di,di,32")[0]
    record += """
 imul di,di,80
 add di,2048
 push ds
 pop es
 cld
"""
    record += "".join(f" mov ax,fs:[{addr}]\n stosw\n" for addr in OFFSETS)
    record += f"""
 push ds
 push fs
 pop ds
 mov si,{POINTER[kind]}
 mov cx,14
 rep movsw
 cmp dx,850
 jne logged
 mov ds,[0x4f8a]
 xor si,si
 mov di,10848
 mov cx,512
 rep movsw
logged:
 pop ds
tick:
 inc word ptr [ticks-start+256]
 mov ax,[ticks-start+256]
 sub ax,866
 cmp ax,94
 je writevideo
 ja done
 and ax,7
 jne done
 cmp word ptr [ticks-start+256],866
 je done
writevideo:
 mov dx,offset fname-start+256
 mov ah,0x3c
 xor cx,cx
 int 0x21
 jc done
 inc byte ptr [fname-start+261]
 cmp byte ptr [fname-start+261],58
 jne tens
 inc byte ptr [fname-start+260]
 mov byte ptr [fname-start+261],48
tens:
 mov bx,ax
 mov dx,12288
 mov cx,4096
 mov ah,0x40
 int 0x21
 mov ah,0x3e
 int 0x21
 push ds
 pop es
 xor ax,ax
 mov di,12288
 mov cx,2048
 cld
 rep stosw
 cmp word ptr [ticks-start+256],960
 jne done
"""
    record += " mov dx,offset memname-start+256" + raw.split(" mov dx,offset memname-start+256")[1]
    record = record.replace("mov dx,1024", "mov dx,2048").replace("mov cx,3520", f"mov cx,{SIZE-START}")
    record += """
paint: .long 0
clipped:
 .byte 0x2e,0xff,0x1e
 .word paint-start+256
 pushf
 pusha
 push ds
 push es
 cld
 mov ax,cs:[ticks-start+256]
 sub ax,866
 cmp ax,93
 ja skip
 mov si,[0x8bae]
 mov bx,[0x65ca]
 cmp bx,170
 jge outside
 add bx,[0x65d8]
 cmp bx,150
 jg inside
outside:
 cmp word ptr [si+0x12],""" + str(POINTER[kind]) + """
 jne skip
inside:
 push cs
 pop es
 mov di,ax
 shr di,1
 and di,3
 shl di,10
 add di,12288
 mov bp,di
 mov bx,es:[di+2]
 cmp bx,12
 jae skip
 stosw
 inc bx
 mov ax,bx
 stosw
"""
    record += "".join(f" mov ax,[{addr}]\n stosw\n" for addr in
                      (0x81EC, 0x81E2, 0x81E6, 0x81E4, 0x8ACE, 0x1014, 0x8970, 0x1B20, 0x2926,
                       0x292A, 0x4F88, 0xF90, 0x81AC, 0x8B14))
    record += """
 push si
 mov si,0x285e
 mov cx,100
 rep movsw
 push ds
 mov ds,[0x6694]
 mov si,160
 mov cx,200
video:
 movsb
 add si,319
 loop video
 pop ds
 pop si
 dec bx
 imul bx,bx,48
 add di,bx
 mov ax,si
 stosw
"""
    record += "".join(f" mov ax,[{addr}]\n stosw\n" for addr in
                      ("si+18", "si", "si+2", "si+4", "si+12", "si+15", "si+20", "si+22",
                       0x65CA, 0x65CC, 0x65D8, 0x65E0, 0x8970, 0x1B20, 0x2926, 0x292A, 0x8BA8,
                       0x65D0, 0x65D2, 0x65CE, 0x9248, 0x924A))
    record += """
 mov bx,[si+18]
 xor ax,ax
 or bx,bx
 jz noflags
 mov ax,[bx+20]
noflags:
 stosw
skip:
 pop es
 pop ds
 popa
 popf
 .byte 0xcb
"""
    return record


def run(name, kind, dx, dy, clock=None, modify=None, limit=56):
    start = timer(clock) if clock else None
    work = WORK / name
    work.mkdir(parents=True, exist_ok=False)
    shutil.copytree(ROOT / "original", work / "dos")
    raw = source(kind, dx, dy, start)
    if modify:
        raw = modify(raw)
    (work / "probe.s").write_text(raw)
    base = OLD / f"sweep{kind}"
    conf = (base / "dos.conf").read_text().replace(str(base),str(work))
    (work / "dos.conf").write_text(conf)
    subprocess.run([sys.executable, ASSEMBLER], cwd=work, check=True)
    assert (work / "dos/PROBE.COM").stat().st_size < START - 256
    env = dict(os.environ, HOME=str(work), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    cmd = ["dosbox-x", "-fastlaunch", "-time-limit",str(limit),"-conf","dos.conf","-c","probe",
           "-c","autotype -w 3 -p 1 " + KEYS, "-c","rampage.com","-c","exit"]
    print(name, "requested BIOS time", start, "from", clock, flush=True)
    with (work / "probe.log").open("wb") as stream:
        p = subprocess.Popen(cmd, cwd=work, stdout=stream, stderr=subprocess.STDOUT, env=env)
        try:
            for _ in range(limit*4):
                time.sleep(.5)
                if p.poll() is not None: break
                if stream.tell() > 200000: break
        finally:
            if p.poll() is None: p.kill()
            p.wait()
    data = (work / "dos/READ.RAW").read_bytes()
    assert len(data) == SIZE - START
    data += b"".join((work / f"dos/SHOT{i:02}.RAW").read_bytes() for i in range(12))
    seed = struct.unpack_from("<I",data,36)[0] * pow(0x6d002d,-512,2**32) % 2**32
    print(name, "BIOS",struct.unpack_from("<II",data,11872-START), "seed",seed, "draws",
          sum(data[i+2]!=0 for i in range(DRAW-START,len(data),1024)), flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("name")
    parser.add_argument("kind",type=int,choices=POINTER)
    parser.add_argument("dx",type=int)
    parser.add_argument("dy",type=int)
    parser.add_argument("--clock")
    args = parser.parse_args()
    run(**vars(args))
