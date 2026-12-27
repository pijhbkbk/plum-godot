"""Functions used to generate source files during build time"""

import subprocess


def make_debug_linuxbsd(target, source, env):
    binary_path = str(target[0])
    subprocess.run(["objcopy", "--only-keep-debug", binary_path, f"{binary_path}.debugsymbols"], check=True)
    subprocess.run(["strip", "--strip-debug", "--strip-unneeded", binary_path], check=True)
    subprocess.run(["objcopy", f"--add-gnu-debuglink={binary_path}.debugsymbols", binary_path], check=True)
