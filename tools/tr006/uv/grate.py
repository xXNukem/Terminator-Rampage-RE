"""Read texture addresses and shade selections with a grille on either side of the eye.

On floor 7 the four EMS banks contain a shared 16 x 256 byte table in their
last 4096 bytes. No file on the original medium is modified.
"""
import struct
import sys
import vectors as v
from vectors import probe, world4, LAB

poses = {"north": (1600,1344,0), "south": (1600,1856,256),
         "front": (12096,4544,0), "back": (12096,5056,256)}
# The game itself switches banks in 69FAh. Select each bank using EMS 4E02h,
# then restore the prior mapping before returning.
template = """
 push ds
 push es
 push dx
 push bp
 mov bp,0
bankTAG:
 push fs
 pop ds
 mov di,[0x4d40]
 cmp di,bp
 je sameTAG
 les di,[di+0x4dce]
 lds si,[bp+0x4dce]
 mov ax,0x4e02
 int 0x67
sameTAG:
 mov es,fs:[0x4dc8]
 BODY
 push fs
 pop ds
 mov si,[0x4d40]
 cmp si,bp
 je restoredTAG
 les di,[bp+0x4dce]
 lds si,[si+0x4dce]
 mov ax,0x4e02
 int 0x67
restoredTAG:
 add bp,4
 cmp bp,16
 jb bankTAG
 pop bp
 pop dx
 pop es
 pop ds
"""
# 8AD4h is the conventional copy. It is addressed by sprites, independently
# of the plane and wall code. Reserve 200 for that diagnostic marker.
table = """
 xor ax,ax
tableTAG:
 mov di,ax
 mov es:[di+0xf000],SOURCE
 inc ax
 cmp ax,4096
 jb tableTAG
"""
conv = """
 mov es,fs:[0x8ad4]
 xor ax,ax
convTAG:
 mov di,ax
 mov byte ptr es:[di],SOURCE
 inc ax
 cmp ax,4096
 jb convTAG
"""
coords = """
 xor di,di
texTAG:
 cmp byte ptr es:[di],0
 je transparentTAG
 mov ax,di
 OP
 inc al
 mov es:[di],al
transparentTAG:
 inc di
 cmp di,0xf000
 jb texTAG
"""
# Preserve the interpolation data still resident after the draw.
extra = """
 push ds
 mov ds,fs:[0x8b9a]
 xor dx,dx
 mov cx,3200
 mov ah,0x40
 int 0x21
 push fs
 pop ds
 mov dx,0x8ae4
 mov cx,32
 mov ah,0x40
 int 0x21
 pop ds
"""
save = v.save.replace(' inc byte ptr [fname', extra + ' inc byte ptr [fname')


def force_frame(offset):
    # Find the loaded FAN.CFA entry using the same table as D23Bh. Restore
    # every mapping before proceeding. Its first 14 offsets start at byte 12.
    return ("""
 push dx
 push bp
 push ds
 push es
 mov bx,0x8eca
testTAG:
 mov bp,fs:[bx+2]
 cmp bp,4
 jb nextTAG
 cmp bp,64
 jae nextTAG
 shl bp,2
 mov si,fs:[bx]
 cmp si,0x1000
 ja nextTAG
 push fs
 pop ds
 push si
 mov di,[0x4d40]
 cmp di,bp
 je alreadyTAG
 les di,[di+0x4dce]
 lds si,ds:[bp+0x4dce]
 mov ax,0x4e02
 int 0x67
alreadyTAG:
 pop si
 mov es,fs:[0x4dc8]
 cmp dword ptr es:[si],0x005a0059
 jne restoreTAG
 cmp byte ptr es:[si+11],14
 jne restoreTAG
 mov ax,OFFSET
 lea di,[si+12]
 mov cx,14
 rep stosw
 COPY
restoreTAG:
 push fs
 pop ds
 mov si,[0x4d40]
 cmp si,bp
 je nextTAG
 les di,ds:[bp+0x4dce]
 lds si,[si+0x4dce]
 mov ax,0x4e02
 int 0x67
nextTAG:
 add bx,4
 cmp bx,0x9246
 jb testTAG
 pop es
 pop ds
 pop bp
 pop dx
""" .replace("TAG",str(offset)).replace("OFFSET",str(138 if not offset else 76)).replace("COPY","" if not offset else f"""
 mov word ptr es:[si+4],89
 mov byte ptr es:[si+10],8
 push bx
 push ds
 push cs
 pop ds
 mov dx,offset coord-start+256
 mov ax,0x3d00
 int 0x21
 mov bx,ax
 mov ax,0x4200
 xor cx,cx
 mov dx,{offset-13000}
 int 0x21
 push es
 pop ds
 lea dx,[si+76]
 mov cx,8073
 mov ah,0x3f
 int 0x21
 mov ah,0x3e
 int 0x21
 pop ds
 pop bx
"""))


def install(work,source):
    frame = (LAB / "uv/FAN.CFA-0.dat").read_bytes()
    assert len(frame) == 8010
    data = bytearray()
    for channel in (0,1):
        for start in range(0,len(frame),128):
            block = frame[start:start+128]
            data.append(len(block)-1)
            for i,val in enumerate(block,start):
                data.append((i//89 if channel else i%89)+1 if val else 0)
    assert len(data) == 2*8073
    work.mkdir(parents=True,exist_ok=True)
    (work / "COORD.BIN").write_bytes(data)
    return source.replace("old: .long", 'coord: .asciz "COORD.BIN"\nold: .long')


def run(name):
    folder = "uv/" + name
    level = 7 if name in ("north","south") else 16
    fields = v.fields if level == 7 else v.fields[:22]
    start, chunk = 790, 100
    end = start + chunk * 7
    if "--read" not in sys.argv:
        commands = world4.descend(level) + v.pose(906,0,poses[name])
        if level == 16:
            commands += probe.at(960,"freeze",force_frame(0))
        for n, op in enumerate(("", "", "shr ax,12\n mov bx,bp\n shr bx,2\n imul bx,bx,15\n add ax,bx",
                                "shr ax,6\n and al,63", "and al,63")):
            source = "ah" if n == 1 else "al"
            body = table.replace("SOURCE",source) if n < 3 else ""
            if op:
                body += coords.replace("OP",op)
            patch = template.replace("BODY",body).replace("[bp+0x4dce]","ds:[bp+0x4dce]")
            if n < 3:
                patch += conv.replace("SOURCE",source if n < 2 else "200")
            if level == 16 and n >= 3:
                patch += force_frame(13000+(n-3)*8073)
                patch += conv.replace("TAG","reset"+str(n)).replace("SOURCE","al")
            commands += probe.at(1002+chunk*n,f"start{n}",patch.replace("TAG",str(n)))
        source = probe.record(commands,fields,start,end,save=save,chunk=chunk)
        if level == 16:
            source = install(LAB/folder/"dos",source)
        probe.run(folder,source,end)
    path = LAB / folder / "dos"
    records = (path/"READ.RAW").read_bytes()
    for i in range(1,7):
        row = struct.unpack_from(f"<{len(fields)}H", records, 2 * len(fields) * ((i+1)*chunk-1))
        assert row[2:4] == (poses[name][2],60) and row[20:22] == poses[name][:2] and row[4]%256 == level-1, row
        raw = (path/f"SHOT0{i}.RAW").read_bytes()
        assert len(raw) == 79876
        print(name,i,row[:11],row[22:],list(raw[90*320+148:90*320+168]),flush=True)


if __name__ == "__main__":
    for key in sys.argv[1:]:
        if key in poses:
            run(key)
