"""Audit color and transparency at x=160, one captured column per native candidate."""
from archive import CASES, read, POINTER, WORK
from diff import native, export, signed
import sys


def main(cases):
    replays,_=native(cases)
    records=[]
    for name,kind,dx,dy,tag in cases:
        _,draws,seed,_=read(name)
        for j,q in sorted(draws.items()):
            if j<2: continue
            row=next(a for a in replays[name,seed,j] if a['id']==a['mark'])
            s=q.actor(POINTER[kind])
            raw=(WORK/name/f'dos/SHOT{j//8:02}.RAW').read_bytes()[(j//2%4)*1024:][:1024]
            previous=raw[480:680]
            shade=raw[680:936]
            expected=bytearray(previous)
            source=bytes.fromhex(row['indices'])
            top=max(0,row['top'])
            for offset,texel in enumerate(source):
                if texel:
                    expected[top+offset]=shade[texel]
            differences=sum(a!=b for a,b in zip(expected,q.final))
            matching=tuple(row[k] for k in ('left','top','width','height'))==tuple(map(signed,s[9:13]))
            records.append(dict(name=name,j=j,match=int(matching),differences=differences,
                                eligible=int(s[9]<160<s[9]+s[11]),
                                texels=len(source),alpha=source.count(0),
                                changes=sum(a!=b for a,b in zip(previous,q.final)),
                                frame=row['file'],index=row['cfa'],tx=row['texX'],raw=source.hex(),
                                prev=previous.hex(),expected=expected.hex(),dos=q.final.hex()))
        rows=[r for r in records if r['name']==name]
        fields=['match','differences','eligible','texels','alpha','changes']
        print(name,len(rows),' '.join(f'{k}={sum(r[k] for r in rows)}' for k in fields))
    export(WORK/'palette.csv',records)


if __name__=='__main__':
    cases=[]
    for i in range(len(CASES)):
        key='color'+str(i)
        if (WORK/key/'dos/READ.RAW').exists() and len(read(key)[1])==46:
            cases.append((key,*CASES[i][1:]))
    main(cases)
