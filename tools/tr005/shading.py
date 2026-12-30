"""Identify the input texel and row without inferring either from the output RGB.
Run on an isolated copy. Modify only the resident shade table after the control.
"""
import csv
import struct
import sys
import world
from world import probe, world4, LAB

fields = world.fields+(0x81e8,0x81ea,0x8b06,0x8b08,0x7914,0x961e,0x8b16,0x8b90,0x8b92,0x8ad6)
start=790
length=72
end=start+4*length

def run(name):
    pages='--planes' in sys.argv
    floor,view=map(int,name.split('-'))
    with (LAB/'views.csv').open() as f:
        data=next(r for r in csv.reader(f) if int(r[0])==floor and int(r[1])==view-1)
    commands=world4.descend(floor) if floor>1 else ''
    commands+=probe.at(878,'position',world4.set_pose(*map(int,data[2:5]))+"""
 mov word ptr fs:[0x1012],0
 or word ptr fs:[0x1018],0x100
 mov word ptr fs:[0x101c],8
 mov word ptr fs:[0x86ff],0xffff""")
    commands+=probe.at(884,'reset','mov word ptr fs:[0x86ff],0xffff')
    for n,register in enumerate(('al','ah')):
        commands+=probe.at(947+n*length,'alter'+register,f"""cmp word ptr fs:[0x8ace],0
 je alter{register}
 mov es,fs:[0x8ad4]
 xor ax,ax
l{register}:
 mov di,ax
 mov es:[di],{register}
 inc ax
 cmp ax,4096
 jb l{register}""")
    snapshot=world.save
    if pages:
        commands=commands.replace('mov es,fs:[0x8ad4]', 'mov es,fs:[0x4dc8]').replace('mov es:[di],','mov es:[di+0xf000],')
        snapshot=snapshot.replace(' pop ds\n push es',''' mov ds,fs:[0x4dc8]
 mov dx,0xf000
 mov cx,4096
 mov ah,0x40
 int 0x21
 mov ds,fs:[0x8ae2]
 xor dx,dx
 mov cx,32768
 mov ah,0x40
 int 0x21
 pop ds
 push es''')
    loc=('planes/' if pages else 'shade/')+name
    if '--read' in sys.argv:
        buf=(LAB/loc/'dos/READ.RAW').read_bytes()
    else:
        buf=probe.run(loc,probe.record(commands,fields,start,end,save=snapshot,chunk=length),end)
    for i in range(1,4):
        row=struct.unpack_from('<32H',buf,64*((i+1)*length-1))
        assert row[4]%256+1==floor and row[3]==60 and row[2]==int(data[4]) and row[18]==0,row
        sample=(LAB/loc/f'dos/SHOT0{i}.RAW').read_bytes()
        if i>1:
            offset=74276 if pages else 67368
            assert sample[offset:offset+4096]==bytes((k&255 if i==2 else k>>8) for k in range(4096))
        print(name,i,row,flush=True)

if __name__=='__main__':
    with world.ThreadPoolExecutor(2) as pool:
        list(pool.map(run,[v for v in sys.argv[1:] if not v.startswith('--')]))
