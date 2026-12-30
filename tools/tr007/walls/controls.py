"""Re-run the unchanged TR-006 control cameras, keeping old recordings immutable."""
import csv
from pathlib import Path
import shlex
import subprocess as sp
import sys

import numpy as np

root = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(root / "tools/tr006/uv"))
from walls import samples
from metrics import palette

lab = root / "research/tr007/walls"
lab.mkdir(exist_ok=True, parents=True)
build = root / sys.argv[1]
link = (build / "CMakeFiles/tr_tests.dir/link.txt").read_text().split("-o tr_tests  ")[1]


def controls():
    src = root / "src"
    # Label only the resident RGB copies. Keep the original opacity indices,
    # resource dimensions, actor image data and all camera inputs.
    text = (src / "render/scene_materials.h").read_text()
    position = "            for (const auto& texture : bank.textures)"
    assert text.count(position) == 1
    (lab / "scene_materials.h").write_text(text.replace(position, """
            for (std::size_t n = 0; n < bank.textures.size(); ++n) {
                auto& image = bank.textures[n];
                for (std::size_t i = 0; i < image.pixels.size(); ++i) {
                    const auto code = (n<<18) | (row<<14) | ((i%image.width)<<7) | (i/image.width);
                    image.pixels[i] = {std::uint8_t(code>>16),std::uint8_t(code>>8),std::uint8_t(code)};
                }
            }
""" + position))
    scene = (src / "render/scene.cpp").read_text()
    (lab / "scene.cpp").write_text(scene.replace('"render/scene_materials.h"', '"scene_materials.h"'))
    surfaces = (root / "tools/tr006/uv/surfaces.cpp").read_text()
    for tag in ("address", "rgb"):
        folder = lab / tag
        folder.mkdir(exist_ok=True)
        contents = surfaces.replace("research/tr006/original", "research/tr007/original")
        (lab / "surfaces.cpp").write_text(contents.replace("research/tr006/uv", str(folder)))
        extra = [lab / "scene.cpp"] if tag == "address" else []
        binary = lab / "probe"
        sp.run(["clang++", "-std=c++17", "-DTR_GPU=1", "-O3", "-DNDEBUG", "-I"+str(src),
                "-I"+str(root.parent/"VortexEngine/include"), "-I/opt/homebrew/include",
                lab / "surfaces.cpp", *extra, *shlex.split(link), "-o", binary], cwd=build, check=True)
        for backend in ("cpu", "metal"):
            sp.run([binary, backend], cwd=root, check=True)


def report(key, slots):
    def read(subdir, backend):
        return np.fromfile(lab/subdir/(key+"."+backend), "u1").reshape(200, 320, 3).astype(int)
    x, y, visible, raw, row, material, u, v, lut = samples(key)
    level = 31 if key == "31-2" else 7 if key in ("north", "south") else 16
    if level == 16:
        # Restrict the comparison to adjacent screen rows with identical U,V
        # and a visible change of VGA index. Some table entries are invariant.
        index = {(a, b): i for i, (a, b) in enumerate(zip(x, y)) if material[i] == 58}
        pairs = [(i, index[a, b+1]) for (a, b), i in index.items() if (a, b+1) in index]
        pairs = [(i, j) for i, j in pairs if u[i] == u[j] and v[i] == v[j] and visible[i] != visible[j]]
        assert all(raw[i] == raw[j] and row[i] != row[j] for i, j in pairs)
    for backend in ("cpu", "metal"):
        rgb = read("rgb", backend)[y, x]
        red, green, blue = read("address", backend)[y, x].T
        code = (red << 16) | (green << 8) | blue
        slot, table, tu, tv = code >> 18, (code >> 14) & 15, (code >> 7) & 127, code & 127
        if level == 16:
            match = (slot == material) & (table == row) & (tu == u) & (tv == v)
            print(key, backend, "adjacent pairs", sum(bool(match[i] and match[j]) for i, j in pairs), len(pairs))
        for target in slots:
            mask = material == target
            art = np.fromfile(lab / f"rgb/{level}-{target}.dat", "u1").reshape(64, 64)
            assert np.all(art[v[mask], u[mask]] == raw[mask])
            assert np.all(lut[row[mask], raw[mask]] == visible[mask])
            same = mask & (slot == target) & (tu < 64) & (tv < 64) & (table < 14)
            uv = same & (tu == u) & (tv == v)
            texel = art[tv[same], tu[same]]
            expected = palette[lut[table[same], texel]]
            assert np.array_equal(expected, rgb[same]), (key, target, backend)
            exact = (rgb == palette[visible]).all(1)
            result = [key, backend, target, mask.sum(), same.sum(), (same & (tu == u)).sum(),
                      (same & (tv == v)).sum(), uv.sum(), (same & (table == row)).sum(),
                      (uv & (table == row)).sum(), (texel == raw[same]).sum(), (mask & exact).sum()]
            print(*result)
            yield result
    print(key, "unequal RGB", ((read("rgb", "cpu") != read("rgb", "metal")).any(2)).sum())


if __name__ == "__main__":
    if "--read" not in sys.argv:
        controls()
    with (lab / "controls.csv").open("w") as stream:
        writer = csv.writer(stream)
        writer.writerow("camera backend slot samples sameMaterial sameU sameV UV row UVrow source RGB".split())
        for key, slots in (("north", [17, 43]), ("south", [17, 14]), ("front", [58]), ("back", [58]),
                           ("31-2", [10, 11])):
            writer.writerows(report(key, slots))
