/**************************************************************************/
/*  text_server_extension.cpp                                             */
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

#include "text_server_extension.h"

#include "core/object/class_db.h" // IWYU pragma: keep. `GDVIRTUAL_BIND` macro.

void TextServerExtension::_bind_methods() {
	GDVIRTUAL_BIND(_has_feature, "feature");
	GDVIRTUAL_BIND(_get_name);
	GDVIRTUAL_BIND(_get_short_name);
	GDVIRTUAL_BIND(_get_features);

	GDVIRTUAL_BIND(_free_rid, "rid");
	GDVIRTUAL_BIND(_has, "rid");
	GDVIRTUAL_BIND(_load_support_data, "filename");

	GDVIRTUAL_BIND(_get_support_data_filename);
	GDVIRTUAL_BIND(_get_support_data_info);
	GDVIRTUAL_BIND(_save_support_data, "filename");
	GDVIRTUAL_BIND(_get_support_data);
	GDVIRTUAL_BIND(_is_locale_using_support_data, "locale");

	GDVIRTUAL_BIND(_is_locale_right_to_left, "locale");

	GDVIRTUAL_BIND(_name_to_tag, "name");
	GDVIRTUAL_BIND(_tag_to_name, "tag");

	/* Font interface */

	GDVIRTUAL_BIND(_create_font);
	GDVIRTUAL_BIND(_create_font_linked_variation, "font_rid");

	GDVIRTUAL_BIND(_font_set_data, "font_rid", "data");
	GDVIRTUAL_BIND(_font_set_data_ptr, "font_rid", "data_ptr", "data_size");
	GDVIRTUAL_BIND(_font_validate, "font_rid");

	GDVIRTUAL_BIND(_font_set_face_index, "font_rid", "face_index");
	GDVIRTUAL_BIND(_font_get_face_index, "font_rid");

	GDVIRTUAL_BIND(_font_get_face_count, "font_rid");

	GDVIRTUAL_BIND(_font_set_style, "font_rid", "style");
	GDVIRTUAL_BIND(_font_get_style, "font_rid");

	GDVIRTUAL_BIND(_font_set_name, "font_rid", "name");
	GDVIRTUAL_BIND(_font_get_name, "font_rid");
	GDVIRTUAL_BIND(_font_get_ot_name_strings, "font_rid");

	GDVIRTUAL_BIND(_font_set_style_name, "font_rid", "name_style");
	GDVIRTUAL_BIND(_font_get_style_name, "font_rid");

	GDVIRTUAL_BIND(_font_set_weight, "font_rid", "weight");
	GDVIRTUAL_BIND(_font_get_weight, "font_rid");

	GDVIRTUAL_BIND(_font_set_stretch, "font_rid", "stretch");
	GDVIRTUAL_BIND(_font_get_stretch, "font_rid");

	GDVIRTUAL_BIND(_font_set_antialiasing, "font_rid", "antialiasing");
	GDVIRTUAL_BIND(_font_get_antialiasing, "font_rid");

	GDVIRTUAL_BIND(_font_set_disable_embedded_bitmaps, "font_rid", "disable_embedded_bitmaps");
	GDVIRTUAL_BIND(_font_get_disable_embedded_bitmaps, "font_rid");

	GDVIRTUAL_BIND(_font_set_generate_mipmaps, "font_rid", "generate_mipmaps");
	GDVIRTUAL_BIND(_font_get_generate_mipmaps, "font_rid");

	GDVIRTUAL_BIND(_font_set_multichannel_signed_distance_field, "font_rid", "msdf");
	GDVIRTUAL_BIND(_font_is_multichannel_signed_distance_field, "font_rid");

	GDVIRTUAL_BIND(_font_set_msdf_pixel_range, "font_rid", "msdf_pixel_range");
	GDVIRTUAL_BIND(_font_get_msdf_pixel_range, "font_rid");

	GDVIRTUAL_BIND(_font_set_msdf_size, "font_rid", "msdf_size");
	GDVIRTUAL_BIND(_font_get_msdf_size, "font_rid");

	GDVIRTUAL_BIND(_font_set_fixed_size, "font_rid", "fixed_size");
	GDVIRTUAL_BIND(_font_get_fixed_size, "font_rid");

	GDVIRTUAL_BIND(_font_set_fixed_size_scale_mode, "font_rid", "fixed_size_scale_mode");
	GDVIRTUAL_BIND(_font_get_fixed_size_scale_mode, "font_rid");

	GDVIRTUAL_BIND(_font_set_allow_system_fallback, "font_rid", "allow_system_fallback");
	GDVIRTUAL_BIND(_font_is_allow_system_fallback, "font_rid");
	GDVIRTUAL_BIND(_font_clear_system_fallback_cache);

	GDVIRTUAL_BIND(_font_set_force_autohinter, "font_rid", "force_autohinter");
	GDVIRTUAL_BIND(_font_is_force_autohinter, "font_rid");

	GDVIRTUAL_BIND(_font_set_modulate_color_glyphs, "font_rid", "modulate");
	GDVIRTUAL_BIND(_font_is_modulate_color_glyphs, "font_rid");

	GDVIRTUAL_BIND(_font_get_palette_count, "font_rid");
	GDVIRTUAL_BIND(_font_get_palette_name, "font_rid", "index");
	GDVIRTUAL_BIND(_font_get_palette_colors, "font_rid", "index");
	GDVIRTUAL_BIND(_font_set_palette_custom_colors, "font_rid", "colors");
	GDVIRTUAL_BIND(_font_get_palette_custom_colors, "font_rid");
	GDVIRTUAL_BIND(_font_get_used_palette, "font_rid");
	GDVIRTUAL_BIND(_font_set_used_palette, "font_rid", "index");

	GDVIRTUAL_BIND(_font_set_hinting, "font_rid", "hinting");
	GDVIRTUAL_BIND(_font_get_hinting, "font_rid");

	GDVIRTUAL_BIND(_font_set_subpixel_positioning, "font_rid", "subpixel_positioning");
	GDVIRTUAL_BIND(_font_get_subpixel_positioning, "font_rid");

	GDVIRTUAL_BIND(_font_set_keep_rounding_remainders, "font_rid", "keep_rounding_remainders");
	GDVIRTUAL_BIND(_font_get_keep_rounding_remainders, "font_rid");

	GDVIRTUAL_BIND(_font_set_embolden, "font_rid", "strength");
	GDVIRTUAL_BIND(_font_get_embolden, "font_rid");

	GDVIRTUAL_BIND(_font_set_spacing, "font_rid", "spacing", "value");
	GDVIRTUAL_BIND(_font_get_spacing, "font_rid", "spacing");

	GDVIRTUAL_BIND(_font_set_baseline_offset, "font_rid", "baseline_offset");
	GDVIRTUAL_BIND(_font_get_baseline_offset, "font_rid");

	GDVIRTUAL_BIND(_font_set_transform, "font_rid", "transform");
	GDVIRTUAL_BIND(_font_get_transform, "font_rid");

	GDVIRTUAL_BIND(_font_set_variation_coordinates, "font_rid", "variation_coordinates");
	GDVIRTUAL_BIND(_font_get_variation_coordinates, "font_rid");

#ifndef DISABLE_DEPRECATED
	GDVIRTUAL_BIND(_font_set_oversampling, "font_rid", "oversampling");
	GDVIRTUAL_BIND(_font_get_oversampling, "font_rid");
#endif

	GDVIRTUAL_BIND(_font_get_size_cache_list, "font_rid");
	GDVIRTUAL_BIND(_font_clear_size_cache, "font_rid");
	GDVIRTUAL_BIND(_font_remove_size_cache, "font_rid", "size");
	GDVIRTUAL_BIND(_font_get_size_cache_info, "font_rid");

	GDVIRTUAL_BIND(_font_set_ascent, "font_rid", "size", "ascent");
	GDVIRTUAL_BIND(_font_get_ascent, "font_rid", "size");

	GDVIRTUAL_BIND(_font_set_descent, "font_rid", "size", "descent");
	GDVIRTUAL_BIND(_font_get_descent, "font_rid", "size");

	GDVIRTUAL_BIND(_font_set_underline_position, "font_rid", "size", "underline_position");
	GDVIRTUAL_BIND(_font_get_underline_position, "font_rid", "size");

	GDVIRTUAL_BIND(_font_set_underline_thickness, "font_rid", "size", "underline_thickness");
	GDVIRTUAL_BIND(_font_get_underline_thickness, "font_rid", "size");

	GDVIRTUAL_BIND(_font_set_scale, "font_rid", "size", "scale");
	GDVIRTUAL_BIND(_font_get_scale, "font_rid", "size");

	GDVIRTUAL_BIND(_font_get_texture_count, "font_rid", "size");
	GDVIRTUAL_BIND(_font_clear_textures, "font_rid", "size");
	GDVIRTUAL_BIND(_font_remove_texture, "font_rid", "size", "texture_index");

	GDVIRTUAL_BIND(_font_set_texture_image, "font_rid", "size", "texture_index", "image");
	GDVIRTUAL_BIND(_font_get_texture_image, "font_rid", "size", "texture_index");

	GDVIRTUAL_BIND(_font_set_texture_offsets, "font_rid", "size", "texture_index", "offset");
	GDVIRTUAL_BIND(_font_get_texture_offsets, "font_rid", "size", "texture_index");

	GDVIRTUAL_BIND(_font_get_glyph_list, "font_rid", "size");
	GDVIRTUAL_BIND(_font_clear_glyphs, "font_rid", "size");
	GDVIRTUAL_BIND(_font_remove_glyph, "font_rid", "size", "glyph");

	GDVIRTUAL_BIND(_font_get_glyph_advance, "font_rid", "size", "glyph");
	GDVIRTUAL_BIND(_font_set_glyph_advance, "font_rid", "size", "glyph", "advance");

	GDVIRTUAL_BIND(_font_get_glyph_offset, "font_rid", "size", "glyph");
	GDVIRTUAL_BIND(_font_set_glyph_offset, "font_rid", "size", "glyph", "offset");

	GDVIRTUAL_BIND(_font_get_glyph_size, "font_rid", "size", "glyph");
	GDVIRTUAL_BIND(_font_set_glyph_size, "font_rid", "size", "glyph", "gl_size");

	GDVIRTUAL_BIND(_font_get_glyph_uv_rect, "font_rid", "size", "glyph");
	GDVIRTUAL_BIND(_font_set_glyph_uv_rect, "font_rid", "size", "glyph", "uv_rect");

	GDVIRTUAL_BIND(_font_get_glyph_texture_idx, "font_rid", "size", "glyph");
	GDVIRTUAL_BIND(_font_set_glyph_texture_idx, "font_rid", "size", "glyph", "texture_idx");

	GDVIRTUAL_BIND(_font_get_glyph_texture_rid, "font_rid", "size", "glyph");
	GDVIRTUAL_BIND(_font_get_glyph_texture_size, "font_rid", "size", "glyph");

	GDVIRTUAL_BIND(_font_get_glyph_contours, "font_rid", "size", "index");

	GDVIRTUAL_BIND(_font_get_kerning_list, "font_rid", "size");
	GDVIRTUAL_BIND(_font_clear_kerning_map, "font_rid", "size");
	GDVIRTUAL_BIND(_font_remove_kerning, "font_rid", "size", "glyph_pair");

	GDVIRTUAL_BIND(_font_set_kerning, "font_rid", "size", "glyph_pair", "kerning");
	GDVIRTUAL_BIND(_font_get_kerning, "font_rid", "size", "glyph_pair");

	GDVIRTUAL_BIND(_font_get_glyph_index, "font_rid", "size", "char", "variation_selector");
	GDVIRTUAL_BIND(_font_get_char_from_glyph_index, "font_rid", "size", "glyph_index");

	GDVIRTUAL_BIND(_font_has_char, "font_rid", "char");
	GDVIRTUAL_BIND(_font_get_supported_chars, "font_rid");
	GDVIRTUAL_BIND(_font_get_supported_glyphs, "font_rid");

	GDVIRTUAL_BIND(_font_render_range, "font_rid", "size", "start", "end");
	GDVIRTUAL_BIND(_font_render_glyph, "font_rid", "size", "index");

	GDVIRTUAL_BIND(_font_draw_glyph, "font_rid", "canvas", "size", "pos", "index", "color", "oversampling");
	GDVIRTUAL_BIND(_font_draw_glyph_outline, "font_rid", "canvas", "size", "outline_size", "pos", "index", "color", "oversampling");
#ifndef DISABLE_DEPRECATED
	GDVIRTUAL_BIND_COMPAT(_font_draw_glyph_bind_compat_104872, "font_rid", "canvas", "size", "pos", "index", "color");
	GDVIRTUAL_BIND_COMPAT(_font_draw_glyph_outline_bind_compat_104872, "font_rid", "canvas", "size", "outline_size", "pos", "index", "color");
#endif

	GDVIRTUAL_BIND(_font_is_language_supported, "font_rid", "language");
	GDVIRTUAL_BIND(_font_set_language_support_override, "font_rid", "language", "supported");
	GDVIRTUAL_BIND(_font_get_language_support_override, "font_rid", "language");
	GDVIRTUAL_BIND(_font_remove_language_support_override, "font_rid", "language");
	GDVIRTUAL_BIND(_font_get_language_support_overrides, "font_rid");

	GDVIRTUAL_BIND(_font_is_script_supported, "font_rid", "script");
	GDVIRTUAL_BIND(_font_set_script_support_override, "font_rid", "script", "supported");
	GDVIRTUAL_BIND(_font_get_script_support_override, "font_rid", "script");
	GDVIRTUAL_BIND(_font_remove_script_support_override, "font_rid", "script");
	GDVIRTUAL_BIND(_font_get_script_support_overrides, "font_rid");

	GDVIRTUAL_BIND(_font_set_opentype_feature_overrides, "font_rid", "overrides");
	GDVIRTUAL_BIND(_font_get_opentype_feature_overrides, "font_rid");

	GDVIRTUAL_BIND(_font_supported_feature_list, "font_rid");
	GDVIRTUAL_BIND(_font_supported_variation_list, "font_rid");

#ifndef DISABLE_DEPRECATED
	GDVIRTUAL_BIND(_font_get_global_oversampling);
	GDVIRTUAL_BIND(_font_set_global_oversampling, "oversampling");
#endif
	GDVIRTUAL_BIND(_reference_oversampling_level, "oversampling");
	GDVIRTUAL_BIND(_unreference_oversampling_level, "oversampling");

	GDVIRTUAL_BIND(_get_hex_code_box_size, "size", "index");
	GDVIRTUAL_BIND(_draw_hex_code_box, "canvas", "size", "pos", "index", "color");

	/* Shaped text buffer interface */

	GDVIRTUAL_BIND(_create_shaped_text, "direction", "orientation");

	GDVIRTUAL_BIND(_shaped_text_clear, "shaped");
	GDVIRTUAL_BIND(_shaped_text_duplicate, "shaped");

	GDVIRTUAL_BIND(_shaped_text_set_direction, "shaped", "direction");
	GDVIRTUAL_BIND(_shaped_text_get_direction, "shaped");
	GDVIRTUAL_BIND(_shaped_text_get_inferred_direction, "shaped");

	GDVIRTUAL_BIND(_shaped_text_set_bidi_override, "shaped", "override");

	GDVIRTUAL_BIND(_shaped_text_set_custom_punctuation, "shaped", "punct");
	GDVIRTUAL_BIND(_shaped_text_get_custom_punctuation, "shaped");

	GDVIRTUAL_BIND(_shaped_text_set_custom_ellipsis, "shaped", "char");
	GDVIRTUAL_BIND(_shaped_text_get_custom_ellipsis, "shaped");

	GDVIRTUAL_BIND(_shaped_text_set_orientation, "shaped", "orientation");
	GDVIRTUAL_BIND(_shaped_text_get_orientation, "shaped");

	GDVIRTUAL_BIND(_shaped_text_set_preserve_invalid, "shaped", "enabled");
	GDVIRTUAL_BIND(_shaped_text_get_preserve_invalid, "shaped");

	GDVIRTUAL_BIND(_shaped_text_set_preserve_control, "shaped", "enabled");
	GDVIRTUAL_BIND(_shaped_text_get_preserve_control, "shaped");

	GDVIRTUAL_BIND(_shaped_text_set_spacing, "shaped", "spacing", "value");
	GDVIRTUAL_BIND(_shaped_text_get_spacing, "shaped", "spacing");

	GDVIRTUAL_BIND(_shaped_text_add_string, "shaped", "text", "fonts", "size", "opentype_features", "language", "meta");
	GDVIRTUAL_BIND(_shaped_text_add_object, "shaped", "key", "size", "inline_align", "length", "baseline");
	GDVIRTUAL_BIND(_shaped_text_resize_object, "shaped", "key", "size", "inline_align", "baseline");
	GDVIRTUAL_BIND(_shaped_text_has_object, "shaped", "key");
	GDVIRTUAL_BIND(_shaped_get_text, "shaped");

	GDVIRTUAL_BIND(_shaped_get_span_count, "shaped");
	GDVIRTUAL_BIND(_shaped_get_span_meta, "shaped", "index");
	GDVIRTUAL_BIND(_shaped_get_span_embedded_object, "shaped", "index");
	GDVIRTUAL_BIND(_shaped_get_span_text, "shaped", "index");
	GDVIRTUAL_BIND(_shaped_get_span_object, "shaped", "index");
	GDVIRTUAL_BIND(_shaped_set_span_update_font, "shaped", "index", "fonts", "size", "opentype_features");

	GDVIRTUAL_BIND(_shaped_get_run_count, "shaped");
	GDVIRTUAL_BIND(_shaped_get_run_text, "shaped", "index");
	GDVIRTUAL_BIND(_shaped_get_run_range, "shaped", "index");
	GDVIRTUAL_BIND(_shaped_get_run_glyph_range, "shaped", "index");
	GDVIRTUAL_BIND(_shaped_get_run_font_rid, "shaped", "index");
	GDVIRTUAL_BIND(_shaped_get_run_font_size, "shaped", "index");
	GDVIRTUAL_BIND(_shaped_get_run_language, "shaped", "index");
	GDVIRTUAL_BIND(_shaped_get_run_direction, "shaped", "index");
	GDVIRTUAL_BIND(_shaped_get_run_object, "shaped", "index");

	GDVIRTUAL_BIND(_shaped_text_substr, "shaped", "start", "length");
	GDVIRTUAL_BIND(_shaped_text_get_parent, "shaped");

	GDVIRTUAL_BIND(_shaped_text_fit_to_width, "shaped", "width", "justification_flags");
	GDVIRTUAL_BIND(_shaped_text_tab_align, "shaped", "tab_stops");

	GDVIRTUAL_BIND(_shaped_text_shape, "shaped");
	GDVIRTUAL_BIND(_shaped_text_update_breaks, "shaped");
	GDVIRTUAL_BIND(_shaped_text_update_justification_ops, "shaped");

	GDVIRTUAL_BIND(_shaped_text_is_ready, "shaped");

	GDVIRTUAL_BIND(_shaped_text_get_glyphs, "shaped");
	GDVIRTUAL_BIND(_shaped_text_sort_logical, "shaped");
	GDVIRTUAL_BIND(_shaped_text_get_glyph_count, "shaped");

	GDVIRTUAL_BIND(_shaped_text_get_range, "shaped");

	GDVIRTUAL_BIND(_shaped_text_get_line_breaks_adv, "shaped", "width", "start", "once", "break_flags");
	GDVIRTUAL_BIND(_shaped_text_get_line_breaks, "shaped", "width", "start", "break_flags");
	GDVIRTUAL_BIND(_shaped_text_get_word_breaks, "shaped", "grapheme_flags", "skip_grapheme_flags");

	GDVIRTUAL_BIND(_shaped_text_get_trim_pos, "shaped");
	GDVIRTUAL_BIND(_shaped_text_get_ellipsis_pos, "shaped");
	GDVIRTUAL_BIND(_shaped_text_get_ellipsis_glyph_count, "shaped");
	GDVIRTUAL_BIND(_shaped_text_get_ellipsis_glyphs, "shaped");

	GDVIRTUAL_BIND(_shaped_text_overrun_trim_to_width, "shaped", "width", "trim_flags");

	GDVIRTUAL_BIND(_shaped_text_get_objects, "shaped");
	GDVIRTUAL_BIND(_shaped_text_get_object_rect, "shaped", "key");
	GDVIRTUAL_BIND(_shaped_text_get_object_range, "shaped", "key");
	GDVIRTUAL_BIND(_shaped_text_get_object_glyph, "shaped", "key");

	GDVIRTUAL_BIND(_shaped_text_get_size, "shaped");
	GDVIRTUAL_BIND(_shaped_text_get_ascent, "shaped");
	GDVIRTUAL_BIND(_shaped_text_get_descent, "shaped");
	GDVIRTUAL_BIND(_shaped_text_get_width, "shaped");
	GDVIRTUAL_BIND(_shaped_text_get_underline_position, "shaped");
	GDVIRTUAL_BIND(_shaped_text_get_underline_thickness, "shaped");

	GDVIRTUAL_BIND(_shaped_text_get_dominant_direction_in_range, "shaped", "start", "end");

	GDVIRTUAL_BIND(_shaped_text_get_carets, "shaped", "position", "r_caret");
	GDVIRTUAL_BIND(_shaped_text_get_selection, "shaped", "start", "end");

	GDVIRTUAL_BIND(_shaped_text_hit_test_grapheme, "shaped", "coord");
	GDVIRTUAL_BIND(_shaped_text_hit_test_position, "shaped", "coord");

	GDVIRTUAL_BIND(_shaped_text_draw, "shaped", "canvas", "pos", "clip_l", "clip_r", "color", "oversampling");
	GDVIRTUAL_BIND(_shaped_text_draw_outline, "shaped", "canvas", "pos", "clip_l", "clip_r", "outline_size", "color", "oversampling");
#ifndef DISABLE_DEPRECATED
	GDVIRTUAL_BIND_COMPAT(_shaped_text_draw_bind_compat_104872, "shaped", "canvas", "pos", "clip_l", "clip_r", "color");
	GDVIRTUAL_BIND_COMPAT(_shaped_text_draw_outline_bind_compat_104872, "shaped", "canvas", "pos", "clip_l", "clip_r", "outline_size", "color");
#endif

	GDVIRTUAL_BIND(_shaped_text_get_grapheme_bounds, "shaped", "pos");
	GDVIRTUAL_BIND(_shaped_text_next_grapheme_pos, "shaped", "pos");
	GDVIRTUAL_BIND(_shaped_text_prev_grapheme_pos, "shaped", "pos");

	GDVIRTUAL_BIND(_shaped_text_get_character_breaks, "shaped");
	GDVIRTUAL_BIND(_shaped_text_next_character_pos, "shaped", "pos");
	GDVIRTUAL_BIND(_shaped_text_prev_character_pos, "shaped", "pos");
	GDVIRTUAL_BIND(_shaped_text_closest_character_pos, "shaped", "pos");

#ifndef DISABLE_DEPRECATED
	GDVIRTUAL_BIND(_format_number, "number", "language");
	GDVIRTUAL_BIND(_parse_number, "number", "language");
	GDVIRTUAL_BIND(_percent_sign, "language");
#endif

	GDVIRTUAL_BIND(_strip_diacritics, "string");
	GDVIRTUAL_BIND(_is_valid_identifier, "string");
	GDVIRTUAL_BIND(_is_valid_letter, "unicode");

	GDVIRTUAL_BIND(_string_get_word_breaks, "string", "language", "chars_per_line");
	GDVIRTUAL_BIND(_string_get_character_breaks, "string", "language");

	GDVIRTUAL_BIND(_is_confusable, "string", "dict");
	GDVIRTUAL_BIND(_spoof_check, "string");

	GDVIRTUAL_BIND(_string_to_upper, "string", "language");
	GDVIRTUAL_BIND(_string_to_lower, "string", "language");
	GDVIRTUAL_BIND(_string_to_title, "string", "language");

	GDVIRTUAL_BIND(_parse_structured_text, "parser_type", "args", "text");

	GDVIRTUAL_BIND(_cleanup);
}

bool TextServerExtension::has_feature(Feature p_feature) const {
	bool feature_supported = false;
	GDVIRTUAL_CALL(_has_feature, p_feature, feature_supported);
	return feature_supported;
}

String TextServerExtension::get_name() const {
	String server_name = "Unknown";
	GDVIRTUAL_CALL(_get_name, server_name);
	return server_name;
}

String TextServerExtension::get_short_name() const {
	String ret = "unknown";
	GDVIRTUAL_CALL(_get_short_name, ret);
	if (ret == "unknown") {
		// Fall back to a simplified version of the full name if not overridden.
		ret = get_name().to_lower().replace_char(' ', '_');
	}
	return ret;
}

int64_t TextServerExtension::get_features() const {
	int64_t feature_flags = 0;
	GDVIRTUAL_CALL(_get_features, feature_flags);
	return feature_flags;
}

void TextServerExtension::free_rid(const RID &p_rid) {
	GDVIRTUAL_CALL(_free_rid, p_rid);
}

bool TextServerExtension::has(const RID &p_rid) {
	bool owns_rid = false;
	GDVIRTUAL_CALL(_has, p_rid, owns_rid);
	return owns_rid;
}

bool TextServerExtension::load_support_data(const String &p_filename) {
	bool support_data_loaded = false;
	GDVIRTUAL_CALL(_load_support_data, p_filename, support_data_loaded);
	return support_data_loaded;
}

String TextServerExtension::get_support_data_filename() const {
	String support_data_filename;
	GDVIRTUAL_CALL(_get_support_data_filename, support_data_filename);
	return support_data_filename;
}

String TextServerExtension::get_support_data_info() const {
	String support_data_info;
	GDVIRTUAL_CALL(_get_support_data_info, support_data_info);
	return support_data_info;
}

bool TextServerExtension::save_support_data(const String &p_filename) const {
	bool support_data_saved = false;
	GDVIRTUAL_CALL(_save_support_data, p_filename, support_data_saved);
	return support_data_saved;
}

PackedByteArray TextServerExtension::get_support_data() const {
	PackedByteArray support_data;
	GDVIRTUAL_CALL(_get_support_data, support_data);
	return support_data;
}

bool TextServerExtension::is_locale_using_support_data(const String &p_locale) const {
	bool uses_support_data = false;
	GDVIRTUAL_CALL(_is_locale_using_support_data, p_locale, uses_support_data);
	return uses_support_data;
}

bool TextServerExtension::is_locale_right_to_left(const String &p_locale) const {
	bool locale_is_rtl = false;
	GDVIRTUAL_CALL(_is_locale_right_to_left, p_locale, locale_is_rtl);
	return locale_is_rtl;
}

int64_t TextServerExtension::name_to_tag(const String &p_name) const {
	int64_t tag_value = 0;
	if (GDVIRTUAL_CALL(_name_to_tag, p_name, tag_value)) {
		return tag_value;
	}
	return TextServer::name_to_tag(p_name);
}

String TextServerExtension::tag_to_name(int64_t p_tag) const {
	String tag_name;
	if (GDVIRTUAL_CALL(_tag_to_name, p_tag, tag_name)) {
		return tag_name;
	}
	return TextServer::tag_to_name(p_tag);
}

/*************************************************************************/
/* Font                                                                  */
/*************************************************************************/

RID TextServerExtension::create_font() {
	RID font_rid;
	GDVIRTUAL_CALL(_create_font, font_rid);
	return font_rid;
}

RID TextServerExtension::create_font_linked_variation(const RID &p_font_rid) {
	RID variation_rid;
	GDVIRTUAL_CALL(_create_font_linked_variation, p_font_rid, variation_rid);
	return variation_rid;
}

void TextServerExtension::font_set_data(const RID &p_font_rid, const PackedByteArray &p_data) {
	GDVIRTUAL_CALL(_font_set_data, p_font_rid, p_data);
}

void TextServerExtension::font_set_data_ptr(const RID &p_font_rid, const uint8_t *p_data_ptr, int64_t p_data_size) {
	GDVIRTUAL_CALL(_font_set_data_ptr, p_font_rid, p_data_ptr, p_data_size);
}

bool TextServerExtension::font_validate(const RID &p_font_rid) const {
	bool font_valid = false;
	GDVIRTUAL_CALL(_font_validate, p_font_rid, font_valid);
	return font_valid;
}

void TextServerExtension::font_set_face_index(const RID &p_font_rid, int64_t p_index) {
	GDVIRTUAL_CALL(_font_set_face_index, p_font_rid, p_index);
}

int64_t TextServerExtension::font_get_face_index(const RID &p_font_rid) const {
	int64_t face_index = 0;
	GDVIRTUAL_CALL(_font_get_face_index, p_font_rid, face_index);
	return face_index;
}

int64_t TextServerExtension::font_get_face_count(const RID &p_font_rid) const {
	int64_t face_count = 1;
	GDVIRTUAL_CALL(_font_get_face_count, p_font_rid, face_count);
	return face_count;
}

void TextServerExtension::font_set_style(const RID &p_font_rid, BitField<TextServer::FontStyle> p_style) {
	GDVIRTUAL_CALL(_font_set_style, p_font_rid, p_style);
}

BitField<TextServer::FontStyle> TextServerExtension::font_get_style(const RID &p_font_rid) const {
	BitField<TextServer::FontStyle> style_flags = 0;
	GDVIRTUAL_CALL(_font_get_style, p_font_rid, style_flags);
	return style_flags;
}

void TextServerExtension::font_set_style_name(const RID &p_font_rid, const String &p_name) {
	GDVIRTUAL_CALL(_font_set_style_name, p_font_rid, p_name);
}

String TextServerExtension::font_get_style_name(const RID &p_font_rid) const {
	String style_name;
	GDVIRTUAL_CALL(_font_get_style_name, p_font_rid, style_name);
	return style_name;
}

void TextServerExtension::font_set_weight(const RID &p_font_rid, int64_t p_weight) {
	GDVIRTUAL_CALL(_font_set_weight, p_font_rid, p_weight);
}

int64_t TextServerExtension::font_get_weight(const RID &p_font_rid) const {
	int64_t font_weight = 400;
	GDVIRTUAL_CALL(_font_get_weight, p_font_rid, font_weight);
	return font_weight;
}

void TextServerExtension::font_set_stretch(const RID &p_font_rid, int64_t p_stretch) {
	GDVIRTUAL_CALL(_font_set_stretch, p_font_rid, p_stretch);
}

int64_t TextServerExtension::font_get_stretch(const RID &p_font_rid) const {
	int64_t font_stretch = 100;
	GDVIRTUAL_CALL(_font_get_stretch, p_font_rid, font_stretch);
	return font_stretch;
}

void TextServerExtension::font_set_name(const RID &p_font_rid, const String &p_name) {
	GDVIRTUAL_CALL(_font_set_name, p_font_rid, p_name);
}

String TextServerExtension::font_get_name(const RID &p_font_rid) const {
	String font_name;
	GDVIRTUAL_CALL(_font_get_name, p_font_rid, font_name);
	return font_name;
}

Dictionary TextServerExtension::font_get_ot_name_strings(const RID &p_font_rid) const {
	Dictionary opentype_names;
	GDVIRTUAL_CALL(_font_get_ot_name_strings, p_font_rid, opentype_names);
	return opentype_names;
}

void TextServerExtension::font_set_antialiasing(const RID &p_font_rid, TextServer::FontAntialiasing p_antialiasing) {
	GDVIRTUAL_CALL(_font_set_antialiasing, p_font_rid, p_antialiasing);
}

TextServer::FontAntialiasing TextServerExtension::font_get_antialiasing(const RID &p_font_rid) const {
	TextServer::FontAntialiasing antialiasing_mode = TextServer::FONT_ANTIALIASING_NONE;
	GDVIRTUAL_CALL(_font_get_antialiasing, p_font_rid, antialiasing_mode);
	return antialiasing_mode;
}

void TextServerExtension::font_set_disable_embedded_bitmaps(const RID &p_font_rid, bool p_disable_embedded_bitmaps) {
	GDVIRTUAL_CALL(_font_set_disable_embedded_bitmaps, p_font_rid, p_disable_embedded_bitmaps);
}

bool TextServerExtension::font_get_disable_embedded_bitmaps(const RID &p_font_rid) const {
	bool embedded_bitmaps_disabled = false;
	GDVIRTUAL_CALL(_font_get_disable_embedded_bitmaps, p_font_rid, embedded_bitmaps_disabled);
	return embedded_bitmaps_disabled;
}

void TextServerExtension::font_set_generate_mipmaps(const RID &p_font_rid, bool p_generate_mipmaps) {
	GDVIRTUAL_CALL(_font_set_generate_mipmaps, p_font_rid, p_generate_mipmaps);
}

bool TextServerExtension::font_get_generate_mipmaps(const RID &p_font_rid) const {
	bool mipmap_generation_enabled = false;
	GDVIRTUAL_CALL(_font_get_generate_mipmaps, p_font_rid, mipmap_generation_enabled);
	return mipmap_generation_enabled;
}

void TextServerExtension::font_set_multichannel_signed_distance_field(const RID &p_font_rid, bool p_msdf) {
	GDVIRTUAL_CALL(_font_set_multichannel_signed_distance_field, p_font_rid, p_msdf);
}

bool TextServerExtension::font_is_multichannel_signed_distance_field(const RID &p_font_rid) const {
	bool uses_msdf = false;
	GDVIRTUAL_CALL(_font_is_multichannel_signed_distance_field, p_font_rid, uses_msdf);
	return uses_msdf;
}

void TextServerExtension::font_set_msdf_pixel_range(const RID &p_font_rid, int64_t p_msdf_pixel_range) {
	GDVIRTUAL_CALL(_font_set_msdf_pixel_range, p_font_rid, p_msdf_pixel_range);
}

int64_t TextServerExtension::font_get_msdf_pixel_range(const RID &p_font_rid) const {
	int64_t msdf_pixel_range = 0;
	GDVIRTUAL_CALL(_font_get_msdf_pixel_range, p_font_rid, msdf_pixel_range);
	return msdf_pixel_range;
}

void TextServerExtension::font_set_msdf_size(const RID &p_font_rid, int64_t p_msdf_size) {
	GDVIRTUAL_CALL(_font_set_msdf_size, p_font_rid, p_msdf_size);
}

int64_t TextServerExtension::font_get_msdf_size(const RID &p_font_rid) const {
	int64_t msdf_source_size = 0;
	GDVIRTUAL_CALL(_font_get_msdf_size, p_font_rid, msdf_source_size);
	return msdf_source_size;
}

void TextServerExtension::font_set_fixed_size(const RID &p_font_rid, int64_t p_fixed_size) {
	GDVIRTUAL_CALL(_font_set_fixed_size, p_font_rid, p_fixed_size);
}

int64_t TextServerExtension::font_get_fixed_size(const RID &p_font_rid) const {
	int64_t fixed_size = 0;
	GDVIRTUAL_CALL(_font_get_fixed_size, p_font_rid, fixed_size);
	return fixed_size;
}

void TextServerExtension::font_set_fixed_size_scale_mode(const RID &p_font_rid, TextServer::FixedSizeScaleMode p_fixed_size_scale_mode) {
	GDVIRTUAL_CALL(_font_set_fixed_size_scale_mode, p_font_rid, p_fixed_size_scale_mode);
}

TextServer::FixedSizeScaleMode TextServerExtension::font_get_fixed_size_scale_mode(const RID &p_font_rid) const {
	FixedSizeScaleMode fixed_size_scale_mode = FIXED_SIZE_SCALE_DISABLE;
	GDVIRTUAL_CALL(_font_get_fixed_size_scale_mode, p_font_rid, fixed_size_scale_mode);
	return fixed_size_scale_mode;
}

void TextServerExtension::font_set_allow_system_fallback(const RID &p_font_rid, bool p_allow_system_fallback) {
	GDVIRTUAL_CALL(_font_set_allow_system_fallback, p_font_rid, p_allow_system_fallback);
}

bool TextServerExtension::font_is_allow_system_fallback(const RID &p_font_rid) const {
	bool system_fallback_allowed = false;
	GDVIRTUAL_CALL(_font_is_allow_system_fallback, p_font_rid, system_fallback_allowed);
	return system_fallback_allowed;
}

void TextServerExtension::font_clear_system_fallback_cache() {
	GDVIRTUAL_CALL(_font_clear_system_fallback_cache);
}

void TextServerExtension::font_set_force_autohinter(const RID &p_font_rid, bool p_force_autohinter) {
	GDVIRTUAL_CALL(_font_set_force_autohinter, p_font_rid, p_force_autohinter);
}

bool TextServerExtension::font_is_force_autohinter(const RID &p_font_rid) const {
	bool autohinter_forced = false;
	GDVIRTUAL_CALL(_font_is_force_autohinter, p_font_rid, autohinter_forced);
	return autohinter_forced;
}

void TextServerExtension::font_set_modulate_color_glyphs(const RID &p_font_rid, bool p_modulate) {
	GDVIRTUAL_CALL(_font_set_modulate_color_glyphs, p_font_rid, p_modulate);
}

bool TextServerExtension::font_is_modulate_color_glyphs(const RID &p_font_rid) const {
	bool color_glyph_modulation_enabled = false;
	GDVIRTUAL_CALL(_font_is_modulate_color_glyphs, p_font_rid, color_glyph_modulation_enabled);
	return color_glyph_modulation_enabled;
}

int64_t TextServerExtension::font_get_palette_count(const RID &p_font_rid) const {
	int64_t palette_count = 0;
	GDVIRTUAL_CALL(_font_get_palette_count, p_font_rid, palette_count);
	return palette_count;
}

String TextServerExtension::font_get_palette_name(const RID &p_font_rid, int64_t p_index) const {
	String palette_name;
	GDVIRTUAL_CALL(_font_get_palette_name, p_font_rid, p_index, palette_name);
	return palette_name;
}
Vector<Color> TextServerExtension::font_get_palette_colors(const RID &p_font_rid, int64_t p_index) const {
	Vector<Color> palette_colors;
	GDVIRTUAL_CALL(_font_get_palette_colors, p_font_rid, p_index, palette_colors);
	return palette_colors;
}

void TextServerExtension::font_set_palette_custom_colors(const RID &p_font_rid, const Vector<Color> &p_colors) {
	GDVIRTUAL_CALL(_font_set_palette_custom_colors, p_font_rid, p_colors);
}

Vector<Color> TextServerExtension::font_get_palette_custom_colors(const RID &p_font_rid) const {
	Vector<Color> custom_palette_colors;
	GDVIRTUAL_CALL(_font_get_palette_custom_colors, p_font_rid, custom_palette_colors);
	return custom_palette_colors;
}

int64_t TextServerExtension::font_get_used_palette(const RID &p_font_rid) const {
	int64_t palette_index = 0;
	GDVIRTUAL_CALL(_font_get_used_palette, p_font_rid, palette_index);
	return palette_index;
}

void TextServerExtension::font_set_used_palette(const RID &p_font_rid, int64_t p_index) {
	GDVIRTUAL_CALL(_font_set_used_palette, p_font_rid, p_index);
}

void TextServerExtension::font_set_hinting(const RID &p_font_rid, TextServer::Hinting p_hinting) {
	GDVIRTUAL_CALL(_font_set_hinting, p_font_rid, p_hinting);
}

TextServer::Hinting TextServerExtension::font_get_hinting(const RID &p_font_rid) const {
	TextServer::Hinting hinting_mode = TextServer::HINTING_NONE;
	GDVIRTUAL_CALL(_font_get_hinting, p_font_rid, hinting_mode);
	return hinting_mode;
}

void TextServerExtension::font_set_subpixel_positioning(const RID &p_font_rid, TextServer::SubpixelPositioning p_subpixel) {
	GDVIRTUAL_CALL(_font_set_subpixel_positioning, p_font_rid, p_subpixel);
}

TextServer::SubpixelPositioning TextServerExtension::font_get_subpixel_positioning(const RID &p_font_rid) const {
	TextServer::SubpixelPositioning subpixel_positioning = TextServer::SUBPIXEL_POSITIONING_DISABLED;
	GDVIRTUAL_CALL(_font_get_subpixel_positioning, p_font_rid, subpixel_positioning);
	return subpixel_positioning;
}

void TextServerExtension::font_set_keep_rounding_remainders(const RID &p_font_rid, bool p_keep_rounding_remainders) {
	GDVIRTUAL_CALL(_font_set_keep_rounding_remainders, p_font_rid, p_keep_rounding_remainders);
}

bool TextServerExtension::font_get_keep_rounding_remainders(const RID &p_font_rid) const {
	bool keeps_rounding_remainders = true;
	GDVIRTUAL_CALL(_font_get_keep_rounding_remainders, p_font_rid, keeps_rounding_remainders);
	return keeps_rounding_remainders;
}

void TextServerExtension::font_set_embolden(const RID &p_font_rid, double p_strength) {
	GDVIRTUAL_CALL(_font_set_embolden, p_font_rid, p_strength);
}

double TextServerExtension::font_get_embolden(const RID &p_font_rid) const {
	double embolden_strength = 0;
	GDVIRTUAL_CALL(_font_get_embolden, p_font_rid, embolden_strength);
	return embolden_strength;
}

void TextServerExtension::font_set_spacing(const RID &p_font_rid, SpacingType p_spacing, int64_t p_value) {
	GDVIRTUAL_CALL(_font_set_spacing, p_font_rid, p_spacing, p_value);
}

int64_t TextServerExtension::font_get_spacing(const RID &p_font_rid, SpacingType p_spacing) const {
	int64_t font_spacing = 0;
	GDVIRTUAL_CALL(_font_get_spacing, p_font_rid, p_spacing, font_spacing);
	return font_spacing;
}

void TextServerExtension::font_set_baseline_offset(const RID &p_font_rid, double p_baseline_offset) {
	GDVIRTUAL_CALL(_font_set_baseline_offset, p_font_rid, p_baseline_offset);
}

double TextServerExtension::font_get_baseline_offset(const RID &p_font_rid) const {
	double baseline_offset = 0.0;
	GDVIRTUAL_CALL(_font_get_baseline_offset, p_font_rid, baseline_offset);
	return baseline_offset;
}

void TextServerExtension::font_set_transform(const RID &p_font_rid, const Transform2D &p_transform) {
	GDVIRTUAL_CALL(_font_set_transform, p_font_rid, p_transform);
}

Transform2D TextServerExtension::font_get_transform(const RID &p_font_rid) const {
	Transform2D font_transform;
	GDVIRTUAL_CALL(_font_get_transform, p_font_rid, font_transform);
	return font_transform;
}

void TextServerExtension::font_set_variation_coordinates(const RID &p_font_rid, const Dictionary &p_variation_coordinates) {
	GDVIRTUAL_CALL(_font_set_variation_coordinates, p_font_rid, p_variation_coordinates);
}

Dictionary TextServerExtension::font_get_variation_coordinates(const RID &p_font_rid) const {
	Dictionary variation_coordinates;
	GDVIRTUAL_CALL(_font_get_variation_coordinates, p_font_rid, variation_coordinates);
	return variation_coordinates;
}

void TextServerExtension::font_set_oversampling(const RID &p_font_rid, double p_oversampling) {
	GDVIRTUAL_CALL(_font_set_oversampling, p_font_rid, p_oversampling);
}

double TextServerExtension::font_get_oversampling(const RID &p_font_rid) const {
	double oversampling_factor = -1.0;
	GDVIRTUAL_CALL(_font_get_oversampling, p_font_rid, oversampling_factor);
	return oversampling_factor;
}

TypedArray<Vector2i> TextServerExtension::font_get_size_cache_list(const RID &p_font_rid) const {
	TypedArray<Vector2i> size_cache_keys;
	GDVIRTUAL_CALL(_font_get_size_cache_list, p_font_rid, size_cache_keys);
	return size_cache_keys;
}

void TextServerExtension::font_clear_size_cache(const RID &p_font_rid) {
	GDVIRTUAL_CALL(_font_clear_size_cache, p_font_rid);
}

void TextServerExtension::font_remove_size_cache(const RID &p_font_rid, const Vector2i &p_size) {
	GDVIRTUAL_CALL(_font_remove_size_cache, p_font_rid, p_size);
}

TypedArray<Dictionary> TextServerExtension::font_get_size_cache_info(const RID &p_font_rid) const {
	TypedArray<Dictionary> size_cache_info;
	GDVIRTUAL_CALL(_font_get_size_cache_info, p_font_rid, size_cache_info);
	return size_cache_info;
}

void TextServerExtension::font_set_ascent(const RID &p_font_rid, int64_t p_size, double p_ascent) {
	GDVIRTUAL_CALL(_font_set_ascent, p_font_rid, p_size, p_ascent);
}

double TextServerExtension::font_get_ascent(const RID &p_font_rid, int64_t p_size) const {
	double font_ascent = 0;
	GDVIRTUAL_CALL(_font_get_ascent, p_font_rid, p_size, font_ascent);
	return font_ascent;
}

void TextServerExtension::font_set_descent(const RID &p_font_rid, int64_t p_size, double p_descent) {
	GDVIRTUAL_CALL(_font_set_descent, p_font_rid, p_size, p_descent);
}

double TextServerExtension::font_get_descent(const RID &p_font_rid, int64_t p_size) const {
	double font_descent = 0;
	GDVIRTUAL_CALL(_font_get_descent, p_font_rid, p_size, font_descent);
	return font_descent;
}

void TextServerExtension::font_set_underline_position(const RID &p_font_rid, int64_t p_size, double p_underline_position) {
	GDVIRTUAL_CALL(_font_set_underline_position, p_font_rid, p_size, p_underline_position);
}

double TextServerExtension::font_get_underline_position(const RID &p_font_rid, int64_t p_size) const {
	double underline_position = 0;
	GDVIRTUAL_CALL(_font_get_underline_position, p_font_rid, p_size, underline_position);
	return underline_position;
}

void TextServerExtension::font_set_underline_thickness(const RID &p_font_rid, int64_t p_size, double p_underline_thickness) {
	GDVIRTUAL_CALL(_font_set_underline_thickness, p_font_rid, p_size, p_underline_thickness);
}

double TextServerExtension::font_get_underline_thickness(const RID &p_font_rid, int64_t p_size) const {
	double underline_thickness = 0;
	GDVIRTUAL_CALL(_font_get_underline_thickness, p_font_rid, p_size, underline_thickness);
	return underline_thickness;
}

void TextServerExtension::font_set_scale(const RID &p_font_rid, int64_t p_size, double p_scale) {
	GDVIRTUAL_CALL(_font_set_scale, p_font_rid, p_size, p_scale);
}

double TextServerExtension::font_get_scale(const RID &p_font_rid, int64_t p_size) const {
	double font_scale = 0;
	GDVIRTUAL_CALL(_font_get_scale, p_font_rid, p_size, font_scale);
	return font_scale;
}

int64_t TextServerExtension::font_get_texture_count(const RID &p_font_rid, const Vector2i &p_size) const {
	int64_t texture_count = 0;
	GDVIRTUAL_CALL(_font_get_texture_count, p_font_rid, p_size, texture_count);
	return texture_count;
}

void TextServerExtension::font_clear_textures(const RID &p_font_rid, const Vector2i &p_size) {
	GDVIRTUAL_CALL(_font_clear_textures, p_font_rid, p_size);
}

void TextServerExtension::font_remove_texture(const RID &p_font_rid, const Vector2i &p_size, int64_t p_texture_index) {
	GDVIRTUAL_CALL(_font_remove_texture, p_font_rid, p_size, p_texture_index);
}

void TextServerExtension::font_set_texture_image(const RID &p_font_rid, const Vector2i &p_size, int64_t p_texture_index, const Ref<Image> &p_image) {
	GDVIRTUAL_CALL(_font_set_texture_image, p_font_rid, p_size, p_texture_index, p_image);
}

Ref<Image> TextServerExtension::font_get_texture_image(const RID &p_font_rid, const Vector2i &p_size, int64_t p_texture_index) const {
	Ref<Image> texture_image;
	GDVIRTUAL_CALL(_font_get_texture_image, p_font_rid, p_size, p_texture_index, texture_image);
	return texture_image;
}

void TextServerExtension::font_set_texture_offsets(const RID &p_font_rid, const Vector2i &p_size, int64_t p_texture_index, const PackedInt32Array &p_offset) {
	GDVIRTUAL_CALL(_font_set_texture_offsets, p_font_rid, p_size, p_texture_index, p_offset);
}

PackedInt32Array TextServerExtension::font_get_texture_offsets(const RID &p_font_rid, const Vector2i &p_size, int64_t p_texture_index) const {
	PackedInt32Array texture_offsets;
	GDVIRTUAL_CALL(_font_get_texture_offsets, p_font_rid, p_size, p_texture_index, texture_offsets);
	return texture_offsets;
}

PackedInt32Array TextServerExtension::font_get_glyph_list(const RID &p_font_rid, const Vector2i &p_size) const {
	PackedInt32Array cached_glyph_indices;
	GDVIRTUAL_CALL(_font_get_glyph_list, p_font_rid, p_size, cached_glyph_indices);
	return cached_glyph_indices;
}

void TextServerExtension::font_clear_glyphs(const RID &p_font_rid, const Vector2i &p_size) {
	GDVIRTUAL_CALL(_font_clear_glyphs, p_font_rid, p_size);
}

void TextServerExtension::font_remove_glyph(const RID &p_font_rid, const Vector2i &p_size, int64_t p_glyph) {
	GDVIRTUAL_CALL(_font_remove_glyph, p_font_rid, p_size, p_glyph);
}

Vector2 TextServerExtension::font_get_glyph_advance(const RID &p_font_rid, int64_t p_size, int64_t p_glyph) const {
	Vector2 glyph_advance;
	GDVIRTUAL_CALL(_font_get_glyph_advance, p_font_rid, p_size, p_glyph, glyph_advance);
	return glyph_advance;
}

void TextServerExtension::font_set_glyph_advance(const RID &p_font_rid, int64_t p_size, int64_t p_glyph, const Vector2 &p_advance) {
	GDVIRTUAL_CALL(_font_set_glyph_advance, p_font_rid, p_size, p_glyph, p_advance);
}

Vector2 TextServerExtension::font_get_glyph_offset(const RID &p_font_rid, const Vector2i &p_size, int64_t p_glyph) const {
	Vector2 glyph_offset;
	GDVIRTUAL_CALL(_font_get_glyph_offset, p_font_rid, p_size, p_glyph, glyph_offset);
	return glyph_offset;
}

void TextServerExtension::font_set_glyph_offset(const RID &p_font_rid, const Vector2i &p_size, int64_t p_glyph, const Vector2 &p_offset) {
	GDVIRTUAL_CALL(_font_set_glyph_offset, p_font_rid, p_size, p_glyph, p_offset);
}

Vector2 TextServerExtension::font_get_glyph_size(const RID &p_font_rid, const Vector2i &p_size, int64_t p_glyph) const {
	Vector2 glyph_size;
	GDVIRTUAL_CALL(_font_get_glyph_size, p_font_rid, p_size, p_glyph, glyph_size);
	return glyph_size;
}

void TextServerExtension::font_set_glyph_size(const RID &p_font_rid, const Vector2i &p_size, int64_t p_glyph, const Vector2 &p_gl_size) {
	GDVIRTUAL_CALL(_font_set_glyph_size, p_font_rid, p_size, p_glyph, p_gl_size);
}

Rect2 TextServerExtension::font_get_glyph_uv_rect(const RID &p_font_rid, const Vector2i &p_size, int64_t p_glyph) const {
	Rect2 glyph_uv_rect;
	GDVIRTUAL_CALL(_font_get_glyph_uv_rect, p_font_rid, p_size, p_glyph, glyph_uv_rect);
	return glyph_uv_rect;
}

void TextServerExtension::font_set_glyph_uv_rect(const RID &p_font_rid, const Vector2i &p_size, int64_t p_glyph, const Rect2 &p_uv_rect) {
	GDVIRTUAL_CALL(_font_set_glyph_uv_rect, p_font_rid, p_size, p_glyph, p_uv_rect);
}

int64_t TextServerExtension::font_get_glyph_texture_idx(const RID &p_font_rid, const Vector2i &p_size, int64_t p_glyph) const {
	int64_t glyph_texture_index = 0;
	GDVIRTUAL_CALL(_font_get_glyph_texture_idx, p_font_rid, p_size, p_glyph, glyph_texture_index);
	return glyph_texture_index;
}

void TextServerExtension::font_set_glyph_texture_idx(const RID &p_font_rid, const Vector2i &p_size, int64_t p_glyph, int64_t p_texture_idx) {
	GDVIRTUAL_CALL(_font_set_glyph_texture_idx, p_font_rid, p_size, p_glyph, p_texture_idx);
}

RID TextServerExtension::font_get_glyph_texture_rid(const RID &p_font_rid, const Vector2i &p_size, int64_t p_glyph) const {
	RID glyph_texture_rid;
	GDVIRTUAL_CALL(_font_get_glyph_texture_rid, p_font_rid, p_size, p_glyph, glyph_texture_rid);
	return glyph_texture_rid;
}

Size2 TextServerExtension::font_get_glyph_texture_size(const RID &p_font_rid, const Vector2i &p_size, int64_t p_glyph) const {
	Size2 glyph_texture_size;
	GDVIRTUAL_CALL(_font_get_glyph_texture_size, p_font_rid, p_size, p_glyph, glyph_texture_size);
	return glyph_texture_size;
}

Dictionary TextServerExtension::font_get_glyph_contours(const RID &p_font_rid, int64_t p_size, int64_t p_index) const {
	Dictionary glyph_contours;
	GDVIRTUAL_CALL(_font_get_glyph_contours, p_font_rid, p_size, p_index, glyph_contours);
	return glyph_contours;
}

TypedArray<Vector2i> TextServerExtension::font_get_kerning_list(const RID &p_font_rid, int64_t p_size) const {
	TypedArray<Vector2i> kerning_pairs;
	GDVIRTUAL_CALL(_font_get_kerning_list, p_font_rid, p_size, kerning_pairs);
	return kerning_pairs;
}

void TextServerExtension::font_clear_kerning_map(const RID &p_font_rid, int64_t p_size) {
	GDVIRTUAL_CALL(_font_clear_kerning_map, p_font_rid, p_size);
}

void TextServerExtension::font_remove_kerning(const RID &p_font_rid, int64_t p_size, const Vector2i &p_glyph_pair) {
	GDVIRTUAL_CALL(_font_remove_kerning, p_font_rid, p_size, p_glyph_pair);
}

void TextServerExtension::font_set_kerning(const RID &p_font_rid, int64_t p_size, const Vector2i &p_glyph_pair, const Vector2 &p_kerning) {
	GDVIRTUAL_CALL(_font_set_kerning, p_font_rid, p_size, p_glyph_pair, p_kerning);
}

Vector2 TextServerExtension::font_get_kerning(const RID &p_font_rid, int64_t p_size, const Vector2i &p_glyph_pair) const {
	Vector2 kerning_adjustment;
	GDVIRTUAL_CALL(_font_get_kerning, p_font_rid, p_size, p_glyph_pair, kerning_adjustment);
	return kerning_adjustment;
}

int64_t TextServerExtension::font_get_glyph_index(const RID &p_font_rid, int64_t p_size, int64_t p_char, int64_t p_variation_selector) const {
	int64_t glyph_index = 0;
	GDVIRTUAL_CALL(_font_get_glyph_index, p_font_rid, p_size, p_char, p_variation_selector, glyph_index);
	return glyph_index;
}

int64_t TextServerExtension::font_get_char_from_glyph_index(const RID &p_font_rid, int64_t p_size, int64_t p_glyph_index) const {
	int64_t character_code = 0;
	GDVIRTUAL_CALL(_font_get_char_from_glyph_index, p_font_rid, p_size, p_glyph_index, character_code);
	return character_code;
}

bool TextServerExtension::font_has_char(const RID &p_font_rid, int64_t p_char) const {
	bool character_supported = false;
	GDVIRTUAL_CALL(_font_has_char, p_font_rid, p_char, character_supported);
	return character_supported;
}

String TextServerExtension::font_get_supported_chars(const RID &p_font_rid) const {
	String supported_characters;
	GDVIRTUAL_CALL(_font_get_supported_chars, p_font_rid, supported_characters);
	return supported_characters;
}

PackedInt32Array TextServerExtension::font_get_supported_glyphs(const RID &p_font_rid) const {
	PackedInt32Array supported_glyphs;
	GDVIRTUAL_CALL(_font_get_supported_glyphs, p_font_rid, supported_glyphs);
	return supported_glyphs;
}

void TextServerExtension::font_render_range(const RID &p_font_rid, const Vector2i &p_size, int64_t p_start, int64_t p_end) {
	GDVIRTUAL_CALL(_font_render_range, p_font_rid, p_size, p_start, p_end);
}

void TextServerExtension::font_render_glyph(const RID &p_font_rid, const Vector2i &p_size, int64_t p_index) {
	GDVIRTUAL_CALL(_font_render_glyph, p_font_rid, p_size, p_index);
}

void TextServerExtension::font_draw_glyph(const RID &p_font_rid, const RID &p_canvas, int64_t p_size, const Vector2 &p_pos, int64_t p_index, const Color &p_color, float p_oversampling) const {
	GDVIRTUAL_CALL(_font_draw_glyph, p_font_rid, p_canvas, p_size, p_pos, p_index, p_color, p_oversampling);
#ifndef DISABLE_DEPRECATED
	GDVIRTUAL_CALL(_font_draw_glyph_bind_compat_104872, p_font_rid, p_canvas, p_size, p_pos, p_index, p_color);
#endif
}

void TextServerExtension::font_draw_glyph_outline(const RID &p_font_rid, const RID &p_canvas, int64_t p_size, int64_t p_outline_size, const Vector2 &p_pos, int64_t p_index, const Color &p_color, float p_oversampling) const {
	GDVIRTUAL_CALL(_font_draw_glyph_outline, p_font_rid, p_canvas, p_size, p_outline_size, p_pos, p_index, p_color, p_oversampling);
#ifndef DISABLE_DEPRECATED
	GDVIRTUAL_CALL(_font_draw_glyph_outline_bind_compat_104872, p_font_rid, p_canvas, p_size, p_outline_size, p_pos, p_index, p_color);
#endif
}

bool TextServerExtension::font_is_language_supported(const RID &p_font_rid, const String &p_language) const {
	bool language_supported = false;
	GDVIRTUAL_CALL(_font_is_language_supported, p_font_rid, p_language, language_supported);
	return language_supported;
}

void TextServerExtension::font_set_language_support_override(const RID &p_font_rid, const String &p_language, bool p_supported) {
	GDVIRTUAL_CALL(_font_set_language_support_override, p_font_rid, p_language, p_supported);
}

bool TextServerExtension::font_get_language_support_override(const RID &p_font_rid, const String &p_language) {
	bool language_override_enabled = false;
	GDVIRTUAL_CALL(_font_get_language_support_override, p_font_rid, p_language, language_override_enabled);
	return language_override_enabled;
}

void TextServerExtension::font_remove_language_support_override(const RID &p_font_rid, const String &p_language) {
	GDVIRTUAL_CALL(_font_remove_language_support_override, p_font_rid, p_language);
}

PackedStringArray TextServerExtension::font_get_language_support_overrides(const RID &p_font_rid) {
	PackedStringArray language_overrides;
	GDVIRTUAL_CALL(_font_get_language_support_overrides, p_font_rid, language_overrides);
	return language_overrides;
}

bool TextServerExtension::font_is_script_supported(const RID &p_font_rid, const String &p_script) const {
	bool script_supported = false;
	GDVIRTUAL_CALL(_font_is_script_supported, p_font_rid, p_script, script_supported);
	return script_supported;
}

void TextServerExtension::font_set_script_support_override(const RID &p_font_rid, const String &p_script, bool p_supported) {
	GDVIRTUAL_CALL(_font_set_script_support_override, p_font_rid, p_script, p_supported);
}

bool TextServerExtension::font_get_script_support_override(const RID &p_font_rid, const String &p_script) {
	bool script_override_enabled = false;
	GDVIRTUAL_CALL(_font_get_script_support_override, p_font_rid, p_script, script_override_enabled);
	return script_override_enabled;
}

void TextServerExtension::font_remove_script_support_override(const RID &p_font_rid, const String &p_script) {
	GDVIRTUAL_CALL(_font_remove_script_support_override, p_font_rid, p_script);
}

PackedStringArray TextServerExtension::font_get_script_support_overrides(const RID &p_font_rid) {
	PackedStringArray script_overrides;
	GDVIRTUAL_CALL(_font_get_script_support_overrides, p_font_rid, script_overrides);
	return script_overrides;
}

void TextServerExtension::font_set_opentype_feature_overrides(const RID &p_font_rid, const Dictionary &p_overrides) {
	GDVIRTUAL_CALL(_font_set_opentype_feature_overrides, p_font_rid, p_overrides);
}

Dictionary TextServerExtension::font_get_opentype_feature_overrides(const RID &p_font_rid) const {
	Dictionary feature_overrides;
	GDVIRTUAL_CALL(_font_get_opentype_feature_overrides, p_font_rid, feature_overrides);
	return feature_overrides;
}

Dictionary TextServerExtension::font_supported_feature_list(const RID &p_font_rid) const {
	Dictionary supported_features;
	GDVIRTUAL_CALL(_font_supported_feature_list, p_font_rid, supported_features);
	return supported_features;
}

Dictionary TextServerExtension::font_supported_variation_list(const RID &p_font_rid) const {
	Dictionary supported_variations;
	GDVIRTUAL_CALL(_font_supported_variation_list, p_font_rid, supported_variations);
	return supported_variations;
}

#ifndef DISABLE_DEPRECATED
double TextServerExtension::font_get_global_oversampling() const {
	return 1.0;
}

void TextServerExtension::font_set_global_oversampling(double p_oversampling) {
	// NOP
}
#endif

void TextServerExtension::reference_oversampling_level(double p_oversampling) {
	GDVIRTUAL_CALL(_reference_oversampling_level, p_oversampling);
}

void TextServerExtension::unreference_oversampling_level(double p_oversampling) {
	GDVIRTUAL_CALL(_unreference_oversampling_level, p_oversampling);
}

Vector2 TextServerExtension::get_hex_code_box_size(int64_t p_size, int64_t p_index) const {
	Vector2 hex_code_box_size;
	if (GDVIRTUAL_CALL(_get_hex_code_box_size, p_size, p_index, hex_code_box_size)) {
		return hex_code_box_size;
	}
	return TextServer::get_hex_code_box_size(p_size, p_index);
}

void TextServerExtension::draw_hex_code_box(const RID &p_canvas, int64_t p_size, const Vector2 &p_pos, int64_t p_index, const Color &p_color) const {
	if (!GDVIRTUAL_CALL(_draw_hex_code_box, p_canvas, p_size, p_pos, p_index, p_color)) {
		TextServer::draw_hex_code_box(p_canvas, p_size, p_pos, p_index, p_color);
	}
}

/*************************************************************************/
/* Shaped text buffer interface                                          */
/*************************************************************************/

RID TextServerExtension::create_shaped_text(TextServer::Direction p_direction, TextServer::Orientation p_orientation) {
	RID shaped_text_rid;
	GDVIRTUAL_CALL(_create_shaped_text, p_direction, p_orientation, shaped_text_rid);
	return shaped_text_rid;
}

void TextServerExtension::shaped_text_clear(const RID &p_shaped) {
	GDVIRTUAL_CALL(_shaped_text_clear, p_shaped);
}

RID TextServerExtension::shaped_text_duplicate(const RID &p_shaped) {
	RID duplicate_rid;
	GDVIRTUAL_CALL(_shaped_text_duplicate, p_shaped, duplicate_rid);
	return duplicate_rid;
}

void TextServerExtension::shaped_text_set_direction(const RID &p_shaped, TextServer::Direction p_direction) {
	GDVIRTUAL_CALL(_shaped_text_set_direction, p_shaped, p_direction);
}

TextServer::Direction TextServerExtension::shaped_text_get_direction(const RID &p_shaped) const {
	TextServer::Direction text_direction = TextServer::DIRECTION_AUTO;
	GDVIRTUAL_CALL(_shaped_text_get_direction, p_shaped, text_direction);
	return text_direction;
}

TextServer::Direction TextServerExtension::shaped_text_get_inferred_direction(const RID &p_shaped) const {
	TextServer::Direction inferred_direction = TextServer::DIRECTION_LTR;
	GDVIRTUAL_CALL(_shaped_text_get_inferred_direction, p_shaped, inferred_direction);
	return inferred_direction;
}

void TextServerExtension::shaped_text_set_orientation(const RID &p_shaped, TextServer::Orientation p_orientation) {
	GDVIRTUAL_CALL(_shaped_text_set_orientation, p_shaped, p_orientation);
}

TextServer::Orientation TextServerExtension::shaped_text_get_orientation(const RID &p_shaped) const {
	TextServer::Orientation text_orientation = TextServer::ORIENTATION_HORIZONTAL;
	GDVIRTUAL_CALL(_shaped_text_get_orientation, p_shaped, text_orientation);
	return text_orientation;
}

void TextServerExtension::shaped_text_set_bidi_override(const RID &p_shaped, const Array &p_override) {
	GDVIRTUAL_CALL(_shaped_text_set_bidi_override, p_shaped, p_override);
}

void TextServerExtension::shaped_text_set_custom_punctuation(const RID &p_shaped, const String &p_punct) {
	GDVIRTUAL_CALL(_shaped_text_set_custom_punctuation, p_shaped, p_punct);
}

String TextServerExtension::shaped_text_get_custom_punctuation(const RID &p_shaped) const {
	String custom_punctuation;
	GDVIRTUAL_CALL(_shaped_text_get_custom_punctuation, p_shaped, custom_punctuation);
	return custom_punctuation;
}

void TextServerExtension::shaped_text_set_custom_ellipsis(const RID &p_shaped, int64_t p_char) {
	GDVIRTUAL_CALL(_shaped_text_set_custom_ellipsis, p_shaped, p_char);
}

int64_t TextServerExtension::shaped_text_get_custom_ellipsis(const RID &p_shaped) const {
	int64_t custom_ellipsis_code = 0;
	GDVIRTUAL_CALL(_shaped_text_get_custom_ellipsis, p_shaped, custom_ellipsis_code);
	return custom_ellipsis_code;
}

void TextServerExtension::shaped_text_set_preserve_invalid(const RID &p_shaped, bool p_enabled) {
	GDVIRTUAL_CALL(_shaped_text_set_preserve_invalid, p_shaped, p_enabled);
}

bool TextServerExtension::shaped_text_get_preserve_invalid(const RID &p_shaped) const {
	bool preserves_invalid_characters = false;
	GDVIRTUAL_CALL(_shaped_text_get_preserve_invalid, p_shaped, preserves_invalid_characters);
	return preserves_invalid_characters;
}

void TextServerExtension::shaped_text_set_preserve_control(const RID &p_shaped, bool p_enabled) {
	GDVIRTUAL_CALL(_shaped_text_set_preserve_control, p_shaped, p_enabled);
}

bool TextServerExtension::shaped_text_get_preserve_control(const RID &p_shaped) const {
	bool preserves_control_characters = false;
	GDVIRTUAL_CALL(_shaped_text_get_preserve_control, p_shaped, preserves_control_characters);
	return preserves_control_characters;
}

void TextServerExtension::shaped_text_set_spacing(const RID &p_shaped, TextServer::SpacingType p_spacing, int64_t p_value) {
	GDVIRTUAL_CALL(_shaped_text_set_spacing, p_shaped, p_spacing, p_value);
}

int64_t TextServerExtension::shaped_text_get_spacing(const RID &p_shaped, TextServer::SpacingType p_spacing) const {
	int64_t text_spacing = 0;
	GDVIRTUAL_CALL(_shaped_text_get_spacing, p_shaped, p_spacing, text_spacing);
	return text_spacing;
}

bool TextServerExtension::shaped_text_add_string(const RID &p_shaped, const String &p_text, const TypedArray<RID> &p_fonts, int64_t p_size, const Dictionary &p_opentype_features, const String &p_language, const Variant &p_meta) {
	bool string_added = false;
	GDVIRTUAL_CALL(_shaped_text_add_string, p_shaped, p_text, p_fonts, p_size, p_opentype_features, p_language, p_meta, string_added);
	return string_added;
}

bool TextServerExtension::shaped_text_add_object(const RID &p_shaped, const Variant &p_key, const Size2 &p_size, InlineAlignment p_inline_align, int64_t p_length, double p_baseline) {
	bool object_added = false;
	GDVIRTUAL_CALL(_shaped_text_add_object, p_shaped, p_key, p_size, p_inline_align, p_length, p_baseline, object_added);
	return object_added;
}

bool TextServerExtension::shaped_text_resize_object(const RID &p_shaped, const Variant &p_key, const Size2 &p_size, InlineAlignment p_inline_align, double p_baseline) {
	bool object_resized = false;
	GDVIRTUAL_CALL(_shaped_text_resize_object, p_shaped, p_key, p_size, p_inline_align, p_baseline, object_resized);
	return object_resized;
}

bool TextServerExtension::shaped_text_has_object(const RID &p_shaped, const Variant &p_key) const {
	bool contains_object = false;
	GDVIRTUAL_CALL(_shaped_text_has_object, p_shaped, p_key, contains_object);
	return contains_object;
}

String TextServerExtension::shaped_get_text(const RID &p_shaped) const {
	String shaped_text;
	GDVIRTUAL_CALL(_shaped_get_text, p_shaped, shaped_text);
	return shaped_text;
}

int64_t TextServerExtension::shaped_get_span_count(const RID &p_shaped) const {
	int64_t span_count = 0;
	GDVIRTUAL_CALL(_shaped_get_span_count, p_shaped, span_count);
	return span_count;
}

Variant TextServerExtension::shaped_get_span_meta(const RID &p_shaped, int64_t p_index) const {
	Variant span_metadata;
	GDVIRTUAL_CALL(_shaped_get_span_meta, p_shaped, p_index, span_metadata);
	return span_metadata;
}

Variant TextServerExtension::shaped_get_span_embedded_object(const RID &p_shaped, int64_t p_index) const {
	Variant embedded_object_key;
	GDVIRTUAL_CALL(_shaped_get_span_embedded_object, p_shaped, p_index, embedded_object_key);
	return embedded_object_key;
}

String TextServerExtension::shaped_get_span_text(const RID &p_shaped, int64_t p_index) const {
	String span_text;
	GDVIRTUAL_CALL(_shaped_get_span_text, p_shaped, p_index, span_text);
	return span_text;
}

Variant TextServerExtension::shaped_get_span_object(const RID &p_shaped, int64_t p_index) const {
	Variant span_object_key = false;
	GDVIRTUAL_CALL(_shaped_get_span_object, p_shaped, p_index, span_object_key);
	return span_object_key;
}

void TextServerExtension::shaped_set_span_update_font(const RID &p_shaped, int64_t p_index, const TypedArray<RID> &p_fonts, int64_t p_size, const Dictionary &p_opentype_features) {
	GDVIRTUAL_CALL(_shaped_set_span_update_font, p_shaped, p_index, p_fonts, p_size, p_opentype_features);
}

int64_t TextServerExtension::shaped_get_run_count(const RID &p_shaped) const {
	int64_t run_count = 0;
	GDVIRTUAL_CALL(_shaped_get_run_count, p_shaped, run_count);
	return run_count;
}

String TextServerExtension::shaped_get_run_text(const RID &p_shaped, int64_t p_index) const {
	String run_text;
	GDVIRTUAL_CALL(_shaped_get_run_text, p_shaped, p_index, run_text);
	return run_text;
}

Vector2i TextServerExtension::shaped_get_run_range(const RID &p_shaped, int64_t p_index) const {
	Vector2i run_range;
	GDVIRTUAL_CALL(_shaped_get_run_range, p_shaped, p_index, run_range);
	return run_range;
}

Vector2i TextServerExtension::shaped_get_run_glyph_range(const RID &p_shaped, int64_t p_index) const {
	Vector2i run_glyph_range;
	GDVIRTUAL_CALL(_shaped_get_run_glyph_range, p_shaped, p_index, run_glyph_range);
	return run_glyph_range;
}

RID TextServerExtension::shaped_get_run_font_rid(const RID &p_shaped, int64_t p_index) const {
	RID run_font_rid;
	GDVIRTUAL_CALL(_shaped_get_run_font_rid, p_shaped, p_index, run_font_rid);
	return run_font_rid;
}

int TextServerExtension::shaped_get_run_font_size(const RID &p_shaped, int64_t p_index) const {
	int run_font_size = 0;
	GDVIRTUAL_CALL(_shaped_get_run_font_size, p_shaped, p_index, run_font_size);
	return run_font_size;
}

String TextServerExtension::shaped_get_run_language(const RID &p_shaped, int64_t p_index) const {
	String run_language;
	GDVIRTUAL_CALL(_shaped_get_run_language, p_shaped, p_index, run_language);
	return run_language;
}

TextServer::Direction TextServerExtension::shaped_get_run_direction(const RID &p_shaped, int64_t p_index) const {
	TextServer::Direction run_direction = TextServer::DIRECTION_LTR;
	GDVIRTUAL_CALL(_shaped_get_run_direction, p_shaped, p_index, run_direction);
	return run_direction;
}

Variant TextServerExtension::shaped_get_run_object(const RID &p_shaped, int64_t p_index) const {
	Variant run_object_key;
	GDVIRTUAL_CALL(_shaped_get_run_object, p_shaped, p_index, run_object_key);
	return run_object_key;
}

RID TextServerExtension::shaped_text_substr(const RID &p_shaped, int64_t p_start, int64_t p_length) const {
	RID substring_rid;
	GDVIRTUAL_CALL(_shaped_text_substr, p_shaped, p_start, p_length, substring_rid);
	return substring_rid;
}

RID TextServerExtension::shaped_text_get_parent(const RID &p_shaped) const {
	RID parent_rid;
	GDVIRTUAL_CALL(_shaped_text_get_parent, p_shaped, parent_rid);
	return parent_rid;
}

double TextServerExtension::shaped_text_fit_to_width(const RID &p_shaped, double p_width, BitField<TextServer::JustificationFlag> p_jst_flags) {
	double fitted_width = 0;
	GDVIRTUAL_CALL(_shaped_text_fit_to_width, p_shaped, p_width, p_jst_flags, fitted_width);
	return fitted_width;
}

double TextServerExtension::shaped_text_tab_align(const RID &p_shaped, const PackedFloat32Array &p_tab_stops) {
	double tab_alignment_result = 0;
	GDVIRTUAL_CALL(_shaped_text_tab_align, p_shaped, p_tab_stops, tab_alignment_result);
	return tab_alignment_result;
}

bool TextServerExtension::shaped_text_shape(const RID &p_shaped) {
	bool shaping_succeeded = false;
	GDVIRTUAL_CALL(_shaped_text_shape, p_shaped, shaping_succeeded);
	return shaping_succeeded;
}

bool TextServerExtension::shaped_text_update_breaks(const RID &p_shaped) {
	bool break_update_result = false;
	GDVIRTUAL_CALL(_shaped_text_update_breaks, p_shaped, break_update_result);
	return break_update_result;
}

bool TextServerExtension::shaped_text_update_justification_ops(const RID &p_shaped) {
	bool justification_update_result = false;
	GDVIRTUAL_CALL(_shaped_text_update_justification_ops, p_shaped, justification_update_result);
	return justification_update_result;
}

bool TextServerExtension::shaped_text_is_ready(const RID &p_shaped) const {
	bool layout_ready = false;
	GDVIRTUAL_CALL(_shaped_text_is_ready, p_shaped, layout_ready);
	return layout_ready;
}

const Glyph *TextServerExtension::shaped_text_get_glyphs(const RID &p_shaped) const {
	GDExtensionPtr<const Glyph> shaped_glyphs;
	GDVIRTUAL_CALL(_shaped_text_get_glyphs, p_shaped, shaped_glyphs);
	return shaped_glyphs;
}

const Glyph *TextServerExtension::shaped_text_sort_logical(const RID &p_shaped) {
	GDExtensionPtr<const Glyph> logical_glyphs;
	GDVIRTUAL_CALL(_shaped_text_sort_logical, p_shaped, logical_glyphs);
	return logical_glyphs;
}

int64_t TextServerExtension::shaped_text_get_glyph_count(const RID &p_shaped) const {
	int64_t glyph_count = 0;
	GDVIRTUAL_CALL(_shaped_text_get_glyph_count, p_shaped, glyph_count);
	return glyph_count;
}

Vector2i TextServerExtension::shaped_text_get_range(const RID &p_shaped) const {
	Vector2i character_range;
	GDVIRTUAL_CALL(_shaped_text_get_range, p_shaped, character_range);
	return character_range;
}

PackedInt32Array TextServerExtension::shaped_text_get_line_breaks_adv(const RID &p_shaped, const PackedFloat32Array &p_width, int64_t p_start, bool p_once, BitField<TextServer::LineBreakFlag> p_break_flags) const {
	PackedInt32Array line_breaks;
	if (GDVIRTUAL_CALL(_shaped_text_get_line_breaks_adv, p_shaped, p_width, p_start, p_once, p_break_flags, line_breaks)) {
		return line_breaks;
	}
	return TextServer::shaped_text_get_line_breaks_adv(p_shaped, p_width, p_start, p_once, p_break_flags);
}

PackedInt32Array TextServerExtension::shaped_text_get_line_breaks(const RID &p_shaped, double p_width, int64_t p_start, BitField<TextServer::LineBreakFlag> p_break_flags) const {
	PackedInt32Array line_breaks;
	if (GDVIRTUAL_CALL(_shaped_text_get_line_breaks, p_shaped, p_width, p_start, p_break_flags, line_breaks)) {
		return line_breaks;
	}
	return TextServer::shaped_text_get_line_breaks(p_shaped, p_width, p_start, p_break_flags);
}

PackedInt32Array TextServerExtension::shaped_text_get_word_breaks(const RID &p_shaped, BitField<TextServer::GraphemeFlag> p_grapheme_flags, BitField<TextServer::GraphemeFlag> p_skip_grapheme_flags) const {
	PackedInt32Array word_breaks;
	if (GDVIRTUAL_CALL(_shaped_text_get_word_breaks, p_shaped, p_grapheme_flags, p_skip_grapheme_flags, word_breaks)) {
		return word_breaks;
	}
	return TextServer::shaped_text_get_word_breaks(p_shaped, p_grapheme_flags, p_skip_grapheme_flags);
}

int64_t TextServerExtension::shaped_text_get_trim_pos(const RID &p_shaped) const {
	int64_t trim_position = -1;
	GDVIRTUAL_CALL(_shaped_text_get_trim_pos, p_shaped, trim_position);
	return trim_position;
}

int64_t TextServerExtension::shaped_text_get_ellipsis_pos(const RID &p_shaped) const {
	int64_t ellipsis_position = -1;
	GDVIRTUAL_CALL(_shaped_text_get_ellipsis_pos, p_shaped, ellipsis_position);
	return ellipsis_position;
}

const Glyph *TextServerExtension::shaped_text_get_ellipsis_glyphs(const RID &p_shaped) const {
	GDExtensionPtr<const Glyph> ellipsis_glyphs;
	GDVIRTUAL_CALL(_shaped_text_get_ellipsis_glyphs, p_shaped, ellipsis_glyphs);
	return ellipsis_glyphs;
}

int64_t TextServerExtension::shaped_text_get_ellipsis_glyph_count(const RID &p_shaped) const {
	int64_t ellipsis_glyph_count = -1;
	GDVIRTUAL_CALL(_shaped_text_get_ellipsis_glyph_count, p_shaped, ellipsis_glyph_count);
	return ellipsis_glyph_count;
}

void TextServerExtension::shaped_text_overrun_trim_to_width(const RID &p_shaped_line, double p_width, BitField<TextServer::TextOverrunFlag> p_trim_flags) {
	GDVIRTUAL_CALL(_shaped_text_overrun_trim_to_width, p_shaped_line, p_width, p_trim_flags);
}

Array TextServerExtension::shaped_text_get_objects(const RID &p_shaped) const {
	Array object_keys;
	GDVIRTUAL_CALL(_shaped_text_get_objects, p_shaped, object_keys);
	return object_keys;
}

Rect2 TextServerExtension::shaped_text_get_object_rect(const RID &p_shaped, const Variant &p_key) const {
	Rect2 object_rect;
	GDVIRTUAL_CALL(_shaped_text_get_object_rect, p_shaped, p_key, object_rect);
	return object_rect;
}

Vector2i TextServerExtension::shaped_text_get_object_range(const RID &p_shaped, const Variant &p_key) const {
	Vector2i object_range;
	GDVIRTUAL_CALL(_shaped_text_get_object_range, p_shaped, p_key, object_range);
	return object_range;
}

int64_t TextServerExtension::shaped_text_get_object_glyph(const RID &p_shaped, const Variant &p_key) const {
	int64_t object_glyph_index = -1;
	GDVIRTUAL_CALL(_shaped_text_get_object_glyph, p_shaped, p_key, object_glyph_index);
	return object_glyph_index;
}

Size2 TextServerExtension::shaped_text_get_size(const RID &p_shaped) const {
	Size2 text_size;
	GDVIRTUAL_CALL(_shaped_text_get_size, p_shaped, text_size);
	return text_size;
}

double TextServerExtension::shaped_text_get_ascent(const RID &p_shaped) const {
	double text_ascent = 0;
	GDVIRTUAL_CALL(_shaped_text_get_ascent, p_shaped, text_ascent);
	return text_ascent;
}

double TextServerExtension::shaped_text_get_descent(const RID &p_shaped) const {
	double text_descent = 0;
	GDVIRTUAL_CALL(_shaped_text_get_descent, p_shaped, text_descent);
	return text_descent;
}

double TextServerExtension::shaped_text_get_width(const RID &p_shaped) const {
	double text_width = 0;
	GDVIRTUAL_CALL(_shaped_text_get_width, p_shaped, text_width);
	return text_width;
}

double TextServerExtension::shaped_text_get_underline_position(const RID &p_shaped) const {
	double underline_position = 0;
	GDVIRTUAL_CALL(_shaped_text_get_underline_position, p_shaped, underline_position);
	return underline_position;
}

double TextServerExtension::shaped_text_get_underline_thickness(const RID &p_shaped) const {
	double underline_thickness = 0;
	GDVIRTUAL_CALL(_shaped_text_get_underline_thickness, p_shaped, underline_thickness);
	return underline_thickness;
}

TextServer::Direction TextServerExtension::shaped_text_get_dominant_direction_in_range(const RID &p_shaped, int64_t p_start, int64_t p_end) const {
	int64_t dominant_direction_value;
	if (GDVIRTUAL_CALL(_shaped_text_get_dominant_direction_in_range, p_shaped, p_start, p_end, dominant_direction_value)) {
		return (TextServer::Direction)dominant_direction_value;
	}
	return TextServer::shaped_text_get_dominant_direction_in_range(p_shaped, p_start, p_end);
}

CaretInfo TextServerExtension::shaped_text_get_carets(const RID &p_shaped, int64_t p_position) const {
	CaretInfo caret_info;
	if (GDVIRTUAL_CALL(_shaped_text_get_carets, p_shaped, p_position, &caret_info)) {
		return caret_info;
	}
	return TextServer::shaped_text_get_carets(p_shaped, p_position);
}

Vector<Vector2> TextServerExtension::shaped_text_get_selection(const RID &p_shaped, int64_t p_start, int64_t p_end) const {
	Vector<Vector2> selection_spans;
	if (GDVIRTUAL_CALL(_shaped_text_get_selection, p_shaped, p_start, p_end, selection_spans)) {
		return selection_spans;
	}
	return TextServer::shaped_text_get_selection(p_shaped, p_start, p_end);
}

int64_t TextServerExtension::shaped_text_hit_test_grapheme(const RID &p_shaped, double p_coords) const {
	int64_t grapheme_index;
	if (GDVIRTUAL_CALL(_shaped_text_hit_test_grapheme, p_shaped, p_coords, grapheme_index)) {
		return grapheme_index;
	}
	return TextServer::shaped_text_hit_test_grapheme(p_shaped, p_coords);
}

int64_t TextServerExtension::shaped_text_hit_test_position(const RID &p_shaped, double p_coords) const {
	int64_t caret_offset;
	if (GDVIRTUAL_CALL(_shaped_text_hit_test_position, p_shaped, p_coords, caret_offset)) {
		return caret_offset;
	}
	return TextServer::shaped_text_hit_test_position(p_shaped, p_coords);
}

void TextServerExtension::shaped_text_draw(const RID &p_shaped, const RID &p_canvas, const Vector2 &p_pos, double p_clip_l, double p_clip_r, const Color &p_color, float p_oversampling) const {
	if (GDVIRTUAL_CALL(_shaped_text_draw, p_shaped, p_canvas, p_pos, p_clip_l, p_clip_r, p_color, p_oversampling)) {
		return;
	}
#ifndef DISABLE_DEPRECATED
	if (GDVIRTUAL_CALL(_shaped_text_draw_bind_compat_104872, p_shaped, p_canvas, p_pos, p_clip_l, p_clip_r, p_color)) {
		return;
	}
#endif
	TextServer::shaped_text_draw(p_shaped, p_canvas, p_pos, p_clip_l, p_clip_r, p_color, p_oversampling);
}

void TextServerExtension::shaped_text_draw_outline(const RID &p_shaped, const RID &p_canvas, const Vector2 &p_pos, double p_clip_l, double p_clip_r, int64_t p_outline_size, const Color &p_color, float p_oversampling) const {
	if (GDVIRTUAL_CALL(_shaped_text_draw_outline, p_shaped, p_canvas, p_pos, p_clip_l, p_clip_r, p_outline_size, p_color, p_oversampling)) {
		return;
	}
#ifndef DISABLE_DEPRECATED
	if (GDVIRTUAL_CALL(_shaped_text_draw_outline_bind_compat_104872, p_shaped, p_canvas, p_pos, p_clip_l, p_clip_r, p_outline_size, p_color)) {
		return;
	}
#endif
	TextServer::shaped_text_draw_outline(p_shaped, p_canvas, p_pos, p_clip_l, p_clip_r, p_outline_size, p_color, p_oversampling);
}

Vector2 TextServerExtension::shaped_text_get_grapheme_bounds(const RID &p_shaped, int64_t p_pos) const {
	Vector2 grapheme_bounds;
	if (GDVIRTUAL_CALL(_shaped_text_get_grapheme_bounds, p_shaped, p_pos, grapheme_bounds)) {
		return grapheme_bounds;
	}
	return TextServer::shaped_text_get_grapheme_bounds(p_shaped, p_pos);
}

int64_t TextServerExtension::shaped_text_next_grapheme_pos(const RID &p_shaped, int64_t p_pos) const {
	int64_t next_grapheme_position;
	if (GDVIRTUAL_CALL(_shaped_text_next_grapheme_pos, p_shaped, p_pos, next_grapheme_position)) {
		return next_grapheme_position;
	}
	return TextServer::shaped_text_next_grapheme_pos(p_shaped, p_pos);
}

int64_t TextServerExtension::shaped_text_prev_grapheme_pos(const RID &p_shaped, int64_t p_pos) const {
	int64_t previous_grapheme_position;
	if (GDVIRTUAL_CALL(_shaped_text_prev_grapheme_pos, p_shaped, p_pos, previous_grapheme_position)) {
		return previous_grapheme_position;
	}
	return TextServer::shaped_text_prev_grapheme_pos(p_shaped, p_pos);
}

PackedInt32Array TextServerExtension::shaped_text_get_character_breaks(const RID &p_shaped) const {
	PackedInt32Array character_breaks;
	if (GDVIRTUAL_CALL(_shaped_text_get_character_breaks, p_shaped, character_breaks)) {
		return character_breaks;
	}
	return PackedInt32Array();
}

int64_t TextServerExtension::shaped_text_next_character_pos(const RID &p_shaped, int64_t p_pos) const {
	int64_t next_character_position;
	if (GDVIRTUAL_CALL(_shaped_text_next_character_pos, p_shaped, p_pos, next_character_position)) {
		return next_character_position;
	}
	return TextServer::shaped_text_next_character_pos(p_shaped, p_pos);
}

int64_t TextServerExtension::shaped_text_prev_character_pos(const RID &p_shaped, int64_t p_pos) const {
	int64_t previous_character_position;
	if (GDVIRTUAL_CALL(_shaped_text_prev_character_pos, p_shaped, p_pos, previous_character_position)) {
		return previous_character_position;
	}
	return TextServer::shaped_text_prev_character_pos(p_shaped, p_pos);
}

int64_t TextServerExtension::shaped_text_closest_character_pos(const RID &p_shaped, int64_t p_pos) const {
	int64_t closest_character_position;
	if (GDVIRTUAL_CALL(_shaped_text_closest_character_pos, p_shaped, p_pos, closest_character_position)) {
		return closest_character_position;
	}
	return TextServer::shaped_text_closest_character_pos(p_shaped, p_pos);
}

#ifndef DISABLE_DEPRECATED
String TextServerExtension::format_number(const String &p_string, const String &p_language) const {
	String formatted_number;
	if (GDVIRTUAL_CALL(_format_number, p_string, p_language, formatted_number)) {
		return formatted_number;
	}
	return TextServer::format_number(p_string, p_language);
}

String TextServerExtension::parse_number(const String &p_string, const String &p_language) const {
	String parsed_number;
	if (GDVIRTUAL_CALL(_parse_number, p_string, p_language, parsed_number)) {
		return parsed_number;
	}
	return TextServer::parse_number(p_string, p_language);
}

String TextServerExtension::percent_sign(const String &p_language) const {
	String localized_percent_sign = "%";
	if (GDVIRTUAL_CALL(_percent_sign, p_language, localized_percent_sign)) {
		return localized_percent_sign;
	}
	return TextServer::percent_sign(p_language);
}
#endif // DISABLE_DEPRECATED

bool TextServerExtension::is_valid_identifier(const String &p_string) const {
	bool identifier_valid;
	if (GDVIRTUAL_CALL(_is_valid_identifier, p_string, identifier_valid)) {
		return identifier_valid;
	}
	return TextServer::is_valid_identifier(p_string);
}

bool TextServerExtension::is_valid_letter(uint64_t p_unicode) const {
	bool letter_valid;
	if (GDVIRTUAL_CALL(_is_valid_letter, p_unicode, letter_valid)) {
		return letter_valid;
	}
	return TextServer::is_valid_letter(p_unicode);
}

String TextServerExtension::strip_diacritics(const String &p_string) const {
	String text_without_diacritics;
	if (GDVIRTUAL_CALL(_strip_diacritics, p_string, text_without_diacritics)) {
		return text_without_diacritics;
	}
	return TextServer::strip_diacritics(p_string);
}

String TextServerExtension::string_to_upper(const String &p_string, const String &p_language) const {
	String uppercase_text;
	if (GDVIRTUAL_CALL(_string_to_upper, p_string, p_language, uppercase_text)) {
		return uppercase_text;
	}
	return p_string;
}

String TextServerExtension::string_to_title(const String &p_string, const String &p_language) const {
	String titlecase_text;
	if (GDVIRTUAL_CALL(_string_to_title, p_string, p_language, titlecase_text)) {
		return titlecase_text;
	}
	return p_string;
}

String TextServerExtension::string_to_lower(const String &p_string, const String &p_language) const {
	String lowercase_text;
	if (GDVIRTUAL_CALL(_string_to_lower, p_string, p_language, lowercase_text)) {
		return lowercase_text;
	}
	return p_string;
}

TypedArray<Vector3i> TextServerExtension::parse_structured_text(StructuredTextParser p_parser_type, const Array &p_args, const String &p_text) const {
	TypedArray<Vector3i> structured_ranges;
	if (GDVIRTUAL_CALL(_parse_structured_text, p_parser_type, p_args, p_text, structured_ranges)) {
		return structured_ranges;
	}
	return TextServer::parse_structured_text(p_parser_type, p_args, p_text);
}

PackedInt32Array TextServerExtension::string_get_word_breaks(const String &p_string, const String &p_language, int64_t p_chars_per_line) const {
	PackedInt32Array word_breaks;
	GDVIRTUAL_CALL(_string_get_word_breaks, p_string, p_language, p_chars_per_line, word_breaks);
	return word_breaks;
}

PackedInt32Array TextServerExtension::string_get_character_breaks(const String &p_string, const String &p_language) const {
	PackedInt32Array character_breaks;
	if (GDVIRTUAL_CALL(_string_get_character_breaks, p_string, p_language, character_breaks)) {
		return character_breaks;
	}
	return TextServer::string_get_character_breaks(p_string, p_language);
}

int64_t TextServerExtension::is_confusable(const String &p_string, const PackedStringArray &p_dict) const {
	int64_t confusable_string_index;
	if (GDVIRTUAL_CALL(_is_confusable, p_string, p_dict, confusable_string_index)) {
		return confusable_string_index;
	}
	return TextServer::is_confusable(p_string, p_dict);
}

bool TextServerExtension::spoof_check(const String &p_string) const {
	bool likely_spoof;
	if (GDVIRTUAL_CALL(_spoof_check, p_string, likely_spoof)) {
		return likely_spoof;
	}
	return TextServer::spoof_check(p_string);
}

void TextServerExtension::cleanup() {
	GDVIRTUAL_CALL(_cleanup);
}

TextServerExtension::TextServerExtension() {
	//NOP
}

TextServerExtension::~TextServerExtension() {
	//NOP
}
