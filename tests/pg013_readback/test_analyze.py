# SPDX-License-Identifier: MIT
"""Synthetic controls. These do not require a Godot executable."""

from __future__ import annotations

import ast
import csv
import json
import struct
import sys
import tempfile
import unittest
import zlib
from hashlib import sha256
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from analyze import analyze, check_png, contrasts, filtered, read  # noqa: E402

BASE = [0, 60, 63, 64, 65, 120, 180, 239, 240]
SHIFT = [0, 43, 46, 47, 48, 103, 163, 222, 240]
SHOTS = {"D0": BASE, "D1": SHIFT, "D2": BASE, "D3": [240]}


def pixels(frame, channels):
    phase = frame % 240
    rows = []
    for y in range(20):
        line = bytearray()
        for x in range(32):
            if y == 2 and x < 8:
                on = (phase // (2**x)) % 2
            else:
                on = ((phase if y in (3, 9, 15) else 0) + 17 * y + 13 * x) % 23 <= 8
            color = (b"\xff" if on else b"\x00") * 3
            if channels == 4:
                color += b"\xff"
            line.extend(color * 40)
        rows.extend([bytes(line)] * 40)
    return rows


def chunk(name, payload):
    return struct.pack(">I", len(payload)) + name + payload + struct.pack(">I", zlib.crc32(name + payload))


def png(frame, channels):
    header = struct.pack(">IIBBBBB", 1280, 800, 8, 2 if channels == 3 else 6, 0, 0, 0)
    scanlines = b"".join(b"\x00" + row for row in pixels(frame, channels))
    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", header)
        + chunk(b"IDAT", zlib.compress(scanlines, 1))
        + chunk(b"IEND", b"")
    )


def trace(arm, channels=3, extra=None):
    shots = SHOTS[arm]
    data = {
        "arm": arm,
        "schema": 1,
        "error": "",
        "events": [],
        "outputs": [],
        "vsync": 0,
        "fps_limit": 0,
        "channels": channels,
        "size": [1280, 800],
        "engine": "synthetic",
        "driver": "mock",
        "renderer": "mock",
    }
    tick = 10_000
    origin = pixels(0, channels)
    for i in range(241):
        data["events"].append([i, tick - 10, tick, tick + 100 if i != 240 else -1, int(i in shots)])
        if i < 240:
            tick += 5000 + (extra or {}).get(i, 0)
    data["end_us"] = tick + 2000 + (extra or {}).get(240, 0)
    for slot, i in enumerate(shots):
        t = data["events"][i][2]
        emit = 240 if arm == "D2" else i
        start = data["events"][emit][2] + 20 + (slot * 100 if arm == "D2" else 0)
        compare = i != 0 and arm != "D3"
        current = pixels(i, channels)
        count = 0
        for a, b in {(origin[y], current[y]) for y in range(50, 800)}:
            n = sum(x != y for x, y in zip(a, b))
            count += n * sum(origin[y] == a and current[y] == b for y in range(50, 800))
        data["outputs"].append({
            "frame": i,
            "get_start": t + 1,
            "get_end": t + 10,
            "ready": t + 11,
            "save_frame": emit,
            "save_start": start,
            "save_end": start + 20,
            "data_start": start + 21,
            "data_end": start + 22,
            "equal_start": start + 23 if compare else None,
            "equal_end": start + 24 if compare else None,
            "scan_start": start + 25 if compare else None,
            "scan_end": start + 55 if compare else None,
            "hash_start": start + 56,
            "hash_end": start + 60,
            "changes": count if arm != "D3" else None,
            "png_sha256": "synthetic",
        })
    return data


class ReadbackTests(unittest.TestCase):
    def test_matrix_matches_the_scene(self):
        here = Path(__file__).resolve().parent
        with (here / "matrix.csv").open(encoding="utf-8", newline="") as handle:
            entries = list(csv.DictReader(handle))
        self.assertEqual({e["arm"]: list(map(int, e["indices"].split())) for e in entries}, SHOTS)
        source = (here / "godot/readback.gd").read_text(encoding="utf-8")
        for name, indices in (("PULSE", BASE), ("EARLY", SHIFT)):
            line = next(s for s in source.splitlines() if s.startswith("const " + name + " :="))
            self.assertEqual(ast.literal_eval(line.partition(":=")[2].strip()), indices)
        self.assertEqual(source.count(".get_image()"), 1)
        self.assertEqual(source.count(".save_png("), 1)
        self.assertIn("if _wanted(frame) and not _sample():", source)
        self.assertIn("buffered[slot] = photo", source)

    def test_index_mapping_and_strict_boundary(self):
        raw = trace("D0", extra={0: 45_000, 60: 45_001, 239: 55_000, 240: 110_000})
        report = analyze(raw)
        self.assertEqual(len(report["interval_us"]), 240)
        self.assertEqual(report["first_us"], 50_000)
        self.assertEqual(report["over_50ms_at"], [60, 239])
        self.assertEqual(report["other_us"]["n"], 225)
        self.assertEqual(report["tail_us"], 112_000)

    def test_paired_medians_follow_the_read(self):
        group = []
        for arm in ("D0", "D1", "D3", "D2"):
            extra = {i: 51_000 for i in SHOTS[arm][1:-1]} if arm in ("D0", "D1") else {}
            group.append(analyze(trace(arm, extra=extra)))
        delta = contrasts(group)
        self.assertEqual(delta["D0-D1_original"], 51_000)
        self.assertEqual(delta["D1-D0_shifted"], 51_000)
        self.assertEqual(delta["D2-D3_original"], 0)
        group[0]["configuration"]["channels"] = 4
        with self.assertRaisesRegex(ValueError, "different configurations"):
            contrasts(group)

    def test_moved_sample_cannot_be_renamed(self):
        data = trace("D1")
        data["arm"] = "D0"
        with self.assertRaisesRegex(ValueError, "wrong capture sequence"):
            analyze(data)

    def test_deferred_outputs_follow_the_final_read(self):
        data = trace("D2")
        report = analyze(data)
        self.assertEqual(report["outside_measured_stages_us"][60], 5000 - 9)
        data["outputs"][0]["save_start"] = data["events"][-1][2]
        with self.assertRaisesRegex(ValueError, "before the last snapshot"):
            analyze(data)

    def test_deferred_cannot_use_one_late_frame(self):
        data = trace("D2")
        data["outputs"][0]["get_start"] = data["events"][-1][2]
        with self.assertRaisesRegex(ValueError, "outside its interval"):
            analyze(data)

    def test_hidden_read_and_missing_comparison(self):
        data = trace("D3")
        data["events"][60][4] = 1
        with self.assertRaisesRegex(ValueError, "wrong capture sequence"):
            analyze(data)
        data = trace("D3")
        data["outputs"][0]["changes"] = 0
        with self.assertRaisesRegex(ValueError, "bad byte comparison"):
            analyze(data)

    def test_boolean_is_not_a_timestamp(self):
        data = trace("D0")
        data["events"][1][2] = True
        with self.assertRaisesRegex(ValueError, "nonnegative integer"):
            analyze(data)

    def test_row_filters(self):
        row = bytes([20, 20, 20, 42, 42, 42])
        above = bytes([10, 10, 10, 35, 35, 35])
        for method, expected in enumerate(((20, 42), (20, 22), (10, 7), (15, 15), (10, 7))):
            self.assertEqual(filtered(row, above, 3, method), bytes([expected[0]] * 3 + [expected[1]] * 3))

    def test_files_and_pixel_identity(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            for arm in ("D1", "D3"):
                n = 3 if arm == "D1" else 4
                run = root / arm
                run.mkdir()
                doc = trace(arm, channels=n)
                for image in doc["outputs"]:
                    encoded = png(image["frame"], n)
                    (run / f"tile-{image['frame']:03d}.png").write_bytes(encoded)
                    image["png_sha256"] = sha256(encoded).hexdigest()
                (run / "trace.json").write_text(json.dumps(doc), encoding="utf-8")
                self.assertEqual(read(run)["arm"], arm)
            with self.assertRaisesRegex(ValueError, "pixel mismatch"):
                check_png(png(60, 3), 43, 3)
            with self.assertRaisesRegex(ValueError, "RGB/RGBA"):
                check_png(png(240, 4), 240, 3)
            (run / "tile-240.png").unlink()
            with self.assertRaisesRegex(ValueError, "missing or extra"):
                read(run)


if __name__ == "__main__":
    unittest.main()
