"""Trace the live BIOS time, generator and three real lift transits in private copies."""
from pathlib import Path
import struct
import sys
import csv

root = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root / "tools/tr004"))
import probe
probe.LAB = root / "research/tr005"
import lifts

fields = dict(cursor=0x4f88, segment=0x4f8a, left=0x4f8c, total=0x4f8e,
              residueLo=0x4f90,residueHi=0x4f92,floor=0x791c, cycle=0x8ace, ammo=0xf9c,
              biosLo=0, biosHi=0, time=0)
extra = """ sub di,6
 push ds
 xor ax,ax
 mov ds,ax
 mov ax,[0x46c]
 stosw
 mov ax,[0x46e]
 stosw
 pop ds
 mov ax,dx
 stosw"""
# DX is the pulse ordinal throughout the logging block.
start,end=160,1360
name="clock"
path=probe.LAB/name
raw=(path/"dos/READ.RAW").read_bytes() if "--read" in sys.argv else probe.run(
    name,probe.record(lifts.commands,fields.values(),start,end,extra=extra,chunk=120),end)
rows=list(struct.iter_unpack("<12H",raw))
with (path/"bios.csv").open("w") as out:
    table=csv.writer(out)
    table.writerow(fields)
    table.writerows(rows)

prior=None
for r in rows:
    if r[:8] != prior:
        if prior is None or r[:7] != prior[:7]:
            print(r[-1],*(r[:4]), hex(r[4]+65536*r[5]),1+(r[6]&255),r[7],r[8],r[9]+65536*r[10])
        prior=r[:8]
i=next(i for i,r in enumerate(rows) if r[1] and r[3]==512 and not r[0])
first=rows[i]
residue=first[4]+65536*first[5]
origin=(pow(0x006d002d,-512,2**32)*residue)%(2**32)
print("Initial clock",origin,first[-1],first[9]+65536*first[10])
assert (first[9]+65536*first[10]-1)|1 == origin
assert len(rows)==end-start and rows[-1][-1]==end-1
assert [r[6]&255 for i,r in enumerate(rows) if r[-1]>800 and r[6]!=rows[i-1][6]]==[1,0,1]
