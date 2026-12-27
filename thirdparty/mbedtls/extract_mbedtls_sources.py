#!/usr/bin/env python3

import argparse
import os
import shutil
import signal
from pathlib import Path

if __name__ != "__main__":
    raise ImportError(f"{__name__} should not be used as a module.")

default_destination = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(
        description="Extract relevant mbedTLS sources from an upstream release into the Godot source tree"
    )
    parser.add_argument("sources", help="Path to the directory containing the mbedTLS sources")
    parser.add_argument(
        "--destination",
        help="Destination directory where to extract the mbedTLS sources (default: {})".format(default_destination),
        default=default_destination,
    )
    args = parser.parse_args()

    source_root = Path(args.sources)
    destination_root = Path(args.destination)

    header_dirs = [
        "include/mbedtls/",
        "tf-psa-crypto/include/",
        "tf-psa-crypto/drivers/builtin/include",
    ]
    library_dirs = [
        "library/",
        "tf-psa-crypto/core",
        "tf-psa-crypto/dispatch",
        "tf-psa-crypto/extras",
        "tf-psa-crypto/platform",
        "tf-psa-crypto/utilities",
        "tf-psa-crypto/drivers/builtin/src",
    ]
    files = []
    for subdirectory in header_dirs:
        files.extend((source_root / subdirectory).rglob("*.h"))

    for subdirectory in library_dirs:
        files.extend((source_root / subdirectory).rglob("*.h"))
        files.extend((source_root / subdirectory).rglob("*.c"))

    for source_file in files:
        destination_file = destination_root / source_file.relative_to(source_root)
        print("Copying '{}' to '{}'".format(source_file, destination_file))
        os.makedirs(destination_file.parent, exist_ok=True)
        shutil.copyfile(source_file, destination_file)


try:
    raise SystemExit(main())
except KeyboardInterrupt:
    import signal

    signal.signal(signal.SIGINT, signal.SIG_DFL)
    os.kill(os.getpid(), signal.SIGINT)
