"""Private 1Ch snapshots of unmodified Rampage. Needs the TR-003 TSR scaffolding."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os
import shutil
import struct
import subprocess
import sys

BASE = Path('research/tr005/ai').resolve()
PROBE = Path('research/geo3/arrival4/probe.py').resolve()
KEYS = 'space , enter , , esc , esc , , space , , enter o n , , t e d , enter , , n , , , , , , , , , , ,'
WINDOW = 160


def run(tag):
    kind = tag[0]
    assert kind in '0123456' and tag[1:] in ('', 'run', 'noise', 'quiet', 'audit', 'mute', 'floor', 'walk')
    old = Path('research/tr3/enemy' + kind).resolve()
    work = BASE / ('dos' + tag)
    work.mkdir(parents=True, exist_ok=True)
    shutil.copytree(BASE.parent / 'original', work / 'dos', dirs_exist_ok=True)
    out = work / 'dos/READ.RAW'
    if out.exists():
        raise FileExistsError(out)
    src = (old / 'probe.s').read_text()
    src = src[:src.index('placed:')].replace('mov dx,360', 'mov dx,160')
    src += '''
 mov dx,offset memname-start+256
 mov ah,0x3c
 xor cx,cx
 int 0x21
 jc tick
 mov bx,ax
 mov word ptr [1810],bx
 mov word ptr [1812],fs
 mov dx,1812
 mov cx,2
 call write
 push ds
 push fs
 pop ds
 xor dx,dx
 mov cx,65535
 call write
 mov ax,[0x9618]
 mov ds,ax
 xor dx,dx
 mov cx,32768
 call write
 mov ax,fs:[0x4f8a]
 mov ds,ax
 xor dx,dx
 mov cx,1024
 call write
 pop ds
placed:
 mov dx,word ptr [ticks-start+256]
 cmp dx,866
 jb tick
 cmp dx,LAST
 ja tick
'''
    if tag.endswith(('run','walk')):
        # Alternate turning and advancing. Keep the first instrumented
        # run's even-pulse controls for replay of the Seeker recording.
        if tag.endswith('run'):
            src += ' test dx,1\n jnz tick\n'
        else:
            src += ' mov word ptr fs:[0x6dbc],36872\n'
        src += '''
 cmp dx,900
 setb byte ptr fs:[0x6a91]
 cmp dx,916
 setb byte ptr fs:[0x6a96]
 cmp dx,920
 jb moved
 cmp dx,944
 setb byte ptr fs:[0x6a91]
moved:
'''
    if tag.endswith(('noise','quiet','audit','mute')):
        src += '''
 cmp dx,950
 jb quiet
 cmp dx,960
 setb byte ptr fs:[0x6a65]
 setb byte ptr fs:[0x6a82]
quiet:
 mov word ptr fs:[0x6dbc],36872
 mov ax,fs:[0x9618]
 mov es,ax
 mov word ptr es:[21*256+48*2],0x1313
'''
        if tag.endswith(('quiet','mute')):
            src = src.replace('cmp dx,960','cmp dx,949')
    src += '''
 test dx,1
 jnz tick
 mov bx,word ptr [1810]
 push ds
 push fs
 pop ds
 mov dx,0x101e
 mov cx,2800
 call write
 mov dx,0x81e2
 mov cx,12
 call write
 mov dx,0x4f88
 mov cx,12
 call write
 mov dx,0x0f75
 mov cx,27
 call write
 mov dx,0x0d96
 mov cx,64
 call write
 pop ds
 cmp word ptr [ticks-start+256],LAST
 jne tick
 push ds
 mov ax,fs:[0x8ae2]
 mov ds,ax
 xor dx,dx
 mov cx,32768
 call write
 pop ds
 mov ah,0x3e
 int 0x21
 jmp tick
write:
 mov ah,0x40
 int 0x21
 ret
tick:
 inc word ptr [ticks-start+256]
done:
 pop fs
 pop es
 pop ds
 popa
 popf
 .byte 0x2e,0xff,0x2e
 .word old-start+256
'''.replace('LAST',str(866+2*WINDOW))
    src = src.replace('LAST',str(866+2*WINDOW))
    if tag.endswith(('audit','mute')):
        # Keep the shot counter and ammunition beside the 64-cell goal grid.
        src = src.replace(" mov dx,0x0d96", " mov dx,0xf9a\n mov cx,16\n call write\n mov dx,0x0d96")
    if tag.endswith(('floor','walk')):
        # Preserve FLOR before a long engagement can unload it on death.
        src = src.replace(' mov cx,1024\n call write', ' mov cx,1024\n call write\n mov ax,fs:[0x8ae2]\n mov ds,ax\n xor dx,dx\n mov cx,32768\n call write')
    (work / 'probe.s').write_text(src)
    (work / 'dos.conf').write_text((old / 'dos.conf').read_text().replace(str(old), str(work)))
    subprocess.run(['python3', str(PROBE)], cwd=work, check=True)
    command = ['dosbox-x', '-fastlaunch', '-time-limit', '70', '-conf', 'dos.conf',
               '-c', 'probe', '-c', 'autotype -w 3 -p 1 ' + KEYS, '-c', 'rampage.com', '-c', 'exit']
    env = dict(os.environ, HOME=str(work), SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    with (work / 'probe.log').open('wb') as log:
        subprocess.run(command, cwd=work, env=env, stdout=log, stderr=log, timeout=180)
    buf = out.read_bytes()
    stride=2931 if tag.endswith(('audit','mute')) else 2915
    print(tag, len(buf), 'expected', 99329+(WINDOW+1)*stride+(65536 if tag.endswith(('floor','walk')) else 32768), 'DS', hex(struct.unpack_from('<H',buf)[0]),
          'floor', 1+buf[2+0x791c], 'actors', buf[2+0x1012], flush=True)


if __name__ == '__main__':
    with ThreadPoolExecutor(max_workers=2) as pool:
        list(pool.map(run, sys.argv[1:]))
