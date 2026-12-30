"""Press Enter twice per gun, at the earliest repeat predicted from the CFA counters."""
from probe import LAB, at, hold, key, record, run
from weapons import fields, start, end
import csv
import struct
import sys
periods = [6,4,6,6,20,8,22,4]
switches = [0,20,24,24,20,18,20,20]
commands = at(800, "stock", "mov word ptr fs:[0xf92],255\n mov word ptr fs:[0xf98],0x3fff")
for i,delay in enumerate(periods):
    t = 810 + i*96
    commands += key(t,0x83+i)+hold(t+43,t+45,0x1c)+hold(t+43+delay,t+45+delay,0x1c)
if __name__=="__main__":
    name="cadence"
    data=(LAB/name/"dos/READ.RAW").read_bytes() if "--read" in sys.argv else run(
        name,record(commands,fields.values(),start,end,chunk=80),end)
    rows={n:dict(zip(fields,vals)) for n,vals in enumerate(struct.iter_unpack("<18H",data),start)}
    with (LAB/name/"state.csv").open("w") as out:
        writer=csv.writer(out)
        writer.writerow(["pulse",*fields])
        for pulse,row in rows.items():
            writer.writerow([pulse,*row.values()])
    for i,delay in enumerate(periods):
        t=810+i*96
        events=[n for n in range(t+38,t+76) if rows[n]['phase']==1 and rows[n]['frame']==1 and rows[n-1]['phase']!=1]
        assert len(events)==2 and events[1]-events[0]==delay, (i,events)
        assert rows[t+switches[i]]['gun']==1<<i
        assert rows[events[0]]['light']==rows[events[1]]['light']==1500
        print(i,events,[n-t for n in events],rows[t+switches[i]]['gun'],rows[t+switches[i]]['phase'])
