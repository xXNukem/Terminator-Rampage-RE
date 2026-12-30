"""Generate compact regression fingerprints from the DOS half of the differential."""
import json
from pathlib import Path

base=Path('research/tr005/ai')
for k in range(7):
    h=2166136261
    for line in (base/f'map{k}.jsonl').read_text().splitlines():
        data=json.loads(line)
        for key,a in data['dos'].items():
            dead=a[12]==1
            fields=[int(key),a[0],int(dead)]
            if not dead:fields.extend([*a[1:8],a[9],a[10],a[14],a[16],a[17]])
            for value in fields:
                h=(h^value)*16777619%2**32
        for value in data['dosWorld'][:14]:
            h=(h^value)*16777619%2**32
        if data['dosWorld'][2]==0:break
    print(k,data['cycle'],hex(data['seed']),hex(h),data['dosWorld'][:3])
