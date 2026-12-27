#!/usr/bin/env python3

if __name__ != "__main__":
    raise SystemExit(f'Utility script "{__file__}" should not be used as a module!')

import os
import shutil
import sys
import urllib.request

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../"))


# Base Godot dependencies path
# If cross-compiling (no LOCALAPPDATA), we install in `bin`
deps_folder = os.getenv("LOCALAPPDATA")
if deps_folder and not os.getenv("MSYSTEM"):
    deps_folder = os.path.join(deps_folder, "Godot", "build_deps")
else:
    deps_folder = os.path.join("bin", "build_deps")

# AccessKit
accesskit_version = "0.23.1"

# Create dependencies folder
if not os.path.exists(deps_folder):
    os.makedirs(deps_folder)

archive_name = "accesskit-c-" + accesskit_version + ".zip"
archive_path = os.path.join(deps_folder, "accesskit.zip")
install_dir = os.path.join(deps_folder, "accesskit")

if os.path.isfile(archive_path):
    os.remove(archive_path)

print(f"Downloading AccessKit {archive_name} ...")
urllib.request.urlretrieve(
    f"https://github.com/godotengine/godot-accesskit-c-static/releases/download/{accesskit_version}/{archive_name}",
    archive_path,
)
if os.path.exists(install_dir):
    print(f"Removing existing local AccessKit installation in {install_dir} ...")
    shutil.rmtree(install_dir)
print(f"Extracting AccessKit {archive_name} to {install_dir} ...")
shutil.unpack_archive(archive_path, deps_folder)
os.remove(archive_path)
os.rename(os.path.join(deps_folder, "accesskit-c-" + accesskit_version), install_dir)

with open(os.path.join(install_dir, "version"), "w") as f:
    f.write(accesskit_version)

print("AccessKit installed successfully.\n")
