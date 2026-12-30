"""Audit forced headings in the 32 legacy landings. Preserve all original reads."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import struct
import sys

root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'tools/tr006/uv'))
import vectors
from vectors import probe,world4,world
lab=root/'research/tr007'
probe.LAB=lab


def capture(level):
    start=world4.starts[level-1]
    angle=level*41%512
    commands=world4.descend(level) if level>1 else ''
    commands+=probe.at(875,'pose',world4.set_pose(*start,angle))
    if level==21:
        start=(27*128+64,94*128+64)
        commands+=probe.at(878,'door',world4.set_pose(*start,angle))
    commands+=probe.at(888,'map','or word ptr fs:[0x1018],0x100\n mov word ptr fs:[0x101c],8')
    # Preserve the old probe's direct assignment. On the next three shots
    # pass through the original turn path at the same pivot.
    for i in range(3):
        commands+=vectors.pose(946+25*i,i,(*start,(angle+2*i)%512))
    save=''' cmp word ptr [ticks-start+256],940
 jb skipshot
'''+vectors.save+'''skipshot:
'''
    name=f'landing/{level}'
    folder=lab/name/'dos'
    try:
        if '--read' not in sys.argv:
            probe.run(name,probe.record(commands,world.fields,790,1015,save=save,chunk=25),1015)
        for i in range(4):
            state=(folder/'READ.RAW').read_bytes()
            row=struct.unpack_from('<22H',state,44*(149+25*i))
            assert row[4]%256+1==level and row[3]==60 and row[2]==(angle+max(i-1,0)*2)%512,row
            assert row[5] and row[20:22]==start,row
            assert (folder/f'SHOT0{i}.RAW').stat().st_size==76644
        print(level,'OK',flush=True)
    except Exception as e:
        print(level,repr(e),flush=True)
        return level


if __name__=='__main__':
    levels=[int(s) for s in sys.argv[1:] if s.isdigit()] or list(range(1,33))
    with ThreadPoolExecutor(4) as pool:
        failed=list(filter(None,pool.map(capture,levels)))
    if failed: sys.exit(f'Incomplete {failed}')
