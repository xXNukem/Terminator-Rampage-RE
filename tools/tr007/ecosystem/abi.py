"""Reenlaza objetos del control sin recompilarlos y verifica ejecuciones con el SDK candidato."""
import argparse
import json
import os
from pathlib import Path
import re
import shlex
import subprocess

from verify import LAB, ROOT, SRC, PROGRAMS, digest, run, wrath, zero


def records(sdk):
    names = ('first_person::View', 'first_person::WallSample', 'first_person::SceneStyle',
             'first_person::RenderBuffers', 'first_person::RenderWorkers', 'first_person::RegionLayer',
             'gpu::SceneMaterials', 'gpu::SceneRenderer', 'gpu::SceneRenderer::RegionSlots',
             'gpu::Planes', 'gpu::Walls', 'gpu::WallTexels', 'gpu::PlaneTile', 'gpu::HorizontalSpan')
    source = '#include <vortex/render/first_person/render_workers.h>\n#include <vortex/gpu/scene_materials.h>\n'
    source += ''.join(f'static_assert(sizeof(vortex::{name}) > 0);\n' for name in names)
    db = ROOT/'build/ecosystem7/base/Editor/compile_commands.json'
    entry = next(i for i in json.loads(db.read_text()) if i['file'].endswith('/tests/showcase.cpp'))
    flags = [opt for opt in shlex.split(entry['command'])
             if opt.startswith('-I') and (Path(opt[2:])/'SDL3/SDL.h').is_file()]
    command = ['clang++', '-std=c++17', '-isystem', sdk/'include', *flags, '-Xclang',
               '-fdump-record-layouts', '-fsyntax-only', '-x', 'c++', '-']
    raw = subprocess.check_output(command, input=source, text=True)
    layouts = {}
    for block in raw.split('*** Dumping AST Record Layout'):
        tag = re.match(r'\s*0 \| (?:struct|class) vortex::([^\n]+)\n', block)
        if tag and tag[1] in names:
            layouts[tag[1]] = block.strip()
    assert layouts.keys() == set(names), layouts.keys()
    return '\n'.join(layouts[key] for key in names)+'\n'


def symbols(archive):
    listing = subprocess.check_output(['nm', '-gU', archive], text=True)
    names = [line.split()[-1][1:] for line in listing.splitlines()
             if ' T ' in line and '__ZN' in line and '6vortex' in line]
    return set(subprocess.check_output(['c++filt', *names], text=True).splitlines())


def relink(build, target, sdk, dest, name, obj=None):
    spec = next(build.rglob(f'CMakeFiles/{target}.dir/link.txt'))
    cmd = shlex.split(spec.read_text())
    exe = dest/name
    cmd[cmd.index('-o')+1] = str(exe)
    for i, arg in enumerate(cmd):
        if arg.endswith('.a') and Path(arg).name.startswith('libvortex_'):
            cmd[i] = str(sdk / Path(arg).name)
        if obj and arg.endswith('/showcase.cpp.o'):
            cmd[i] = str(obj)
    (dest/(name+'.link')).write_text(shlex.join(cmd)+'\n')
    subprocess.run(cmd, check=True, cwd=spec.parents[2])
    return exe


def smoke_extremis(app, dest):
    for backend in ('cpu', 'gpu'):
        trial = dest/(backend+'-startup')
        trial.mkdir(exist_ok=True)
        for marker in ('input', 'capture'):
            (trial/marker).write_bytes((LAB/'base/Extremis'/trial.name/marker).read_bytes())
        run(dest, [app, '--vortex-play', trial], EXTREMIS_RENDER_BACKEND=backend, SDL_AUDIO_DRIVER='dummy')
        assert (trial/'status').read_text().strip() == 'Ready level=0 changes=0'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sdk', default='sdk')
    args = parser.parse_args()
    builds = ROOT/'build/ecosystem7'
    sdk = builds/'actual'/args.sdk
    identity = digest(sdk/'share/Vortex/VortexSourceManifest.txt')
    report = LAB/'abi'/identity
    report.mkdir(exist_ok=True, parents=True)
    os.environ.update(SDL_GPU_DRIVER='metal', PYTHONDONTWRITEBYTECODE='1')
    before_layout = records(builds/'base/sdk')
    after_layout = records(sdk)
    (report/'layout-base.txt').write_text(before_layout)
    (report/'layout-actual.txt').write_text(after_layout)
    assert before_layout == after_layout
    for archive in ('libvortex_cpu.a', 'libvortex_gpu.a'):
        before = symbols(builds/'base/sdk/lib'/archive)
        after = symbols(sdk/'lib'/archive)
        print(archive, len(before), len(after), 'retirados', len(before-after), flush=True)
        (report/(archive+'.removed')).write_text('\n'.join(sorted(before-after)))
        (report/(archive+'.added')).write_text('\n'.join(sorted(after-before)))
    for project, product in PROGRAMS.items():
        dest = report/project
        dest.mkdir(exist_ok=True)
        build = builds/'base'/project
        target = 'InExtremisPort' if project == 'Extremis' else product
        app = relink(build, target, sdk/'lib', dest, product)
        if project == 'Editor':
            preview = relink(build, 'ShowcaseTests', sdk/'lib', dest, 'preview', LAB/'base/Editor/preview.o')
            run(dest, [preview, SRC/'Vortex-Editor/examples/VE-016/VerticalShowcase.velevel'])
        else:
            {'Extremis': smoke_extremis, 'Zero': zero, 'Wrath': wrath}[project](app, dest)
        images = sorted(dest.rglob('*.bmp'))
        assert len(images) == {'Extremis': 2, 'Editor': 16, 'Zero': 12, 'Wrath': 24}[project]
        for image in images:
            assert image.read_bytes() == (LAB/'base'/project/image.relative_to(dest)).read_bytes(), image
        if project == 'Zero':
            assert (dest/'traces.txt').read_bytes() == (LAB/'base/Zero/traces.txt').read_bytes()
        print(project, 'ABI', len(images), 'idénticas', flush=True)


if __name__ == '__main__':
    main()
