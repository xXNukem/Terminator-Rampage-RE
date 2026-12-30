"""Private free-running and controlled encounter differential. Run from repository root."""
import json
import struct
import subprocess
import sys
from collections import Counter
from oracle import BASE, CODE, DATA, DOS, FIRST, FLOR, MAP, RECORD, RNG, word

FIELDS = 'kind x y z goalX goalY angle hp active voice seen changed mode bank frame mirror timer regen flight steering shot vx vy vz'.split()
PLAYER = ['draws','state','health','score'] + ['zone'+str(i) for i in range(10)] + ['shot'+str(i) for i in range(7)]
TAGS = list('0123456')
TYPES = [(7360,448),(192,448),(7488,4416),(9024,2752),(7360,5696),(6208,2368),(6208,6464)]
DEFENSE = (20,15,45,40,60,75,145)
HP = (25,50,100,100,150,200,2000)
MULT = 0x6d002d
MOD = 2**32


def prepare(kind, roster, cells, seed):
    d=DOS(TAGS[kind])
    assert d.read(0x1012)==100
    d.write(0x1006,0xffff)
    d.write(0x8ada,0xffff)
    d.write(0xf75,0)
    d.write(0xf77,0)
    d.write(0x4f88,2)
    d.cpu.mem_write(RNG,struct.pack('<512H',*[seed*pow(MULT,n,MOD)%MOD>>16 for n in range(1,513)]))
    d.cpu.mem_write(DATA+0x4f90,struct.pack('<I',seed*pow(MULT,512,MOD)%MOD))
    for x,y,raw,base,top in cells:
        if raw==0x8003:
            d.cpu.mem_write(DATA+0x8bb1+5*3,bytes((45,0,1)))
        d.cpu.mem_write(MAP + 256*y+2*x,struct.pack('<H',raw))
        d.cpu.mem_write(FLOR + 256*y+2*x,bytes(2))
    if not roster:
        roster = [(a[14],a[0],a[2],280 if a[14]>=2 else 0) for a in map(d.actor,range(100))]
    d.write(0x1012,len(roster))
    for i,(k,x,y,angle) in enumerate(roster):
        addr=DATA+FIRST+28*i
        d.cpu.mem_write(addr,RECORD.pack(x,-60 if not k else 0,y,0,0,HP[k],0,0,angle,0,128 if k>=2 else 0,
                                         0,(0,0,20,20,15,10,5)[k],0,k,d.origin[0x8752+k],2 if 2<=k<=5 else 0))
    return d


def expected(d, i, a):
    flags=a[10]
    # 3A6Dh gives a transformation priority over the interrupted burst.
    # Preserve the raw bits in the trace and compare the dispatched mode.
    mode=1 if flags&1 else 0x4000 if flags&0x4000 else flags&0xff00
    return [a[14],a[0],a[2],-a[1],a[3],a[4] if a[3] else 0,a[8],a[5],bool(flags&16),bool(flags&2),
            bool(flags&4),bool(flags&64),mode,a[15]-d.origin[0x8752+a[14]],
            a[16],bool(flags&8),a[11],a[12],a[13] if a[14]==0 else 0,a[9] if a[14]==0 else 0]


def run(name,kind,trajectory,seed,roster,cells):
    d=prepare(kind,roster,cells,seed)
    d.write(0x8ab6,trajectory[0][0]>>7)
    d.write(0x8ab8,trajectory[0][1]>>7)
    data = [(d.origin[0x791c]+1,seed,len(trajectory),len(cells),len(roster)),*cells,*roster,*trajectory]
    payload=''.join(' '.join(map(str,row))+'\n' for row in data)
    (BASE/(name+'.in')).write_text(payload)
    return payload,d


def diagnose(field):
    """First operation to inspect. Confirm the cause against the x86 trace."""
    if field in ('seen','voice','active'):
        return ['28B5h/2AFAh','contact or voice','check visibility, door phase and persistent flags']
    if field in ('goalX','goalY'):
        return ['2944h/35FEh','different waypoint','check cached samples before the tie roll']
    if field in ('x','y','vx','vy'):
        return ['354Dh/10138h','different movement','compare signed products, contact mask and snapped waypoint']
    if field in ('z','vz','flight','steering','angle'):
        return ['2BEDh/3527h/4AC0h','different bearing or height','check steering registers and flight phase']
    if field in ('draws','state'):
        return ['7C10h','different random stream','inspect caller addresses and actor order']
    if field.startswith(('zone','shot')) or field in ('health','score','hp'):
        return ['38BFh/3BF8h/4D79h','different health or damage','compare defense, recovery and zone rolls']
    return ['3763h/3A6Dh','different action or CFA','check pre-turn octant, transition priority and timers']


def compare(name,kind,trajectory,seed,roster,cells,d,stream):
    totals=Counter()
    first={}
    previous = {}
    counts = d.read(0x1012)
    draws=1
    dump=(BASE/(name+'.jsonl')).open('w')
    for tick,(x,y,angle,z,shot,target,doorX,doorY,phase) in enumerate(trajectory,1):
        if doorX>=0:
            addr=256*doorY+2*doorX
            d.cpu.mem_write(MAP+addr,struct.pack('<H',0xb001+abs(phase)*512))
            d.write(0x8ada,addr)
        d.events.clear()
        if shot==-2:
            d.cpu.mem_write(MAP+40*256+2*47,bytes(2))
        if shot==-1:
            d.write(0x1014,0)
            d.write(0x1018,0)
            d.write(0x8970,0)
            d.run(0x4f71)
        if shot>0:
            d.write(0x1014,FIRST+28*target)
            d.run(0x38bf,shot)
        damageEvents=d.events[:]
        d.advance(x,y,angle,z)
        events=damageEvents+d.events
        countsShots=Counter()
        firing=set()
        for pc,ret,di,ax in events:
            if pc==0x3bf8:countsShots[d.actor((di-FIRST)//28)[14]]+=1
            if pc==0x5388 and ret==0x2e28:countsShots[1]+=1
            if pc==0x3bf8 or (pc==0x5388 and ret==0x2e28):firing.add((di-FIRST)//28)
        draws+=(d.read(0x4f88)//2-draws)%512
        index=draws
        if draws%512==0:index=512+256*(draws//512)
        elif draws>=512:index=draws%512+(256*(1+draws//512) if draws%512<=256 else 0)
        state=seed*pow(MULT,index,MOD)%MOD
        hp,*armor=struct.unpack('<11h',d.cpu.mem_read(DATA+0xf7a,22))
        world=[draws,state,max(hp,0),d.read(0xf75),*armor,*[countsShots[i] for i in range(7)]]
        e={}
        for i in range(counts):
            a=d.actor(i)
            if roster or a[10]&16:e[i]=expected(d,i,a)
        p=[int(n) for n in next(stream).split()]
        r={}
        for line in stream:
            if line=='-1': break
            key,*v=map(int,line.split())
            r[key]=v
        for i,v in e.items():
            v.append(i in firing)
        for j,samples in enumerate((e,r)):
            for i,v in samples.items():
                prev=previous.get(i)
                old=prev[j] if prev and prev[j][0]!='missing' else v
                v.extend(v[n]-old[n] for n in (1,2,3))
        info={'name':name,'seed':seed,'cycle':tick,'input':trajectory[tick-1],'events':events,
              'flags':{i:d.actor(i)[10] for i in e},'dos':e,'native':r,'dosWorld':world,'nativeWorld':p}
        dump.write(json.dumps(info,separators=(',',':'))+'\n')
        e['world']=world
        r['world']=p
        for key in list(dict.fromkeys([*e,*r])):
            fields=PLAYER if key=='world' else FIELDS
            E=e.get(key,['missing']*len(fields))
            R=r.get(key,['missing']*len(fields))
            diffs={}
            for col,(fld,u,v) in enumerate(zip(fields,E,R)):
                if u==v:continue
                if key=='world':
                    if fld.startswith('shot') and v<0:continue
                elif E[0]!='missing' and R[0]!='missing':
                    # The projectile/explosion record is separate from the
                    # actor record. Dead slots keep obsolete motion bytes.
                    if E[12]==R[12]==1 and fld not in ('kind','mode','shot'):continue
                    if fld=='mirror' and (E[0]<2 or E[13]>=5):continue
                diffs[fld]=(u,v)
                totals[fld]+=1
            totals['world' if key=='world' else 'actors']+=1
            if diffs:
                totals['divWorld' if key=='world' else 'divActors']+=1
                first.setdefault(key,{'cycle':tick,'diff':diffs,'previous':previous.get(key),
                                      'expected':E,'actual':R,'events':events,
                                      'diagnosis':diagnose(next(iter(diffs)))})
            previous[key]=(E,R)
    dump.close()
    print(name,dict(totals),[(i,a['cycle'],a['diff']) for i,a in list(first.items())[:3]],flush=True)
    return dict(name=name,seed=seed,cycles=len(trajectory),totals=totals,first=first)


def cycle(x,y,angle=0,z=60,shot=0,target=0,door=(-1,-1,0)):
    return (x,y,angle,z,shot,target,*door)


def room(kind,shape):
    grid={(x,y):0 for x in range(16,75) for y in range(15,66)}
    if shape in ('props','noise','silent','blind'):
        grid.update({(47,y):0x1313 for y in range(16,65)})
        if shape=='props':grid[47,40]=0x8003
    if shape=='door':
        grid.update({(47,y):0x1313 for y in range(16,65)})
        grid[47,40]=0xb001
    if shape=='outer':
        grid.update({(47,y):0x1313 for y in range(38,44)})
        grid.update({(x,43):0x1313 for x in range(47,51)})
    if shape=='diagonal':
        grid.update({(47,y):0xd101 for y in range(38,44)})
    if shape=='corner':
        grid.update({(47,y):0x1313 for y in range(37,44)})
        grid.update({(x,37):0x1313 for x in range(44,48)})
    if shape=='hall':
        grid.update({(x,y):0x1313 for x in range(22,70) for y in (39,41)})
    if shape=='steps':
        grid.update({(x,y):raw for x,raw in ((42,0x1001),(43,0x1801),(44,0x2801),(46,0x7001)) for y in range(34,47)})
    d=DOS(TAGS[kind])
    out=[]
    for (x,y),raw in grid.items():
        base=top=0
        if raw and raw<0x8000 and (raw&255)!=raw>>8:
            base=d.read(0x89a6+2*((raw>>8)&7))
            top=base+d.read(0x89d6+2*((raw>>11)&15))
        out.append((x,y,raw,base,top))
    return out


def scenarios():
    for k in range(7):
        x,y=TYPES[k]
        player=[(7886,448,384),(718,448,384),(6961,4416,128),(9024,3278,256),(6833,5696,128),
                (6208,2894,256),(6208,6990,256)][k]
        seed=(0x51417+0x1081*k)|1
        yield 'map'+str(k),k,[cycle(*player)]*160,seed,[],[]
        for shape in ('room','hall','corner','door','steps','fire','flank','mob','props','noise','silent','outer','diagonal','near','action','long'):
            src=[(k,40*128+64,40*128+64,280 if k>=2 else 0)]
            traj=[]
            if shape=='mob':
                src.extend((k,40*128+64,40*128+64+128*(i+1),280 if k>=2 else 0) for i in range(3))
            for tick in range(1,641 if shape=='long' else 121):
                px=54*128+64
                py=40*128+64
                if shape in ('room','corner','mob','outer','diagonal'):
                    px-=min(tick,42)*22
                    py+=max(0,min(tick-23,28))*24 - max(0,min(tick-60,40))*26
                if shape=='flank':
                    px=40*128+64+[2050,1920,1536,256,-256,-1000,2200,500][(tick-1)//15]
                z=60
                if shape=='steps':z=60+[0,30,50,0][(tick-1)//30]
                shot=0
                if shape=='near':
                    px=40*128+64 + 230
                if shape=='props' and tick==15:shot=-2
                if shape=='noise' and tick==10:shot=-1
                if shape=='action':
                    px=40*128+64+900
                    shot={4:DEFENSE[k]+10,6:DEFENSE[k]+3,8:DEFENSE[k]+2,
                          12:DEFENSE[k]+5,14:DEFENSE[k]+1,16:DEFENSE[k]-1,
                          28:DEFENSE[k]+32,48:DEFENSE[k]+HP[k]+110}.get(tick,0)
                if shape=='long':px-=650
                if shape=='fire':
                    px=40*128+64+750
                    shot={4:DEFENSE[k]-1,6:DEFENSE[k]+5,12:DEFENSE[k]+HP[k]-4,
                          81:DEFENSE[k]+HP[k]+110}.get(tick,0)
                door=(-1,-1,0)
                if shape=='door':
                    phase=max(0,min(7,tick-8,43-tick)) if tick<55 else max(0,min(7,tick-68))
                    door=(47,40,-phase if 36<=tick<43 else phase)
                traj.append(cycle(px,py,384 if shape in ('noise','silent','door') else 128,z,shot,0,door))
            yield shape+str(k),k,traj,seed,src,room(k,shape)


if __name__=='__main__':
    args=[args for args in scenarios() if len(sys.argv)==1 or any(args[0].startswith(a) for a in sys.argv[1:])]
    pairs=[run(*a) for a in args]
    stream=iter(subprocess.check_output([BASE/'replay',BASE.parent/'original'],input=''.join(a[0] for a in pairs),text=True).splitlines())
    results=[compare(*a,p[1],stream) for a,p in zip(args,pairs)]
    (BASE/'results.json').write_text(json.dumps(results,indent=2)+'\n')
