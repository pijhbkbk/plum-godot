# SPDX-License-Identifier: MIT
"""Validate a tile probe and measure the interval following each readback."""

from __future__ import annotations

import argparse
import json
import struct
import sys
import zlib
from hashlib import sha256
from pathlib import Path
from statistics import median

ORIGINAL = (60, 63, 64, 65, 120, 180, 239)
MOVED = tuple(i - 17 for i in ORIGINAL)
SCHEDULE = {
    "D0": (0, *ORIGINAL, 240),
    "D1": (0, *MOVED, 240),
    "D2": (0, *ORIGINAL, 240),
    "D3": (240,),
}
STAGES = ("get", "save", "data", "equal", "scan", "hash")
WIDTH, HEIGHT = 1280, 800


def require(ok, message):
    if not ok:
        raise ValueError(message)


def integer(value):
    require(type(value) is int and 0 <= value < 2**63, "invalid nonnegative integer")
    return value


def unique(pairs):
    result = {}
    for name, value in pairs:
        require(name not in result, "duplicate field")
        result[name] = value
    return result


def bright(frame, col, row):
    phase = frame % 240
    if row == 2 and col < 8:
        return bool((phase >> col) & 1)
    shift = phase if row % 6 == 3 else 0
    return (13 * col + 17 * row + shift) % 23 < 9


def changed(frame):
    # Ignore the first 50 rows. Opaque alpha is constant in both formats.
    count = 0
    for row in range(20):
        height = min(40, max(0, 40 * (row + 1) - 50))
        for col in range(32):
            if bright(0, col, row) != bright(frame, col, row):
                count += 3 * 40 * height
    return count


def filtered(row, previous, size, method):
    """Predict a scanline after filtering, so pixels can be checked without Pillow."""
    require(0 <= method <= 4, "invalid PNG row filter")
    if method == 0:
        return row
    result = bytearray(len(row))
    for i, value in enumerate(row):
        a = row[i - size] if i >= size else 0
        b = previous[i]
        c = previous[i - size] if i >= size else 0
        if method == 1:
            prediction = a
        elif method == 2:
            prediction = b
        elif method == 3:
            prediction = (a + b) // 2
        else:
            p = a + b - c
            prediction = min((a, b, c), key=lambda v: abs(p - v))
        result[i] = (value - prediction) & 255
    return bytes(result)


def check_png(data, frame, channels):
    require(data.startswith(b"\x89PNG\r\n\x1a\n"), "invalid PNG signature")
    cursor = 8
    stream = bytearray()
    finished = False
    while cursor < len(data):
        size, tag = struct.unpack_from(">I4s", data, cursor)
        stop = cursor + size + 12
        require(stop <= len(data), "partial PNG chunk")
        payload = data[cursor + 8 : stop - 4]
        require(zlib.crc32(tag + payload) == struct.unpack_from(">I", data, stop - 4)[0], "PNG CRC")
        if cursor == 8:
            wanted = struct.pack(">IIBBBBB", WIDTH, HEIGHT, 8, 2 if channels == 3 else 6, 0, 0, 0)
            require(tag == b"IHDR" and payload == wanted, "expected a noninterlaced 8-bit RGB/RGBA PNG")
        elif tag == b"IDAT":
            stream.extend(payload)
        elif tag == b"IEND":
            require(size == 0 and stop == len(data), "unexpected PNG tail")
            finished = True
        else:
            require(tag not in (b"IHDR", b"tRNS", b"acTL", b"fcTL", b"fdAT"), "unexpected PNG layout")
        cursor = stop
    require(finished and stream, "incomplete PNG")
    pitch = WIDTH * channels
    expected_size = (pitch + 1) * HEIGHT
    inflater = zlib.decompressobj()
    scan = inflater.decompress(stream, expected_size + 1)
    require(inflater.eof and not inflater.unused_data and len(scan) == expected_size, "wrong pixel length")
    previous = bytes(pitch)
    dark = (b"\x00\x00\x00\xff"[:channels]) * 40
    light = (b"\xff" * channels) * 40
    for tile_y in range(20):
        row = b"".join(light if bright(frame, x, tile_y) else dark for x in range(32))
        cache = {}
        for y in range(tile_y * 40, tile_y * 40 + 40):
            start = y * (pitch + 1)
            method = scan[start]
            key = (method, previous == row)
            if key not in cache:
                cache[key] = filtered(row, previous, channels, method)
            require(scan[start + 1 : start + 1 + pitch] == cache[key], f"pixel mismatch at frame {frame}, row {y}")
            previous = row


def summary(samples):
    ordered = sorted(samples)

    def rank(p):
        return ordered[(len(ordered) * p + 99) // 100 - 1]

    return {"n": len(ordered), "p50": rank(50), "p95": rank(95), "p99": rank(99), "max": ordered[-1]}


def analyze(document):
    """Use event i+1 minus event i. Work at event 240 only contributes to the tail."""
    require(integer(document["schema"]) == 1 and document["error"] == "", "incomplete run")
    arm = document["arm"]
    require(arm in SCHEDULE, "unknown arm")
    require(integer(document["vsync"]) == integer(document["fps_limit"]) == 0, "unexpected frame limiter")
    channels = integer(document["channels"])
    size = [integer(x) for x in document["size"]]
    require(channels in (3, 4) and size == [WIDTH, HEIGHT], "unexpected image format")
    for key in ("engine", "driver", "renderer"):
        require(type(document[key]) is str and document[key], "missing environment field")
    rows = document["events"]
    require(len(rows) == 241, "missing event")
    prev = 0
    times = []
    actual = []
    for n, row in enumerate(rows):
        index, start, tick, tail, calls = row
        require(integer(index) == n and prev <= integer(start) <= integer(tick), "event order")
        require(not times or tick > times[-1], "non-increasing ticks")
        require(integer(calls) <= 1, "multiple image calls")
        if calls:
            actual.append(n)
        times.append(tick)
        if n < 240:
            require(integer(tail) >= tick, "return before event")
            prev = tail
        else:
            require(type(tail) is int and tail == -1, "unexpected terminal return")
    require(tuple(actual) == SCHEDULE[arm], "wrong capture sequence")
    outputs = document["outputs"]
    require(len(outputs) == len(actual), "wrong output count")
    close = integer(document["end_us"])
    require(close >= times[-1], "completion before last event")
    ready = []
    previous_save = 0
    active = [0] * 241
    spans = []
    for frame, photo in zip(actual, outputs):
        require(integer(photo["frame"]) == frame, "wrong image index")
        saved_on = integer(photo["save_frame"])
        require(saved_on == (240 if arm == "D2" else frame), "incorrect output frame")
        expect_changes = None if arm == "D3" else changed(frame)
        require(
            type(photo["changes"]) is type(expect_changes) and photo["changes"] == expect_changes, "bad byte comparison"
        )
        cursor = times[frame]
        measured = {"frame": frame, "save_frame": saved_on}
        for step in STAGES:
            begin, end = photo[step + "_start"], photo[step + "_end"]
            if step in ("equal", "scan") and (frame == 0 or arm == "D3"):
                require(begin is None and end is None, "unperformed comparison")
                measured[step] = None
                continue
            owner = frame if step == "get" else saved_on
            limit = rows[owner][3] if owner < 240 else close
            require(max(cursor, times[owner]) <= integer(begin) <= integer(end) <= limit, "stage outside its interval")
            if step == "save":
                require(begin >= previous_save, "overlapping outputs")
            measured[step] = end - begin
            active[owner] += end - begin
            cursor = end
            if step == "get":
                cursor = integer(photo["ready"])
                require(end <= cursor <= limit, "late snapshot")
                ready.append(cursor)
        previous_save = cursor
        spans.append(measured)
    if arm == "D2":
        require(outputs[0]["save_start"] >= ready[-1], "output before the last snapshot")
    gaps = [b - a for a, b in zip(times, times[1:])]
    unmeasured = [gap - active[i] for i, gap in enumerate(gaps)]
    require(min(unmeasured) >= 0, "overlapping intervals")
    return {
        "arm": arm,
        "configuration": {k: document[k] for k in ("engine", "driver", "renderer", "size", "channels")},
        "all_us": summary(gaps),
        "first_us": gaps[0],
        "original_us": summary([gaps[i] for i in ORIGINAL]),
        "shifted_us": summary([gaps[i] for i in MOVED]),
        "other_us": summary([gaps[i] for i in range(1, 240) if i not in ORIGINAL + MOVED]),
        "over_50ms_at": [i for i, gap in enumerate(gaps) if gap > 50_000],
        "tail_us": close - times[-1],
        "stages_us": spans,
        "interval_us": gaps,
        "outside_measured_stages_us": unmeasured,
    }


def read(folder):
    trace = folder / "trace.json"
    require(0 < trace.stat().st_size <= 1 << 20, "bad trace size")
    document = json.loads(trace.read_text(encoding="utf-8"), object_pairs_hook=unique)
    result = analyze(document)
    names = {f"tile-{n:03d}.png" for n in SCHEDULE[result["arm"]]}
    require(names == {p.name for p in folder.glob("tile-*.png")}, "missing or extra PNG")
    for photo in document["outputs"]:
        frame = photo["frame"]
        image = folder / f"tile-{frame:03d}.png"
        require(0 < image.stat().st_size <= 8 << 20, "bad PNG size")
        data = image.read_bytes()
        require(sha256(data).hexdigest() == photo["png_sha256"], "wrong PNG hash")
        check_png(data, frame, document["channels"])
    return result


def contrasts(runs):
    require(len(runs) == 4 and {r["arm"] for r in runs} == set(SCHEDULE), "one result per arm required")
    require(all(r["configuration"] == runs[0]["configuration"] for r in runs), "different configurations")
    gaps = {r["arm"]: r["interval_us"] for r in runs}

    def difference(a, b, indices):
        return median([gaps[a][i] - gaps[b][i] for i in indices])

    return {
        "D0-D1_original": difference("D0", "D1", ORIGINAL),
        "D1-D0_shifted": difference("D1", "D0", MOVED),
        "D0-D2_original": difference("D0", "D2", ORIGINAL),
        "D2-D3_original": difference("D2", "D3", ORIGINAL),
        "D0-D3_original": difference("D0", "D3", ORIGINAL),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folders", type=Path, nargs="+", help="one run directory or one four-arm block")
    args = parser.parse_args()
    try:
        require(len(args.folders) in (1, 4), "supply one or four folders")
        runs = [read(folder) for folder in args.folders]
        result = {"runs": runs}
        if len(runs) == 4:
            result["paired_median_differences_us"] = contrasts(runs)
        print(json.dumps(result, indent=2))
    except (OSError, KeyError, TypeError, ValueError, struct.error, zlib.error) as error:
        print(f"Invalid readback trace: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
