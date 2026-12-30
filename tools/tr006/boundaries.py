"""Audit exact edge ties only, using rational arithmetic on cardinal diagnostic views."""
from pathlib import Path
import csv
import numpy as np

root=Path(__file__).resolve().parents[2]
lab=root/'research/tr006'
docs=root/'docs/fidelity'
stats=[]
for view in csv.DictReader((docs/'views6.csv').open()):
    key=view['id']
    yaw=int(view['yaw'])
    if yaw % 128 or view['series']=='holdout': continue
    def read(name,backend):
        return np.fromfile(lab/name/(key+'.'+backend),'u1').reshape(200,320,3)
    y,x=np.nonzero(np.any(read('scene6','cpu')!=read('scene6','metal'),2))
    if not len(x): continue
    cpu,metal=[read('coords/history',route)[y,x].astype(int)-1 for route in ('cpu','metal')]
    assert np.array_equal(cpu[:,2],metal[:,2])
    # At a cardinal yaw a rational texel boundary occurs iff the numerator
    # is divisible by twice the absolute vertical offset in half pixels.
    fx,fy=((0,1),(1,0),(0,-1),(-1,0))[yaw//128]
    side=2*x+1-320
    den=np.abs(2*y+1-200)
    height=np.where(y<100,int(view['ceilingUnits'])-int(view['z']),int(view['z']))
    for axis,ray in enumerate((320*fx+side*fy,320*fy-side*fx)):
        error=cpu[:,axis]!=metal[:,axis]
        if not error.any(): continue
        eye=int(view['eyeX' if axis==0 else 'eyeY'])
        num=eye*den+height*ray
        exact=(num%(2*den)==0)
        boundary=num//(2*den)%64
        for i in np.flatnonzero(error):
            stats.append([key,x[i],y[i],'UV'[axis],cpu[i,2],cpu[i,axis],metal[i,axis],
                          int(exact[i]),boundary[i],int(cpu[i,axis]==boundary[i]),int(metal[i,axis]==boundary[i])])
with (docs/'boundaries6.csv').open('w') as stream:
    writer=csv.writer(stream,lineterminator='\n')
    writer.writerow('id x y axis slot cpu metal exactEdge floor64 cpuFloor metalFloor'.split())
    writer.writerows(stats)
print(len(stats),sum(r[7] for r in stats),sum(r[-2] for r in stats),sum(r[-1] for r in stats))
