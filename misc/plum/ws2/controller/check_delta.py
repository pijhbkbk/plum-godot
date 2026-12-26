"""Rebuild the optional WS2 delta in an isolated directory and run synthetic checks only."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ORIGINAL = "b80d63a1df01ab44eeee29322ade822793928241c33c599c651e313f326d3e82"
WS2 = "bed65ed19e068f9f51f76f1281eb0d378feeb340f97d332c0b1a8f7f5e6bf2c0"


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
    assert inventory(original) == ORIGINAL
    out.mkdir(mode=0o700)
    with tempfile.TemporaryDirectory(dir=out) as folder:
        root = Path(folder)
        env = dict(os.environ, HOME=folder, CFFIXED_USER_HOME=folder, TMPDIR=folder,
                   GIT_CEILING_DIRECTORIES=str(out), GIT_CONFIG_NOSYSTEM="1", GIT_CONFIG_GLOBAL=os.devnull)
        for name in ("offline", "candidate/review"):
            shutil.copytree(original / name, root / name)
        assert inventory(root) == ORIGINAL
        subprocess.run(["git", "init", "--template=", "-q"], check=True, cwd=root, env=env)
        apply = ["git", "apply", "--unidiff-zero", "--whitespace=error"]
        delta = HERE / "controller-only.patch"
        for options in (["--check"], []):
            subprocess.run([*apply, *options, delta], check=True, cwd=root, env=env)
        # The original formatter has one extra empty line at EOF.
        formatter = (HERE.parent / "diagnostics/continuity.py").read_bytes() + b"\n"
        with (root / "candidate/review/guard/continuity.py").open("xb") as stream:
            stream.write(formatter)
        assert inventory(root) == WS2
        py = [sys.executable, "-IB"]
        smoke = root / "smoke"
        smoke.mkdir()
        subprocess.run([*py, HERE / "controller-smoke.py", root / "candidate/review", smoke],
                       cwd=root, env=env, check=True, timeout=90)
        subprocess.run([*py, HERE / "verify_ws2.py", original, root, prior, out / "paired"],
                       cwd=root, env=env, check=True, timeout=650)
        assert inventory(root) == WS2 and inventory(original) == ORIGINAL


if __name__ == "__main__":
    if not (__debug__ and sys.flags.isolated and sys.dont_write_bytecode and len(sys.argv) == 4):
        raise SystemExit("python3 -IB controller/check_delta.py ORIGINAL_TREE FIXTURES NEW_OUTPUT")
    os.umask(0o077)
    run(*(Path(p).resolve() for p in sys.argv[1:]))
