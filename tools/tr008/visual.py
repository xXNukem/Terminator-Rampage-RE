"""Re-render private TR-007 camera fixtures, retaining only numerical results."""
import csv
from pathlib import Path
import shlex
import subprocess as sp
import sys
import tempfile
import numpy as np

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root/'tools/tr005'))
from metrics import palette, raw, regions, union

lab = root/'research/tr007'
build = root/sys.argv[1]
link = shlex.split((build/'CMakeFiles/tr_tests.dir/link.txt').read_text().split('-o tr_tests  ')[1])
groups = [('scene7','views0-7',128), ('extra7','views6-7',24), ('fresh7','views7-7',24),
          ('motion7','turns7',96), ('offsets/scene7','offsets/views7-7',12)]
results = []
poses = {}
with (root/'docs/fidelity/turns7.csv').open() as stream:
    heights = {(r['level'], r['step']): int(r['currentHeight']) for r in csv.DictReader(stream)}
for group, fixture, count in groups:
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        app = folder/'compare'
        # Adapt archived camera drivers without changing the private originals.
        source = (lab/(fixture+'.cpp')).read_text()
        source = source.replace('"scene.h"', '"render/scene.h"').replace(
            '"simulation/lighting.h"', '"render/lighting.h"')
        driver = folder/'driver.cpp'
        driver.write_text(source)
        sp.run(['clang++','-std=c++17','-DTR_GPU=1','-O3','-DNDEBUG','-I'+str(root/'src'),
                '-I'+str(root.parent/'VortexEngine/include'),'-I/opt/homebrew/include',
                driver,*link,'-o',app],cwd=build,check=True)
        sp.run([app,folder]+(['partial'] if count != 128 else []),cwd=root,check=True,stdout=sp.DEVNULL)
        assert len(list(folder.glob('*.metal'))) == count
        with (folder/'views.csv').open() as stream:
            for pose in csv.DictReader(stream):
                poses[group, pose['id']] = tuple(pose[k] for k in ('pivotX','pivotY','eyeX','eyeY','z','yaw'))
        group_rows = []
        for f in sorted(folder.glob('*.cpu')):
            key = f.stem
            level, n = key.split('-')
            if group == 'scene7':
                data = raw(key)
            else:
                source = {'extra7':root/'research/tr006/turn','motion7':lab/'landing',
                          'fresh7':lab/'turn','offsets/scene7':lab/'offsets/turn'}[group]
                data = np.fromfile(source/level/f'dos/SHOT0{n}.RAW','u1')
            dos = palette[data[:64000].reshape(200,320)].astype(int)
            cpu, gpu, old = [np.fromfile(p,'u1').reshape(200,320,3)
                             for p in (f,f.with_suffix('.metal'),lab/group/f.name)]
            assert np.array_equal(cpu,gpu), (group,key,'CPU/Metal')
            before, after = [np.abs(a-dos) for a in (old,cpu)]
            row = [group,key,int(before[union].sum()),int(after[union].sum()),
                   int(after[union].any(1).sum()),int((cpu!=old).any(2).sum()),
                   *[round(float(after[m].mean()),5) for m in regions]]
            if group == 'motion7' and key in ('26-1','32-1'):
                assert poses[group,key] == poses['scene7',level+'-0']
                assert (heights[level,'0'], heights[level,'1']) == (0, 200)
                assert not after[regions[-1]].any(), (key, 'lower region')
            group_rows.append(row)
            if row[2]!=row[3] or key in ('26-1','32-1','15-2'):
                print(group,key,row[2:],flush=True)
        assert len(group_rows) == count
        results += group_rows
        pixels = count*int(union.sum())
        print(group, pixels, sum(r[3] for r in group_rows)/(3*pixels),
              100-100*sum(r[4] for r in group_rows)/pixels,flush=True)
        if count == 128 and '--quick' in sys.argv:
            break
if '--quick' not in sys.argv:
    pixels = 152 * int(union.sum())
    exact = 100 - 100 * sum(r[4] for r in results[:152]) / pixels
    print('Combined', pixels, exact)
    assert exact >= 97.32264
output = 'quick8.csv' if '--quick' in sys.argv else 'visual8.csv'
with (build/output).open('w') as stream:
    writer = csv.writer(stream,lineterminator='\n')
    writer.writerow('series camera abs7 abs8 wrong8 changedFull upper middle lower'.split())
    writer.writerows(results)
