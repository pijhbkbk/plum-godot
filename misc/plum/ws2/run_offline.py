"""Replay WS2 using local Git objects, five source files and standalone C++ stubs."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

KIT_ROOT = Path(__file__).resolve().parent
REPOSITORY_ROOT = KIT_ROOT.parents[2]
BASE_COMMIT = "6315f2f5072712f7f91c82945a8e6ec3600589d9"
METAL_SOURCE = "drivers/metal/rendering_context_driver_metal.cpp"
PREREQUISITE_COMMITS = (
    "de475eb3012131fd2b5a5ecfa9def2eb7e1c090b",  # PG-010
    "55647d6fd8c3e9c113d108ee81f1d3a451202aba",  # PG-001
)
OPTIMIZATION_COMMITS = (
    "9dd21a4383fb20495ed850e7ec310fff491cd11d",
    "1edf9ca1308abcffd89050c2d43519d8efa82b25",
    "03a86620df2ac1dd15c183d429164acec9750585",
)


def git(repo, *args, data=None):
    return subprocess.check_output(["git", "--no-replace-objects", "--no-optional-locks", *args],
                                   input=data, cwd=repo, timeout=60)


def delta(commit, *files):
    return git(REPOSITORY_ROOT, "diff", "--no-color", "--no-textconv", "--no-ext-diff", "--full-index",
               BASE_COMMIT, commit, "--", *files)


def apply(root, patch, *, counters=False):
    args = ["apply", "--whitespace=error"]
    if counters:
        args.append("--unidiff-zero")
    git(root, *args, "--check", "-", data=patch)
    git(root, *args, "-", data=patch)


def replay(scratch_root):
    python_command = [sys.executable, "-IB"]
    kit = scratch_root / "kit"
    for name in ("checks", "diagnostics"):
        shutil.copytree(KIT_ROOT / name, kit / name)
    shutil.copyfile(KIT_ROOT / "inputs.json", kit / "inputs.json")
    (kit / "patches").mkdir()
    source_manifest = json.loads((kit / "inputs.json").read_bytes())
    roots = {name: scratch_root / name for name in ("B", "C", "B-D", "C-D")}
    for root in roots.values():
        git(scratch_root, "init", "--template=", "-q", str(root))

    # Construct just the five B inputs. Only two earlier patches touch these files.
    for name in source_manifest["B"]:
        path = roots["B"] / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(git(REPOSITORY_ROOT, "cat-file", "blob", BASE_COMMIT + ":" + name))
    for commit in PREREQUISITE_COMMITS:
        apply(roots["B"], delta(commit, METAL_SOURCE))
    for name in source_manifest["B"]:
        candidate_source = roots["C"] / name
        candidate_source.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(roots["B"] / name, candidate_source)
    for i, commit in enumerate(OPTIMIZATION_COMMITS, 1):
        patch = delta(commit, *source_manifest["B"])
        (kit / "patches" / f"{i:02}.patch").write_bytes(patch)
        apply(roots["C"], patch)

    for arm in ("B", "C"):
        instrumented_root = roots[arm + "-D"]
        for name, expected in source_manifest[arm].items():
            data = (roots[arm] / name).read_bytes()
            assert hashlib.sha256(data).hexdigest() == expected["sha256"], name
            (instrumented_root / name).parent.mkdir(parents=True, exist_ok=True)
            (instrumented_root / name).write_bytes(data)
        for component in ("dock", "metal"):
            patch = kit / "diagnostics" / arm / (component + "-counters.patch")
            apply(instrumented_root, patch.read_bytes(), counters=True)

    for test in ("check_continuity.py", "check_engine.py"):
        args = [roots["B"]] if test == "check_engine.py" else []
        subprocess.run([*python_command, kit / "checks" / test, *args], cwd=scratch_root, check=True, timeout=240)
    result = subprocess.check_output([*python_command, kit / "checks/edge_cases.py", kit, *roots.values()],
                                     cwd=scratch_root, timeout=240)
    data = json.loads(result)
    assert [case["verdict"] for case in data["results"]] == ["PASS"] * 4 + ["DETECTED"] * 2
    print("PASS queue, reentrant redraw and mutation controls", hashlib.sha256(result).hexdigest())


if __name__ == "__main__":
    if not (__debug__ and sys.flags.isolated and sys.dont_write_bytecode):
        raise SystemExit("python3 -IB run_offline.py")
    os.umask(0o077)
    os.environ["GIT_NO_LAZY_FETCH"] = "1"
    with tempfile.TemporaryDirectory(prefix="ws2-") as folder:
        os.environ["TMPDIR"] = folder
        tempfile.tempdir = folder
        replay(Path(folder))
