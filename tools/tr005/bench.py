"""Private ABBA measurement, same compile flags and draw path for both versions."""
import csv
from pathlib import Path
import re
import shlex
import subprocess as sp
import sys
from variants import root,lab,flags


def compile_scene(version, fixed):
    src=lab/'base/src' if version==4 else root/'src'
    build=root/('build/baseline5' if version==4 else 'build/release')
    text=(src/('render/scene.cpp' if (src/'render').is_dir() else 'scene.cpp')).read_text().replace('struct Scene::View {','''struct Scene::View {
    unsigned samples = 0;
    Uint64 prepareNs = 0;
    ~View() { if (samples > 15) std::cout << "preparation " << prepareNs / 1e6 / (samples-15) << "\\n"; }
''').replace('if (loaded != &game.level()) bind(game);','auto beginPrepare = SDL_GetTicksNS(); if (loaded != &game.level()) bind(game);')
    text=text.replace('const fp::View camera{','if (++samples > 15) prepareNs += SDL_GetTicksNS()-beginPrepare; const fp::View camera{')
    path=lab/f'bench{version}'
    path.with_suffix('.cpp').write_text(text)
    sp.run(flags[:-3]+['-I'+str(src)]+flags[-2:]+['-c',path.with_suffix('.cpp'),'-o',path.with_suffix('.o')],check=True)
    link=shlex.split((build/'CMakeFiles/TerminatorRampageRE.dir/link.txt').read_text())
    link[link.index('-o')+1]=path
    link.insert(link.index('librampage.a'),path.with_suffix('.o'))
    if fixed:
        # Control only. Present the same 756 headings regardless of host timing.
        original=(src/('app/session.cpp' if (src/'app').is_dir() else 'app.cpp')).read_text()
        line='update(options.headless ? 1. / 60. : std::min(.2, double(begin - previous) / 1e9));'
        assert original.count(line)==1
        ctrl=lab/f'control{version}.cpp'
        ctrl.write_text(original.replace(line,'update(1. / tickRate);'))
        sp.run(flags[:-3]+['-I'+str(src)]+flags[-2:]+['-c',ctrl,'-o',ctrl.with_suffix('.o')],check=True)
        old = 'CMakeFiles/TerminatorRampageRE.dir/src/app.cpp.o'
        if old in link:
            link.remove(old)
        link.insert(link.index('librampage.a'), ctrl.with_suffix('.o'))
    sp.run(link,cwd=build,check=True)

def run(level,backend,version,num,frames):
    invocation=[lab/f'bench{version}','--data-dir',lab/'original','--benchmark','--windowed',
                '--frames',str(frames),'--level',str(level),'--renderer',backend,'--width','1280','--height','720',
                '--fov','78','--aspect','auto','--no-vsync']
    trace=sp.check_output(invocation,text=True,cwd=root,stderr=sp.STDOUT)
    (lab/f'bench-{level}-{backend}-{num}-{frames}.log').write_text(trace)
    assert 'BENCHMARK '+backend.upper()+' 1280x720 FOV 78 frames '+str(frames) in trace and 'Frame cap 0 VSync 0' in trace,trace
    def measure(key):
        return float(re.search(key+r' ([.0-9e+-]+)',trace)[1])
    prep=measure('preparation')
    return [level,backend,num,version,measure('sim ms/tick'),prep,round(measure('draw ms')-prep,7),
            measure('present ms'),measure('ms/frame'),measure('p95'),measure('p99'),int(measure('ticks'))]

if __name__=='__main__':
    reverse='--reverse' in sys.argv
    fixed='--fixed' in sys.argv or reverse
    extended='--long' in sys.argv
    assert not (fixed and extended)
    frames=756 if fixed else 1512 if extended else 360
    levels=[17,1] if fixed else [17] if extended else [1,9,17,25,32]
    for version in (4,5):
        compile_scene(version,fixed)
    if '--build' in sys.argv: sys.exit()
    filename='repeat5.csv' if reverse else 'control5.csv' if fixed else 'long5.csv' if extended else 'performance5.csv'
    with (root/'docs/fidelity'/filename).open('w') as stream:
        writer=csv.writer(stream)
        writer.writerow(['floor','backend','pass','TR','simMsPerTick','prepareMs','remainingDrawMs','presentMs','frameMs','p95Ms','p99Ms','ticks'])
        for level in levels:
            for backend in (('gpu',) if fixed or extended else ('gpu','cpu')):
                durations=[]
                for i,version in enumerate((5,4,4,5) if fixed and not reverse else (4,5,5,4)):
                    row=run(level,backend,version,i+4 if reverse else i,frames)
                    if fixed: assert row[-1]==756
                    writer.writerow(row)
                    stream.flush()
                    durations.append(row[8])
                a,b,c,d=durations
                if fixed and not reverse: a,b,c,d=b,a,d,c
                print(level,backend,(a+d)/2,(b+c)/2,100*((b+c)/(a+d)-1),flush=True)
