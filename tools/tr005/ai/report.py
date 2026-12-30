"""Count only complete pairs. Do not mix post-mortem procedure stress with play."""
import json
from pathlib import Path
import struct

base=Path('research/tr005/ai')


def summarize(result):
    assert not result['first'],result['first']
    rows=[json.loads(line) for line in (base/(result['name']+'.jsonl')).read_text().splitlines()]
    assert len(rows)==result['cycles']
    end=next((i+1 for i,e in enumerate(rows) if not e['dosWorld'][2]),len(rows))
    count=sum(len(r['dos']) for r in rows[:end])
    living=sum(a[12]!=1 for r in rows[:end] for a in r['dos'].values())
    shots=sum(a[20] for r in rows[:end] for a in r['dos'].values())
    turns=sum(a[6]!=rows[i-1]['dos'][key][6]
              for i,row in enumerate(rows[:end]) if i
              for key,a in row['dos'].items() if key in rows[i-1]['dos'])
    return len(rows),sum(len(r['dos']) for r in rows),end,count,living,shots,turns,rows[end-1]['dosWorld'][0]-1


def total(series):
    return tuple(map(sum,zip(*series)))


if __name__=='__main__':
    expected=json.loads((base/'results.json').read_text())
    assert len(expected)==119
    rows=[]
    for kind in range(7):
        group=[summarize(r) for r in expected if r['name'].endswith(str(kind))]
        assert len(group)==17
        print(kind,total(group))
        rows+=group
    print('controlled',total(rows))
    for tags in ('0123456',['1run' if k==1 else f'{k}walk' for k in range(7)],['5audit','5mute']):
        rows=[]
        for tag in tags:
            result=json.loads((base/('live'+tag+'.json')).read_text())
            values=summarize(result)
            rows.append(values)
            print(tag,result['seed'],result['pivots'],values)
        print('live',total(rows))
    audio,quiet=[(base/('dos5'+tag)/'dos/READ.RAW').read_bytes() for tag in ('audit','mute')]
    assert audio[98305:99329]==quiet[98305:99329]
    for i in range(161):
        off=99329+2931*i
        assert audio[off:off+2800]==quiet[off:off+2800]
        for j,buf in enumerate((audio,quiet)):
            fired=int(not j and i>=43)
            assert struct.unpack_from('<H',buf,off+2812)[0]==2+4*fired
            assert struct.unpack_from('<H',buf,off+2853)[0]==643-fired
            assert struct.unpack_from('<H',buf,off+2863)[0]==fired
    print('paired audio',161*100)
