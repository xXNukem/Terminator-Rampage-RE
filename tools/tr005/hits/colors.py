"""Measure the actual input and output of 8604h including the dynamic shade table."""
from archive import CASES, POINTER
from trace import run
import sys


def colors(kind):
    def instrument(raw):
        raw = raw.replace(' mov ax,fs:[0x8b50]', ''' cmp word ptr fs:[0x8b6e],0
 jne installed
 mov word ptr fs:[0x8b6c],offset before-start+256
 mov word ptr fs:[0x8b6e],cs
 mov ax,fs:[0x8b50]''')
        # One actor only per draw. Use bytes 480..935 for the previous
        # center column and the 256-entry shade table before CFA remapping.
        raw = raw.replace(' cmp bx,170\n jge outside', ' jmp outside')
        return raw+f'''
before:
 pushf
 pusha
 push ds
 push es
 mov bx,[0x8bae]
 cmp word ptr [bx+18],{POINTER[kind]}
 jne before_done
 mov di,cs:[ticks-start+256]
 sub di,866
 cmp di,93
 ja before_done
 shr di,1
 and di,3
 shl di,10
 add di,12768
 push cs
 pop es
 cld
 mov si,ax
 push ds
 mov ds,[0x6694]
 mov bx,160
 mov cx,200
previous:
 mov al,[bx]
 stosb
 add bx,320
 loop previous
 pop ds
 push fs
 pop ds
 mov cx,128
 rep movsw
 mov ax,fs
 stosw
before_done:
 pop es
 pop ds
 popa
 popf
 .byte 0xcb
'''
    return instrument


if __name__ == '__main__':
    for i in map(int,sys.argv[1:]):
        name,kind,dx,dy,tag=CASES[i]
        run('color'+str(i),kind,dx,dy,tag,colors(kind))
