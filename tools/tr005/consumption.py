"""Run an unmodified campaign driver with instrumented copies of just the consumers."""
from collections import Counter
import csv
from pathlib import Path
import shlex
import subprocess as sp
from variants import root, lab, flags

build=root/'build/release'
cpp=root/'src'
link=shlex.split((build/'CMakeFiles/tr_tests.dir/link.txt').read_text())
link[link.index('-o')+1]=lab/'traced'
for part in ['combat.cpp','simulation/inventory.cpp','simulation/enemies.cpp']:
    src=cpp/part
    code=src.read_text()
    i=code.index('namespace tr {')
    note='''#include <cstdio>
#define random(arg) ([&]{const int bound=(arg); const auto count=state.randomDraws; const int value=random(bound); std::fprintf(stderr,"R,%d,%d,%lld,%u,%s,%d,%d,%d\\n",state.difficulty,state.number,(long long)state.ticks,count,"'''+src.stem+'''",__LINE__,bound,value);return value;}())
#line '''+str(code[:i].count('\n')+1)+'\n'
    traced=lab/src.name
    traced.write_text(code[:i]+note+code[i:])
    obj=traced.with_suffix('.o')
    sp.run(flags[:-3]+['-I'+str(cpp),'-I'+str(src.parent)]+flags[-2:]+['-c',traced,'-o',obj],check=True)
    link.insert(link.index('librampage.a'),obj)
sp.run(link,cwd=build,check=True)
with (lab/'draws.csv').open('w') as err:
    for mode in ('campaign','normal','hard'):
        sp.run([lab/'traced',mode,lab/'original'],stderr=err,check=True)
# Continuation::advance also ticks a second live simulation for 600 ticks
# at each checkpoint. Require duplicate draws to match in all eight fields.
issued={}
repeated=Counter()
with (lab/'draws.csv').open() as stream:
    for row in csv.reader(stream):
        if not row or row[0]!='R': continue
        _,diff,num,tick,cursor,sub,line,bound,value=row
        key=(int(diff),int(cursor))
        if key in issued:
            assert row==issued[key], (row,issued[key])
            repeated[int(diff)]+=1
        issued[key]=row
freq=Counter()
for (diff,draw),row in issued.items():
    if draw: assert (diff,draw-1) in issued
    assert row[2:]==issued[0,draw][2:]
    freq[diff,row[5]]+=1
with (root/'docs/fidelity/consumption5.csv').open('w') as stream:
    writer=csv.writer(stream)
    writer.writerow(['floor','firstDraw','lastDraw','enemies','combat','inventory'])
    records=[]
    for (diff,draw),row in sorted(issued.items()):
        if diff: continue
        if not records or records[-1][0]!=row[2]: records.append([row[2],draw+1,0,0,0,0])
        records[-1][2]=draw+1
        records[-1][3+('enemies','combat','inventory').index(row[5])]+=1
    writer.writerows(records)
print(freq,repeated)
