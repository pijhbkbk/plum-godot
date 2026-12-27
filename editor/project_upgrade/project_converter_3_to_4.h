/**************************************************************************/
/*  project_converter_3_to_4.h                                            */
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

#pragma once

#ifndef DISABLE_DEPRECATED

#include "core/string/ustring.h"
#include "core/templates/local_vector.h"
#include "core/templates/vector.h"

struct SourceLine {
	String line;
	bool is_comment;
};

class RegEx;
template <typename T>
class Ref;

class ProjectConverter3To4 {
	class RegExContainer;

	uint64_t maximum_file_size;
	uint64_t maximum_line_length;

	void fix_tool_declaration(Vector<SourceLine> &r_source_lines, const RegExContainer &p_regex_container);
	void fix_pause_mode(Vector<SourceLine> &r_source_lines, const RegExContainer &p_regex_container);

	void rename_colors(Vector<SourceLine> &r_source_lines, const RegExContainer &p_regex_container);
	void convert_hexadecimal_colors(Vector<SourceLine> &r_source_lines, const RegExContainer &p_regex_container);
	Vector<String> check_for_rename_colors(Vector<String> &p_lines, const RegExContainer &p_regex_container);

	void rename_classes(Vector<SourceLine> &r_source_lines, const RegExContainer &p_regex_container);
	Vector<String> check_for_rename_classes(Vector<String> &r_lines, const RegExContainer &p_regex_container);

	void rename_gdscript_functions(Vector<SourceLine> &r_source_lines, const RegExContainer &p_regex_container, bool p_builtin);
	Vector<String> check_for_rename_gdscript_functions(Vector<String> &r_lines, const RegExContainer &p_regex_container, bool p_builtin);
	void process_gdscript_line(String &r_line, const RegExContainer &p_regex_container, bool p_builtin);

	void rename_csharp_functions(Vector<SourceLine> &r_source_lines, const RegExContainer &p_regex_container);
	Vector<String> check_for_rename_csharp_functions(Vector<String> &r_lines, const RegExContainer &p_regex_container);
	void process_csharp_line(String &r_line, const RegExContainer &p_regex_container);

	void rename_csharp_attributes(Vector<SourceLine> &r_source_lines, const RegExContainer &p_regex_container);
	Vector<String> check_for_rename_csharp_attributes(Vector<String> &r_lines, const RegExContainer &p_regex_container);

	void rename_gdscript_keywords(Vector<SourceLine> &r_source_lines, const RegExContainer &p_reg_container, bool p_builtin);
	Vector<String> check_for_rename_gdscript_keywords(Vector<String> &r_lines, const RegExContainer &p_reg_container, bool p_builtin);

	void rename_input_map_scancode(Vector<SourceLine> &r_source_lines, const RegExContainer &p_regex_container);
	Vector<String> check_for_rename_input_map_scancode(Vector<String> &p_lines, const RegExContainer &p_regex_container);

	void rename_joypad_buttons_and_axes(Vector<SourceLine> &r_source_lines, const RegExContainer &p_regex_container);
	Vector<String> check_for_rename_joypad_buttons_and_axes(Vector<String> &p_lines, const RegExContainer &p_regex_container);

	void rename_animation_suffixes(Vector<SourceLine> &r_source_lines, const RegExContainer &p_regex_container);
	Vector<String> check_for_rename_animation_suffixes(Vector<String> &p_lines, const RegExContainer &p_regex_container);

	void custom_rename(Vector<SourceLine> &r_source_lines, const String &p_source, const String &p_destination);
	Vector<String> check_for_custom_rename(Vector<String> &p_lines, const String &p_source, const String &p_destination);

	void rename_common(const char *p_array[][2], LocalVector<Ref<RegEx>> &p_cached_regexes, Vector<SourceLine> &r_source_lines);
	Vector<String> check_for_rename_common(const char *p_array[][2], LocalVector<Ref<RegEx>> &p_cached_regexes, Vector<String> &p_lines);

	Vector<String> check_for_files();

	Vector<String> parse_arguments(const String &p_line);
	int get_end_parenthesis(const String &p_line) const;
	String connect_arguments(const Vector<String> &p_arguments, int p_begin_index, int p_end_index_exclusive = -1) const;
	String get_starting_space(const String &p_line) const;
	String get_object_of_execution(const String &p_line) const;
	bool contains_function_call(const String &p_line, const String &p_function) const;

	String line_formatter(int p_current_line, String p_source, String p_destination, String p_line);
	String simple_line_formatter(int p_current_line, String p_old_line, String p_line);
	String collect_string_from_vector(Vector<SourceLine> &p_lines);
	Vector<SourceLine> split_lines(const String &p_text);

	bool test_single_array(const char *p_array[][2], bool p_ignore_second_check = false);
	bool test_conversion_gdscript_builtin(const String &p_name, const String &p_expected, void (ProjectConverter3To4::*p_func)(Vector<SourceLine> &, const RegExContainer &, bool), const String &p_what, const RegExContainer &p_regex_container, bool p_builtin);
	bool test_conversion_with_regex(const String &p_name, const String &p_expected, void (ProjectConverter3To4::*p_func)(Vector<SourceLine> &, const RegExContainer &), const String &p_what, const RegExContainer &p_regex_container);
	bool test_conversion_basic(const String &p_name, const String &p_expected, const char *p_array[][2], LocalVector<Ref<RegEx>> &p_regex_cache, const String &p_what);
	bool test_array_names();
	bool test_conversion(RegExContainer &p_regex_container);

public:
	ProjectConverter3To4(int, int);
	bool validate_conversion();
	bool convert();
};

#endif // DISABLE_DEPRECATED
