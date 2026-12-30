"""Write native, DOS and first-difference ledgers. Every CSV stays with the private traces."""
import collections
import csv
import io
import subprocess
from archive import recovered, read, reference, OLD, ROOT, WORK, POINTER


def pose_string(kind, frames):
    base = frames[0] & 255
    fire = base + (1 if kind == 6 else 5)
    return ''.join(chr((f >> 8) + (65 if f & 255 == fire else 48))
                   if f & 255 in (base, fire) else '*' for f in frames)


def native(cases):
    commands = []
    for name, kind, dx, dy, tag in cases:
        _, floor, _, x, y, tx, ty, _ = map(int,(OLD / 'targets.txt').read_text().splitlines()[kind].split())
        rows, draws, seed, _ = read(name)
        first = 3 if kind < 4 else 2
        if tag:
            frames = [r[10 if tag.startswith('sweep') else 11] for r in reference(tag)[first::2]]
        else:
            frames = [draws[j].actor(POINTER[kind])[5] for j in range(first,94,2)]
        for origin in [0, seed]:
            commands.append(f'{name} {origin} {floor} {x+dx} {y+dy} {tx} {ty} {128 if kind in (2,4) else 256} '
                            f'{pose_string(kind,frames)}')
    text = subprocess.run([WORK/'replay',ROOT/'original'], input='\n'.join(commands)+'\n',
                          text=True, capture_output=True, check=True).stdout
    out = collections.defaultdict(list)
    for r in csv.DictReader(io.StringIO(text)):
        for key in r:
            if key not in ('label', 'file', 'indices'):
                r[key] = int(r[key])
        out[(r['label'],r['seed'],r['j'])].append(r)
    return out, text


def signed(word):
    return word-65536 if word>=32768 else word


def column(d):
    # 384Ah accumulates in AH and 3866h uses signed JL.
    changed = sum(a and a != b for a,b in zip(d.saved,d.final))
    return changed if changed < 128 else changed-256


def export(path,records):
    if not records:
        path.unlink(missing_ok=True)
        return
    with path.open('w') as stream:
        writer=csv.DictWriter(stream,records[0].keys())
        writer.writeheader()
        writer.writerows(records)


def diagnosis(field, origin, event):
    operation = {'cursor':'7C10h', 'angle':'3BD5h', 'frame':'3B0Ch / 33FBh',
                 'rect':'D229h', 'owner':'51F6h / 380Bh', 'column':'5256h / 3864h',
                 'live':'380Bh', 'pose':'380Bh'}[field]
    if origin:
        return operation, 'unresolved', 'inspect previous record with identical input clock'
    if field=='cursor':
        return operation, 'legacy run skips menu and starts at fixed 1993', 'restore timed DOS menu state'
    if field=='pose' or field=='owner' and event['old'] and event['native']:
        return operation, 'another actor enters the column', 'restore world RNG before AI update'
    return operation, 'legacy RNG changes burst and pose', 'restore RNG before projection'


def main(cases,prefix=''):
    events=[]
    pulses=[]
    sprites=[]
    diffs=[]
    firsts=[]
    replays,text = native(cases)
    (WORK/(prefix+'native.csv')).write_text(text)
    for name, kind, dx, dy, tag in cases:
        rows, draws, seed, _ = read(name)
        auxiliary = {'clk5':'flags5', 'clk5shift':'sight5', 'clk6back':'sight6'}.get(name)
        flags = draws
        if auxiliary:
            # The first TSR logged +14h only on the designated actor.
            # A second launch records it on the moving interlopers too.
            _, flags, _, _ = read(auxiliary)
            for j,d in draws.items():
                assert [s[:23] for s in d.sprites] == [s[:23] for s in flags[j].sprites]
                assert d.header[2:6] == flags[j].header[2:6]
        first = 3 if kind<4 else 2
        owner=POINTER[kind]
        observed = ([r[12 if tag.startswith('sweep') else 14] for r in reference(tag)] if tag else
                    [r[3] for r in rows])
        for origin in (0,seed):
            counts=collections.Counter()
            previous={'dosOrigin':seed, 'reOrigin':origin or 1993, 'dosCursor':1,
                      'reCursor':1 if origin else 0}
            for j in range(first,94,2):
                predicted=replays[name,origin,j]
                focus=next(a for a in predicted if a['id']==owner)
                d=draws[j]
                assert d.header[0]==j and focus['mark']==owner
                s=d.actor(owner)
                assert s
                changes=column(d)
                final=d.header[9]
                tolerance=(d.header[10]&255)//4
                state = rows[j]
                active = flags[j].actor(final) if final else None
                bits = (state[36] if final == owner else
                        active[23] if active and active[23] != active[0] else None)
                result=final if changes<tolerance and (bits is None or bits&5==4) else 0
                e=dict(name=name,origin=origin,j=j,heading=d.header[2],eyeX=d.header[3],eyeY=d.header[4],
                       eyeZ=d.header[5],weapon=d.header[13],cursor=state[17]//2,hp=signed(state[31]),
                       angle=state[34],flags=state[36],wait=state[37]&255,burst=state[38]&255,
                       cfa=s[5],x=s[2],y=s[4],left=signed(s[9]),top=signed(s[10]),width=s[11],
                       height=s[12],drawn=final,drawnFlags=bits,tolerance=tolerance,changed=changes,computed=result,
                       direct=rows[j][3],old=observed[j],native=focus['owner'],aligned=focus['aligned'],
                       alignedOwner=focus['alignedOwner'],
                       nCursor=focus['rng'],nAngle=focus['direction'],nWait=focus['wait'],nBurst=focus['burst'],
                       nFrame=focus['cfa'],nFile=focus['file'],nRect='/'.join(str(focus[key]) for key in
                                                                         ('left','top','width','height')))
                events.append(e)
                if origin:
                    for order,actor in enumerate(d.sprites):
                        sprites.append(dict(name=name,j=j,order=order,
                                            **{f'd{i}':v for i,v in enumerate(actor)},
                                            changes=changes,saved=d.saved.hex(),final=d.final.hex()))
                stats={'cursor':focus['rng']!=e['cursor'],'angle':e['angle']!=focus['direction'],
                       'frame':focus['cfa']!=s[5]>>8,'rect':any(e[key]!=focus[key] for key in
                                                               ('left','top','width','height')),
                       'owner':focus['owner']!=observed[j], 'column':result!=rows[j][3],
                       'live':(focus['owner']==owner)!=(observed[j]==owner),
                       'pose':bool(focus['aligned'])!=(observed[j]==owner)}
                for field,value in stats.items():
                    if value and not counts[field]:
                        op,cause,action=diagnosis(field,origin,e)
                        firsts.append(dict(field=field,before=str(previous),operation=op,cause=cause,
                                           effect=field,action=action,**e))
                    counts[field]+=value
                if stats['live'] or stats['pose']:
                    for k in (j,j+1):
                        diffs.append(dict(tick=k,**e))
                previous=e
            print(f'{name:11} {origin:7} '+' '.join(f'{key}={value}' for key,value in counts.items() if value))
            # Only one update every two pulses. The first draw can start at
            # pulse 3, with only one sample left for the final draw at 93.
            live = aligned = 0
            for pulse, expected in enumerate(observed):
                if pulse >= first and (pulse - first) % 2 == 0:
                    sample = replays[name,origin,pulse][0]
                    live, aligned = sample['owner'], sample['alignedOwner']
                pulses.append(dict(name=name,origin=origin,pulse=pulse,expected=expected,
                                   live=live,aligned=aligned))
    for label,records in [('draws',events),('sprites',sprites),('misses',diffs),('firsts',firsts),('pulses',pulses)]:
        export(WORK/(prefix+label+'.csv'),records)
    timed = [p for p in pulses if p['origin']]
    mismatches = [p for p in timed if p['expected'] != p['live'] or p['expected'] != p['aligned']]
    print('DS 1014h, BIOS start, live and aligned', len(timed)-len(mismatches), '/', len(timed))
    if mismatches:
        raise RuntimeError(f"First divergent pulse {mismatches[0]}")


if __name__ == '__main__':
    main(list(recovered()))
