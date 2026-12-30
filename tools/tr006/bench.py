"""Release ABBA. Only timestamps and resource counters are added to private Scene copies."""
from pathlib import Path
import csv
import re
import shlex
import subprocess as sp
import sys

root=Path(__file__).resolve().parents[2]
lab=root/'research/tr006'

def compile_scene(version):
    src=lab/'base/src' if version==5 else root/'src'
    build=root/('build/baseline6' if version==5 else 'build/release')
    banks = 'walls.textures' if version==5 else 'materials.sources()'
    ref = 's' if version==5 else '*s.texture'
    text=(src/('render/scene.cpp' if (src/'render').is_dir() else 'scene.cpp')).read_text().replace('struct Scene::View {','''struct Scene::View {
    unsigned samples = 0;
    Uint64 prepareNs = 0;
    ~View() {
        size_t body = 0, actors = 0;
        for (auto& s : BANKS) body += (REF).pixels.size() * sizeof(vortex::Rgb);
        for (auto& s : bank.images) actors += s.indices.size() + s.texture.pixels.size() * sizeof(vortex::Rgb);
        if (samples > 15) std::cout << "preparation " << prepareNs / 1e6 / (samples-15)
             << " wallBytes " << body << " actorBytes " << actors << " atlases "
             << (gpu ? gpu->materials.atlasGeneration() : 0) << "\\n";
    }
'''.replace('BANKS',banks).replace('REF',ref))
    text=text.replace('if (loaded != &game.level()) bind(game);','auto beginPrepare = SDL_GetTicksNS(); if (loaded != &game.level()) bind(game);')
    text=text.replace('const fp::View camera{','if (++samples > 15) prepareNs += SDL_GetTicksNS()-beginPrepare; const fp::View camera{')
    path=lab/f'bench{version}'
    path.with_suffix('.cpp').write_text(text)
    flags=['clang++','-std=c++17','-DTR_GPU=1','-O3','-DNDEBUG','-I'+str(src),'-I'+str(root.parent/'VortexEngine/include'),'-I/opt/homebrew/include']
    sp.run(flags+['-c',path.with_suffix('.cpp'),'-o',path.with_suffix('.o')],check=True)
    link=shlex.split((build/'CMakeFiles/TerminatorRampageRE.dir/link.txt').read_text())
    link[link.index('-o')+1]=path
    link.insert(link.index('librampage.a'),path.with_suffix('.o'))
    sp.run(link,cwd=build,check=True)

def run(level,backend,version,num,frames,w,h):
    invocation=['/usr/bin/time','-l',lab/f'bench{version}','--data-dir',lab/'original','--benchmark','--windowed',
                '--frames',str(frames),'--level',str(level),'--renderer',backend,'--width',str(w),'--height',str(h),
                '--fov','78','--aspect','auto','--no-vsync']
    trace=sp.check_output(invocation,text=True,cwd=root,stderr=sp.STDOUT)
    (lab/f'bench-{w}-{level}-{backend}-{num}-{frames}.log').write_text(trace)
    assert f'BENCHMARK {backend.upper()} {w}x{h} FOV 78 frames {frames}' in trace and 'Frame cap 0 VSync 0' in trace and f'Verified world texture {w}x{h},' in trace,trace
    def measure(key):
        return float(re.search(key+r' ([.0-9e+-]+)',trace)[1])
    prep=measure('preparation')
    rss=int(re.search(r'(\d+)  maximum resident set size',trace)[1])
    return [level,backend,num,version,w,h,frames,measure('FPS'),measure('ms/frame'),measure('p95'),measure('p99'),
            measure('sim ms/tick'),prep,round(measure('draw ms')-prep,7),measure('present ms'),int(measure('ticks')),rss,
            int(measure('wallBytes')),int(measure('actorBytes')),int(measure('atlases'))]

if __name__=='__main__':
    for version in (5,6):
        compile_scene(version)
    if '--build' in sys.argv: sys.exit()
    if '--smoke' in sys.argv:
        for version in (5,6):
            for backend in ('gpu','cpu'):
                print(run(17,backend,version,version,60,3440,1440))
        sys.exit()
    repeats='--long' in sys.argv
    frames=360 if repeats else 150
    with (root/'docs/fidelity'/('long6.csv' if repeats else 'performance6.csv')).open('w') as stream:
        writer=csv.writer(stream,lineterminator='\n')
        writer.writerow(['floor','backend','pass','TR','width','height','frames','fps','frameMs','p95Ms','p99Ms','simMsPerTick','prepareMs','remainingDrawMs','presentMs','ticks','rssBytes','worldTextureBytes','spriteBytes','worldAtlases'])
        for w,h in ((1280,720),(1920,1080),(3440,1440)):
            for level in ([17,1] if repeats else [1,9,17,25,32]):
                for backend in ('gpu','cpu'):
                    if repeats and level==1 and (w,backend) not in ((1280,'cpu'),(3440,'gpu')):
                        continue
                    durations=[]
                    for i,version in enumerate((6,5,5,6) if repeats else (5,6,6,5)):
                        row=run(level,backend,version,i,frames,w,h)
                        writer.writerow(row)
                        stream.flush()
                        durations.append(row[8])
                    a,b,c,d=durations
                    if repeats: a,b,c,d=b,a,d,c
                    print(w,level,backend,(a+d)/2,(b+c)/2,100*((b+c)/(a+d)-1),flush=True)
