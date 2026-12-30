"""Twelve additional headings for the four MAP1 samples. Never change the comparison set."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import csv
import shutil
import sys
import numpy as np
from PIL import Image, ImageDraw

root = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(root / 'tools/tr005'))
import world
from metrics import union, palette

lab = root / 'research/tr007'
folder = lab / 'offsets'
world.LAB = world.probe.LAB = folder
ids = ['19-1', '26-2', '30-1', '31-2']
levels = [int(k.split('-')[0]) for k in ids]


def capture():
    folder.mkdir(exist_ok=True)
    if not (folder / 'original').exists():
        shutil.copytree(lab / 'original', folder / 'original')
    with (lab / 'scene6/views.csv').open() as stream:
        samples = {row['id']: row for row in csv.DictReader(stream)}
    with (folder / 'views.csv').open('w') as stream:
        writer = csv.writer(stream)
        for key, level in zip(ids, levels):
            s = samples[key]
            for i, delta in enumerate((-5, 7, 11)):
                writer.writerow([level, i, s['pivotX'], s['pivotY'], (int(s['yaw'])+delta)%512, 'MAP1', 0])
    with ThreadPoolExecutor(2) as pool:
        selected = [int(s) for s in sys.argv[1:] if s.isdigit()] or levels
        failed = list(filter(None, pool.map(world.attempt, selected)))
        if failed:
            sys.exit(f'Incomplete references {failed}')


def measure():
    out = root / 'captures/tr007/world'
    rows = []
    for version in (6, 7):
        sample = folder / f'scene{version}'
        with (sample / 'views.csv').open() as stream:
            views = list(csv.DictReader(stream))
        assert len(views) == 12
        if version == 6:
            original = views
        else:
            assert [list(v.values())[:-1] for v in views] == [list(v.values())[:-1] for v in original]
    for level in levels:
        sheet = Image.new('RGB', (1600, 660))
        for i in range(1, 4):
            k = f'{level}-{i}'
            data = np.fromfile(folder / f'turn/{level}/dos/SHOT0{i}.RAW', 'u1')
            ref = palette[data[:64000].reshape(200, 320)]
            frames, maps = [ref], []
            for v in (6, 7):
                a, b = [np.fromfile(folder / f'scene{v}/{k}.{name}', 'u1').reshape(200, 320, 3)
                        for name in ('cpu', 'metal')]
                frames.append(a)
                d = np.abs(a.astype(int)-ref)
                d[~union] = 0
                maps.append(np.minimum(255, 3*d).astype('u1'))
                rows.append([k, next(s['yaw'] for s in views if s['id']==k), v,
                             int(union.sum()), d[union].mean(), np.abs(b.astype(int)-ref)[union].mean(),
                             int(np.count_nonzero(d.any(2))), int(np.count_nonzero((a!=b).any(2)))])
            y = (i-1)*220
            sheet.paste(Image.fromarray(np.hstack(frames+maps)), (0, y+20))
            pen = ImageDraw.Draw(sheet)
            for j, text in enumerate([k+' DOS', 'TR-006', 'TR-007', 'TR-006 x3 ROI', 'TR-007 x3 ROI']):
                pen.text((320*j+4, y+3), text, fill='white')
        sheet.save(out / f'offset-{level:02d}.png')
    with (root / 'docs/fidelity/offsets7.csv').open('w') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow('id yaw TR samples cpuMAE metalMAE wrongRGB cpuMetal'.split())
        writer.writerows(rows)


if __name__ == '__main__':
    if '--measure' in sys.argv:
        sys.path.insert(0, str(root / 'tools/tr007'))
        import diagnostics
        for version in (6, 7):
            diagnostics.render(7, version, offsets=True)
        measure()
    else:
        capture()
