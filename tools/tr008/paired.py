"""Use identical clock steps and the same presentation target with two independently built static libraries."""
from pathlib import Path
import csv
import os
import re
import shlex
import subprocess as sp
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
control, release = [Path(p).resolve() for p in sys.argv[1:]]
clock = 'update(options.headless ? 1. / 60. : std::min(.2, double(begin - previous) / 1e9));'


def fixed_driver(build, cmd, folder):
    # Link only one version of the port. Mixing the old and new archives
    # duplicates audio symbols and can combine incompatible session layouts.
    old = 'CMakeFiles/TerminatorRampageRE.dir/src/app.cpp.o'
    driver = folder/(build.name + '.cpp')
    archived = old in cmd
    if archived:
        src = build.parent/'original-src'
        source = (src/'app.cpp').read_text()
        # The frozen TR-008 control predates --benchmark-offscreen.
        # Give its measurement loop the same warmup and readback target.
        signature = 'void run(const FrameObserver& observer) {'
        prefix, run = source.split(signature)
        target = ('BenchmarkTarget target(renderer(), std::getenv("TR_OFFSCREEN") != nullptr, '
                  'cfg.width, cfg.height);')
        assert run.count('check(SDL_RenderPresent(renderer()));') == 2
        run = run.replace('int count = 0;', 'int count = 0;\n'+target, 1)
        run = run.replace('check(SDL_RenderPresent(renderer()));', 'check(target.finish());')
        source = ('#include <cstdlib>\n#include "app/benchmark.h"\n' + prefix + signature + run)
        cmd[cmd.index(old)] = driver
    else:
        src = root/'src'
        source = (src/'app/session.cpp').read_text()
        cmd.insert(cmd.index('librampage.a'), driver)
    assert source.count(clock) == 1
    driver.write_text(source.replace(clock,'update(1. / 60.);'))
    return src, archived


with tempfile.TemporaryDirectory() as temp:
    folder = Path(temp)
    legacy = set()
    for build in (control, release):
        cmd = shlex.split((build/'CMakeFiles/TerminatorRampageRE.dir/link.txt').read_text())
        cmd[cmd.index('-o')+1] = folder/build.name
        src, archived = fixed_driver(build, cmd, folder)
        if archived:
            legacy.add(build)
        sp.run(cmd+['-std=c++17','-DTR_GPU=1','-I'+str(src),'-I'+str(root/'src'),
                    '-I'+str(root.parent/'VortexEngine/include'),'-I/opt/homebrew/include'],
               cwd=build,check=True)
    with (release/'paired.csv').open('w') as stream:
        writer = csv.writer(stream,lineterminator='\n')
        keys = ['FPS','ms/frame','p95','p99','draw ms','present ms','ticks']
        writer.writerow(['build','device','mode','width','frames',*keys])
        for device, mode, w, h, frames in [('gpu','window',3440,1440,240),
                                            ('gpu','offscreen',3440,1440,300),
                                            ('cpu','offscreen',3440,1440,180),
                                            ('gpu','offscreen',1280,720,240)]:
            for build in (control,release,release,control):
                env = os.environ.copy()
                env.pop('TR_OFFSCREEN', None)
                if mode == 'offscreen':
                    env['TR_OFFSCREEN'] = '1'
                log = sp.check_output([folder/build.name,'--data-dir',Path.home()/'Desktop/RAMPAGE',
                                       '--benchmark' if mode=='window' or build in legacy else '--benchmark-offscreen',
                                       '--windowed','--frames',str(frames),'--level','17','--renderer',device,
                                       '--width',str(w),'--height',str(h),'--fov','78','--aspect','auto',
                                       '--no-vsync'],text=True,cwd=root,env=env)
                assert ('Offscreen composition' in log) == (mode == 'offscreen')
                assert f'BENCHMARK {device.upper()} {w}x{h} FOV 78 frames {frames}' in log
                assert 'Frame cap 0 VSync 0' in log
                fields = [re.search(key+r' ([.0-9]+)',log)[1] for key in keys]
                print(build.name, device, mode, w, *fields,flush=True)
                writer.writerow([build.name,device,mode,w,frames,*fields])
                stream.flush()
