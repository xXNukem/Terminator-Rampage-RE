"""Re-run the prior 650 ticks without modifying any TR-004 capture or CSV."""
import importlib.util
from pathlib import Path
import subprocess

base = Path('research/tr005/ai')
spec = importlib.util.spec_from_file_location('history', 'tools/tr004/ai/compare.py')
old = importlib.util.module_from_spec(spec)
spec.loader.exec_module(old)
targets = Path('research/tr3/targets.txt').read_text().splitlines()


def run():
    passed = 0
    for kind in range(7):
        number, floor, _, x, y, ax, ay, _ = targets[kind].split()
        for solo in (0, 1):
            tag = number+'o'+('solo' if solo else '')
            seed, reference = old.read(tag)
            args = f'{number} {floor} {x} {y} {ax} {ay} {solo} {seed} 1 0\n'
            result = subprocess.check_output([base/'historical', base.parent/'original'], input=args, text=True)
            samples = [list(map(int, row.split())) for row in result.splitlines()]
            assert len(samples) >= len(reference)
            for cycle,(expected,observed) in enumerate(zip(reference,samples),1):
                assert expected == observed, (tag,cycle,expected,observed)
                passed += 1
            print(tag,len(reference))
    assert passed == 650
    print('TR-004',passed)


if __name__ == '__main__':
    run()
