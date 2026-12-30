"""Run the commercial BIOS initialization, real refill and extraction in Unicorn."""
from pathlib import Path
import csv
import struct
import sys
from unicorn.x86_const import (UC_X86_REG_AX, UC_X86_REG_EAX, UC_X86_REG_SP)

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT / "tools/tr004/ai"))
from rules import machine, DATA, IMAGE

LAB = ROOT / "research/tr005"
LIMIT = 131072
CHECK = [1,2,255,256,511,512,513,768,769,1023,1024,1025,2048,4096,8192,16384,32768,65535,65536,65537,131072]


def sample(ticks, writer):
    cpu = machine()
    cpu.mem_write(0x46c,struct.pack("<I",ticks))
    cpu.mem_write(DATA+0x4f88,bytes(12))
    cpu.reg_write(UC_X86_REG_AX,1024)
    cpu.reg_write(UC_X86_REG_SP,0xfffc)
    cpu.mem_write(0x8fffc,b"\x00\x90")
    cpu.emu_start(0x7d24,0x7d55,count=128)
    seed=struct.unpack("<I",cpu.mem_read(DATA+0x4f90,4))[0]
    assert seed==ticks|1 and cpu.reg_read(UC_X86_REG_AX)==1024
    # Stub only the host allocation at 5E60h, giving ES:DI a free 1 KiB block.
    cpu.reg_write(UC_X86_REG_EAX,0x70000000)
    cpu.emu_start(0x7d58,0x9000,count=25000)
    queue=cpu.mem_read(0x70000,1024)
    h=2166136261
    before=0
    with (LAB/f"random-{seed}.bin").open("wb") as file:
        for i in range(1,LIMIT+1):
            cpu.reg_write(UC_X86_REG_SP,0xfffc)
            cpu.emu_start(0x7c10,0x9000,count=10000)
            output=cpu.reg_read(UC_X86_REG_AX)
            h=((h^output)*16777619)&0xffffffff
            file.write(struct.pack("<H",output))
            if i%512==0:
                assert cpu.mem_read(0x70200,512)==queue[512:]
                assert cpu.mem_read(0x701fe,2)==struct.pack("<H",output)
            if i in CHECK:
                cursor,seg,left,total,residue=struct.unpack("<4HI",cpu.mem_read(DATA+0x4f88,12))
                assert (cursor,seg,left,total)==(2*(i%512),0x7000,512-i%512,512)
                writer.writerow((ticks,seed,i,before,output,cursor,left,hex(residue),hex(h)))
            before=output
    print(seed, LIMIT, hex(h), flush=True)


def callers():
    for dest in (0x7d24,0x7b78,0x7c10,0x7c56):
        refs=[i for i in range(0xe70,0x10e70) if IMAGE[i] in (232,233)
              and (i+3+struct.unpack_from("<H",IMAGE,i+1)[0])%65536==dest]
        print(hex(dest),*(f"{i:04X}" for i in refs))
    print("order checks",*[hex(pow(0x006d002d,1<<n,1<<32)) for n in (29,30)])


if __name__=="__main__":
    callers()
    with (LAB/"random.csv").open("w") as file:
        w=csv.writer(file)
        w.writerow(("biosTicks","seed","draw","prior","word","cursorBytes","left","generator","prefixFNV"))
        for ticks in (1993,1541748,0,0x1800af):
            sample(ticks,w)
