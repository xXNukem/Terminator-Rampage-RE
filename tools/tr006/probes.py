"""Label inputs to the regional scene locally, without reading/modifying the final framebuffer.
Color probe = translated index, 1 + selector, source index. Category probe uses native
material slots and a separate bank label. Run from the port root after holdout.py.
"""
from pathlib import Path
import re
import shlex
import subprocess as sp

root=Path(__file__).resolve().parents[2]
lab=root/'research/tr006'
build=root/'build/release'
flags=['clang++','-std=c++17','-DTR_GPU=1','-O3','-DNDEBUG','-I'+str(root/'src'),
       '-I'+str(root.parent/'VortexEngine/include'),'-I/opt/homebrew/include']
link=shlex.split((build/'CMakeFiles/tr_tests.dir/link.txt').read_text().split('-o tr_tests  ')[1])

def replace(source,pattern,replacement):
    code,n=re.subn(pattern,lambda m: replacement,source,count=1,flags=re.S)
    assert n==1,pattern
    return code

def labels(code):
    # The four bins are ranges along the hit depth or the distance to
    # a plane region's center. Masks still come from the original image.
    code=replace(code,r'std::vector<vortex::IndexedTextureSource> images;',r'''
        std::vector<vortex::IndexedTextureSource> images;
        std::vector<Bytes> labels;
        for (const auto& m : map.materials)
            std::cout << "SLOT " << map.number << ' ' << m.file << '.' << m.frame << '\n';''')
    code=replace(code,r'images.push_back\(source\(img\)\);',r'''
            if (i>=254) throw std::runtime_error("label overflow");
            const auto& tag = labels.emplace_back(img.pixels.size(), i+1);
            images.push_back({tag.data(),tag.size(),img.width,img.height});''')
    code=replace(code,r'const auto row = materials.at\(pos\);','const unsigned row = 0;')
    code=code.replace('materials.colors(row)','materials.colors(13)')
    code=replace(code,r'fp::WallSample sample\(','''static int bin(double d) {
        return d < 256 ? 0 : d < 550 ? 1 : d < 1100 ? 2 : 3;
    }
    fp::WallSample sample(''')
    code=replace(code,r'const auto row = face.cap.*?;', 'const auto row = face.cap ? 12 : 8 + bin(hit.distance*128);')
    code=replace(code,r'const auto& textures = materials.bank.*?surfaces\[i\] = .*?;','''
            const int d=bin(lighting::distance(tile.x-int(preparedEye.x*128),tile.y-int(preparedEye.y*128)));
            surfaces[i]={{&materials.bank(4+d).textures[tile.floor]},
                         {&materials.bank(d).textures[loaded->ceiling]}};''')
    return code

def probe(name):
    folder=lab/name
    folder.mkdir(exist_ok=True)
    header=(root/'src/render/scene_materials.h').read_text()
    scene=(root/'src/render/scene.cpp').read_text()
    if name=='tags':
        scene=labels(scene)
    # Keep translation in IndexedMaterial::rgba even with the index palette.
    header=replace(header,r'const auto image =\s+lights.material', '''Palette id{};
            for (unsigned j=0; j<256; ++j) id[j]=vortex::packOpaqueRgb(j,j,j);
            const auto image = lights.material''').replace('palette.data()', 'id.data()')
    v='i' if name=='tags' else 'c >> 24'
    header=replace(header,r'palettes\[row\]\[i\] = .*?;',
                   'palettes[row][i] = {std::uint8_t('+v+'), std::uint8_t(row+1), std::uint8_t(i)};')
    if name=='coords':
        # Label the input textures only. Coverage still uses the original
        # byte planes, so translated black and holes remain distinct.
        header=replace(header,r'for \(const auto& texture : bank.textures\)', '''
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
    sp.run(flags+['-c',folder/'scene.cpp','-o',folder/'scene.o'],check=True)
    for extra in (False,True):
        target=folder/('extra' if extra else 'history')
        fixture=lab/'reserve6.cpp' if extra else root/'tools/tr005/visual.cpp'
        if extra:
            source = fixture.read_text().replace('"scene.h"', '"render/scene.h"').replace(
                '"simulation/lighting.h"', '"render/lighting.h"')
            fixture = folder/'reserve.cpp'
            fixture.write_text(source)
        sp.run(flags+[folder/'scene.o',fixture,*link,'-o',folder/'render'],cwd=build,check=True)
        args=[folder/'render',target]+(['partial'] if extra else [])
        with (folder/(target.name+'.log')).open('w') as stream:
            sp.run(args,cwd=root,check=True,stdout=stream)
        assert len(list(target.glob('*.metal')))==(24 if extra else 128)

if __name__=='__main__':
    import sys
    for name in sys.argv[1:] or ('color','tags','coords'):
        probe(name)
