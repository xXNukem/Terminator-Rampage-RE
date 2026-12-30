"""Re-run a private DOS sweep, shot or crossing probe in a new directory."""
import argparse
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = Path('research/tr004').resolve()
PROBE = Path('research/geo3/arrival4/probe.py').resolve()
KEYS = 'space , enter , , esc , esc , , space , , enter , n , , t e d , enter , , n , , , , , , , , , , ,'


def run(tag):
    # Reuse the assembly that created the archived trace, never the old DOS tree.
    source = ROOT / 'hits' / tag
    work = Path(tempfile.mkdtemp(prefix='repeat-' + tag + '-', dir=source.parent))
    print(work, flush=True)
    shutil.copytree(ROOT / 'original', work / 'dos')
    shutil.copyfile(source / 'probe.s', work / 'probe.s')
    config = (source / 'dos.conf').read_text()
    old = next(line.split('=', 1)[1] for line in config.splitlines() if line.startswith('captures='))
    config = config.replace(old, str(work))
    assert f'mount c "{work}/dos"' in config
    (work / 'dos.conf').write_text(config)
    subprocess.run([sys.executable, PROBE], cwd=work, check=True)
    seconds = 88 if tag == 'shot7' else 56
    cmd = ['dosbox-x', '-fastlaunch', '-time-limit', str(seconds), '-conf', 'dos.conf',
           '-c', 'probe', '-c', 'autotype -w 3 -p 1 ' + KEYS, '-c', 'rampage.com', '-c', 'exit']
    env = dict(os.environ, HOME=str(work), SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    with (work / 'dosbox.log').open('wb') as log:
        subprocess.run(cmd, cwd=work, env=env, stdout=log, stderr=subprocess.STDOUT, timeout=seconds * 4)
    if tag == 'shot7':
        for gun in range(8):
            rows = list(struct.iter_unpack('<28H', (work / f'dos/READ{gun}.RAW').read_bytes()))
            assert len(rows) == 84 and rows[-1][3] == 1 << gun
    else:
        rows = list(struct.iter_unpack('<16H', (work / 'dos/READ.RAW').read_bytes()))[16:]
        assert len(rows) == 94
        if tag.startswith('rerun'):
            assert rows[-1][3] == 159
        elif tag.startswith('cross'):
            assert rows[0][0:2] == (6592, 6976) and rows[0][3] >> 8 == 5
        elif tag.startswith('guard'):
            assert rows[0][1:3] == (6720, 7360)
    print('Trace complete. Verify actor coordinates and timing before comparison.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    archived = [p.name for p in (ROOT / 'hits').glob('rerun*_*') if (p / 'probe.s').exists()]
    archived.extend(['shot7', 'overlap6_-56', 'guard6_-56', 'guard1_6_-56', 'cross1_6_0', 'cross2_6_0'])
    parser.add_argument('capture', choices=sorted(archived))
    run(parser.parse_args().capture)
