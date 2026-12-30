"""Release ABBA. Only timestamps and resource counters are added to private Scene copies."""
from pathlib import Path
import csv
import re
import shlex
import subprocess as sp
import sys

root=Path(__file__).resolve().parents[2]
lab=root/'research/tr007'

def compile_scene(version):
    src=lab/'base/src' if version==6 else root/'src'
    build=root/('build/baseline7' if version==6 else 'build/release')
    banks = 'materials.sources()'
    ref = '*s.texture'
    text=(src/('render/scene.cpp' if (src/'render').is_dir() else 'scene.cpp')).read_text().replace('struct Scene::View {','''struct Scene::View {
    unsigned samples = 0;
    Uint64 prepareNs = 0, geometryNs=0, materialNs=0, worldNs=0;
    ~View() {
        size_t body = 0, actors = 0;
        for (auto& s : BANKS) body += (REF).pixels.size() * sizeof(vortex::Rgb);
        for (auto& s : bank.images) actors += s.indices.size() + s.texture.pixels.size() * sizeof(vortex::Rgb);
        double n=samples-15;
        if (n>0) std::cout << "geometry " << geometryNs/1e6/n << " materials " << materialNs/1e6/n
             << " world " << worldNs/1e6/n << " uploads " << uploads/n << " uniforms " << uniforms/n
             << " textureBytes " << textureBytes/n << " draws " << draws/n << " intervals " << intervals/n << " ";
        if (samples > 15) std::cout << "preparation " << prepareNs / 1e6 / (samples-15)
             << " wallBytes " << body << " actorBytes " << actors << " atlases "
             << (gpu ? gpu->materials.atlasGeneration() : 0) << "\\n";
    }
'''.replace('BANKS',banks).replace('REF',ref))
    text=text.replace('if (loaded != &game.level()', 'auto beginPrepare = SDL_GetTicksNS(); if (loaded != &game.level()')
    text=text.replace('const fp::View camera{','if (++samples > 15) prepareNs += SDL_GetTicksNS()-beginPrepare; const fp::View camera{')
    text=(root/'tools/tr007/measure_calls.cpp').read_text()+chr(10)+text
    text=text.replace('prepare(game, pose.pos);','prepare(game, pose.pos); auto afterGeometry=SDL_GetTicksNS();')
    text=text.replace('if (++samples > 15)', 'if (samples>=15) geometryNs+=afterGeometry-beginPrepare,materialNs+=SDL_GetTicksNS()-afterGeometry; if (++samples > 15)')
    text=text.replace('if (!workers.renderWithRegions', 'auto ts=SDL_GetTicksNS(); if (!workers.renderWithRegions')
    text=text.replace('return &pixels;', 'if(samples>15) worldNs+=SDL_GetTicksNS()-ts; return &pixels;')
    text=text.replace('if (!gpu->materials.renderWithRegions', 'auto ts=SDL_GetTicksNS(); observeWorld=samples>15; if (!gpu->materials.renderWithRegions')
    text=text.replace('return gpu->scene.colorTarget();', 'observeWorld=false; if (samples>15) worldNs+=SDL_GetTicksNS()-ts; return gpu->scene.colorTarget();')
    path=lab/f'bench{version}'
    path.with_suffix('.cpp').write_text(text)
    flags=['clang++','-std=c++17','-DTR_GPU=1','-O3','-DNDEBUG','-I'+str(src),'-I'+str((lab/'engine-base/include' if version==6 else root.parent/'VortexEngine/include')),'-I/opt/homebrew/include']
    sp.run(flags+['-c',path.with_suffix('.cpp'),'-o',path.with_suffix('.o')],check=True)
    link=shlex.split((build/'CMakeFiles/TerminatorRampageRE.dir/link.txt').read_text())
    link[link.index('-o')+1]=path
    link.insert(link.index('librampage.a'),path.with_suffix('.o'))
    if '--fixed' in sys.argv:
        # Match elapsed simulation time per input across runs, preserving the
        # producer's normal tick rate, inputs, renderer and presentation.
        app=(src/('app/session.cpp' if (src/'app').is_dir() else 'app.cpp')).read_text()
        match='update(options.headless ? 1. / 60. : std::min(.2, double(begin - previous) / 1e9));'
        assert app.count(match)==1
        driver=lab/f'fixed{version}.cpp'
        driver.write_text(app.replace(match,'update(1. / 60.);'))
        sp.run(flags+['-c',driver,'-o',driver.with_suffix('.o')],check=True)
        old = 'CMakeFiles/TerminatorRampageRE.dir/src/app.cpp.o'
        if old in link:
            link.remove(old)
        link.insert(link.index('librampage.a'), driver.with_suffix('.o'))
        link[link.index('-o')+1]=driver.with_suffix('')
    sp.run(link,cwd=build,check=True)

def run(level,backend,version,num,frames,w,h):
    invocation=['/usr/bin/time','-l',lab/f'bench{version}','--data-dir',lab/'original','--benchmark','--windowed',
                '--frames',str(frames),'--level',str(level),'--renderer',backend,'--width',str(w),'--height',str(h),
                '--fov','78','--aspect','auto','--no-vsync']
    if '--fixed' in sys.argv:
        invocation[2]=lab/f'fixed{version}'
    trace=sp.check_output(invocation,text=True,cwd=root,stderr=sp.STDOUT)
    (lab/f'bench-{w}-{level}-{backend}-{num}-{frames}.log').write_text(trace)
    assert f'BENCHMARK {backend.upper()} {w}x{h} FOV 78 frames {frames}' in trace and 'Frame cap 0 VSync 0' in trace and f'Verified world texture {w}x{h},' in trace,trace
    def measure(key):
        return float(re.search(key+r' ([.0-9e+-]+)',trace)[1])
    prep=measure('preparation')
    rss=int(re.search(r'(\d+)  maximum resident set size',trace)[1])
    return [level,backend,num,version,w,h,frames,measure('FPS'),measure('ms/frame'),measure('p95'),measure('p99'),
            measure('sim ms/tick'),prep,round(measure('draw ms')-prep,7),measure('present ms'),int(measure('ticks')),rss,
            int(measure('wallBytes')),int(measure('actorBytes')),int(measure('atlases')),*[measure(s) for s in ('geometry','materials','world','uploads','uniforms','textureBytes','draws','intervals')]]

if __name__=='__main__':
    for version in (6,7):
        compile_scene(version)
    if '--build' in sys.argv: sys.exit()
    if '--smoke' in sys.argv:
        for version in (6,7):
            for backend in ('gpu','cpu'):
                print(run(17,backend,version,version,60,3440,1440))
        sys.exit()
    fixed='--fixed' in sys.argv
    repeats='--long' in sys.argv
    frames=160 if fixed else 240 if repeats else 100
    with (root/'docs/fidelity'/('fixed7.csv' if fixed else 'long7.csv' if repeats else 'performance7.csv')).open('w') as stream:
        writer=csv.writer(stream,lineterminator='\n')
        writer.writerow(['floor','backend','pass','TR','width','height','frames','fps','frameMs','p95Ms','p99Ms','simMsPerTick','prepareMs','remainingDrawMs','presentMs','ticks','rssBytes','worldTextureBytes','spriteBytes','worldAtlases','geometryMs','materialsAndActorsMs','worldPassMs','bufferBytes','uniformBytes','textureBytes','draws','planeIntervals'])
        for w,h in ((1280,720),(1920,1080),(3440,1440)):
            for level in ([17,25,32,1,9] if repeats else [1,9,17,25,32]):
                for backend in ('gpu','cpu'):
                    if fixed and not (w==3440 and level==17 or
                                      w==1280 and level in (25,32) and backend=='cpu' or
                                      w==1280 and level in (1,9,25) and backend=='gpu' or
                                      w==1920 and level==25 and backend=='cpu' or
                                      w==3440 and level in (9,25) and backend=='cpu'):
                        continue
                    if repeats and level!=17 and not (
                        w==1280 and ((level in (1,9,25) and backend=='gpu') or
                                     (level in (25,32) and backend=='cpu'))
                        or w==1920 and level==25 and backend=='cpu'
                        or w==3440 and ((level in (1,9,25,32) and backend=='cpu') or (level==1 and backend=='gpu'))):
                        continue
                    durations=[]
                    order=(7,6,6,7) if repeats else (6,7,7,6)
                    if fixed and w==3440 and level==17:
                        order=order+(7,6,6,7)
                    for i,version in enumerate(order):
                        row=run(level,backend,version,i,frames,w,h)
                        writer.writerow(row)
                        stream.flush()
                        durations.append(row[8])
                    if fixed:
                        import statistics
                        medians=[statistics.median(d for d,v in zip(durations,order) if v==t) for t in (6,7)]
                        print(w,level,backend,*medians,flush=True)
                        continue
                    a,b,c,d=durations
                    if repeats: a,b,c,d=b,a,d,c
                    print(w,level,backend,(a+d)/2,(b+c)/2,100*((b+c)/(a+d)-1),flush=True)
