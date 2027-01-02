"""Exercise a 4.8 Linux editor with an extension discovered during a first import."""

import argparse
import os
import resource
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("editor", type=Path, help="Path to a Godot 4.8 Linux editor executable")
    editor = parser.parse_args().editor.resolve(strict=True)
    if sys.platform != "linux" or os.uname().machine not in ("x86_64", "aarch64"):
        parser.error("This runner requires a native 64-bit Linux editor.")
    if any((editor.parent / marker).exists() for marker in ("_sc_", "._sc_")):
        parser.error("Use a non-self-contained editor so each case gets an isolated cache.")

    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    with tempfile.TemporaryDirectory(prefix="editor-help-import-") as temporary:
        root = Path(temporary)

        def environment(name: str) -> dict[str, str]:
            home = root / name
            home.mkdir(exist_ok=True)
            return dict(
                os.environ,
                HOME=str(home),
                XDG_CACHE_HOME=str(home / "cache"),
                XDG_CONFIG_HOME=str(home / "config"),
                XDG_DATA_HOME=str(home / "data"),
            )

        subprocess.run(
            [editor, "--headless", "--dump-gdextension-interface"],
            cwd=root,
            env=environment("header"),
            timeout=120,
            check=True,
        )
        for variant in ("empty", "class"):
            flags = ["-DEMPTY_EXTENSION"] if variant == "empty" else []
            subprocess.run(
                [
                    "cc",
                    "-std=c11",
                    "-shared",
                    "-fPIC",
                    "-I.",
                    *flags,
                    str(Path(__file__).resolve().with_name("doc_probe.c")),
                    "-o",
                    variant + ".so",
                ],
                cwd=root,
                check=True,
            )

        failed = False
        for case, home, variant in (
            ("seed", "warm", ""),
            ("empty-extension", "warm", "empty"),
            ("fresh-project-warm-cache", "warm", "class"),
            ("fresh-project-cold-cache", "cold", "class"),
        ):
            project = root / case
            project.mkdir()
            (project / "project.godot").write_text('config_version=5\n[application]\nconfig/name="DocProbe"\n')
            markers = ["first_scan_filesystem", "loading_editor_layout"]
            if variant:
                shutil.copyfile(root / (variant + ".so"), project / "probe.so")
                (project / "probe.gdextension").write_text(
                    '[configuration]\nentry_symbol="documentation_probe_init"\n'
                    'compatibility_minimum="4.8"\n[libraries]\nlinux="res://probe.so"\n'
                )
                if variant == "empty":
                    markers.extend(["Empty documentation probe loaded.", "Empty documentation probe unloaded."])
                else:
                    markers.extend(["DocumentationProbe registered.", "DocumentationProbe unregistered."])

            env = environment(home)
            cache = Path(env["XDG_CACHE_HOME"])
            cold_start = case in ("seed", "fresh-project-cold-cache")
            if any(cache.rglob("editor_doc_cache-*.res")) == cold_start:
                raise RuntimeError(f"Unexpected initial cache state for {case}")
            result = subprocess.run(
                [editor, "--headless", "--verbose", "--path", project, "--import"],
                env=env,
                cwd=root,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                errors="replace",
                timeout=180,
            )
            log = result.stdout
            missing = [marker for marker in markers if marker not in log]
            if ("Regenerating editor help cache" in log) != cold_start:
                missing.append("expected cold/warm cache behavior")
            loads = sum("Completed load for:" in line and "editor_doc_cache-" in line for line in log.splitlines())
            # Discovering an extension should force a second documentation pass even on a fresh HOME.
            if loads < int(not cold_start) + int(bool(variant)):
                missing.append("native documentation cache load")
            if not any(cache.rglob("editor_doc_cache-*.res")):
                missing.append("saved editor documentation cache")
            if result.returncode or missing or "ERROR:" in log:
                failed = True
                print(log[-1800:], file=sys.stderr)
            print(f"{case}: exit={result.returncode} cache_loads={loads} missing={missing}", flush=True)
        return int(failed)


if __name__ == "__main__":
    sys.exit(main())
