"""Report world-only deltas on identical DOS references. Raw art stays in the local archive."""
from pathlib import Path
import csv
import numpy as np
from PIL import Image, ImageDraw

root=Path(__file__).resolve().parents[2]
lab=root/'research/tr005'
docs=root/'docs/fidelity'
out=root/'captures/tr005/world'
y,x=np.indices((200,320))
regions=[(y>=21)&(y<65)&(x>=42)&(x<278),
    (y>=75)&(y<125)&(((x>=10)&(x<92))|((x>=181)&(x<242))),
    (y>=140)&(y<170)&(x>=50)&(x<117)]
union=regions[0]|regions[1]|regions[2]
names=['upper','middle','lower','all']
palette=np.fromfile(lab/'scene4/palette.rgb','u1').reshape(256,3)
def read(folder,key,backend='cpu'):
    return np.fromfile(lab/folder/f'{key}.{backend}','u1').reshape(200,320,3)
def raw(key):
    level,n=key.split('-')
    folder=lab/'turn' if int(n) else root/'research/tr004/worldB'
    return np.fromfile(folder/level/f'dos/SHOT0{n}.RAW','u1')
def info(key):
    return raw(key)[:64000].reshape(200,320)
def mae(a,b):
    return [np.abs(a[m].astype(int)-b[m]).mean() for m in regions]
def sources(version):
    with (docs/f'world4-tr00{version}.csv').open() as f:
        return np.array([[float(r[k+'MAE']) for k in ('ceiling','walls','floor')] for r in csv.DictReader(f)])
def ablate():
    before,history=sources(3),sources(4)
    shape=['both','pivot','anchor','scene4']
    errors=[]
    for i in range(1,33):
        k=str(i)+'-0'
        reference=palette[info(k)]
        errors.append([mae(read(variant,k),reference) for variant in shape])
    e=np.array(errors)
    print('TR003',before.mean(0),'TR004',history.mean(0),'ablations',e.mean(0),
          'residual',np.abs(e[:,0]-before).max(0),np.abs(e[:,-1]-history).max(0))
    with (docs/'camera5.csv').open('w') as stream:
        writer=csv.writer(stream)
        writer.writerow(['floor','roi','TR003','bothReverted','pivotReverted','lightReverted','TR004','pivotDelta','anchorDelta','otherDelta'])
        for i in range(32):
            for j in range(3):
                both,pivot,anchor,last=e[i,:,j]
                writer.writerow([i+1,names[j],*[round(v,5) for v in [before[i,j],both,pivot,anchor,last,last-pivot,pivot-both,both-before[i,j]]]])
def table():
    with (lab/'scene5/views.csv').open() as f: rows=list(csv.DictReader(f))
    assert len(rows)==128
    out.mkdir(parents=True,exist_ok=True)
    stats=[]
    dacs=[]
    lut=set()
    for row in rows:
        k=row['id']
        a=raw(k)
        if k[-1]!='0':
            dac=a[-768:].reshape(256,3).astype(int)
            assert np.array_equal((dac*255+31)//63,palette)
            dacs.append(np.count_nonzero(((dac<<2)+(dac>>4))!=palette))
            lut.add(a[67368:71464].tobytes())
        idx=info(k)
        dos=palette[idx]
        crop=out/k
        crop.mkdir(exist_ok=True)
        panels=[dos]
        Image.fromarray(dos).save(crop/'dos.png')
        for version in (4,5):
            folder='scene'+str(version)
            cpu=read(folder,k)
            metal=read(folder,k,'metal')
            for backend,image in [('cpu',cpu),('metal',metal)]:
                Image.fromarray(image).save(crop/f'tr{version}-{backend}.png')
            panels.append(cpu)
            for pair,hyp,ref in [('cpu-dos',cpu,dos),('metal-dos',metal,dos),('cpu-metal',cpu,metal)]:
                delta=np.abs(hyp.astype(np.int16)-ref).astype('u1')
                changed=delta.any(2)
                visible=union if pair!='cpu-metal' else np.ones_like(union)
                highlight=np.minimum(delta.astype(int)*3,255).astype('u1')
                highlight[~visible]=0
                Image.fromarray(highlight).save(crop/f'tr{version}-{pair}.png')
                if pair=='cpu-dos': panels.append(highlight)
                for name,mask in zip(names,regions+[visible]):
                    diff=delta[mask]
                    stats.append([k,version,pair,name,len(diff),round(diff.mean(),5),diff.max(),
                                  int(np.percentile(diff,95,method='higher')),round(100*(1-changed[mask].mean()),5)])
                if pair=='cpu-metal': continue
                count=np.bincount(idx[visible],minlength=256)
                lost=np.bincount(idx[visible&changed],minlength=256)
                dist=np.bincount(idx[visible],weights=delta[visible].mean(1),minlength=256)
                with (crop/f'tr{version}-{pair}.csv').open('w') as stream:
                    writer=csv.writer(stream)
                    writer.writerow(['DOSindex','pixels','different','mae'])
                    writer.writerows([i,count[i],lost[i],round(dist[i]/count[i],5)] for i in range(256) if count[i])
        if k[-1]=='0': sheet=Image.new('RGB',(1600,4*220))
        offset=int(k[-1])*220
        sheet.paste(Image.fromarray(np.hstack(panels)),(0,offset+20))
        label=ImageDraw.Draw(sheet)
        for j,title in enumerate([k+' DOS','TR-004 CPU','TR-004 x3 ROI','TR-005 CPU','TR-005 x3 ROI']):
            label.text((j*320+4,offset+3),title,fill=(245,245,245))
        if k[-1]=='3': sheet.save(out/f"floor-{int(k[:-2]):02d}.png")
    with (docs/'visual5.csv').open('w') as stream:
        writer=csv.writer(stream)
        writer.writerow(['id','TR','pair','roi','pixels','mae','max','p95','exactPct'])
        writer.writerows(stats)
    print('DAC',len(dacs),min(dacs),max(dacs),'LUT',len(lut))
    for group in ('old','new'):
        for version in (4,5):
            for pair in ('cpu-dos','metal-dos','cpu-metal'):
                sub=[r for r in stats if ((r[0][-1]=='0')==(group=='old')) and r[1]==version and r[2]==pair]
                total=[r for r in sub if r[3]=='all']
                print(group,version,pair,'mae',*(round(np.mean([r[5] for r in sub if r[3]==n]),5) for n in names),
                      'peak',max(r[6] for r in total),'exact%',round(np.mean([r[-1] for r in total]),4),
                      'frames',sum(r[-1]==100 for r in total))
if __name__=='__main__':
    ablate()
    table()
