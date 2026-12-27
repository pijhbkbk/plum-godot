#!/usr/bin/env python3

import sys

if len(sys.argv) < 2:
    print("Invalid usage of header_guards.py, it should be called with a path to one or multiple files.")
    sys.exit(1)

changed = []
invalid = []

for file in sys.argv[1:]:
    header_start = -1
    header_end = -1

    with open(file.strip(), "rt", encoding="utf-8", newline="\n") as f:
        lines = f.readlines()

    for idx, line in enumerate(lines):
        stripped_line = line.strip()

        if header_start < 0:
            if stripped_line == "":  # Skip empty lines at the top.
                continue

            if stripped_line.startswith("/**********"):  # Godot header starts this way.
                header_start = idx
            else:
                header_end = 0  # There is no Godot header.
                break
        else:
            if not stripped_line.startswith(("*", "/*")):  # Not in the Godot header anymore.
                header_end = idx + 1  # The guard should be two lines below the Godot header.
                break

    if (guard_index := header_end) < 0 or guard_index >= len(lines):
        invalid.append(file)
        continue

    if lines[guard_index].startswith("#pragma once"):
        continue

    # Might be using legacy header guards.
    define_index = guard_index + 1
    last_line_index = len(lines) - 1

    if define_index >= last_line_index:
        invalid.append(file)
        continue

    if (
        lines[guard_index].startswith("#ifndef")
        and lines[define_index].startswith("#define")
        and lines[last_line_index].startswith("#endif")
    ):
        lines[guard_index] = "#pragma once"
        lines[define_index] = "\n"
        lines.pop()
        with open(file, "wt", encoding="utf-8", newline="\n") as f:
            f.writelines(lines)
        changed.append(file)
        continue

    # Verify `#pragma once` doesn't exist at invalid location.
    misplaced = False
    for line in lines:
        if line.startswith("#pragma once"):
            misplaced = True
            break

    if misplaced:
        invalid.append(file)
        continue

    # Assume that we're simply missing a guard entirely.
    lines.insert(guard_index, "#pragma once\n\n")
    with open(file, "wt", encoding="utf-8", newline="\n") as f:
        f.writelines(lines)
    changed.append(file)

if changed:
    for file in changed:
        print(f"FIXED: {file}")
if invalid:
    for file in invalid:
        print(f"REQUIRES MANUAL CHANGES: {file}")
    sys.exit(1)
