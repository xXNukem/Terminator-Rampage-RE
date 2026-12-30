"""Compare the carry flag from 2AFAh at each original tile."""
from collections import Counter
import subprocess
import struct
from oracle import BASE, DATA, DOS, MAP, FLOR, word

worlds={4:DOS('0'),13:DOS('2'),24:DOS('5floor'),32:DOS('6floor')}
native=subprocess.check_output([BASE/'replay',BASE.parent/'original','--cells'],text=True)
totals=Counter()
errors=Counter()
cache={}
for row in native.splitlines():
    floor,x,y,raw,flor,blocks=map(int,row.split())
    d=worlds[floor]
    off=256*y+2*x
    key=(floor,word(d.cpu.mem_read(MAP+off,2)),word(d.cpu.mem_read(FLOR+off,2)))
    if key not in cache:
        cache[key]=d.run(0x2afa,off)
    expected=cache[key]
    totals[floor]+=1
    if expected!=bool(blocks):errors[floor,hex(raw),hex(flor),hex(key[1]),hex(key[2]),blocks]+=1
print(totals,'unique',len(cache),'errors',sum(errors.values()),errors.most_common(20))

assert not errors, errors
checks=0
for d in worlds.values():
    d.cpu.mem_write(FLOR,bytes(2))
    for flag in (0,1):
        for slot in range(64):
            d.cpu.mem_write(DATA+0x8bb3+slot*5,bytes([flag]))
            d.cpu.mem_write(MAP,struct.pack('<H',0x8000+slot))
            assert d.run(0x2afa,0)==(bool(flag) or slot==0xb)
            checks+=1
print('2B41h',checks)
