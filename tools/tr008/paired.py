"""Use identical clock steps and current benchmark frontend with two independently built static libraries."""
from pathlib import Path
import csv
import re
import shlex
import subprocess as sp
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
control, release = [Path(p).resolve() for p in sys.argv[1:]]
clock = 'update(options.headless ? 1. / 60. : std::min(.2, double(begin - previous) / 1e9));'
source = (root/'src/app.cpp').read_text()
assert source.count(clock) == 1
with tempfile.TemporaryDirectory() as temp:
    folder = Path(temp)
    app = folder/'fixed.cpp'
    app.write_text(source.replace(clock,'update(1. / 60.);'))
    for build in (control, release):
        cmd = shlex.split((build/'CMakeFiles/TerminatorRampageRE.dir/link.txt').read_text())
        cmd[cmd.index('-o')+1] = folder/build.name
        for unit in ('main','app','options'):
            obj = 'CMakeFiles/TerminatorRampageRE.dir/src/'+unit+'.cpp.o'
            cmd[cmd.index(obj)] = app if unit == 'app' else release/obj
        sp.run(cmd+['-std=c++17','-DTR_GPU=1','-I'+str(root/'src'),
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
                log = sp.check_output([folder/build.name,'--data-dir',Path.home()/'Desktop/RAMPAGE',
                                       '--benchmark' if mode=='window' else '--benchmark-offscreen',
                                       '--windowed','--frames',str(frames),'--level','17','--renderer',device,
                                       '--width',str(w),'--height',str(h),'--fov','78','--aspect','auto',
                                       '--no-vsync'],text=True,cwd=root)
                assert f'BENCHMARK {device.upper()} {w}x{h} FOV 78 frames {frames}' in log
                assert 'Frame cap 0 VSync 0' in log
                fields = [re.search(key+r' ([.0-9]+)',log)[1] for key in keys]
                print(build.name, device, mode, w, *fields,flush=True)
                writer.writerow([build.name,device,mode,w,frames,*fields])
                stream.flush()
