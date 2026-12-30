"""Exercise the unpacked DOS difficulty operations, random source and corner contact.

Requires the private memory image from TR-001 and Unicorn 2.x.
"""
from pathlib import Path
import struct
from unicorn import Uc, UC_ARCH_X86, UC_MODE_16
from unicorn.x86_const import (UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_CS, UC_X86_REG_CX, UC_X86_REG_DS,
                              UC_X86_REG_DI, UC_X86_REG_DX, UC_X86_REG_EAX, UC_X86_REG_IP, UC_X86_REG_SI,
                              UC_X86_REG_SP, UC_X86_REG_SS)

IMAGE = Path('research/run1/GAME.RAW').read_bytes()
DATA = 0x16d70
SELECTOR = DATA + 0x3a6c
POINTS = [struct.unpack_from('<H', IMAGE, DATA + 0x2e3b + 45 * family + 29)[0] for family in range(7)]
OPERATIONS = {
    0x1c5f: range(1, 6), 0x1c92: range(10, 31), 0x1cc2: range(4),
    0x1cf3: range(2), 0x1d24: range(2), 0x1d6e: (5, 10, 25), 0x1dd8: (5, 10, 25),
    0x273d: POINTS, 0x3a15: range(5, 161, 5),
}


def machine():
    cpu = Uc(UC_ARCH_X86, UC_MODE_16)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0, IMAGE)
    cpu.reg_write(UC_X86_REG_DS, DATA >> 4)
    cpu.reg_write(UC_X86_REG_SS, 0x8000)
    return cpu


def difficulty():
    expected = [0x5971, 0x5977, 0x597d]
    for pc in OPERATIONS:
        expected += [pc + 2, pc + (12 if pc == 0x273d else 11)]
    observed = [a for a in range(0xe70, DATA) if IMAGE[a:a+2] == b'\x6c\x3a']
    assert observed == sorted(expected)
    print('Direct references', ' '.join(f'{a:X}' for a in observed))
    cpu = machine()
    tests = limits = 0
    for pc, values in OPERATIONS.items():
        wide = pc == 0x273d
        end = pc + (20 if wide else 18)
        reg = UC_X86_REG_EAX if wide else (UC_X86_REG_CX if pc == 0x3a15 else UC_X86_REG_AX)
        high = 1 << (31 if wide else 15)
        assert max(values) < high
        for selector in (1, 0, 3, 2):
            cpu.mem_write(SELECTOR, bytes([selector]))
            for value in [*values, high - 1, high, 2 * high - 1]:
                cpu.reg_write(reg, value)
                cpu.emu_start(pc, end, count=10)
                result = cpu.reg_read(reg)
                wanted = value if not selector else value >> 1 if selector == 2 else value % high
                assert result == wanted, (pc, selector, value, result, wanted)
                if value in values and selector != 2:
                    tests += 1
                else:
                    limits += 1
    print('Reachable checks', tests, 'boundary/unused-selector controls', limits)


def queue():
    cpu = machine()
    seed = 0x1669d7
    expected = []
    state = seed
    for _ in range(1280):
        state = (state * 0x006d002d) & 0xffffffff
        expected.append(state >> 16)
    cpu.mem_write(DATA + 0x4f88, struct.pack('<4HI', 0, 0x7000, 512, 512,
                                           pow(0x006d002d, 512, 1 << 32) * seed % (1 << 32)))
    cpu.mem_write(0x70000, struct.pack('<512H', *expected[:512]))
    actual = []
    for _ in range(1024):
        cpu.reg_write(UC_X86_REG_SP, 0xfffc)
        cpu.mem_write(0x8fffc, b'\x00\x90')
        cpu.emu_start(0x7c10, 0x9000, count=20000)
        actual.append(cpu.reg_read(UC_X86_REG_AX))
    assert actual == expected[:511] + [expected[767]] + expected[512:768] + expected[256:511] + [expected[1023]]
    print('DOS random words', len(actual), 'first difference from a linear stream',
          1 + next(i for i, (x, y) in enumerate(zip(actual, expected)) if x != y))


def recover():
    cpu = machine()
    actor = 0x101e
    cpu.reg_write(UC_X86_REG_DI, actor)
    total = 0
    for kind in range(2, 7):
        table = DATA + 0x2e3b + kind * 45
        maximum, lethal = struct.unpack_from('<h4xh', IMAGE, table + 21)
        period = IMAGE[table + 35]
        for hp in range(lethal, maximum + 1):
            record = bytearray(28)
            struct.pack_into('<h', record, 10, hp)
            flags = 0x1014 if hp < 0 else 0x14
            struct.pack_into('<H4B', record, 20, flags, 20, 1, 0, kind)
            cpu.mem_write(DATA + actor, bytes(record))
            cpu.reg_write(UC_X86_REG_SP, 0xfffc)
            cpu.mem_write(0x8fffc, struct.pack('<H', 0x9000))
            cpu.emu_start(0x3763, 0x9000, count=100)
            result = cpu.mem_read(DATA + actor, 28)
            updated = struct.unpack_from('<h', result, 10)[0]
            assert updated == (hp + 2 if hp < maximum else maximum), (kind, hp)
            expected = 0x2014 if hp in (-2, -1) else flags
            assert struct.unpack_from('<H2B', result, 20) == (expected, 19, period), (kind, hp)
            total += 1
    print('DOS recovery HP values', total)


def corner():
    cpu = machine()
    masks = {
        0xa1b2: lambda x, y: True,
        0xa2b2: lambda x, y: abs(2*x-15) + abs(2*y-15) <= 8,
        0xa3b2: lambda x, y: abs(x-y) <= 3,
        0xa4b2: lambda x, y: abs(x+y-15) <= 3,
    }
    for offset, occupied in masks.items():
        for i in range(256):
            assert bool(IMAGE[DATA + offset + i]) == occupied(i % 16, i // 16), (offset, i)
    print('DOS cell masks 4 x 256')
    # 1092Ch loads the DOS relocation of DS into ES for masked stores.
    segment = struct.unpack_from('<H', IMAGE, 0x1092d)[0]
    base = segment << 4
    cpu.mem_write(base, bytes(cpu.mem_read(DATA, 65536)))
    cpu.reg_write(UC_X86_REG_DS, segment)
    cpu.mem_write(base + 0x9618, struct.pack('<H', 0x7000))
    cpu.mem_write(base + 0xa1b1, bytes([1]))
    cpu.mem_write(base + 0x81aa, bytes(2))
    cpu.mem_write(base + 0x81e4, struct.pack('<H', 60))
    cpu.mem_write(0x70000 + (46 + 17 * 128) * 2, bytes([0x13, 0x13]))

    def invoke(pc, values):
        cpu.reg_write(UC_X86_REG_CS, (pc >> 16) << 12)
        cpu.reg_write(UC_X86_REG_SP, 0xfffc)
        cpu.mem_write(0x8fffc, struct.pack('<H', 0x9000))
        registers = (UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_CX, UC_X86_REG_DX)
        for reg, value in zip(registers, values):
            cpu.reg_write(reg, value)
        cpu.emu_start(pc, (pc & 0x10000) + 0x9000, count=20000)
        assert cpu.reg_read(UC_X86_REG_IP) == 0x9000
        return tuple(cpu.reg_read(reg) for reg in (UC_X86_REG_AX, UC_X86_REG_BX, UC_X86_REG_SI))

    for x in range(6025, 6041, 3):
        step = invoke(0x10138, (x+3, 2169, x, 2150))
        assert step == (x+3, 2150 if x < 6037 else 2169, int(x < 6037)), (x, step)
    for i in range(32):
        for j in range(32):
            x, y = 47*128 + i, 17*128 - 1 - j
            _, _, index = invoke(0x10138, (x, y, x, y))
            assert index == (3 if i < 24 and j < 24 else 0), (i, j, index)
    assert invoke(0x4ac0, (6221, 2614, 6208, 2894))[0] == 509
    assert invoke(0x4ac0, (6208, 2624, 6208, 2894))[0] == 0
    print('DOS corner offsets 1024, X-only steps 4, unrestricted steps 2, headings 509/0')


if __name__ == '__main__':
    difficulty()
    queue()
    recover()
    corner()
