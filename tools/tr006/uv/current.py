"""Private oracle for TR-006's selected row, UV and actual CPU/Metal RGB."""
import csv
import shlex
import subprocess as sp
import sys
from pathlib import Path
import numpy as np
from compare import ROOT, work, build, archive
from walls import samples, count


def prepare():
    src = ROOT / "src"
    tmp = work / "live"
    tmp.mkdir(exist_ok=True)
    source = (src / "render/scene.cpp").read_text()
    materials = (src / "render/scene_materials.h").read_text()
    # Six bits of slot, four of table, seven each of U and V. Emit marker
    # values in place of RGB without changing the array of opacity indices.
    position = "            for (const auto& texture : bank.textures)"
    assert position in materials
    materials = materials.replace(position, """
            for (std::size_t n = 0; n < bank.textures.size(); ++n)
                label(bank.textures[n], n, row);
""" + position)
    materials = materials.replace("class SceneMaterials {", """
inline void label(vortex::Texture& image, unsigned slot, unsigned row) {
    for (std::size_t i = 0; i < image.pixels.size(); ++i) {
        const auto code = (slot<<18) | (row<<14) | ((i%image.width)<<7) | (i/image.width);
        image.pixels[i] = {std::uint8_t(code>>16),std::uint8_t(code>>8),std::uint8_t(code)};
    }
}
class SceneMaterials {""")
    position = "&materials.colors(row));"
    assert position in source
    source = source.replace(position, position + '''
            label(bank.editImage(handle - 1).texture, pose.file=="FAN.CFA" ? 63 : 62, row);
''')
    (tmp / "scene.cpp").write_text(source.replace('"render/scene_materials.h"', '"scene_materials.h"'))
    (tmp / "scene_materials.h").write_text(materials)
    arguments = shlex.split((build / "CMakeFiles/tr_tests.dir/link.txt").read_text().split("-o tr_tests  ")[1])
    for origin in (tmp,src/"render"):
        sp.run(["clang++", "-std=c++17", "-DTR_GPU=1", "-O3", "-DNDEBUG", "-I"+str(src),
                "-I"+str(ROOT.parent/"VortexEngine/include"), "-I/opt/homebrew/include",
                origin / "scene.cpp", src / "assets/shade_table.cpp",Path(__file__).with_name("surfaces.cpp"),
                *arguments,"-o",tmp/"current"],cwd=build,check=True)
        for channel in (["address"] if origin==tmp else ["rgb","metal"]):
            sp.run([tmp/"current", channel],cwd=ROOT,check=True)


def report(key,slots):
    def read(name):
        return np.fromfile(work/f"{key}.{name}","u1").reshape(200,320,3).astype(int)
    x,y,visible,raw,row,material,u,v,lut = samples(key)
    rgb,metal=read("rgb"),read("metal")
    image=read("address")
    r,g,b=image[y,x].T
    code=(r<<16)|(g<<8)|b
    trSlot,table,tu,tv=code>>18,(code>>14)&15,(code>>7)&127,code&127
    level = 31 if key == "31-2" else 7 if key in ("north","south") else 16
    palette=np.fromfile(archive/"scene5/palette.rgb","u1").reshape(256,3)
    print(key,"CPU/Metal changed pixels",count((rgb!=metal).any(2)))
    for slot in slots:
        frame = "FAN.CFA-0.dat" if slot == 199 else f"{level}-{slot}.dat"
        art = np.fromfile(work/frame,"u1").reshape((90,89) if slot == 199 else (64,64))
        mask = material == slot
        if slot == 199:
            mask &= ~((u+1==raw)&(v+1==raw))
        same = mask & (trSlot==(63 if slot==199 else slot))
        assert np.all(lut[row[mask],art[v[mask],u[mask]]] == visible[mask])
        tx = art[tv[same],tu[same]]
        actual = palette[lut[table[same],tx]]
        assert np.array_equal(actual,rgb[y[same],x[same]]),(key,frame)
        exact = same & (tu == u) & (tv == v)
        mismatch = (rgb[y,x] != metal[y,x]).any(1)
        result = [key, frame, count(mask), count(same), count(exact), count(same&(row==table)),
                  count(exact&(row==table)),count(tx==raw[same]), count(mask&~mismatch),
                  count(mask&(rgb[y,x]==palette[visible]).all(1)),
                  count(mask&(metal[y,x]==palette[visible]).all(1))]
        print(*result)
        yield result


def planes(key,device):
    level=key.split("-")[0]
    images=np.fromfile(work/(level+".planes"),"u1").reshape(-1,64,64)
    csv_path = ROOT / "captures/tr005/world" / key / "plane.csv"
    a = np.genfromtxt(csv_path,delimiter=",",names=True,dtype=None)
    a = a[a["material"] < len(images)]
    def read(base):
        return np.fromfile(work.parent/base/f"{key}.{device}","u1").reshape(200,320,3).astype(int)[a["y"],a["x"]]
    color,row,raw = read("color/history").T
    slot,group,_ = read("tags/history").T
    rgb=read("scene6")
    palette=np.fromfile(archive/"scene5/palette.rgb","u1").reshape(256,3)
    assert np.array_equal(palette[color],rgb)
    samePlane = np.where(a["y"]<99, (group>=1)&(group<=4), (group>=5)&(group<=8))
    same = samePlane & (slot == a["material"]+1)
    return np.array([len(a),count(samePlane),count(same),count(same&(row==a["row"]+1)),
                     count(same&(raw==a["raw"])),count(same&(raw==a["raw"])&(row==a["row"]+1)),
                     count((palette[a["visible"]]==rgb).all(1))])


if __name__ == "__main__":
    if "--read" not in sys.argv:
        prepare()
    with (work / "current.csv").open("w") as stream:
        writer=csv.writer(stream)
        writer.writerow(["camera","image","samples","sameMaterial","sameUV","sameRow","sameUVRow",
                         "sameRaw","cpuMetal","cpuDOS","metalDOS"])
        for name,ids in (("31-2",[10,11]),("north",[17,43]),("south",[17,14]),
                         ("back",[58,199]),("front",[58,199])):
            writer.writerows(report(name,ids))
    if "--planes" in sys.argv:
        for backend in ("cpu","metal"):
            values=[planes(key,backend) for key in ("1-1","1-2","1-3","17-2","25-1","31-2")]
            print("plane samples, plane, slot, slot+row, slot+index, slot+index+row, RGB")
            print(backend,*np.sum(values,axis=0))
