"""Record controlled TR-003 encounters, including the BIOS-derived random queue and armor.

Run from the root with a private copy under research/tr004/original, TR-003 probes,
clang and DOSBox-X. Example: python3 tools/tr004/ai/trace.py 6e 6o 6h
"""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys

BASE = Path('research/tr004/ai').resolve()
PROBE = Path('research/geo3/arrival4/probe.py').resolve()
FIELDS = (0x3a6c, 0x4f88, 0x4f8c, 0x4f8e, 0x4f90, 0x4f92, 0x1016,
          0x81e2, 0x81e6, 0x81ec, 0x36d0, 0x1012, 0xf75, 0xf77, *range(0xf7c, 0xf90, 2))
STRIDE = 32 + 2 * len(FIELDS)
N = 110
FIRST = 2048
QUEUE = FIRST + N * STRIDE
GRID = QUEUE + 1024
SIZE = GRID + 64
KEYS = 'space , enter , , esc , esc , , space , , enter {} n , , t e d , enter , , n , , , , , , , , , , ,'


def run(tag):
    kind, difficulty = tag[:2]
    mode = tag[2:]
    if mode.startswith('group'):
        anchor = int(mode[5:] or 868)
        assert 868 <= anchor <= 956 and not anchor % 2
        mode = "group"
    if mode == 'watch':
        assert kind == '5'
    old = Path('research/tr3/enemy' + kind).resolve()
    work = BASE / tag
    work.mkdir(parents=True, exist_ok=True)
    shutil.copytree(BASE.parent / 'original', work / 'dos', dirs_exist_ok=True)
    raw = work / 'dos/READ.RAW'
    if raw.exists():
        raw.unlink()
    src = (old / 'probe.s').read_text()
    size = SIZE + (2 * 2800 if mode == 'group' else 47 * 56 if mode == 'watch' else 0)
    src = (src.replace('mov dx,360', f'mov dx,{(size + 15) // 16 + 64}')
           .replace('imul di,di,32', f'imul di,di,{STRIDE}')
           .replace('add di,1024', f'add di,{FIRST}')
           .replace('mov dx,1024', f'mov dx,{FIRST}')
           .replace('mov cx,3520', f'mov cx,{size-FIRST}')
           .replace('[986]', '[2000]'))
    if mode == 'solo':
        # Isolate a single record, preserving the original map and queue.
        src = src.replace('fallback:\n', """fallback:
 cmp dx,866
 jb record
 ja selected
 push ds
 push es
 push di
 push fs
 pop ds
 push fs
 pop es
 mov si,bx
 mov di,0x101e
 mov cx,14
 rep movsw
 mov word ptr [0x1012],1
 pop di
 pop es
 pop ds
selected:
 mov bx,0x101e
record:
""")
    extra = ''.join(f' mov ax,fs:[{field}]\n stosw\n' for field in FIELDS)
    if mode == 'watch':
        # Follow the same two floor 24 actors throughout the encounter.
        extra += f"""
 cmp dx,866
 jb nowatch
 test dx,1
 jnz nowatch
 mov di,dx
 sub di,866
 imul di,di,28
 add di,{SIZE}
 push ds
 push fs
 pop ds
 mov si,{0x101e + 14 * 28}
 mov cx,14
 rep movsw
 add si,28
 mov cx,14
 rep movsw
 pop ds
nowatch:
"""
    if mode == 'group':
        extra += f"""
 cmp dx,{anchor}
 jb nogroup
 cmp dx,{anchor+4}
 jae nogroup
 test dx,1
 jnz nogroup
 mov di,dx
 sub di,{anchor}
 imul di,di,1400
 add di,{SIZE}
 mov si,0x101e
 mov cx,1400
 push ds
 push fs
 pop ds
 rep movsw
 pop ds
nogroup:
"""
    extra += f'''
 cmp dx,885
 jne tick
 push ds
 mov si,0x0d96
 mov di,{GRID}
 mov cx,64
 push fs
 pop ds
 rep movsb
 mov ax,[0x4f8a]
 mov ds,ax
 xor si,si
 mov di,{QUEUE}
 mov cx,512
 rep movsw
 pop ds
'''
    src = src.replace('\ntick:\n', '\n' + extra + 'tick:\n')
    src = src[:src.index(' mov dx,offset fname')] + src[src.index(' mov dx,offset memname'):]
    (work / 'probe.s').write_text(src)
    (work / 'dos.conf').write_text((old / 'dos.conf').read_text().replace(str(old), str(work)))
    subprocess.run(['python3', str(PROBE)], cwd=work, check=True)
    command = ['dosbox-x', '-fastlaunch', '-time-limit', '56', '-conf', 'dos.conf',
               '-c', 'probe', '-c', 'autotype -w 3 -p 1 ' + KEYS.format(difficulty),
               '-c', 'rampage.com', '-c', 'exit']
    env = dict(os.environ, HOME=str(work), SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    with (work / 'probe.log').open('wb') as log:
        try:
            subprocess.run(command, cwd=work, env=env, stdout=log, stderr=log, timeout=85)
        except subprocess.TimeoutExpired:
            print(tag, 'process timed out', flush=True)
    buf = raw.read_bytes()
    assert len(buf) == size - FIRST
    print(tag, struct.unpack_from('<40H', buf, 18 * STRIDE), flush=True)


if __name__ == '__main__':
    workers = 3 if all(tag.endswith('pair') for tag in sys.argv[1:]) else 2
    with ThreadPoolExecutor(max_workers=workers) as pool:
        list(pool.map(run, sys.argv[1:]))
