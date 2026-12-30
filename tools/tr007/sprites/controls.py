"""Replay the private TR-006 DOS probes without changing their cameras or masks."""
import csv
import shlex
import subprocess
import sys
from pathlib import Path

import numpy as np

root = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(root / "tools/tr006/uv"))
from walls import samples
from metrics import palette, raw, union

build = root / sys.argv[1]
lab = root / "research/tr007/sprites"
if build.name != "sprites7":
    lab /= build.name
lab.mkdir(parents=True, exist_ok=True)
cache = (build / "CMakeCache.txt").read_text().splitlines()


def directory(key):
    return Path(next(line.split("=", 1)[1] for line in cache if line.startswith(key + ":")))


src = directory("CMAKE_HOME_DIRECTORY") / "src"
engine = directory("VortexEngine_SOURCE_DIR")
link = (build / "CMakeFiles/tr_tests.dir/link.txt").read_text()


def compile_probe(name, text, *extra):
    driver = lab / (name + ".cpp")
    driver.write_text(text)
    binary = lab / name
    subprocess.run(["clang++", "-std=c++17", "-DTR_GPU=1", "-O3", "-DNDEBUG",
                    "-I" + str(src), "-I" + str(engine / "include"), "-I/opt/homebrew/include",
                    driver, *extra, *shlex.split(link.split("-o tr_tests  ")[1]),
                    "-o", binary], cwd=build, check=True)
    return binary


def run():
    # Keep the original frame and index plane. Replace the diagnostic RGB
    # of FAN only with a channel absent from the source palette and U,V.
    assert not (palette[:, 0] == 7).any()
    scene = (src / "render/scene.cpp").read_text()
    at = "&materials.colors(row));"
    assert scene.count(at) == 1
    scene = scene.replace(at, at + '''
            if (pose.file == "FAN.CFA") {
                auto& tex = bank.editImage(handle - 1).texture;
                for (std::size_t n = 0; n < tex.pixels.size(); ++n)
                    tex.pixels[n] = {7, std::uint8_t(n % tex.width), std::uint8_t(n / tex.width)};
            }
''')
    tagged = lab / "tagged.cpp"
    tagged.write_text(scene)
    for channel, additional in [("rgb", []), ("uv", [tagged])]:
        target = lab / channel
        target.mkdir(exist_ok=True)
        surfaces = (root / "tools/tr006/uv/surfaces.cpp").read_text()
        surfaces = surfaces.replace("research/tr006/original", "research/tr007/original")
        surfaces = surfaces.replace("research/tr006/uv", str(target))
        probe = compile_probe("probe-" + channel, surfaces, *additional)
        for backend in ("cpu", "metal"):
            subprocess.run([probe, backend], cwd=root, check=True)


def report():
    def frame(channel, key, backend):
        return np.fromfile(lab / channel / (key + "." + backend), "u1").reshape(200, 320, 3)

    art = np.fromfile(lab / "rgb/FAN.CFA-0.dat", "u1").reshape(90, 89)
    for key in ("front", "back"):
        x, y, visible, index, row, material, u, v, lut = samples(key)
        fan = (material == 199) & ~((u + 1 == index) & (v + 1 == index))
        assert np.all(art[v[fan], u[fan]] == index[fan])
        assert np.all(lut[row[fan], index[fan]] == visible[fan])
        assert np.all(row[fan] == 0)
        grate = material == 58
        for backend in ("cpu", "metal"):
            rgb = frame("rgb", key, backend)[y, x]
            red, tu, tv = frame("uv", key, backend)[y, x].T
            same = (red == 7) & fan
            uv = same & (tu == u) & (tv == v)
            assert np.all(art[tv[same], tu[same]] != 0)
            exact = np.all(rgb == palette[visible], axis=1)
            print(key, backend, "DOS", fan.sum(), "visible", same.sum(), "UV", uv.sum(),
                  "RGB", (fan & exact).sum(), "over grate", (grate & (red == 7)).sum(),
                  "grate DOS", grate.sum(), "grate RGB", (grate & exact).sum())


def views():
    for prefix in ("scene", "extra"):
        text = (root / "tools/tr005/visual.cpp").read_text()
        if prefix == "extra":
            text = text.replace("research/tr005", "research/tr006").replace("int view = 0", "int view = 1")
        text = text.replace('lab / "original"', '"research/tr007/original"')
        binary = compile_probe("views-" + prefix, text)
        before, after = root / "research/tr006" / (prefix + "6"), lab / prefix
        args = ["partial"] if prefix == "extra" else []
        subprocess.run([binary, after, *args], cwd=root, check=True)
        with (before / "views.csv").open() as a, (after / "views.csv").open() as b:
            old, new = list(csv.DictReader(a)), list(csv.DictReader(b))
        assert len(new) == len(old) == (128 if prefix == "scene" else 24)
        for backend in ("cpu", "metal"):
            errors = []
            for first, last in zip(old, new):
                assert list(first.values())[:-1] == list(last.values())[:-1]
                key = first["id"]
                level, number = key.split("-")
                shot = (raw(key) if prefix == "scene" else
                        np.fromfile(root / f"research/tr006/turn/{level}/dos/SHOT0{number}.RAW", "u1"))
                dos = palette[shot[:64000].reshape(200, 320)].astype(int)
                frames = [np.fromfile(folder / (key + "." + backend), "u1").reshape(200, 320, 3)
                          for folder in (before, after)]
                errors.append([np.abs(rgb - dos)[union].mean() for rgb in frames])
                if errors[-1][1] > errors[-1][0]:
                    print(prefix, backend, key, "regression", *errors[-1])
            print(prefix, backend, "TR-006 and candidate MAE", *np.mean(errors, axis=0))


if __name__ == "__main__":
    run()
    report()
    if "--views" in sys.argv:
        views()
