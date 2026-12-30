"""Measure UV and lighting on earlier EMS probes. Compile against Vortex through the existing test link."""
from pathlib import Path
import io
import shlex
import struct
import subprocess as sp
import sys
import numpy as np
from vectors import ROOT, LAB, views

work = LAB / "uv"
build = ROOT / "build/baseline6"
archive = ROOT / "research/tr005"


def compile_experiment():
    arguments = shlex.split((build / "CMakeFiles/tr_tests.dir/link.txt").read_text().split("-o tr_tests  ")[1])
    sp.run(["clang++", "-std=c++17", "-DTR_GPU=1", "-O3", "-DNDEBUG", "-I"+str(LAB/"base/src"),
            "-I"+str(ROOT.parent/"VortexEngine/include"), "-I/opt/homebrew/include",
            Path(__file__).with_suffix(".cpp"), *arguments, "-o",work/"compare"], cwd=build, check=True)


def run(shot, x=None, y=None):
    raw = shot.read_bytes()
    def words(address, count=1):
        return struct.unpack_from(f"<{count}H", raw, 64000 + address - 0x79de)
    lights = words(0x81f0, 3 * words(0x81ee)[0]) + words(0x79de,3 * words(0x7a9e)[0])
    count = 0 if x is None else len(x)
    # DS:961E was outside the region saved in TR-005. Obtain it from
    # the loaded level instead. New vector probes use floor 1.
    key = shot.parents[1].name
    level = "1" if key == "vectors" else key.split("-")[0]
    ceiling = (work / (level+".cells")).read_bytes()[1]
    assert words(0x81e4) == (60,)
    lines = io.StringIO()
    print(words(0x81e2)[0],words(0x81e6)[0],words(0x81ec)[0],ceiling,len(lights)//3,count,*lights,file=lines)
    if count:
        np.savetxt(lines,np.column_stack([x,y]),fmt="%d")
    text = sp.check_output([work / "compare"],input=lines.getvalue().encode())
    return np.loadtxt(io.BytesIO(text),dtype=int)


def verify_vectors():
    same = np.zeros(200,dtype=int)
    for n in range(1,len(views)+1):
        shot = work / "vectors/dos" / f"SHOT0{n}.RAW"
        edges = np.fromfile(shot,"<i2",count=800,offset=75044).reshape(200,4)
        control = run(shot)
        same += (edges == control).all(1)
    print("Endpoint pairs",sum(same[:100]),sum(same[100:]),"of",len(views)*100,"per plane")
    assert np.all(same==len(views))


def compare(key):
    csv_path = ROOT / "captures/tr005/world" / key / "plane.csv"
    a = np.genfromtxt(csv_path,delimiter=",",names=True,dtype=None)
    level = key.split("-")[0]
    materials = np.fromfile(work/(level+".planes"),"u1").reshape(-1,64,64)
    cells = np.fromfile(work/(level+".cells"),"u1")
    tiles = cells[2:].reshape(100,100)
    a = a[a["material"] < len(materials)]
    shot = archive / "ems" / key / "dos/SHOT01.RAW"
    lut = np.fromfile(shot,"u1",count=4096,offset=67368).reshape(16,256)
    x,y = a["x"],a["y"]
    raw = run(shot,x,y)
    u,v,direct,planar,sections,interpolated,positive,cu,cv,ru,rv = raw.T
    i,j = u//64,v//64
    slot = np.full(x.shape,int(cells[0]),dtype=int)
    floor = y>99
    assert np.all((0<=i[floor]) & (i[floor]<100) & (0<=j[floor]) & (j[floor]<100))
    slot[floor] = tiles[j[floor],i[floor]]
    tx = materials[slot,v%64,u%64]
    rgb = lut[interpolated,tx]
    def match(left,right):
        return int(np.count_nonzero(left==right))
    def uv(uu,vv):
        return int(np.count_nonzero((a["u"]==uu)&(a["v"]==vv)))
    metrics = [len(a),uv(cu,cv),uv(ru,rv),uv(u%64,v%64),match(slot,a["material"]),match(tx,a["raw"])]
    metrics += [match(s,a["row"]) for s in (direct,planar,sections,interpolated,positive)]
    metrics += [match(rgb,a["visible"])]
    np.savetxt(work/(key+"-planes.csv"),np.column_stack([x,y,u,v,a["row"],direct,planar,sections,interpolated,positive]),
               fmt="%d",delimiter=",",header="x,y,u,v,dos,c410,ea9a,c410-interpolation,signed,unsigned",comments="")
    assert all(metrics[i] == len(a) for i in (3,4,5,9,11))
    return np.array(metrics)


if __name__ == "__main__":
    if "--read" not in sys.argv:
        compile_experiment()
    verify_vectors()
    print("view count continuous +1yaw endpoints slot index C410 EA9A C410int EA9Aint EA9Aunsigned final")
    totals=[]
    for name in ("1-1","1-2","1-3","17-2","25-1","31-2"):
        totals.append(compare(name))
        print(name,*totals[-1])
    print("sum",*np.sum(totals,axis=0))
