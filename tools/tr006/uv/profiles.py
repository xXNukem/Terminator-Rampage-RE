"""Re-use the union of the three ROIs from TR-005 on all views."""
import sys
import numpy as np
from compare import ROOT, work, archive
sys.path.insert(0,str(ROOT / "tools/tr005"))
from metrics import union, palette, info, read


def report():
    for group in ((0,), (1,2,3)):
        before=[]
        for level in range(1,33):
            for number in group:
                key=f"{level}-{number}"
                reference=palette[info(key)][union].astype(int)
                native = read("scene5",key)
                row=[]
                for mode in ("NORMAL","OPENING","PAIRED"):
                    current=np.fromfile(work/f"views-{mode}"/f"{key}.cpu","u1").reshape(200,320,3)
                    if mode == "NORMAL":
                        assert np.array_equal(native,current),key
                    row.append(np.abs(reference-current[union]).mean())
                before.append(row)
        values=np.array(before)
        print(len(values), "normal/opening/paired MAE",values.mean(0),
              "improve",(values<values[:,:1]).sum(0),"worsen",(values>values[:,:1]).sum(0))


if __name__ == "__main__":
    report()
