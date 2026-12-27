#!/usr/bin/env python3
"""Replay the metal-cpp patch from a local Apple repository without modifying it."""

import argparse
import subprocess
import tempfile
from pathlib import Path

UPSTREAM_REVISION = "f567ed836e4cbb85788c42115a2682bbe68097ee"
VENDOR_ROOT = Path("thirdparty/metal-cpp")
UPSTREAM_HEADERS = (
    "Foundation/NSData.hpp",
    "Foundation/NSDefines.hpp",
    "Foundation/NSObject.hpp",
    "Foundation/NSPrivate.hpp",
    "Foundation/NSString.hpp",
    "QuartzCore/CAMetalLayer.hpp",
    "QuartzCore/CAPrivate.hpp",
    "QuartzCore/QuartzCore.hpp",
)
ADDED_HEADERS = ("QuartzCore/CALayer.hpp", "QuartzCore/CATransaction.hpp")


def seed(root: Path, files: dict[str, bytes]) -> None:
    for name, data in files.items():
        destination = root / VENDOR_ROOT / name
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_bytes(data)


def compare(root: Path, expected: dict[str, bytes]) -> None:
    actual = {header_path.relative_to(root).as_posix(): header_path.read_bytes() for header_path in root.rglob("*") if header_path.is_file()}
    if actual.keys() != expected.keys():
        raise ValueError(f"Unexpected metal-cpp file set: {sorted(actual.keys() ^ expected.keys())}")
    for name, data in expected.items():
        if data != actual[name]:
            raise ValueError(f"Header mismatch: {name}")


def replay(apple: Path, project: Path) -> None:
    patch = project / VENDOR_ROOT / "patches/0001-add-missing-apis.patch"
    upstream = {}
    for name in UPSTREAM_HEADERS:
        upstream[name] = subprocess.check_output(["git", "-C", apple, "cat-file", "blob", f"{UPSTREAM_REVISION}:{name}"])
    names = subprocess.check_output(["git", "-C", apple, "ls-tree", "--name-only", UPSTREAM_REVISION, "--", *ADDED_HEADERS])
    if names:
        raise ValueError("The patch must add both layer and transaction headers")
    vendored = {name: (project / VENDOR_ROOT / name).read_bytes() for name in UPSTREAM_HEADERS + ADDED_HEADERS}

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
        compare(forward / VENDOR_ROOT, vendored)
        seed(reverse, vendored)
        apply(reverse, reverse=True)
        compare(reverse / VENDOR_ROOT, upstream)
        apply(reverse)
        compare(reverse / VENDOR_ROOT, vendored)
    print(f"Verified {len(UPSTREAM_HEADERS)} original and {len(ADDED_HEADERS)} added metal-cpp headers at {UPSTREAM_REVISION}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("apple", type=Path, help="Local apple/metal-cpp Git repository containing the pinned commit")
    args = parser.parse_args()
    replay(args.apple.resolve(), Path(__file__).resolve().parents[2])
