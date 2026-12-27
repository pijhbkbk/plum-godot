#!/usr/bin/env python3

import os
import sys

header = """\
/**************************************************************************/
/*  $filename                                                             */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/
"""

if len(sys.argv) < 2:
    print("Invalid usage of copyright_headers.py, it should be called with a path to one or multiple files.")
    sys.exit(1)

for f in sys.argv[1:]:
    file_path = f

    # Handle replacing $filename with actual filename and keep alignment
    base_name = os.path.basename(file_path.strip())
    placeholder = "$filename"
    padded_name = base_name
    placeholder_length = len(placeholder)
    name_length = len(padded_name)
    # Pad with spaces to keep alignment
    if name_length < placeholder_length:
        for x in range(placeholder_length - name_length):
            padded_name += " "
    elif placeholder_length < name_length:
        for x in range(name_length - placeholder_length):
            placeholder += " "
    if header.find(placeholder) != -1:
        text = header.replace(placeholder, padded_name)
    else:
        text = header.replace("$filename", base_name)
    text += "\n"

    # We now have the proper header, so we want to ignore the one in the original file
    # and potentially empty lines and badly formatted lines, while keeping comments that
    # come after the header, and then keep everything non-header unchanged.
    # To do so, we skip empty lines that may be at the top in a first pass.
    # In a second pass, we skip all consecutive comment lines starting with "/*",
    # then we can append the rest (step 2).

    with open(file_path.strip(), "r", encoding="utf-8") as source_file:
        line = source_file.readline()
        header_done = False

        while line.strip() == "" and line != "":  # Skip empty lines at the top
            line = source_file.readline()

        if line.find("/**********") == -1:  # Godot header starts this way
            # Maybe starting with a non-Godot comment, abort header magic
            header_done = True

        while not header_done:  # Handle header now
            if line.find("/*") != 0:  # No more starting with a comment
                header_done = True
                if line.strip() != "":
                    text += line
            line = source_file.readline()

        while line != "":  # Dump everything until EOF
            text += line
            line = source_file.readline()

    # Write
    with open(file_path.strip(), "w", encoding="utf-8", newline="\n") as destination_file:
        destination_file.write(text)
