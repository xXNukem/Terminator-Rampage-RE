"""Audit the AIL IRQ8 traces from rtc.s and the first pass of INTRO.XFM."""

import argparse
import statistics
import struct
from collections import Counter
from pathlib import Path


PIT_COUNTS_PER_US = 2 * 1193182 / 1_000_000  # channel 0, mode 3
RTC_US = 1_000_000 / 256


def load(directory):
    records = {}
    for file in sorted(directory.glob("IRQ?.BIN")):
        data = file.read_bytes()
        if (struct.unpack_from("<I", data, 0xDA)[0] != 8333 or
                struct.unpack_from("<I", data, 0x11E)[0] != 3906):
            raise ValueError(f"{file}: unexpected AIL timer fields")
        for index, _, delta, elapsed, phase, _ in struct.iter_unpack("<6H", data[324:]):
            if index in records:
                raise ValueError(f"{file}: repeated IRQ index")
            records[index] = (delta / PIT_COUNTS_PER_US, elapsed / PIT_COUNTS_PER_US, phase)
    return records


def audit(directory, score):
    data = load(directory)
    phases = {(phase - i * 3906) % 8333 for i, (_, _, phase) in data.items()}
    if len(phases) != 1:
        raise ValueError("Missing or incompatible AIL phases")
    initial = phases.pop()
    with score.open() as stream:
        counts = Counter(int(line.split()[0]) for line in stream)
    # Anchor via the first dense chord, then compare every burst independently.
    def period(i):
        return (i * 3906 + initial) // 8333

    first = min(i for i, (_, elapsed, _) in data.items() if i > 2300 and elapsed > 7800)
    anchor = period(first) - min(i for i, n in counts.items() if n >= 104)
    measured = {}
    spans = Counter()
    ratios = []
    for i, (_, elapsed, _) in sorted(data.items()):
        tick = period(i) - anchor
        if elapsed < 5000 or tick < 0:
            continue
        if counts[tick] >= 78:
            measured[tick] = elapsed
            ratios.append(elapsed / counts[tick])
        if elapsed > 2 * RTC_US and i + 1 in data and i + 2 in data:
            spans[round((data[i + 1][0] + data[i + 2][0]) / RTC_US)] += 1
    if set(measured) != {i for i, n in counts.items() if n >= 78}:
        raise ValueError("Missing dense services")
    print("logged IRQs", len(data), "phase", initial, "XMIDI origin", anchor)
    print("dense bursts", len(ratios), "us/write min median max",
          *(round(x, 3) for x in (min(ratios), statistics.median(ratios), max(ratios))))
    long = {t for t, d in measured.items() if d > 2 * RTC_US}
    predicted = {t for t, n in counts.items() if n * 77 > 2 * RTC_US}
    print("above 2 RTC periods", len(long), "predicted", len(predicted),
          "differences", sorted(predicted ^ long))
    print("RTC periods in two subsequent IRQ intervals, where captured", dict(spans))
    for tick in sorted(measured)[:4]:
        print("tick", tick, "writes", counts[tick], "duration us", round(measured[tick], 2))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("score", type=Path)
    args = parser.parse_args()
    audit(args.directory, args.score)
