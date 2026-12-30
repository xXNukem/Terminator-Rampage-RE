"""Verifica los productos enlazados, ejecuta las baterías y captura el perfil predeterminado."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[3]
LAB = ROOT / 'research/tr007/ecosystem'
SRC = LAB / 'src'
PROGRAMS = {'Extremis': 'EXTREMIS-RE', 'Zero': 'ZeroToleranceRE',
            'Editor': 'VortexEditor', 'Wrath': 'WrathOfEarthRE'}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def run(cwd, args, **env):
    cmd = [str(x) for x in args]
    print(cwd.name, *cmd[:3], flush=True)
    proc = subprocess.run(cmd, cwd=cwd, env={**os.environ, **env}, timeout=600,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    (cwd / 'commands.log').open('ab').write((shlex.join(cmd)+'\n').encode()+proc.stdout)
    proc.check_returncode()
    return proc.stdout.decode(errors='replace')


def verify_identity(build, project, dest):
    product = PROGRAMS[project]
    directory = build / project
    identity = directory / (product+'.identity')
    signature, *products = identity.read_text().splitlines()
    manifest = build / 'sdk/share/Vortex/VortexSourceManifest.txt'
    assert signature.startswith(digest(manifest)+'|version=0.1.0|api=2|abi=5|')
    assert signature.endswith('|cpu=1|GPU=1|FM=1|SDL3=1|Release')
    lib = directory / '_deps/vortex-build/src/vortex' if project == 'Wrath' else build / 'sdk/lib'
    if project == 'Wrath':
        assert digest(lib.parents[1] / manifest.name) == digest(manifest)
    link = next(p for p in directory.rglob('link.txt') if ' -o '+product+' ' in p.read_text()
                or ' -o ../../'+product+' ' in p.read_text())
    archives = {Path(entry).name: (link.parents[2] / entry).resolve()
                for entry in shlex.split(link.read_text()) if 'libvortex_' in entry and entry.endswith('.a')}
    assert {'libvortex_cpu.a', 'libvortex_gpu.a'} <= archives.keys()
    assert all(lib in path.parents for path in archives.values())
    for row in products:
        sha, filename = row.split()
        assert sha == digest(directory / product if filename == product else archives[filename])
    shutil.copy(identity, dest)
    shutil.copy(link, dest/'link.txt')
    return directory/product


def editor(app, dest):
    # Reutiliza únicamente los parámetros de compilación y enlace de ShowcaseTests.
    build = app.parent
    entry = next(i for i in json.loads((build/'compile_commands.json').read_text())
                 if i['file'].endswith('/tests/showcase.cpp'))
    command = shlex.split(entry['command'])
    args = command[:command.index('-o')] + ['-Wall', '-Wextra', '-Wpedantic']
    source = Path(__file__).with_name('preview.cpp').resolve()
    obj = dest/'preview.o'
    run(build, [*args, '--analyze', source, '-o', dest/'preview.plist'])
    run(build, [*args, '-c', source, '-o', obj])
    # El enlace del ejecutable de prueba usa las mismas bibliotecas de Editor.
    command = shlex.split((build/'CMakeFiles/ShowcaseTests.dir/link.txt').read_text())
    command[command.index(entry['output'])] = obj
    command[command.index('-o')+1] = dest/'preview'
    run(build, command)
    run(dest, [dest/'preview', SRC/'Vortex-Editor/examples/VE-016/VerticalShowcase.velevel'])


def extremis(app, dest):
    lab = SRC/'Extremis/GAME.LAB'
    run(app.parent, ['cmake', '--build', '.', '--target', 'lighting_validation', '--parallel', '3'])
    for backend in ('cpu', 'gpu'):
        trial = dest/(backend+'-startup')
        trial.mkdir(exist_ok=True)
        (trial/'capture').touch()
        (trial/'input').write_text(f'VortexTrial1 "{lab}" 0 0\n')
        run(dest, [app, '--vortex-play', trial], EXTREMIS_RENDER_BACKEND=backend, SDL_AUDIO_DRIVER='dummy')
        assert (trial/'status').read_text().strip() == 'Ready level=0 changes=0'
        run(dest, [app.parent/'lighting_validation', lab, backend, dest/backend, '0', '960', '540'])


def zero(app, dest):
    replay = dest/'commands.txt'
    replay.write_text('18 W\n7 WR\n9 J\n6 S\n4 A\n3 L\n17 WJ\n')
    traces = []
    for backend in ('cpu', 'gpu'):
        for level in (1, 9, 17, 25, 32, 40):
            result = run(dest, [app, '--backend', backend, '--level', level, '--mute',
                                '--rom', SRC/'ZeroToleranceRE/original/Zero Tolerance (USA, Europe).md',
                                '--frames', 1, '--replay', replay, '--trace',
                                '--capture', f'{backend}-{level}.bmp'])
            traces += [re.sub(' (seconds|ms/frame)=.*', '', row)
                       for row in result.splitlines() if row.startswith(('trace=', 'backend='))]
    assert len(traces) == 24
    (dest/'traces.txt').write_text('\n'.join(traces)+'\n')


def wrath(app, dest):
    for backend in ('cpu', 'gpu'):
        for light in ('original', 'vortex'):
            for pose in ('initial', 'blackout', 'door-lateral', 'subducator', 'drift-008', 'alien-key'):
                name = f'{backend}-{light}-{pose}'
                run(dest, [app, '--smoke-test', '--pose', pose, '--world-only', '--lighting', light,
                           '--capture', name+'.bmp', *(['--gpu'] if backend == 'gpu' else [])],
                    WOE_PREF_PATH=str(dest/name))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('revision', choices=('base', 'actual'))
    parser.add_argument('--projects', nargs='+', choices=PROGRAMS, default=list(PROGRAMS))
    parser.add_argument('--skip-ctest', action='store_true')
    args = parser.parse_args()
    root = LAB/args.revision
    builds = ROOT/'build/ecosystem7'/args.revision
    os.environ.update(GIT_OPTIONAL_LOCKS='0', PYTHONDONTWRITEBYTECODE='1',
                      SDL_GPU_DRIVER='metal', WOE_PREF_PATH=str(root/'prefs'))
    for project in args.projects:
        dest = root/project
        dest.mkdir(exist_ok=True)
        app = verify_identity(builds, project, dest)
        if not args.skip_ctest:
            overrides = {'SDL_AUDIO_DRIVER': 'dummy'} if project in ('Editor', 'Zero') else {}
            run(dest, ['ctest', '--test-dir', app.parent, '--parallel', '2', '--output-on-failure',
                       '--output-log', dest/'ctest.log', '--timeout', '60', '--no-tests=error'], **overrides)
        {'Extremis': extremis, 'Zero': zero, 'Editor': editor, 'Wrath': wrath}[project](app, dest)
        images = sorted(dest.rglob('*.bmp'))
        assert images
        (dest/'frames.sha256').write_text(''.join(f'{digest(f)}  {f.relative_to(dest)}\n' for f in images))
        print(project, len(images), 'capturas')


if __name__ == '__main__':
    main()
