"""Cross-link the same TR-006 scene to each Vortex library. Balance order over six permutations."""
import csv
from itertools import permutations
import shlex
import subprocess as sp
import sys
import bench

sys.argv.append('--fixed')
root,lab=bench.root,bench.lab
baseline=root/'build/baseline7'
build=root/'build/release'
for v in (6,7):
    bench.compile_scene(v)
link=shlex.split((baseline/'CMakeFiles/TerminatorRampageRE.dir/link.txt').read_text())
link[link.index('-o')+1]=lab/'fixed67'
link[link.index('CMakeFiles/TerminatorRampageRE.dir/src/app.cpp.o')]=lab/'fixed6.o'
link.insert(link.index('librampage.a'),lab/'bench6.o')
link=[str(build/arg) if str(arg).startswith('_deps/vortex-build/') else arg for arg in link]
sp.run(link,cwd=baseline,check=True)
out=root/'docs/fidelity'
with (out/'fixed7.csv').open() as master, (out/'level17.csv').open('w') as stream:
    writer=csv.writer(stream,lineterminator='\n')
    writer.writerow(next(csv.reader(master)))
    counts=None
    for i,group in enumerate(permutations((6,67,7))):
        for j,version in enumerate(group):
            row=bench.run(17,'gpu',version,i*3+j,180,3440,1440)
            writer.writerow(row)
            stream.flush()
            observed=[*row[15:16],*row[17:20],*row[23:]]
            if counts is None:
                counts=observed
            assert observed==counts,(observed,counts)
            print(i,version,row[8],flush=True)
