"""Replay a recorded player trajectory without touching enemy state mid-encounter."""
import json
import struct
import subprocess
import sys
from oracle import BASE, DOS, word, verify
from pairs import MOD, MULT, compare, cycle


def match(tag):
    verify(tag)
    d=DOS(tag)
    seed=struct.unpack_from('<I',d.origin,0x4f90)[0]*pow(MULT,-512,MOD)%MOD
    assert d.read(0x4f88)==2
    inputs=[]
    floor=d.origin[0x791c]+1
    for tick,row in enumerate(d.rows[1:],1):
        pose=d.rows[tick-1] if int(tag[0])>=4 else row
        x,z,y,_,_,angle=struct.unpack_from('<6H',pose,2800)
        inputs.append(cycle(x,y,angle,z,-1 if tag=='5audit' and tick==43 else 0))
        if word(row,2829)>32767 or word(row,2829)==0:break
    cells=[(48,21,0x1313,0,0)] if tag in ('5audit','5mute') else []
    payload=[(floor,seed,len(inputs),len(cells),0),*cells,*inputs]
    data=''.join(' '.join(map(str,row))+'\n' for row in payload)
    stream=iter(subprocess.check_output([BASE/'replay',BASE.parent/'original'],input=data,text=True).splitlines())
    result=compare('live'+tag,int(tag[0]),inputs,seed,[],cells,d,stream)
    result['pivots']=len(set(row[:2] for row in inputs))
    (BASE/('live'+tag+'.json')).write_text(json.dumps(result,indent=2)+'\n')


if __name__=='__main__':
    for tag in sys.argv[1:]:
        match(tag)
