"""Exercise both MAP1 visits of DCAAh in the captured guest image, stopping before projection."""
from pathlib import Path
import sys
import struct
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_DI

root = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(root / "tools/tr006/table"))
from dos import DOS, DATA, CODE, DS, ES, SP


def check():
    dos = DOS()
    cpu = dos.cpu
    observed = []

    def boundary(machine, address, size, context):
        observed.append(address)
        machine.emu_stop()

    for address in (0xdd08, 0xdd90):
        cpu.hook_add(UC_HOOK_CODE, boundary, begin=address, end=address)
    segment = 0x6000
    cell = 0x0308
    flat = 7
    dos.write(0x9618, segment)
    dos.write(0x81a0, 0)
    cpu.mem_write(16 * segment + cell, struct.pack('<H', 0x8000 | flat))
    for value in range(256):
        cpu.mem_write(DATA + 0x8bb0 + 5 * flat, bytes([value]))
        for late in (False, True):
            dos.write(0x81aa, 32 if late else 0)
            for reg, data in ((DS, DATA >> 4), (ES, segment), (UC_X86_REG_DI, cell), (SP, 0xfffc)):
                cpu.reg_write(reg, data)
            before = len(observed)
            cpu.emu_start(0xdcaa, CODE + 0xdead, count=64)
            assert len(observed) == before + 1
            assert (observed[-1] == 0xdd08) == (late != (0 < value < 128)), (value, late)
    print('MAP1 pass decisions', len(observed), 'selected', observed.count(0xdd08))


if __name__ == '__main__':
    check()
