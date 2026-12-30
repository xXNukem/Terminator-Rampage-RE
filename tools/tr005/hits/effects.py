"""One real muzzle activation per launch. Keep the scene fixed and read the first effect slot."""
import sys
import trace


def instrument(gun,grenade,direction):
    def edit(raw):
        start=raw.index('placed:\n')
        end=raw.index('nobearing:\n')
        return raw[:start]+f'''
 mov word ptr fs:[0x6dbc],36872
 mov word ptr fs:[0xf92],255
 mov word ptr fs:[0xf98],0x3fff
 or word ptr fs:[0x101c],8
 mov word ptr fs:[0x1354],2000
 mov word ptr fs:[0xf94],{grenade}
placed:
 cmp dx,866
 jb nobearing
 mov word ptr fs:[0x81ec],{direction}
 cmp dx,{868 if gun else 0}
 jne nokey
 mov bx,fs:[0x69dc]
 cmp bx,0x6a44
 jne writekey
 mov bx,0x69e0
writekey:
 mov byte ptr fs:[bx],{131+gun}
 inc bx
 mov fs:[0x69dc],bx
 inc word ptr fs:[0x6a44]
nokey:
 cmp dx,906
 jb nobearing
 cmp dx,910
 setb byte ptr fs:[0x6a65]
''' +raw[end:]
    return edit


if __name__=='__main__':
    trace.OFFSETS=(0x791c,0x81ec,0x1014,0x8970,0x285c,0x81e2,0x81e6,0x81e4,0x8ace,0x7a9e,
                   0x6d8d,0xf90,0xf94,0x1018,0x101a,0x81a6,0x1354,0x4f88,0x4f90,0x4f92,
                   0x876e,0x876f,0x8777,0x1b20,0x81ac,0x8758)
    trace.POINTER[2]=0x20a2
    for request in sys.argv[1:]:
        gun,grenade,angle=map(int,request.split('-'))
        trace.run('effect'+request,2,0,0,'sweep2',instrument(gun,grenade,angle))
