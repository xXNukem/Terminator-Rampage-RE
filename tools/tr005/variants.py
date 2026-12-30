"""Private TR-004 ablations. All draws still go through Vortex and the stock Scene."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess as sp
import shlex
import sys

root=Path(__file__).resolve().parents[2]
lab=root/'research/tr005'
build=root/'build/baseline5'
src=lab/'base/src'
link=shlex.split((build/'CMakeFiles/tr_tests.dir/link.txt').read_text().split('-o tr_tests  ')[1])
flags=['clang++','-std=c++17','-DTR_GPU=1','-O3','-DNDEBUG','-I'+str(src),'-I'+str(root.parent/'VortexEngine/include'),'-I/opt/homebrew/include']
base=(src/'scene.cpp').read_text()
def run(name):
    code=base
    if name in ('pivot','both'):
        code=code.replace('pose.pos = dosPivot(pose);','pose.pos.x-=15*std::cos(pose.angle)/128.;pose.pos.y-=15*std::sin(pose.angle)/128.;')
    if name in ('anchor','both'):
        code=code.replace('firing, game.lampOrigin','firing, pose.pos')
    if name in ('texel','gain','uv','v','material'):
        color='255' if name=='gain' else 'std::uint8_t(i)'
        code=code.replace('std::uint8_t(c >> 24), std::uint8_t(c >> 16), std::uint8_t(c >> 8)',', '.join([color]*3))
        if name!='gain':
            code=code.replace('&illumination};','nullptr};')
        if name in ('uv','v','material'):
            value={'uv':'z%img.width','v':'z/img.width','material':'i'}[name]
            code=code.replace('return source(img);','''static std::vector<Bytes> coords;
            auto& tex=coords.emplace_back(img.pixels);
            for (std::size_t z=0;z<tex.size();++z) if (tex[z]) tex[z]=1+(VALUE);
            return vortex::IndexedTextureSource{tex.data(),tex.size(),img.width,img.height};'''.replace('VALUE',value))
    assert code!=base
    folder=lab/name
    folder.mkdir(exist_ok=True)
    file=folder/'scene.cpp'
    file.write_text(code)
    sp.run(flags+[file,lab/'visual.o',*link,'-o',folder/'render'],cwd=build,check=True)
    sp.run([folder/'render',folder,'partial','cpu'],cwd=root,check=True)
if __name__=='__main__':
    sp.run(flags+['-c',root/'tools/tr005/visual.cpp','-o',lab/'visual.o'],check=True)
    with ThreadPoolExecutor(max_workers=2) as pool:
        list(pool.map(run,sys.argv[1:] or ('pivot','anchor','both','texel','gain','uv','v','material')))
