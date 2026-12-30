"""Compare synchronized VGA captures with replay.cpp. No reference pixels are distributed."""
import csv
from pathlib import Path
import numpy as np
import sys

lab = Path("research/tr005/hud")


def capture(tag, n):
    raw = np.fromfile(lab/tag/"dos"/("SHOT%02d.RAW" % n), np.uint8)
    indices = raw[:64000].reshape(200, 320)
    palette = ((raw[64000:64768].reshape(256, 3).astype(int)*255+31)//63).astype('B')
    return indices, palette


def native(tag, n, version="native5"):
    return np.fromfile(lab/version/tag/("%02d.rgb" % n), np.uint8).reshape((200, 320, 3))


def menu(tag, n):
    return tag in ("menu", "load", "delete", "score", "entry", "options", "death", "win") or tag.startswith("vtec") or (
        tag in ("tab", "esc") and n >= 36)


def fnv(rgb, skip):
    words = rgb
    if skip:
        keep = np.ones(words.shape[:2], dtype=bool)
        keep[99:110, 159:168] = False
        words = words[keep]
    h = 2166136261
    for v in words.flatten().tolist():
        h = ((h ^ v)*16777619) & 0xFFFFFFFF
    return "0x%08xu" % h


def action():
    # The ISR can interrupt a draw before the page is published. Sample
    # one stable VGA page per distinct frame, in BIOS counter order.
    return [
        *zip((2,4,6,8,10), ("up0-"+str(i) for i in range(5))),
        (12, "idle0"),
        *zip((25,27,29,31,34), ("lower"+str(i) for i in range(5))),
        *zip((36,38,40,42,44), ("up4-"+str(i) for i in range(5))),
        (46, "idle4"),
        *zip((57,59,61,63,65), ("shot"+str(i) for i in range(5))),
        *zip((67,69,72,74,76), ("reload"+str(i) for i in range(5))),
        (78, "rest4"),
    ]


def compare(tag, shot, pointer=False, version="native5", samples=None):
    idx, pal = capture(tag, shot)
    file = "SETUP.MNU" if menu(tag, shot) else "BITENG"
    npal = np.fromfile(lab/"native5"/"art"/(file+".pal"), np.uint8).reshape(256, 4)[:, 1:][:, ::-1]
    if tag == "cycle":
        result = np.fromfile(lab/version/tag/(dict(action())[shot]+".rgb"),np.uint8).reshape((200,320,3))
    else:
        result = native(tag, shot, version)
    visible = (result != [1, 2, 3]).any(axis=2)
    if pointer:
        # Derive the stationary DOS pointer solely from its indexed colours
        # over SETUP.MNU. Vortex uses the platform pointer outside this layer.
        stamp = capture("tab", 45)[0][99:110, 159:168]
        mask = (stamp == 15) | (stamp == 8)
        with (lab/tag/"state.csv").open() as f:
            row = next(r for r in csv.DictReader(f) if r["shot"] == str(shot))
        left, top = int(row["mouseX"]) - 1, int(row["mouseY"]) - 1
        rect = np.s_[top:top+11, left:left+9]
        assert mask.sum() == 65
        # The sound slider reaches y=192, clipping two pointer rows.
        mask, stamp = mask[:200-top], stamp[:200-top]
        assert np.array_equal(stamp[mask], idx[rect][mask]), (tag, shot)
        visible[rect][mask] = False
    diff = visible & (pal[idx] != result).any(axis=2)
    if samples is not None:
        # Compare only the shared UI layer. Mark the untested background
        # in slate on both images and in the absolute difference.
        original = pal[idx]
        delta = np.abs(original.astype(int) - result).astype(np.uint8)
        panels = np.hstack((original, result, delta))
        panels[~np.tile(visible, (1, 3))] = (32, 43, 58)
        samples.append((f"{tag} / {shot}   {visible.sum()} px", panels))
    return int(visible.sum()), int(diff.sum()), int((npal != pal).sum()), fnv(result, pointer)


def cases():
    yield "entry", (5, 22), False
    yield "options", (15, 22, 30, 37, 44, 52, 60, 67, 76, 82), True
    yield "death", (65, 99), True
    yield "win", (62, 99), True
    for tag in ("tab", "esc"):
        yield tag, (45,), True
    yield "menu", (21, 76), True
    yield "menu", (30, 44), False
    yield "load", (58,), True
    yield "delete", (51,), True
    yield "score", (23,), True
    for tag in ("vtec0", "vtec5461", "vtec16383"):
        yield tag, (18,), True
        yield tag, (23,), False
    yield "arms0", (14, 22, 34, 42, 54, 62, 74, 82), False
    yield "arms4", (14, 22, 34, 42, 54, 63, 74, 82), False
    yield "counter", range(11, 66, 6), False
    yield "cycle", dict(action()), False
    yield "target", range(40, 65), False
    yield "pickups", range(23, 87, 6), False
    yield "modes", (14, 18, 23, 35, 40, 44, 48, 54, 61, 65, 68, 71, 75, 78, 82, 85), False


def sheets(samples):
    from PIL import Image, ImageDraw
    out = Path("captures/tr005/hud")
    out.mkdir(parents=True, exist_ok=True)
    for offset in range(0, len(samples), 6):
        group = samples[offset:offset+6]
        page = Image.new("RGB", (960, 222 * len(group)), (12, 17, 26))
        draw = ImageDraw.Draw(page)
        for i, (name, panels) in enumerate(group):
            page.paste(Image.fromarray(panels), (0, i*222 + 22))
            for j, text in enumerate(("DOS    " + name, "TR-005", "Diferencia absoluta")):
                draw.text((j*320 + 6, i*222 + 4), text, fill=(225, 232, 241))
        page.save(out / f"hud-{offset//6+1:02d}.png")


if __name__ == "__main__":
    writer = csv.writer(sys.stdout)
    writer.writerow(["probe", "shot", "pixels", "different", "dacChannelsDifferent", "rgbHash"])
    errors = 0
    samples = [] if "--sheets" in sys.argv else None
    for tag, indices, pointer in cases():
        for number in indices:
            values = compare(tag, number, pointer, samples=samples)
            writer.writerow([tag, number, *values])
            errors += values[1] + values[2]
    if samples:
        sheets(samples)
    sys.exit(1 if errors else 0)
