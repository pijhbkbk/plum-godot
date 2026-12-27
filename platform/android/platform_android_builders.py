"""Functions used to generate source files during build time"""

import subprocess
import sys


def generate_android_binaries(target, source, env):
    gradle_command = []

    if sys.platform.startswith("win"):
        gradle_command = [
            "cmd",
            "/c",
            "gradlew.bat",
        ]
    else:
        gradle_command = ["./gradlew"]

    if env["target"] == "editor":
        gradle_command += ["generateGodotEditor", "generateGodotHorizonOSEditor", "generateGodotPicoOSEditor"]
    else:
        if env["module_mono_enabled"]:
            gradle_command += ["generateGodotMonoTemplates"]
        else:
            gradle_command += ["generateGodotTemplates"]
    gradle_command += ["--quiet"]

    if env["debug_symbols"] and not env["separate_debug_symbols"]:
        gradle_command += ["-PdoNotStrip=true"]

    subprocess.run(
        gradle_command,
        cwd="platform/android/java",
    )
