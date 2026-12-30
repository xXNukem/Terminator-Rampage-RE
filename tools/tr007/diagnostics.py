"""Private measurement of the actual selected source, variant, UV and color.
Reuses TR-006's fixtures. Only the diagnostic copies carry RGB labels.
"""
from pathlib import Path
import re
import sys
import subprocess as sp
import shlex

root = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'tools/tr006'))
import probes
lab = root/'research/tr007'
build = root/'build/release'


def render(extra, version, offsets=False):
    fixture = (root/'tools/tr005/visual.cpp').read_text()
    if extra:
        fixture = fixture.replace('research/tr005', f'research/tr00{extra}').replace('int view = 0','int view = 1')
    folder = lab/'offsets' if offsets else lab
    if offsets:
        assert extra==7
        fixture=fixture.replace('research/tr007','research/tr007/offsets')
    code = folder/f'views{extra}-{version}.cpp'
    code.write_text(fixture)
    target = folder/f'scene{version}' if offsets else lab/({0:'scene',6:'extra',7:'fresh'}[extra]+str(version))
    folder = root/'build/baseline7' if version==6 else build
    src = lab/'base/src' if version==6 else root/'src'
    engine = lab/'engine-base' if version==6 else root.parent/'VortexEngine'
    flags = ['clang++','-std=c++17','-DTR_GPU=1','-O3','-DNDEBUG','-I'+str(src),
             '-I'+str(engine/'include'),'-I/opt/homebrew/include']
    link=shlex.split((folder/'CMakeFiles/tr_tests.dir/link.txt').read_text().split('-o tr_tests  ')[1])
    sp.run(flags+[code,*link,'-o',code.with_suffix('')],cwd=folder,check=True)
    sp.run([code.with_suffix(''),target]+(['partial'] if extra else []),cwd=root,check=True)
    assert len(list(target.glob('*.metal')))==(12 if offsets else 24 if extra else 128)


def probe(name):
    folder=lab/name
    folder.mkdir(exist_ok=True)
    header=(root/'src/render/scene_materials.h').read_text()
    scene=(root/'src/render/scene.cpp').read_text()
    if name=='tags':
        scene=probes.labels(scene)
        for surface in ('wall','plane'):
            filename=surface+'_sampling.h'
            text=(root/'src/render'/filename).read_text()
            if surface=='wall':
                text,n=re.subn(r'scene.materials.bank\(std::min\(13, .*?\)\)(?=\})',
                                'scene.materials.bank(8+View::bin(hit.distance*128))',text)
                assert n==2
            else:
                text=text.replace('return &scene.materials.bank(row)', '''const auto tile=scene.tiles[region];
                const auto d=View::bin(lighting::distance(tile.x-int(scene.preparedEye.x*128),
                                         tile.y-int(scene.preparedEye.y*128)));
                return &scene.materials.bank(d+(ceiling?0:4))''')
            scene = scene.replace(f'"render/{filename}"', f'"{filename}"')
            (folder/filename).write_text(text)
    header=probes.replace(header,r'const auto image =\s+lights.material', '''Palette id{};
            for (unsigned j=0; j<256; ++j) id[j]=vortex::packOpaqueRgb(j,j,j);
            const auto image = lights.material''').replace('palette.data()', 'id.data()')
    v='i' if name=='tags' else 'c >> 24'
    header=probes.replace(header,r'palettes\[row\]\[i\] = .*?;',
                          'palettes[row][i] = {std::uint8_t('+v+'), std::uint8_t(row+1), std::uint8_t(i)};')
    if name=='coords':
        header=probes.replace(header,r'for \(const auto& texture : bank.textures\)', '''
            for (std::size_t slot=0;slot<bank.textures.size();++slot) {
                auto& tile=bank.textures[slot];
                if(tile.width>254||tile.height>254||slot>=254) throw std::runtime_error("UV tag overflow");
                for(std::size_t j=0;j<tile.pixels.size();++j)
                    tile.pixels[j]={std::uint8_t(1+j%tile.width),std::uint8_t(1+j/tile.width),std::uint8_t(1+slot)};
            }
            for (const auto& texture : bank.textures)''')
    (folder/'scene_materials.h').write_text(header)
    # The instrumented translation unit must see the local labelled materials.
    scene = scene.replace('"render/scene_materials.h"', '"scene_materials.h"')
    (folder/'scene.cpp').write_text(scene)
    sp.run(probes.flags+['-I'+str(root/'src'),'-c',folder/'scene.cpp','-o',folder/'scene.o'],check=True)
    for extra,target in [(0,'history'),(6,'extra'),(7,'fresh')]:
        fixture=lab/f'views{extra}-7.cpp'
        if not fixture.exists(): continue
        sp.run(probes.flags+[folder/'scene.o',fixture,*probes.link,'-o',folder/'render'],cwd=build,check=True)
        args=[folder/'render',folder/target]+(['partial'] if extra else [])
        with (folder/(target+'.log')).open('w') as stream:
            sp.run(args,cwd=root,check=True,stdout=stream)
        assert len(list((folder/target).glob('*.metal')))==(12 if offsets else 24 if extra else 128)


if __name__=='__main__':
    for group in ([0,6,7] if '--final' in sys.argv else [0,6]):
        for version in [6,7]:
            render(group,version)
    for name in ('color','tags','coords'):
        probe(name)
