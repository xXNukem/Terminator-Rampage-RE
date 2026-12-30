"""Reproduce sin Git la entrada de la huella de Vortex en un árbol de compilación incremental."""
from pathlib import Path
import hashlib
import shutil

root = Path(__file__).resolve().parents[3]
lab = root/'research/tr007/ecosystem'
source = root.parent/'VortexEngine'
target = lab/'engine'
if not target.exists():
    shutil.copytree(root/'research/tr007/engine-base', target)


def inventory(directory):
    paths = [directory/'CMakeLists.txt', directory/'docs/architecture-contract.md']
    for subset in ('include/vortex', 'src/vortex', 'cmake'):
        paths += [p for p in (directory/subset).rglob('*') if p.is_file()]
    return {p.relative_to(directory): hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}


snapshot = inventory(source)
previous = inventory(target)
if previous.keys() - snapshot.keys():
    raise RuntimeError('La fuente ha eliminado archivos. Seleccionar otro árbol limpio.')
for key, value in snapshot.items():
    if previous.get(key) != value:
        (target/key).parent.mkdir(exist_ok=True, parents=True)
        shutil.copyfile(source/key, target/key)
if inventory(target) != snapshot:
    raise RuntimeError('El espejo del motor no coincide.')
manifest = ''.join(f'{snapshot[p]}  {p}\n' for p in sorted(snapshot, key=str))
(lab/'actual/source.txt').write_text(manifest)
