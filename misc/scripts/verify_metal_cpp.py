#!/usr/bin/env python3
"""Replay the metal-cpp patch from a local Apple repository without modifying it."""

import argparse
import subprocess
import tempfile
from pathlib import Path

REVISION = "f567ed836e4cbb85788c42115a2682bbe68097ee"
VENDOR = Path("thirdparty/metal-cpp")
HEADERS = (
    "Foundation/NSData.hpp",
    "Foundation/NSDefines.hpp",
    "Foundation/NSObject.hpp",
    "Foundation/NSPrivate.hpp",
    "Foundation/NSString.hpp",
    "QuartzCore/CAMetalLayer.hpp",
    "QuartzCore/CAPrivate.hpp",
    "QuartzCore/QuartzCore.hpp",
)
ADDED = ("QuartzCore/CALayer.hpp", "QuartzCore/CATransaction.hpp")


def seed(root: Path, files: dict[str, bytes]) -> None:
    for name, data in files.items():
        dest = root / VENDOR / name
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(data)


def compare(root: Path, expected: dict[str, bytes]) -> None:
    actual = {p.relative_to(root).as_posix(): p.read_bytes() for p in root.rglob("*") if p.is_file()}
    if actual.keys() != expected.keys():
        raise ValueError(f"Unexpected metal-cpp file set: {sorted(actual.keys() ^ expected.keys())}")
    for name, data in expected.items():
        if data != actual[name]:
            raise ValueError(f"Header mismatch: {name}")


def replay(apple: Path, project: Path) -> None:
    patch = project / VENDOR / "patches/0001-add-missing-apis.patch"
    upstream = {}
    for name in HEADERS:
        upstream[name] = subprocess.check_output(["git", "-C", apple, "cat-file", "blob", f"{REVISION}:{name}"])
    names = subprocess.check_output(["git", "-C", apple, "ls-tree", "--name-only", REVISION, "--", *ADDED])
    if names:
        raise ValueError("The patch must add both layer and transaction headers")
    vendored = {name: (project / VENDOR / name).read_bytes() for name in HEADERS + ADDED}

    def apply(root: Path, reverse: bool = False) -> None:
        command = ["git", "apply", "--no-index"]
        if reverse:
            command.append("--reverse")
        subprocess.run([*command, "--check", patch], cwd=root, check=True)
        subprocess.run([*command, patch], cwd=root, check=True)

    with tempfile.TemporaryDirectory() as scratch:
        forward = Path(scratch) / "forward"
        reverse = Path(scratch) / "reverse"
        seed(forward, upstream)
        apply(forward)
        compare(forward / VENDOR, vendored)
        seed(reverse, vendored)
        apply(reverse, reverse=True)
        compare(reverse / VENDOR, upstream)
        apply(reverse)
        compare(reverse / VENDOR, vendored)
    print(f"Verified {len(HEADERS)} original and {len(ADDED)} added metal-cpp headers at {REVISION}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("apple", type=Path, help="Local apple/metal-cpp Git repository containing the pinned commit")
    args = parser.parse_args()
    replay(args.apple.resolve(), Path(__file__).resolve().parents[2])
