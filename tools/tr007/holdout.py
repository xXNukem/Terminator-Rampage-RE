"""Reserve diagonal views before changing the product. Same turn, eye and capture checks as TR-005."""
import csv
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'tools/tr005'))
import world

lab = root/'research/tr007'
world.LAB = world.probe.LAB = lab
levels = [1,7,11,16,17,25,29,32]
if __name__=="__main__":
    with (lab/'views.csv').open('w') as stream:
        writer=csv.writer(stream)
        for row in csv.reader((root/'research/tr005/views.csv').open()):
            if int(row[0]) in levels:
                row[4]=(int(row[4]) + (23,-29,113)[int(row[1])])%512
                writer.writerow(row)
    with ThreadPoolExecutor(3) as pool:
        selected = [int(a) for a in sys.argv[1:] if a.isdigit()] or levels
        failed = list(filter(None,pool.map(world.attempt,selected)))
    if failed: sys.exit(f'Unverified floors {failed}')
