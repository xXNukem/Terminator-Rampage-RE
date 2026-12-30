"""Run individual Rampage procedures from the private unpacked image.

The 16-bit code/data live at their offsets in GAME.RAW and at the DS
relocation used by 1092Ch. Nothing from this image is linked into the port.
"""
from pathlib import Path
import struct
import sys
from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_CX, UC_X86_REG_DX, UC_X86_REG_DI,
                              UC_X86_REG_DS, UC_X86_REG_FS, UC_X86_REG_CS, UC_X86_REG_ES, UC_X86_REG_IP,
                              UC_X86_REG_SS, UC_X86_REG_SP, UC_X86_REG_EFLAGS)

BASE = Path('research/tr005/ai')
IMAGE = Path('research/run1/GAME.RAW').read_bytes()
DATA, MAP, FLOR, RNG = 0x1ed70, 0x50000, 0x60000, 0x70000
CODE = 0xe70
RECORD = struct.Struct('<11h6B')
FIRST = 0x101e
START = 99329
STRIDE = 2915


def word(buf, offset=0):
    return struct.unpack_from('<H', buf, offset)[0]


def capture(tag):
    data = (BASE / ('dos' + tag) / 'dos/READ.RAW').read_bytes()
    if tag.endswith(('floor','walk')):
        data = data[:START] + data[START+32768:-32768] + data[START:START+32768]
    if tag.endswith(('audit','mute')):
        assert len(data)==START+161*(STRIDE+16)+32768
        data=data[:START]+b''.join(data[idx:idx+2851]+data[idx+2867:idx+STRIDE+16]
                                   for idx in range(START,len(data)-32768,STRIDE+16))+data[-32768:]
    assert len(data) in (START + 161*STRIDE, START + 161*STRIDE + 32768)
    ds = data[2:65537]
    cells = data[65537:98305]
    queue = data[98305:START]
    flor = data[START + 161*STRIDE:]
    if not flor:
        # The first two 1Ch probes omitted FLOR. A separate read at
        # placement time avoids buffers released by the death sequence.
        source = BASE / ('dos' + tag + 'floor') / 'dos/READ.RAW'
        extra = source.read_bytes()
        assert extra[2+0x791c] == ds[0x791c] and extra[2+0x1012] == 100
        flor = extra[START:START+32768]
    rows = [data[START+i*STRIDE:START+(i+1)*STRIDE] for i in range(161)]
    return ds, cells, queue, flor, rows


class DOS:
    def __init__(self, tag):
        ds, cells, queue, flor, self.rows = capture(tag)
        self.cpu = c = Uc(UC_ARCH_X86, UC_MODE_16)
        c.mem_map(0, 0x100000)
        c.mem_write(0, IMAGE)
        c.mem_write(DATA, ds)
        c.mem_write(MAP, cells)
        if tag.endswith(('noise','quiet','audit','mute')):
            c.mem_write(MAP+21*256+48*2,b'\x13\x13')
        c.mem_write(FLOR, flor)
        c.mem_write(RNG, queue)
        self.write(0x9618, MAP >> 4)
        self.write(0x8ae2, FLOR >> 4)
        self.write(0x4f8a, RNG >> 4)
        # B06Bh..B099h borrow 81A6h for rendering and restore it from SS.
        self.write(0x81a6, self.read(0x1016) >> 7)
        # Driver calls preserve registers. The game has already allocated
        # its effect and drawn its mirror before entering the visual sink.
        self.events = []
        self.pc = 0
        for pc, op in [(0x5388, b'\xcb'), (0x53cf, b'\xcb'), (0x10a80, b'\xc3'),
                       (0x6d53, b'\xc3'), (0x5461, b'\xb8\xff\xff\xc3'), (0xb5df, b'\xf8\xc3')]:
            c.mem_write(pc, op)
        for pc in (0x5388, 0x53cf, 0x3bf8, 0x4d79, 0x7c10, 0x10a80):
            c.hook_add(UC_HOOK_CODE, self.event, begin=pc, end=pc)
        c.reg_write(UC_X86_REG_CS, CODE >> 4)
        c.reg_write(UC_X86_REG_SS, 0x8000)
        self.origin = ds

    def event(self, c, pc, size, data):
        sp = c.reg_read(UC_X86_REG_SP)
        ret = word(c.mem_read(0x80000 + sp, 2)) + CODE
        self.events.append((pc, ret, c.reg_read(UC_X86_REG_DI), c.reg_read(UC_X86_REG_AX)))
        if pc == 0x10a80:
            # Effects are outside the AI harness and cannot advance here.
            # Release the slot as soon as the constructor is reached.
            from unicorn.x86_const import UC_X86_REG_SI
            self.write(c.reg_read(UC_X86_REG_SI) + 15, 0x4000)

    def write(self, offset, value):
        self.cpu.mem_write(DATA + offset, struct.pack('<H', value & 0xffff))

    def read(self, offset):
        return word(self.cpu.mem_read(DATA + offset, 2))

    def run(self, pc, *args):
        c = self.cpu
        c.reg_write(UC_X86_REG_DS, DATA >> 4)
        c.reg_write(UC_X86_REG_ES, DATA >> 4)
        c.reg_write(UC_X86_REG_SP, 0xfffc)
        c.reg_write(UC_X86_REG_EFLAGS, 2)
        c.mem_write(0x8fffc, struct.pack('<H', 0xdead))
        for reg, value in zip((UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_CX, UC_X86_REG_DX), args):
            c.reg_write(reg, value)
        if pc == 0x2afa:
            c.reg_write(UC_X86_REG_DS, MAP >> 4)
            c.reg_write(UC_X86_REG_FS, FLOR >> 4)
            c.reg_write(UC_X86_REG_DI, args[0])
        try:
            c.emu_start(pc, CODE + 0xdead, count=3000000)
        except Exception:
            print('execution at', hex(c.reg_read(UC_X86_REG_CS)*16 + c.reg_read(UC_X86_REG_IP)),
                  'previous events', self.events[-3:])
            raise
        assert c.reg_read(UC_X86_REG_IP) == 0xdead, hex(c.reg_read(UC_X86_REG_IP) + CODE)
        return bool(c.reg_read(UC_X86_REG_EFLAGS) & 1)

    def advance(self, x, y, angle, z=60):
        self.events.clear()
        # 25D7h uses the cell written by the previous D613h. The contact
        # test sees the new pivot through 81E2h in the very same cycle.
        self.run(0x2944)
        for address, value in [(0x81e2,x),(0x81e4,z),(0x81e6,y),(0x81ec,angle),
                               (0x8ab6,x>>7),(0x8ab8,y>>7)]:
            self.write(address, value)
        self.run(0x26ef)

    def actor(self, i):
        return RECORD.unpack(self.cpu.mem_read(DATA + FIRST + i*28, 28))


def verify(tag):
    dos = DOS(tag)
    matches = total = 0
    first = {}
    count = dos.read(0x1012)
    assert count == 100, 'Incomplete elevator transition in this capture'
    for cycle, row in enumerate(dos.rows[1:], 1):
        previous = dos.rows[cycle-1]
        # The input to 28B5h is the current pivot, before the next B609h.
        pose = previous if int(tag[0]) >= 4 else row
        x, z, y, _, _, angle = struct.unpack_from('<6H', pose, 2800)
        if tag=='5audit' and cycle==43:
            dos.write(0x1014,0)
            dos.write(0x1018,0)
            dos.write(0x8970,0)
            dos.run(0x4f71)
        dos.advance(x,y,angle,z)
        n = dos.read(0x4f88) // 2
        if n != word(row,2812)//2:
            first.setdefault('rng', (cycle, word(row,2812)//2, n, dos.events))
        if dos.read(0xf7a) != word(row,2829):
            first.setdefault('health',(cycle,word(row,2829),dos.read(0xf7a)))
        for i in range(count):
            observed = RECORD.unpack_from(row, i*28)
            actual = dos.actor(i)
            if not ((observed[10] | actual[10]) & 16):
                continue
            total += 1
            if observed != actual:
                first.setdefault(i, (cycle, observed, actual))
            else:
                matches += 1
        if word(row,2829) > 32767 or word(row,2829)==0:
            break
    print(tag, cycle, matches, total, list(first.items())[:5], flush=True)
    assert not first, 'DOSBox-X to procedure replay mismatch'


if __name__ == '__main__':
    for tag in sys.argv[1:]:
        verify(tag)
