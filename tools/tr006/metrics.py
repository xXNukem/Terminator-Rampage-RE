"""Reproduce the TR-005 rectangles, plus new raw index and receiver measurements."""
from collections import defaultdict
from pathlib import Path
import csv
import sys
import numpy as np
from PIL import Image, ImageDraw

root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'tools/tr005'))
from metrics import palette, raw, names, regions, union, x, y

lab=root/'research/tr006'
docs=root/'docs/fidelity'
out=root/'captures/tr006/world'
all_pixels=np.ones_like(union)
table=raw('1-1')[67368:71464].reshape(16,256).copy()
table[13]=112
bands=('ceiling','floor','wall','cap','sprite')
intervals=('0-255','256-549','550-1099','1100+')
def csvfile(path,fields,rows):
    with path.open('w') as stream:
        writer=csv.writer(stream,lineterminator='\n')
        writer.writerow(fields.split())
        writer.writerows(rows)

def read(folder,key,backend):
    return np.fromfile(lab/folder/f'{key}.{backend}','u1').reshape(200,320,3)

def dos(key,extra):
    f,n=key.split('-')
    a=np.fromfile(lab/f'turn/{f}/dos/SHOT0{n}.RAW','u1') if extra else raw(key)
    if n!='0':
        assert np.array_equal((a[-768:].astype(int).reshape(256,3)*255+31)//63,palette)
        assert np.array_equal(a[67368:71464],raw('1-1')[67368:71464])
    return a[:64000].reshape(200,320)

def summary(hist):
    total=hist[:256].sum()
    assert total>0 and total%3==0
    nonzero=np.nonzero(hist[:256])[0]
    p95=int(np.searchsorted(np.cumsum(hist[:256]),1+int(np.ceil((total-1)*.95))))
    return [int(total//3),round(np.dot(hist[:256],np.arange(256))/total,5),
            round(np.sqrt(np.dot(hist[:256],np.arange(256)**2)/total),5),nonzero[-1],
            p95,round(300*hist[256]/total,5),*hist[257:]]

def counts(delta,mask,known=None,wrong=None):
    a=delta[mask]
    return np.r_[np.bincount(a.ravel(),minlength=256),np.count_nonzero(~a.any(axis=1)),
                 0 if known is None else np.count_nonzero(known&mask),
                 0 if wrong is None else np.count_nonzero(wrong&mask)]

def files(prefix,version):
    with (lab/(prefix+str(version))/'views.csv').open() as source:
        return list(csv.DictReader(source))

def gather():
    out.mkdir(parents=True,exist_ok=True)
    stats=[]
    totals=defaultdict(lambda:np.zeros(259,dtype='i8'))
    slots=defaultdict(list)
    for line in (lab/'tags/history.log').read_text().splitlines():
        if line.startswith('SLOT '):
            _,number,name=line.split()
            slots[number].append(name)
    probes=[]; index_hist=[]; regressions=[]; equality=[]; positions=[]
    with (docs/'visual5.csv').open() as source:
        old={(r['id'],int(r['TR']),r['roi']):float(r['mae']) for r in csv.DictReader(source)
             if r['pair']=='cpu-dos'}
    for extra in (False,True):
        prefix,group=('extra','extra') if extra else ('scene','history')
        before,after=files(prefix,5),files(prefix,6)
        assert len(after)==len(before)==(24 if extra else 128)
        for previous,current in zip(before,after):
            assert list(previous.values())[:-1]==list(current.values())[:-1]
            k=current['id']
            f,n=k.split('-')
            series='holdout' if extra else 'original' if n=='0' else 'extended'
            positions.append([series,*current.values()])
            ref=dos(k,extra)
            target=palette[ref]
            crop=out/series/k
            crop.mkdir(exist_ok=True,parents=True)
            frames=[target]; maps=[]; vals={}
            Image.fromarray(target).save(crop/'dos.png')
            tags=read(f'tags/{group}',k,'cpu')
            code=tags[:,:,1].astype(int)-1
            color=read(f'color/{group}',k,'cpu')
            for version in (5,6):
                a,b=(read(prefix+str(version),k,backend) for backend in ('cpu','metal'))
                assert int((current if version==6 else previous)['metalErrors'])==np.count_nonzero(a!=b)
                frames.append(a)
                for backend,pic in [('cpu',a),('metal',b)]:
                    Image.fromarray(pic).save(crop/f'tr{version}-{backend}.png')
                for pair,hyp,reference in [('cpu-dos',a,target),('metal-dos',b,target),('cpu-metal',a,b)]:
                    delta=np.abs(hyp.astype('i2')-reference).astype('u1')
                    area=all_pixels if pair=='cpu-metal' else union
                    heat=np.minimum(delta.astype(int)*3,255).astype('u1')
                    heat[~area]=0
                    Image.fromarray(heat).save(crop/f'tr{version}-{pair}.png')
                    if pair=='cpu-dos': maps.append(heat)
                    known=wrong=None
                    if version==6:
                        diag=read(f'color/{group}',k,pair.split('-')[0])
                        idx,rows,base=diag.transpose(2,0,1)
                        known=rows!=0
                        assert np.array_equal(palette[idx[known]],hyp[known]),(k,pair,'palette')
                        assert np.array_equal(table[rows[known]-1,base[known]],idx[known]),(k,pair,'LUT')
                        if pair=='cpu-metal':
                            comp=read(f'color/{group}',k,'metal')
                            known=known&(comp[:,:,1]>0)
                            wrong=known&(idx!=comp[:,:,0])
                            different=delta.any(2)
                            other=read(f'tags/{group}',k,'metal')
                            uv=read(f'coords/{group}',k,'cpu')
                            other_uv=read(f'coords/{group}',k,'metal')
                            du,dv,ds=(uv!=other_uv).transpose(2,0,1)
                            equality.append([series,k,int(different.sum()),int((different&(code<8)).sum()),
                                             int((different&(code>=8)&(code<13)).sum()),int((different&(code==13)).sum()),
                                             int((different&np.any(tags!=other,2)).sum()),
                                             int((different&(rows!=comp[:,:,1])).sum()),int((different&(base!=comp[:,:,2])).sum()),
                                             int((different&du).sum()),int((different&dv).sum()),int((different&ds).sum()),
                                             int((different&~du&~dv).sum())])
                        else:
                            wrong=known&(idx!=ref)
                            hist=np.bincount(ref[area&known].astype(int)*256+idx[area&known],minlength=65536)
                            index_hist.extend([series,k,pair,i//256,i%256,hist[i]] for i in np.flatnonzero(hist))
                    for roi,mask in zip(names,[*regions,area]):
                        h=counts(delta,mask,known,wrong)
                        values=summary(h)
                        stats.append([series,k,version,pair,roi,*values])
                        if roi=='all':
                            totals[series,version,pair,'all','all']+=h
                            totals[series,version,pair,'level',f]+=h
                        if pair=='cpu-dos':
                            vals[version,roi]=values[1]
                            if not extra and version==5: assert values[1]==old[k,5,roi]
                    if pair=='cpu-metal': continue
                    for j,label in enumerate(bands):
                        mask=union&((code//4==j) if j<=2 else (code==9+j))
                        if not mask.any(): continue
                        totals[series,version,pair,'surface',label]+=counts(delta,mask,known,wrong)
                        if j<3:
                            for q,band in enumerate(intervals):
                                sel=mask&(code%4==q)
                                if sel.any(): totals[series,version,pair,label+'Range',band]+=counts(delta,sel,known,wrong)
                        if j<4:
                            for index in np.unique(tags[:,:,0][mask]):
                                material=slots[f][int(index)-1]
                                part=mask&(tags[:,:,0]==index)
                                totals[series,version,pair,label+'Material',material]+=counts(delta,part,known,wrong)
                    rest=union&(code<0)
                    if rest.any(): totals[series,version,pair,'surface','background']+=counts(delta,rest,known,wrong)
                    if version==6:
                        for value in np.unique(rows[union&known]):
                            totals[series,version,pair,'row',str(value-1)]+=counts(delta,union&(rows==value),known,wrong)
            if series=='extended' and old[k,5,'middle']>old[k,4,'middle']:
                gain=read(root/'research/tr005/gain',k,'cpu')[:,:,0]
                mask=regions[1]&(gain==46)
                groupMAE=[round(np.abs(a[mask].astype(int)-target[mask]).mean(),5) for a in
                          (read(root/'research/tr005/scene4',k,'cpu'),*frames[1:])]
                regressions.append([k,current['front'],current['distance'],old[k,4,'middle'],old[k,5,'middle'],
                                    vals[6,'middle'],int(mask.sum()),*groupMAE,int((mask&(color[:,:,1]==13)).sum())])
            if not extra:
                data=lab/'uv'/f'{k}-planes.csv'
                if data.exists():
                    fields=np.loadtxt(data,delimiter=',',dtype=int,skiprows=1).T
                    xx,yy,u,v,drow=fields[:5]
                    sample=color[yy,xx]
                    ems=root/f'research/tr005/ems/{k}/dos'
                    def layer(i):
                        return np.fromfile(ems/f'SHOT0{i}.RAW','u1')[:64000].reshape(200,320)[yy,xx]
                    for sign,label in [(yy<99,'ceiling'),(yy>=99,'floor')]:
                        if not sign.any():continue
                        match=tags[yy,xx,0]==layer(4)+1
                        uv=read('coords/history',k,'cpu')[yy,xx]
                        sameUV=match&(uv[:,0]==(u%64+1))&(uv[:,1]==(v%64+1))
                        same=match&(sample[:,2]==layer(2))
                        level=sample[:,1]==drow+1
                        probes.append([k,label,int(sign.sum()),int((sign&match).sum()),int((sign&same).sum()),
                            int((sign&level).sum()),int((sign&same&level).sum()),
                            int((sign&(sample[:,0]==layer(1))).sum()),int((sign&sameUV).sum()),
                            int((sign&sameUV&level).sum())])
            if n==('1' if extra else '0'): sheet=Image.new('RGB',(1600,(3 if extra else 4)*220))
            y0=(int(n)-int(extra))*220
            sheet.paste(Image.fromarray(np.hstack(frames+maps)),(0,y0+20))
            pen=ImageDraw.Draw(sheet)
            for i,title in enumerate([k+' DOS','TR-005 CPU','TR-006 CPU','TR-005 x3 ROI','TR-006 x3 ROI']):
                pen.text((320*i+4,y0+3),title,fill=(245,245,245))
            if n=='3':sheet.save(out/f'{"reserve" if extra else "floor"}-{int(f):02d}.png')
    keys='pixels mae rmse max p95 exactPct indexSamples wrongIndex'
    csvfile(docs/'visual6.csv','series id TR pair roi '+keys,stats)
    summary_rows=[[*k,*summary(v)] for k,v in sorted(totals.items())]
    csvfile(docs/'groups6.csv','series TR pair grouping name '+keys,summary_rows)
    csvfile(docs/'views6.csv','series '+' '.join(after[0].keys()),positions)
    csvfile(docs/'affected6.csv','id front distance middle4 middle5 middle6 old46 oldMAE4 oldMAE5 oldMAE6 mapped12',regressions)
    csvfile(docs/'texels6.csv','id plane pixels material materialSource row materialSourceRow outputIndex materialUV materialUVRow',probes)
    csvfile(docs/'edges6.csv','series id changed planes wallsCaps sprites differentLabel differentRow differentSource differentU differentV differentSlot sameUV',equality)
    csvfile(out/'indices.csv','series id pair DOSindex TR6index pixels',index_hist)
    assert len(regressions)==7 and sum(r[2] for r in probes)==59724
    sheet=Image.new('RGB',(1600,len(regressions)*100))
    for j,(k,*_) in enumerate(regressions):
        ref=palette[dos(k,False)]
        a,b=[read(f'scene{v}',k,'cpu') for v in (5,6)]
        def detail(pic):
            diff=np.minimum(255,3*np.abs(pic.astype(int)-ref)).astype('u1')
            diff[~regions[1]]=0
            return diff
        sheet.paste(Image.fromarray(np.hstack((ref,a,b,detail(a),detail(b)))[60:140]),(0,100*j+20))
        pen=ImageDraw.Draw(sheet)
        for col,label in enumerate((k+' DOS','TR-005','TR-006','TR-005 x3 ROI','TR-006 x3 ROI')):
            pen.text((320*col+4,j*100+3),label,fill='white')
    sheet.save(out/'affected.png')
    for r in summary_rows:
        if r[3]=='all': print(*r)
    print('Planes',np.array([r[2:] for r in probes]).sum(axis=0))
    print('CPU/Metal',np.array([r[2:] for r in equality]).sum(axis=0))

if __name__=='__main__': gather()
