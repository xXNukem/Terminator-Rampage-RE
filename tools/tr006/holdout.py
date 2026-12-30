"""Reserve diagonal views before changing the product. Same turn, eye and capture checks as TR-005."""
import csv
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'tools/tr005'))
import world

lab = root/'research/tr006'
world.LAB = world.probe.LAB = lab
levels = [3,8,13,18,23,28,30,32]
if '--render' in sys.argv:
    for version, build, src in ((5,'baseline6','research/tr006/base/src'),(6,'release','src')):
        if str(version) not in sys.argv: continue
        fixture = (root/'tools/tr005/visual.cpp').read_text().replace('research/tr005','research/tr006')
        fixture = fixture.replace('int view = 0','int view = 1')
        name = f'research/tr006/reserve{version}'
        (root/(name+'.cpp')).write_text(fixture)
        subprocess.run(['bash','research/tr004/link.sh','build/'+build,src,name],check=True)
        subprocess.run([name,lab/f'extra{version}','partial'],check=True)
        assert len(list((lab/f'extra{version}').glob('*.metal'))) == 3*len(levels)
else:
    with (lab/'views.csv').open('w') as stream:
        writer=csv.writer(stream)
        for row in csv.reader((root/'research/tr005/views.csv').open()):
            if int(row[0]) in levels:
                row[4]=(int(row[4]) + (37,-51,71)[int(row[1])])%512
                writer.writerow(row)
    with ThreadPoolExecutor(3) as pool:
        selected = [int(a) for a in sys.argv[1:] if a.isdigit()] or levels
        failed = list(filter(None,pool.map(world.attempt,selected)))
    if failed: sys.exit(f'Unverified floors {failed}')
