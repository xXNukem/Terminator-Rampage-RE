"""Sample the floor material EMS bank actually selected by E25Ch, as in 69FAh."""
import sys
import struct
import world
from world import probe, world4,LAB
import csv

# Use EMS function 4E02 like the program and restore the active bank before
# returning to the interrupted frame. Avoid any DOS file I/O with bank 0 active.
enter="""
 push ds
 push es
 push dx
 mov ax,fs
 mov ds,ax
 mov di,[0x4d40]
 push di
 test di,di
 jz sameLABEL
 les di,[di+0x4dce]
 lds si,[0x4dce]
 mov ax,0x4e02
 int 0x67
sameLABEL:
 mov es,fs:[0x4dc8]
"""
leave="""
 pop si
 test si,si
 jz endLABEL
 mov ax,fs
 mov ds,ax
 les di,[0x4dce]
 lds si,[si+0x4dce]
 mov ax,0x4e02
 int 0x67
endLABEL:
 pop dx
 pop es
 pop ds
"""
def run(name):
    floor,view=map(int,name.split('-'))
    with (LAB/'views.csv').open() as f:
        data=next(r for r in csv.reader(f) if int(r[0])==floor and int(r[1])==view-1)
    commands=world4.descend(floor) if floor>1 else ''
    turn='--stale' not in sys.argv
    commands+=probe.at(878,'position',(world.turn if turn else world4.set_pose)(*map(int,data[2:5]))+"""
 mov word ptr fs:[0x1012],0
 or word ptr fs:[0x1018],0x100
 mov word ptr fs:[0x101c],8
 mov word ptr fs:[0x86ff],0xffff""")
    if turn:
        commands+=world.release(878,'released',data[4])
    commands+=probe.at(884,'reset','mov byte ptr fs:[0x6a9d],0\n mov word ptr fs:[0x86ff],0xffff')
    # Each control runs for 36 game cycles. Observe reference, indices, shade,
    # material slot, column, row. Only the in-memory copies are changed.
    for i,op in enumerate(('mov es:[di+0xf000],al','mov es:[di+0xf000],ah',
                           'shr ax,12','and al,63','shr ax,6')):
        inner="""
 xor ax,ax
L:
 mov di,ax
 OP
 inc ax
 cmp ax,4096
 jb L""" if i<2 else """
 xor ax,ax
init:
 mov di,ax
 mov es:[di+0xf000],al
 inc ax
 cmp ax,4096
 jb init
 xor di,di
L:
 mov ax,di
 OP
 mov es:[di],al
 inc di
 cmp di,0xc000
 jb L
 """.replace('init',f'init{i}')
        effect=(enter+inner.replace('OP',op).replace('L',f'iterate{i}')+leave).replace('LABEL',str(i))
        commands+=probe.at(947+72*i,'t'+str(i),'cmp word ptr fs:[0x8ace],0\n je t'+str(i)+effect)
    loc=('ems/' if turn else 'page/')+name
    fields=world.fields+(0x4dc8,0x4d40,0x4d3e,0x4dca,0x8702)
    if '--read' in sys.argv:
        buf=(LAB/loc/'dos/READ.RAW').read_bytes()
    else:
        buf=probe.run(loc,probe.record(commands,fields,790,1294,save=world.save,chunk=72),1294)
    for i in range(1,7):
        row=struct.unpack_from('<27H',buf,54*((i+1)*72-1))
        assert row[4]%256+1==floor and row[3]==60 and row[2]==int(data[4]) and row[18]==0,row
        sample=(LAB/loc/f'dos/SHOT0{i}.RAW').read_bytes()
        print(name,i,row[-5:],list(sample[160*320+94:160*320+110]),flush=True)
if __name__=='__main__':
    with world.ThreadPoolExecutor(2) as pool:
        list(pool.map(run,[v for v in sys.argv[1:] if not v.startswith('--')]))
