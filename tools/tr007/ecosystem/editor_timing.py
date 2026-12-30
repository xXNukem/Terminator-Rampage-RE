"""Ejecuciones alternadas de DoorPreviewTests con la misma hoja móvil."""
import json
import os
import re
from statistics import median
import sys

from verify import LAB, ROOT, SRC, run


def main():
    os.environ.update(SDL_GPU_DRIVER='metal', SDL_AUDIO_DRIVER='dummy')
    directory = LAB/'timing'/(LAB/'actual/identity.txt').read_text().strip()
    if sys.argv[1:] == ['--report-only']:
        report(directory)
        return
    scene = SRC/'Vortex-Editor/examples/VE-018/DoorShowcase.velevel'
    runs = {'base': [], 'actual': []}
    builds = ROOT/'build/ecosystem7'
    for label in ('base', 'actual', 'actual', 'base', 'actual', 'base', 'base', 'actual'):
        trial = directory/label/str(len(runs[label]))
        trial.mkdir(parents=True, exist_ok=True)
        executable = builds/label/'Editor/DoorPreviewTests'
        args = [executable, scene, '--gpu']
        if not runs[label]:
            args.append(trial)
        output = run(trial, args)
        samples = re.findall(r'(CPU|GPU) moving 800x450 submit ms median=([\d.]+) p95=([\d.]+)', output)
        assert len(samples) == 2 and 'shared planes, sprites, moving leaf and retry passed' in output
        runs[label].append({name: [float(mid), float(p95)] for name, mid, p95 in samples})
    (directory/'samples.json').write_text(json.dumps(runs, indent=2)+'\n')
    report(directory)


def report(directory):
    runs = json.loads((directory/'samples.json').read_text())
    for label, series in runs.items():
        for name in ('CPU', 'GPU'):
            for idx, stat in enumerate(('median', 'p95')):
                values = [sample[name][idx] for sample in series]
                print(label, name, stat, median(values), min(values), max(values))
    control = directory/'base/0'
    candidate = directory/'actual/0'
    shots = sorted(p.name for p in control.glob('*.png'))
    assert shots == sorted(p.name for p in candidate.glob('*.png'))
    different = [name for name in shots if (control/name).read_bytes() != (candidate/name).read_bytes()]
    print('PNG', len(shots), 'diferentes', different)
    # La ventana del inspector incluye el contador de rendimiento en vivo.
    # Conservar y señalar cualquier cambio ahí para su revisión por separado.
    assert len(shots) == 38 and set(different) <= {'inspector.png'}


if __name__ == '__main__':
    main()
