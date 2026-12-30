"""Cross the recorded wall and sprite coordinates with the original indexed images."""
import csv
from collections import Counter
import numpy as np
from compare import ROOT, work, archive


def samples(key):
    if key == "31-2":
        # The TR-005 probe named the six low address bits U. Wall pages
        # are column-major, so these address bits actually represent V.
        source = ROOT / "captures/tr005/world" / key / "plane.csv"
        a = np.genfromtxt(source, delimiter=",", names=True, dtype=None)
        a = a[(a["material"] > 0) & (a["y"] != 99)]
        shot = archive / "ems" / key / "dos/SHOT01.RAW"
        lut = np.fromfile(shot,"u1",count=4096,offset=67368).reshape(16,256)
        return a["x"],a["y"],a["visible"],a["raw"],a["row"],a["material"],a["v"],a["u"],lut
    folder = work / key / "dos"
    arrays = [np.fromfile(folder / f"SHOT0{i}.RAW", "u1", count=64000).astype(int) for i in range(1,7)]
    vis, index, row, marker, u, v = arrays
    lut = np.fromfile(folder / "SHOT01.RAW","u1",count=4096,offset=67368).reshape(16,256)
    # Require both a layer marker and a numeric table row. Static HUD
    # indices are unchanged across the diagnostic pages.
    screen = np.where(row < 14)[0]
    return (screen % 320,screen // 320,vis[screen],index[screen],row[screen],
            marker[screen]-1,u[screen]-1,v[screen]-1,lut)


def count(condition):
    return int(np.count_nonzero(condition))


def compare(key,slots):
    x,y,visible,raw,row,material,u,v,lut = samples(key)
    level = 31 if key == "31-2" else 7 if key in ("north","south") else 16
    for target in slots:
        frame = "FAN.CFA-0.dat" if target == 199 else f"{level}-{target}.dat"
        art = np.fromfile(work/frame,"u1").reshape((90,89) if target == 199 else (64,64))
        mask = material == target
        if target == 199:
            # All sprites get marker 200. Only FAN.CFA gets new coordinates.
            # Unmodified sprites retain the raw index on both UV pages.
            unmodified = mask & (u + 1 == raw) & (v + 1 == raw)
            assert np.all(lut[row[unmodified],raw[unmodified]] == visible[unmodified])
            print(key,"unmodified sprite controls",count(unmodified),Counter(map(int,row[unmodified])))
            mask &= ~unmodified
        assert mask.any(),(key,target)
        assert np.all((u[mask]>=0)&(u[mask]<art.shape[1])&(v[mask]>=0)&(v[mask]<art.shape[0]))
        assert np.all(art[v[mask],u[mask]]==raw[mask]),(key,target,"texel")
        assert np.all(lut[row[mask],raw[mask]]==visible[mask]),(key,target,"shade")
        for mode in ("", "PAIRED.", "OPENING."):
            address = np.fromfile(work/f"{key}.{mode}cpu","u1").reshape(200,320,3).astype(int)
            slot,tu,tv = (address[y,x]-1).T
            same = mask & (slot==target)
            uv = same & (u==tu) & (v==tv)
            ix = art[tv[same],tu[same]] == raw[same]
            if not mode:
                print(key,frame,"rows",Counter(map(int,row[mask])),"source",count(mask),
                      "parity",count(mask&(row==((x^y)&1))),"material",count(same),"UV",count(uv),
                      "index",count(ix))
                mismatch = same & ~uv
                if mismatch.any():
                    i = np.where(mismatch)[0][0]
                    print("  first shared mismatch",int(x[i]),int(y[i]),"DOS",int(u[i]),int(v[i]),
                          "CPU",int(tu[i]),int(tv[i]),"row",int(row[i]),"indices",int(raw[i]),
                          int(art[tv[i],tu[i]]),"VGA",int(visible[i]))
            yield [key, frame, mode.rstrip(".") or "NORMAL",count(mask),count(same),count(uv),count(ix),
                   count(mask&(row==((x^y)&1))),count(mask&(row==0))]


if __name__ == "__main__":
    with (work / "walls.csv").open("w") as stream:
        writer=csv.writer(stream)
        writer.writerow(["camera","image","mode","samples","sameMaterial","sameUV","sameRaw","parity","zero"])
        for name,ids in (("31-2",[10,11]),("north",[17,43]),("south",[17,14]),
                         ("back",[58,199]),("front",[58,199])):
            writer.writerows(compare(name,ids))
