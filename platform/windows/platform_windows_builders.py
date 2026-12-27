"""Functions used to generate source files during build time"""

import os
import subprocess


def make_debug_mingw(target, source, env):
    binary_path = str(target[0])
    # Force separate debug symbols if executable size is larger than 1.9 GB.
    if env["separate_debug_symbols"] or os.stat(binary_path).st_size >= 2040109465:
        subprocess.run([env["OBJCOPY"], "--only-keep-debug", binary_path, f"{binary_path}.debugsymbols"], check=True)
        subprocess.run([env["STRIP"], "--strip-debug", "--strip-unneeded", binary_path], check=True)
        subprocess.run([env["OBJCOPY"], f"--add-gnu-debuglink={binary_path}.debugsymbols", binary_path], check=True)
