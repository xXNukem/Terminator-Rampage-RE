"""Preserve the TR-006 crops, metrics and frozen controls. No alignment or filtering."""
import csv
from collections import defaultdict
import importlib.util
import sys
import numpy as np
from PIL import Image,ImageDraw
from texels import root,lab,docs,read,report

sys.path.insert(0,str(root/'tools/tr005'))
from metrics import palette,raw,regions,union,names

spec=importlib.util.spec_from_file_location('previous',root/'tools/tr006/metrics.py')
base=importlib.util.module_from_spec(spec)
spec.loader.exec_module(base)
out=root/'captures/tr007/world'
out.mkdir(parents=True,exist_ok=True)
keys='pixels mae rmse max p95 exactPct indexSamples wrongIndex'
totals=defaultdict(lambda:np.zeros(259,dtype='i8'))
stats,positions,changes=[],[],[]
labels=defaultdict(list)
for line in (lab/'tags/history.log').read_text().splitlines():
    if line.startswith('SLOT '):
        _,num,name=line.split()
        labels[num].append(name)


def metadata(prefix,version):
    with (lab/f'{prefix}{version}/views.csv').open() as stream:
        return list(csv.DictReader(stream))


def evaluate(series,k,group,prefix,target):
    f,n=k.split('-')
    dest=out/series/k
    dest.mkdir(parents=True,exist_ok=True)
    imgs=[target]
    heat=[]
    Image.fromarray(target).save(dest/'dos.png')
    tags=read(f'tags/{group}',k,'cpu')
    code=tags[:,:,1].astype(int)-1
    metrics={}
    for version in (6,7):
        a,b=[read(f'{prefix}{version}',k,device) for device in ('cpu','metal')]
        imgs.append(a)
        for device,pic in [('cpu',a),('metal',b)]:
            if version==6 and series!='fresh':
                assert np.array_equal(pic,base.read(f'{prefix}6',k,device)),(k,device)
            Image.fromarray(pic).save(dest/f'tr{version}-{device}.png')
        for pair,pic,ref in [('cpu-dos',a,target),('metal-dos',b,target),('cpu-metal',a,b)]:
            delta=np.abs(pic.astype('i2')-ref).astype('u1')
            area=base.all_pixels if pair=='cpu-metal' else union
            image=np.minimum(delta.astype(int)*3,255).astype('u1')
            image[~area]=0
            Image.fromarray(image).save(dest/f'tr{version}-{pair}.png')
            if pair=='cpu-dos':heat.append(image)
            known=wrong=None
            if version==7:
                color=read(f'color/{group}',k,pair.split('-')[0])
                idx,row,src=color.transpose(2,0,1)
                known=row>0
                assert np.array_equal(palette[idx[known]],pic[known]),(k,pair,'palette')
                assert np.array_equal(base.table[row[known]-1,src[known]],idx[known]),(k,pair,'translation')
                if pair=='cpu-metal':
                    other=read(f'color/{group}',k,'metal')
                    known=known&(other[:,:,1]>0)
                    wrong=idx!=other[:,:,0]
                    channels=[]
                    for label in ('tags','coords','color'):
                        channels.extend(np.count_nonzero(read(f'{label}/{group}',k,'cpu')!=
                                                        read(f'{label}/{group}',k,'metal'),axis=(0,1)))
                    changes.append([series,k,np.count_nonzero(delta.any(2)),*channels])
                else:
                    wrong=idx!=indices
            def record(category,field,mask):
                if mask.any(): totals[series,version,pair,category,field]+=base.counts(delta,mask,known,wrong)
            for name,mask in zip(names,[*regions,area]):
                hist=base.counts(delta,mask,known,wrong)
                values=base.summary(hist)
                stats.append([series,k,version,pair,name,*values])
                if name=='all':
                    metrics[version,pair]=values[1]
                    totals[series,version,pair,'all','all']+=hist
                    totals[series,version,pair,'level',f]+=hist
                    if series!='fresh':
                        totals['combined',version,pair,'all','all']+=hist
                        if series!='holdout':totals['historical',version,pair,'all','all']+=hist
            if pair=='cpu-metal':continue
            for j,label in enumerate(base.bands):
                mask=area&((code//4==j) if j<=2 else (code==9+j))
                if not mask.any():continue
                record('surface',label,mask)
                if j<3:
                    for q,band in enumerate(base.intervals):record(label+'Range',band,mask&(code%4==q))
                if j<4:
                    for slot in np.unique(tags[:,:,0][mask]):
                        record(label+'Material',labels[f][int(slot)-1],mask&(tags[:,:,0]==slot))
            record('surface','background',area&(code<0))
            if version==7:
                for value in np.unique(row[area&known]):record('row',str(value-1),area&(row==value))
    return np.hstack(imgs+heat)


for prefix,group in [('scene','history'),('extra','extra'),('fresh','fresh')]:
    if prefix=='fresh' and not (lab/'fresh7/views.csv').exists():continue
    before,after=metadata(prefix,6),metadata(prefix,7)
    assert len(before)==len(after)==(128 if prefix=='scene' else 24)
    for old,current in zip(before,after):
        assert list(old.values())[:-1]==list(current.values())[:-1]
        k=current['id']
        f,n=k.split('-')
        multi=prefix!='scene'
        series={'extra':'holdout','fresh':'fresh'}.get(prefix,'original' if n=='0' else 'extended')
        positions.append([series,*current.values()])
        if series=='fresh':
            data=np.fromfile(lab/f'turn/{f}/dos/SHOT0{n}.RAW','u1')
            assert np.array_equal((data[-768:].astype(int).reshape(256,3)*255+31)//63,palette)
            assert np.array_equal(data[67368:71464],raw('1-1')[67368:71464])
            indices=data[:64000].reshape(200,320)
        else:
            indices=base.dos(k,multi)
        composite=evaluate(series,k,group,prefix,palette[indices])
        if n==('1' if multi else '0'):sheet=Image.new('RGB',(1600,(3 if multi else 4)*220))
        y=(int(n)-int(multi))*220
        sheet.paste(Image.fromarray(composite),(0,y+20))
        pen=ImageDraw.Draw(sheet)
        for i,label in enumerate([k+' DOS','TR-006 CPU','TR-007 CPU','TR-006 x3 ROI','TR-007 x3 ROI']):
            pen.text((320*i+4,y+3),label,fill='white')
        if n=='3':sheet.save(out/f'{prefix}-{int(f):02d}.png')
base.csvfile(docs/'visual7.csv','series id TR pair roi '+keys,stats)
base.csvfile(docs/'edges7.csv','series id pixels slot group label u v uvSlot index row source',changes)
base.csvfile(docs/'views7.csv','series '+' '.join(after[0].keys()),positions)
summary=[[*key,*base.summary(value)] for key,value in sorted(totals.items())]
base.csvfile(docs/'groups7.csv','series TR pair grouping name '+keys,summary)
for row in summary:
    if row[3]=='all':print(*row)
report()
