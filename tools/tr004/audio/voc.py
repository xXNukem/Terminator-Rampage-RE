"""Cross-check the digital entry points and resource reachability of the supplied DOS build.

Inputs are a disposable data copy and the local GAME.RAW snapshot described in
docs/reverse-engineering/sequences.md. No game code or waveform is written.
"""

import argparse
import re
import struct
from pathlib import Path


DS = 0x16D70
UNLISTED = {"BORGEXP", "CRANE2", "HKDIVE", "RENTRY", "STEAM1", "STEAM2"}
PRELOADED = {20: "NODESHOT", 21: "NODEFALL", 22: "NODEX"}


def check(condition, what):
    if not condition:
        raise ValueError(f"Different DOS build or unexpected {what}")


def archive(root):
    data = (root / "GLOBAL.BSA").read_bytes()
    directory = len(data) - 18 * struct.unpack_from("<H", data)[0]
    offset = 2
    entries = {}
    for raw, size in struct.iter_unpack("<14sI", data[directory:]):
        name = raw.partition(b"\0")[0].decode("ascii").upper()
        check(name not in entries and offset + size <= directory, "directory entry")
        entries[name] = data[offset : offset + size]
        offset += size
    check(offset == directory and len(entries) == 1119, "BSA length")
    return entries


def sources(files):
    declared, scenery, missing = {}, set(), []
    for floor in range(1, 33):
        data = files[f"LEVEL{floor}.INF"]
        pattern = (0xEA, 0x7B, 0x4E, 0xBD, 0x19, 0xC9, 0x38, 0x99)
        text = bytes(x ^ ((i + pattern[i % 8]) & 255) for i, x in enumerate(data))
        text = re.sub(r"#[^\r\n]*", "", text.decode("cp437").upper())
        rows = re.findall(r"([A-Z0-9_]+)\.VOC\s+(\d+)", text)
        for slot, (name, index) in enumerate(rows):
            key = int(index)
            check(declared.setdefault(key, name) == name, f"alias at {floor}/{key}")
            if key in PRELOADED:
                check((floor, slot, name) == (32, key - 15, PRELOADED[key]), f"node {key}")
        indices = {int(i) for _, i in rows}
        for line in text.splitlines():
            match = re.search(r"\bS:\s*(\d+)", line)
            if match:
                key = int(match.group(1))
                check(key not in PRELOADED, f"node trigger at {floor}")
                if re.search(r"\bH:\s*[1-9]", line):
                    scenery.add(key)
                    if key not in indices:
                        missing.append((floor, key))
    check(scenery == {28, 29}, "destructible sound")
    check(missing == [(n, 28) for n in range(13, 17)], "missing slot")
    check(set(declared) == set(range(48)) - {24}, "level sound IDs")
    return declared, scenery


def callers(code):
    for call, addresses in {
        0xD4C: [0x2472, 0x542E],  # select VOC
        0xD52: [0x245F, 0x54EB],  # format VOC
        0xD5E: [0x247E, 0x544A],  # start VOC
        0xD76: [0x5B61, 0x5D4F],  # volume
        0xD82: [0x543E],          # pan
    }.items():
        instruction = struct.pack("<BHH", 0x9A, call, 0x18C6)
        found = [i for i in range(len(code)) if code.startswith(instruction, i)]
        check(found == addresses, f"AIL callers {call:04X}")
    # CS-relative push cs / call near pairs. Other event sources dispatch via [SI].
    for target, addresses in {
        0x5497: [0x2270, 0x2364, 0x23E6],
        0x5388: [0x2BCE, 0x2E25, 0x3C10],
        0x53CF: [0x1628, 0x16E0, 0x1FB7, 0x222E, 0x275F, 0x282B, 0x38A1,
                 0x3AC6, 0x3DCE, 0x3DDE, 0x50D4, 0x5129, 0x513C],
    }.items():
        found = [i for i in range(1, len(code) - 2) if code[i-1:i+1] == b"\x0e\xe8"
                 and i + 3 + struct.unpack_from("<h", code, i + 1)[0] == target]
        check(found == addresses, f"direct callers {target:04X}")
    load = struct.pack("<BH", 0xBE, 0x8B58)
    sites = [i + 3 for i in range(len(code)) if code.startswith(load, i)]
    check(sites == [0xDADB, 0xDB13, 0xE0D5, 0x103F3, 0x10A3C], "positioned calls")


def verify(root, snapshot):
    files = archive(root)
    raw = snapshot.read_bytes()[:DS + 65536]
    check(len(raw) == DS + 65536, "snapshot size")
    callers(raw[:DS])
    check(b"TRIG" not in (root / "GAME.MIF").read_bytes(), "MIF sound triggers")
    declared, consumed = sources(files)
    # Fixed sources in 16E0, 1FB7, 38A1, 3AC6, 3DCE, 3DDE, 5124 and 513C.
    consumed.update([9, 30, 23, 27, 26, 25, 40, 39])
    door = [raw[i + 4] for i in range(0x1B84, 0x1BCA, 5)]
    check(door == [31, 32, 33, 34, 255, 36, 37, 38, 35] + [255] * 5, "door table")
    consumed.update(set(door) - {255})
    weapons = [struct.unpack_from("<BH", raw, DS + 0x3420 + i * 0x55 + 0x52) for i in range(8)]
    check([index for flags, index in weapons if flags & 1] == [1, 2, 3, 4, 7], "retrigger")
    consumed.update(index for flags, index in weapons)
    for i in range(7):
        row = struct.unpack_from("<4h", raw, DS + 0x2E3B + i * 0x2D + 0x25)
        print("actor", i, row)
        consumed.update(set(row) - {-1})
    check(set(declared) - consumed == set(PRELOADED), "preloaded-only slots")
    movie = {"VTECDONE"}
    for start, count in [(0x92F, 10), (0xA0E, 17), (0xB75, 4)]:
        names = raw[DS + start:].partition(b"\0\0")[0].split(b"\0")
        check(len(names) == count, "film list length")
        movie.update(n.decode("ascii").upper().split(".")[0] for n in names)
    check(raw[DS + 0xADD:].upper().startswith(b"VTECDONE.VOC\0"), "assembly cue")
    vocab = {name[:-4] for name in files if name.endswith(".VOC")}
    check(len(vocab) == 77 and vocab - movie - set(declared.values()) == UNLISTED, "unlisted VOCs")
    check(all(name.encode() not in raw.upper() for name in UNLISTED), "embedded name")
    check(all(files["BORGEXP.VOC"] == files[n + ".VOC"] for n in ("BORGX", "SKIMX", "TERMX")),
          "BORGEXP duplicates")
    routed = movie | {declared[key] for key in consumed}
    check(len(routed) == 68, "number of event-linked VOCs")
    print("routed", len(routed), "preload only", PRELOADED, "unlisted", sorted(UNLISTED))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("copy", type=Path)
    parser.add_argument("snapshot", type=Path)
    args = parser.parse_args()
    verify(args.copy, args.snapshot)
