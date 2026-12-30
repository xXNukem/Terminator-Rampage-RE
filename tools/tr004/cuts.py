"""Measure the per-clip BIOS counter and frame callback in the DOS win sequence."""
from probe import LAB, at, record, run
import csv
import struct
import sys
fields = dict(cycle=0x8ace, end=0xdfc, timer=0x151, cue=0xba2, cb=0x4ede, frames=0, frame=0, delay=0)
extra = """ sub di,6
 push ds
 mov ax,fs
 sub ax,0x15f0
 mov ds,ax
 mov ax,[0x65d3]
 stosw
 mov ax,[0x65d5]
 stosw
 mov ax,[0x65eb]
 stosw
 pop ds"""
start,end=790,1190
if __name__ == "__main__":
    commands=at(810, "win", "mov byte ptr fs:[0xdfc],7")
    name="cuts"
    data=run(name,record(commands,fields.values(),start,end,extra=extra,chunk=100),end)
    with (LAB/name/"state.csv").open("w") as out:
        writer=csv.writer(out)
        writer.writerow(["pulse",*fields])
        for pulse,row in enumerate(struct.iter_unpack("<8H",data),start):
            writer.writerow([pulse,*row])
            if row[-2]<=4 or row[-2]>=row[-3]-2:print(pulse,*row)
