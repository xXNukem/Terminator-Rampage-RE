"""Private RGB diagnostic. Let the original scene select each material, U and V."""
import subprocess as sp
from pathlib import Path
import os
import shlex
import sys
from compare import ROOT, LAB, build, work


def prepare():
    source = (LAB / "base/src/scene.cpp").read_text()
    if "--views" not in sys.argv:
        # Leave visibility, geometry and masks intact. Publish sample addresses as
        # RGB through the same RegionLayer and SpriteLayer as normal play.
        before = "        // Map cells share unit-length edges."
        assert before in source
        source = source.replace(before,"""
            auto identify = [](auto& tex, std::size_t slot) {
                for (std::size_t i = 0; i < tex.pixels.size(); ++i)
                    tex.pixels[i] = {std::uint8_t(slot), std::uint8_t(i%tex.width+1),
                                     std::uint8_t(i/tex.width+1)};
            };
            for (std::size_t slot = 0; slot < walls.textures.size(); ++slot)
                identify(walls.textures[slot], slot+1);
""" + before)
        source = source.replace("            slots.emplace(file,", '''
                for (int j = 0; j < count; ++j)
                    identify(bank.editImage(first+j).texture, file == "FAN.CFA" ? 200 : 201);
                slots.emplace(file,''')
        assert "&illumination};" in source
        source = source.replace("&illumination};","nullptr};")
    source = "#include <cstdlib>\n" + source
    source = source.replace("const fp::View camera", "fp::View camera")
    source = source.replace("        fp::SceneStyle style;", """
        if (std::getenv("TR_OPENING")) {
            camera.wallRows=[](const void*, const vortex::RayHit&){
                return fp::WallRows{fp::WallRows::Opening};
            };
        } else if (std::getenv("TR_PAIRED")) {
            camera.wallRows=[](const void*, const vortex::RayHit&){
                return fp::WallRows{fp::WallRows::Paired};
            };
        }
        fp::SceneStyle style;
    """)
    driver = Path(__file__).with_suffix(".cpp")
    profiles = "--views" in sys.argv
    if profiles:
        driver = work / "views.cpp"
        driver.write_text((ROOT/"tools/tr005/visual.cpp").read_text().replace(
            'Data data(lab / "original");', 'Data data("research/tr006/original");'))
    path = work / ("profile.cpp" if profiles else "scene.cpp")
    path.write_text(source)
    arguments = shlex.split((build / "CMakeFiles/tr_tests.dir/link.txt").read_text().split("-o tr_tests  ")[1])
    sp.run(["clang++", "-std=c++17", "-DTR_GPU=1", "-O3", "-DNDEBUG", "-I"+str(LAB/"base/src"),
            "-I"+str(ROOT.parent/"VortexEngine/include"), "-I/opt/homebrew/include",
            path,driver,*arguments,"-o",work/"surfaces"],cwd=build,check=True)
    for option in ("OPENING","PAIRED",""):
        env = dict(os.environ)
        env.pop("TR_OPENING",None)
        env.pop("TR_PAIRED",None)
        if option:
            env["TR_"+option] = "1"
        if profiles:
            sp.run([work/"surfaces", work/("views-"+(option or "NORMAL")), "complete","cpu"],cwd=ROOT,check=True,env=env)
            continue
        sp.run([work/"surfaces"],cwd=ROOT,check=True,env=env)
        if option:
            for name in ("31-2","front","back","north","south"):
                (work/f"{name}.cpu").rename(work/f"{name}.{option}.cpu")


if __name__ == "__main__":
    prepare()
