"""Private 16-bit binary checks, input dispatcher and all film call sites."""
from pathlib import Path
from struct import pack, unpack_from
from unicorn import Uc, UC_ARCH_X86, UC_MODE_16, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_AX, UC_X86_REG_IP

base = 0xe70
ds = 0x16d70
raw = Path("research/run1/GAME.RAW").read_bytes()


def keyboard():
    cpu = Uc(UC_ARCH_X86, UC_MODE_16)
    cpu.mem_map(0, 0x100000)
    cpu.mem_write(0, raw)

    def stop(instance, address, size, data):
        if not 0x1435 <= address < 0x1497:
            instance.emu_stop()

    cpu.hook_add(UC_HOOK_CODE, stop)
    dispatch = {}
    for value in range(256):
        cpu.reg_write(UC_X86_REG_AX, value)
        cpu.emu_start(0x1435, 0x10000, count=64)
        dispatch[value] = cpu.reg_read(UC_X86_REG_IP)
    assert dispatch[0x64] == dispatch[0x44] == 0x1497
    reserved = {code for code, pc in dispatch.items() if pc != 0x1497}
    assert reserved == {0, 0x1b, 9, *b"atm v=-p", *range(0x83,0x8b)}
    print("Default", 256 - len(reserved), "including d and D. Other paths",
          [(hex(v), hex(dispatch[v])) for v in sorted(reserved)])


def movies():
    def refs(dest):
        result = []
        for i in range(base,ds):
            if raw[i] in (0xe8,0xe9) and (i+3+unpack_from("<H",raw,i+1)[0])%65536 == dest:
                result.append(i)
        assert not raw[:ds+65536].count(pack("<HH", dest-base, base >> 4))
        return result

    # These are both the near entries and the actual RETF veneers.
    assert refs(0x72b6) == refs(0x6da8) == []
    assert refs(0x72ba) == [0x2206,0x72b6] and refs(0x6dac) == [0x6da8,0x72d8]
    sites = refs(0x21e4)
    found = set()
    for call in sites:
        # MOV SI,name followed by MOV AX,cues or XOR AX,AX.
        start = call - (5 if raw[call-2:call] == bytes.fromhex("33c0") else 6)
        assert raw[start] == 0xbe and (start == call-5 or raw[call-3] == 0xb8)
        address = ds+unpack_from("<H",raw,start+1)[0]
        name = raw[address:raw.index(b"\0",address)].decode().upper()
        found.add(name)
        print(hex(call), hex(address-ds), name)
    films = {p.name.upper() for p in Path("research/tr004/original").glob("*") if p.suffix.upper()==".FLC"}
    assert len(sites)==len(found)==21 and len(films)==27
    assert films-found == {s+".FLC" for s in ("AWAY","BOMB","PAN_DOWN","RENTRY","SKYNET","TIMEDIS")}
    print("No call site", sorted(films-found))


if __name__ == "__main__":
    keyboard()
    movies()
