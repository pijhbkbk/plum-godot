"""Rebuild the optional WS2 delta in an isolated directory and run synthetic checks only."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile

CONTROLLER_DIRECTORY = Path(__file__).resolve().parent
ORIGINAL_MAP_SHA256 = "b80d63a1df01ab44eeee29322ade822793928241c33c599c651e313f326d3e82"
WS2_MAP_SHA256 = "bed65ed19e068f9f51f76f1281eb0d378feeb340f97d332c0b1a8f7f5e6bf2c0"


def inventory(root):
    files = {}
    for name in ("offline", "candidate/review"):
        for path in (root / name).rglob("*"):
            if path.is_symlink():
                raise ValueError("unexpected symlink")
            if path.is_file():
                files[str(path.relative_to(root))] = hashlib.sha256(path.read_bytes()).hexdigest()
    return hashlib.sha256(json.dumps(files, sort_keys=True).encode()).hexdigest()


def run(original, prior, out):
    assert inventory(original) == ORIGINAL_MAP_SHA256
    out.mkdir(mode=0o700)
    with tempfile.TemporaryDirectory(dir=out) as folder:
        root = Path(folder)
        env = dict(os.environ, HOME=folder, CFFIXED_USER_HOME=folder, TMPDIR=folder,
                   GIT_CEILING_DIRECTORIES=str(out), GIT_CONFIG_NOSYSTEM="1", GIT_CONFIG_GLOBAL=os.devnull)
        for name in ("offline", "candidate/review"):
            shutil.copytree(original / name, root / name)
        assert inventory(root) == ORIGINAL_MAP_SHA256
        subprocess.run(["git", "init", "--template=", "-q"], check=True, cwd=root, env=env)
        apply_command = ["git", "apply", "--unidiff-zero", "--whitespace=error"]
        patch_path = CONTROLLER_DIRECTORY / "controller-only.patch"
        for options in (["--check"], []):
            subprocess.run([*apply_command, *options, patch_path], check=True, cwd=root, env=env)
        # The original formatter has one extra empty line at EOF.
        formatter = (CONTROLLER_DIRECTORY.parent / "diagnostics/continuity.py").read_bytes() + b"\n"
        with (root / "candidate/review/guard/continuity.py").open("xb") as stream:
            stream.write(formatter)
        assert inventory(root) == WS2_MAP_SHA256
        python_command = [sys.executable, "-IB"]
        smoke = root / "smoke"
        smoke.mkdir()
        subprocess.run([*python_command, CONTROLLER_DIRECTORY / "controller-smoke.py", root / "candidate/review", smoke],
                       cwd=root, env=env, check=True, timeout=90)
        subprocess.run([*python_command, CONTROLLER_DIRECTORY / "verify_ws2.py", original, root, prior, out / "paired"],
                       cwd=root, env=env, check=True, timeout=650)
        assert inventory(root) == WS2_MAP_SHA256 and inventory(original) == ORIGINAL_MAP_SHA256


if __name__ == "__main__":
    if not (__debug__ and sys.flags.isolated and sys.dont_write_bytecode and len(sys.argv) == 4):
        raise SystemExit("python3 -IB controller/check_delta.py ORIGINAL_TREE FIXTURES NEW_OUTPUT")
    os.umask(0o077)
    run(*(Path(p).resolve() for p in sys.argv[1:]))
