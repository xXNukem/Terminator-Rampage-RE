.code16
.intel_syntax noprefix
.org 256
start:
 mov ax,0x351c
 int 0x21
 mov [old-start+256],bx
 mov [old-start+258],es
 mov dx,offset handler-start+256
 mov ax,0x251c
 int 0x21
 mov dx,240
 mov ax,0x3100
 int 0x21
old: .long 0
rtc: .long 0
ticks: .word 0
count: .word 0
pos: .word 1024
prev: .word 0
.space 2
fname: .asciz "IRQA.BIN"
# Poll the installed RTC vector from the BIOS timer. Hook only the measured AIL build.
handler:
 pushf
 pusha
 push ds
 push es
 push cs
 pop ds
 inc word ptr [ticks-start+256]
 cmp word ptr [rtc-start+258],0
 jne active
 xor ax,ax
 mov es,ax
 cmp word ptr es:[0x1c0],0x592
 jne done
 mov ax,word ptr es:[0x1c2]
 mov es,ax
 cmp dword ptr es:[0x592],0x0c06ff2e
 jne done
 mov word ptr [rtc-start+256],0x592
 mov [rtc-start+258],ax
 xor ax,ax
 mov es,ax
 cli
 mov word ptr es:[0x1c0],offset tap-start+256
 mov word ptr es:[0x1c2],cs
active:
 mov ax,[ticks-start+256]
 xor dx,dx
 mov bx,81
 div bx
 test dx,dx
 jne done
# Snapshot CS timer fields and packed 12-byte records for private analysis.
# Use a fresh, disposable DOS drive only.
save:
 mov es,word ptr [rtc-start+258]
 cld
 mov di,700
 push es
 pop ds
 push cs
 pop es
 xor si,si
 mov cx,152
 rep movsw
 push cs
 pop ds
 mov dx,offset fname-start+256
 mov ax,0x3c00
 xor cx,cx
 int 0x21
 jc done
 mov bx,ax
 inc byte ptr [fname-start+259]
 mov dx,700
 mov cx,word ptr [pos-start+256]
 sub cx,700
 mov ah,0x40
 int 0x21
 mov word ptr [pos-start+256],1024
 mov ah,0x3e
 int 0x21
done:
 pop es
 pop ds
 popa
 popf
 .byte 0x2e,0xff,0x2e
 .word old-start+256
# Latch PIT channel zero (mode 3) before and after the original service.
pit:
 xor al,al
 out 0x43,al
 in al,0x40
 mov ah,al
 in al,0x40
 xchg ah,al
 ret
tap:
 pushf
 pusha
 push ds
 push es
 push cs
 pop ds
 mov es,word ptr [rtc-start+258]
 call pit
 mov si,ax
 mov cx,word ptr [prev-start+256]
 mov [prev-start+256],si
 sub cx,si
 inc word ptr [count-start+256]
 pushf
 .byte 0x2e,0xff,0x1e
 .word rtc-start+256
 call pit
 mov dx,si
 sub dx,ax
 cmp word ptr [count-start+256],10
 jbe keep
 cmp dx,4000
 ja keep
 cmp cx,9800
 ja keep
 cmp cx,8800
 ja doneirq
# Keep startup edges, long services and irregular delivery intervals.
keep:
 mov di,word ptr [pos-start+256]
 cmp di,3700
 ja doneirq
 mov ax,word ptr [count-start+256]
 mov [di],ax
 mov [di+2],si
 mov [di+4],cx
 mov [di+6],dx
 mov ax,word ptr es:[0x96]
 mov [di+8],ax
 mov ax,word ptr es:[0x9a]
 mov [di+10],ax
 add word ptr [pos-start+256],12
doneirq:
 pop es
 pop ds
 popa
 popf
 iret
