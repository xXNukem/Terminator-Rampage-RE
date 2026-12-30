"""Correlate the compressed lamp list with an actor by position and frame."""
from probe import LAB, at, run, record
from world import descend, starts, set_pose
import csv
import struct
import sys
fields = dict(level=0x791c, cycle=0x8ace, count=0x7a9e, x=0x79de, y=0x79e0,
              radius=0x79e2, genX=0x791e,genY=0x7920,genR=0x7922,ref=0, flags=0, family=0, slot=0)
extra = """ sub di,8
 mov cx,fs:[0x1012]
 cmp cx,100
 ja unmatched
 jcxz unmatched
 mov si,0x101e
 mov ax,fs:[0x791e]
 mov bx,fs:[0x7920]
search:
 cmp ax,fs:[si]
 jne advance
 cmp bx,fs:[si+4]
 jne advance
 mov ax,si
 stosw
 mov ax,fs:[si+0x14]
 stosw
 mov ax,fs:[si+0x18]
 stosw
 mov ax,fs:[si+0x1a]
 stosw
 jmp logged
advance:
 add si,28
 loop search
unmatched:
 xor ax,ax
 stosw
 stosw
 stosw
 stosw
logged:
"""
start,end=790,1090
if __name__ == "__main__":
    level=int(sys.argv[1])
    commands=descend(level)+at(875,"pose",set_pose(*starts[level-1], (level*41)%512))
    commands+=at(888, "map", "or word ptr fs:[0x1018],0x100\n mov word ptr fs:[0x101c],8")
    name=f"mobile-generation{level}"
    data=(LAB/name/"dos/READ.RAW").read_bytes() if "--read" in sys.argv else run(name,record(commands,fields.values(),start,end,extra=extra,chunk=100),end)
    with (LAB/name/"state.csv").open("w") as out:
        writer=csv.writer(out)
        writer.writerow(["pulse",*fields])
        for pulse,row in enumerate(struct.iter_unpack("<13H",data),start):
            writer.writerow([pulse,*row])
            if row[2]:
                print(pulse,*row[:9],hex(row[9]),hex(row[10]),row[11]>>8,row[12]&255,row[12]>>8)
        assert row[0]%256+1==level and row[1]>40
