"""Report disagreements with the actual EMS reads, including occluded samples."""
import csv
from pathlib import Path
import numpy as np

root=Path(__file__).resolve().parents[2]
lab=root/'research/tr007'
docs=root/'docs/fidelity'


def read(folder,key,backend):
    return np.fromfile(lab/folder/f'{key}.{backend}','u1').reshape(200,320,3)


def report():
    rows=[]
    isolated=0
    for path in sorted((root/'research/tr006/uv').glob('*-planes.csv')):
        key=path.name.split('-planes')[0]
        x,y,u,v,row=np.loadtxt(path,delimiter=',',dtype=int,skiprows=1).T[:5]
        captured=np.fromfile(lab/f'isolated/{key}','<u4').reshape(200,320)[y,x]
        expected=(u%64<<24)|(v%64<<16)|(row<<8)|255
        assert np.array_equal(captured,expected),key
        isolated+=len(x)
        folder=root/f'research/tr005/ems/{key}/dos'
        def layer(i):
            return np.fromfile(folder/f'SHOT0{i}.RAW','u1')[:64000].reshape(200,320)[y,x].astype(int)
        for device in ('cpu','metal'):
            idx,r,source=read('color/history',key,device)[y,x].astype(int).T
            slot,tag,_=read('tags/history',key,device)[y,x].astype(int).T
            tx,ty,material=read('coords/history',key,device)[y,x].astype(int).T
            samePlane=np.where(y<99,(tag>=1)&(tag<=4),(tag>=5)&(tag<=8))
            match=samePlane&(slot==layer(4)+1)
            sameU=match&(tx==u%64+1)
            sameV=match&(ty==v%64+1)
            uv=sameU&sameV
            table=r==row+1
            right=uv&table&(source==layer(2))&(idx==layer(1))
            for name,part in [('ceiling',y<99),('floor',y>=99)]:
                if not part.any():continue
                rows.append([key,name,device,*[int((part&mask).sum()) for mask in
                    [part,samePlane,match,sameU,sameV,uv,match&(source==layer(2)),match&table,idx==layer(1),right]]])
            if device=='cpu':
                detail=np.stack([x,y,u%64,v%64,row,layer(4),layer(2),layer(1),tag,slot-1,tx-1,ty-1,r-1,source,idx],axis=1)
                np.savetxt(lab/f'{key}-residual.csv',detail[~right],fmt='%d',delimiter=',',
                           header='x,y,u,v,row,slot,source,idx,tag,slot7,u7,v7,row7,source7,idx7')
    print('Unobstructed UV and selector',isolated)
    with (docs/'texels7.csv').open('w') as stream:
        writer=csv.writer(stream,lineterminator='\n')
        writer.writerow('id plane backend samples coverage material sameU sameV sameUV sameSource sameRow outputIndex all'.split())
        writer.writerows(rows)
    for device in ('cpu','metal'):
        totals=np.array([r[3:] for r in rows if r[2]==device]).sum(axis=0)
        assert totals[0]==59724
        print(device,totals)

if __name__=='__main__':report()
