"""Audit the first pass of a DOSBox-X OPL2 recording against YM3812 traces.

Usage: compare.py game.dro previous.frames current.frames score.ticks [--csv file]
Text traces are decimal triples (PCM frame or XMIDI tick, register, value).
All times in the CSV are relative to the first rising key-on, in milliseconds.
Only timings are exported. No pitch, volume or instrument data is saved.
"""

import argparse
import csv
import math
import statistics
import struct
from pathlib import Path


def dro(file):
    raw = file.read_bytes()
    if raw[:12] != b"DBRAWOPL\x02\0\0\0" or raw[21:23] != bytes(2):
        raise ValueError(f"{file}: expected uncompressed interleaved DRO v2")
    short, long, count = raw[23:26]
    table = raw[26 : 26 + count]
    data = raw[26 + count :]
    if len(data) != 2 * struct.unpack_from("<I", raw, 12)[0]:
        raise ValueError(f"{file}: truncated capture")
    elapsed = 0
    for cmd, value in struct.iter_unpack("BB", data):
        if cmd == short:
            elapsed += value + 1
        elif cmd == long:
            elapsed += (value + 1) << 8
        else:
            if cmd >= len(table):
                raise ValueError(f"{file}: expected single OPL2 bank")
            yield elapsed, table[cmd], value


def trace(file):
    with file.open() as stream:
        for line in stream:
            yield tuple(map(int, line.split()))


def attacks(commands):
    regs = bytearray(256)
    for time, register, value in commands:
        old = regs[register]
        regs[register] = value
        if not (0xB0 <= register <= 0xB8 and value & 32 and not old & 32):
            continue
        slot = register - 0xB0
        offset = 8 * (slot // 3) + slot % 3
        state = [slot, value & 31, regs[0xA0 + slot]]
        for op in (0x20, 0x40, 0x60, 0x80, 0xE0):
            state.extend([regs[op + offset], regs[op + offset + 3]])
        yield time, bytes(state + [regs[0xC0 + slot]])


def relative(samples, rate, reference):
    if len(samples) != len(reference):
        raise ValueError(f"captured {len(samples)} of {len(reference)} attacks")
    for number, (sample, expected) in enumerate(zip(samples, reference), 1):
        if sample[1] != expected[1]:
            raise ValueError(f"key-on mismatch at attack {number}")
        yield (sample[0] - samples[0][0]) * 1000 / rate


def report(label, times, errors):
    avg = statistics.mean(times)
    slope = sum((x - avg) * y for x, y in zip(times, errors)) / sum((x - avg) ** 2 for x in times)
    absolute = sorted(map(abs, errors))
    p95 = absolute[math.ceil(0.95 * len(errors)) - 1]
    results = (errors[0], errors[-1], absolute[-1], statistics.mean(absolute), p95, 60000 * slope)
    print(label, *(f"{value:.3f}" for value in results))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dro", "previous", "current", "score"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--skip", type=int, default=102, help="attacks before the score, default LOGO")
    parser.add_argument("--csv", type=Path)
    args = parser.parse_args()
    score = list(attacks(trace(args.score)))
    n = len(score)
    captured = list(attacks(dro(args.dro)))
    dos = captured[args.skip : args.skip + n]
    times = list(relative(dos, 1000, score))
    print(args.dro, n, "attacks, onset since LOGO (ms)", dos[0][0] - captured[0][0])
    print("clock initial final max_abs MAE P95_abs drift_per_min")
    columns = {"DOS_ms": times}
    for clock, file, rate in [("nominal", args.score, 120), ("TR003", args.previous, 49716),
                              ("TR004", args.current, 49716)]:
        measured = list(attacks(trace(file)))[:n]
        native = list(relative(measured, rate, score))
        errors = [d - p for d, p in zip(times, native)]
        report(clock, times, errors)
        columns[clock + "_ms"] = native
        columns["DOS_minus_" + clock + "_ms"] = errors
    if args.csv:
        with args.csv.open("w", newline="") as stream:
            writer = csv.writer(stream, lineterminator="\n")
            writer.writerow(["attack"] + list(columns))
            for i, row in enumerate(zip(*columns.values()), 1):
                writer.writerow([i] + [f"{value:.3f}" for value in row])


if __name__ == "__main__":
    main()
