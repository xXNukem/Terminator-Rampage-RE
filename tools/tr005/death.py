"""Measure the 27F2h effect separately from the contact and bullet flashes."""
from concurrent.futures import ThreadPoolExecutor
import csv
import struct
import sys
from world import LAB, probe, world4

scenes = [(4,7872,448,384), (4,704,448,384), (13,6976,4416,128),
          (13,9024,3264,256), (24,6848,5696,128), (24,6208,2880,256), (32,6208,6976,256)]
fields = (0x791c,0x8ace,0x7a9e,*range(0x79de,0x79de+18,2),*range(0x20a2,0x20a2+26,2),0x1012)


def capture(kind):
    level,x,y,angle = scenes[kind]
    # One fatal transition, keeping the original family and resources.
    dx,dy = {128:(512,0),256:(0,512),384:(-512,0)}[angle]
    commands = world4.descend(level)
    commands += probe.at(866,"wounded",world4.set_pose(x,y,angle)+f"""
 mov si,0x101e
 mov cx,fs:[0x1012]
 cmp cx,100
 jne wounded
search:
 cmp byte ptr fs:[si+0x19],{kind}
 jne advance
 mov word ptr fs:[si],{x+dx}
 mov word ptr fs:[si+4],{y+dy}
 mov word ptr fs:[si+10],-300
 and word ptr fs:[si+20],0xfffe
 jmp wounded
advance:
 add si,28
 loop search""")
    if kind == 6:
        # Keep the simulation running after 2774h. Ordinarily the film
        # replaces the scene and the timer hook no longer writes the trace.
        commands += " cmp dx,866\n jb resume\n mov byte ptr fs:[0xdfc],0\nresume:\n"
    name = f"death{kind}" + ("-control" if kind == 6 else "")
    path = LAB/name
    end, chunk = (950, 80) if kind == 6 else (990, 200)
    data = ((path/"dos/READ.RAW").read_bytes() if "--read" in sys.argv else
            probe.run(name, probe.record(commands, fields, 790, end, chunk=chunk), 990))
    rows = list(struct.iter_unpack(f"<{len(fields)}H",data))
    with (path/"state.csv").open("w") as out:
        w=csv.writer(out)
        w.writerow(["pulse",*[hex(f) for f in fields]])
        for t,r in enumerate(rows,790):
            w.writerow([t,*r])
    assert rows[76][0]%256+1 == level and rows[76][-1]==100
    active = [(t,r[1]) for t,r in enumerate(rows,790)
              if any(r[i:i+3]==(x+dx,y+dy,300) for i in range(3,3+3*min(3,r[2]),3))]
    assert active
    first, last = active[0][1], active[-1][1]
    effect = rows[active[0][0]-790]
    assert effect[12] == x+dx and effect[14] == y+dy
    limit = effect[19] & 127
    # 8ACEh can lag the draw by a cycle. Verify the effect's own
    # counter (+0Dh), and the free-slot flag on removal, independently.
    frames = [rows[pulse-790][18] >> 8 for pulse, _ in active]
    assert sorted({cycle for _, cycle in active}) == list(range(first, last+1))
    assert frames == sorted(frames) and frames[-1] == limit
    assert rows[active[-1][0]+1-790][20] & 0x40
    return kind, level, x+dx, y+dy, 300, first, last, limit, len(active)


if __name__ == "__main__":
    kinds = [int(arg) for arg in sys.argv[1:] if arg != "--read"] or range(7)
    writer = csv.writer(sys.stdout)
    writer.writerow(["family","floor","x","y","radius","first","last","effectLimit","samples"])
    with ThreadPoolExecutor(max_workers=4) as pool:
        writer.writerows(pool.map(capture, kinds))
