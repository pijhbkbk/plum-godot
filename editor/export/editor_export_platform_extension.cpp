/**************************************************************************/
/*  editor_export_platform_extension.cpp                                  */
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

#include "editor_export_platform_extension.h"

#include "core/object/class_db.h"
#include "scene/resources/image_texture.h"

void EditorExportPlatformExtension::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_config_error", "error_text"), &EditorExportPlatformExtension::set_config_error);
	ClassDB::bind_method(D_METHOD("get_config_error"), &EditorExportPlatformExtension::get_config_error);

	ClassDB::bind_method(D_METHOD("set_config_missing_templates", "missing_templates"), &EditorExportPlatformExtension::set_config_missing_templates);
	ClassDB::bind_method(D_METHOD("get_config_missing_templates"), &EditorExportPlatformExtension::get_config_missing_templates);

	GDVIRTUAL_BIND(_get_preset_features, "preset");
	GDVIRTUAL_BIND(_is_executable, "path");
	GDVIRTUAL_BIND(_get_export_options);
	GDVIRTUAL_BIND(_should_update_export_options);
	GDVIRTUAL_BIND(_get_export_option_visibility, "preset", "option");
	GDVIRTUAL_BIND(_get_export_option_warning, "preset", "option");

	GDVIRTUAL_BIND(_get_os_name);
	GDVIRTUAL_BIND(_get_name);
	GDVIRTUAL_BIND(_get_logo);

	GDVIRTUAL_BIND(_poll_export);
	GDVIRTUAL_BIND(_get_options_count);
	GDVIRTUAL_BIND(_get_options_tooltip);

	GDVIRTUAL_BIND(_get_option_icon, "device");
#ifndef DISABLE_DEPRECATED
	GDVIRTUAL_BIND_COMPAT(_get_option_icon_bind_compat_108825, "device");
#endif

	GDVIRTUAL_BIND(_get_option_label, "device");
	GDVIRTUAL_BIND(_get_option_tooltip, "device");
	GDVIRTUAL_BIND(_get_device_architecture, "device");

	GDVIRTUAL_BIND(_cleanup);

	GDVIRTUAL_BIND(_run, "preset", "device", "debug_flags");
	GDVIRTUAL_BIND(_get_run_icon);

	GDVIRTUAL_BIND(_can_export, "preset", "debug");
	GDVIRTUAL_BIND(_has_valid_export_configuration, "preset", "debug");
	GDVIRTUAL_BIND(_has_valid_project_configuration, "preset");

	GDVIRTUAL_BIND(_get_binary_extensions, "preset");

	GDVIRTUAL_BIND(_export_project, "preset", "debug", "path", "flags");
	GDVIRTUAL_BIND(_export_pack, "preset", "debug", "path", "flags");
	GDVIRTUAL_BIND(_export_zip, "preset", "debug", "path", "flags");
	GDVIRTUAL_BIND(_export_pack_patch, "preset", "debug", "path", "patches", "flags");
	GDVIRTUAL_BIND(_export_zip_patch, "preset", "debug", "path", "patches", "flags");

	GDVIRTUAL_BIND(_get_platform_features);

	GDVIRTUAL_BIND(_get_debug_protocol);

	GDVIRTUAL_BIND(_initialize);
}

void EditorExportPlatformExtension::get_preset_features(const Ref<EditorExportPreset> &p_preset, List<String> *r_features) const {
	Vector<String> ret;
	if (GDVIRTUAL_CALL(_get_preset_features, p_preset, ret) && r_features) {
		for (const String &E : ret) {
			r_features->push_back(E);
		}
	}
}

bool EditorExportPlatformExtension::is_executable(const String &p_path) const {
	bool path_is_executable = false;
	GDVIRTUAL_CALL(_is_executable, p_path, path_is_executable);
	return path_is_executable;
}

void EditorExportPlatformExtension::get_export_options(List<ExportOption> *r_options) const {
	TypedArray<Dictionary> ret;
	if (GDVIRTUAL_CALL(_get_export_options, ret) && r_options) {
		for (const Variant &var : ret) {
			const Dictionary &d = var;
			ERR_CONTINUE(!d.has("name"));
			ERR_CONTINUE(!d.has("type"));

			PropertyInfo pinfo = PropertyInfo::from_dict(d);
			ERR_CONTINUE(pinfo.name.is_empty() && (pinfo.usage & PROPERTY_USAGE_STORAGE));
			ERR_CONTINUE(pinfo.type < 0 || pinfo.type >= Variant::VARIANT_MAX);

			Variant default_value;
			if (d.has("default_value")) {
				default_value = d["default_value"];
			}
			bool update_visibility = false;
			if (d.has("update_visibility")) {
				update_visibility = d["update_visibility"];
			}
			bool required = false;
			if (d.has("required")) {
				required = d["required"];
			}

			r_options->push_back(ExportOption(pinfo, default_value, update_visibility, required));
		}
	}
}

bool EditorExportPlatformExtension::should_update_export_options() {
	bool needs_option_refresh = false;
	GDVIRTUAL_CALL(_should_update_export_options, needs_option_refresh);
	return needs_option_refresh;
}

bool EditorExportPlatformExtension::get_export_option_visibility(const EditorExportPreset *p_preset, const String &p_option) const {
	bool option_visible = true;
	GDVIRTUAL_CALL(_get_export_option_visibility, Ref<EditorExportPreset>(p_preset), p_option, option_visible);
	return option_visible;
}

String EditorExportPlatformExtension::get_export_option_warning(const EditorExportPreset *p_preset, const StringName &p_name) const {
	String option_warning;
	GDVIRTUAL_CALL(_get_export_option_warning, Ref<EditorExportPreset>(p_preset), p_name, option_warning);
	return option_warning;
}

String EditorExportPlatformExtension::get_os_name() const {
	String operating_system_name;
	GDVIRTUAL_CALL(_get_os_name, operating_system_name);
	return operating_system_name;
}

String EditorExportPlatformExtension::get_name() const {
	String platform_name;
	GDVIRTUAL_CALL(_get_name, platform_name);
	return platform_name;
}

Ref<Texture2D> EditorExportPlatformExtension::get_logo() const {
	Ref<Texture2D> platform_logo;
	GDVIRTUAL_CALL(_get_logo, platform_logo);
	return platform_logo;
}

bool EditorExportPlatformExtension::poll_export() {
	bool deploy_options_changed = false;
	GDVIRTUAL_CALL(_poll_export, deploy_options_changed);
	return deploy_options_changed;
}

int EditorExportPlatformExtension::get_options_count() const {
	int option_count = 0;
	GDVIRTUAL_CALL(_get_options_count, option_count);
	return option_count;
}

String EditorExportPlatformExtension::get_options_tooltip() const {
	String options_tooltip;
	GDVIRTUAL_CALL(_get_options_tooltip, options_tooltip);
	return options_tooltip;
}

Ref<Texture2D> EditorExportPlatformExtension::get_option_icon(int p_index) const {
	Ref<Texture2D> option_icon;
	if (GDVIRTUAL_CALL(_get_option_icon, p_index, option_icon)) {
		return option_icon;
	}
#ifndef DISABLE_DEPRECATED
	Ref<ImageTexture> comp_ret;
	if (GDVIRTUAL_CALL(_get_option_icon_bind_compat_108825, p_index, comp_ret)) {
		return comp_ret;
	}
#endif
	return EditorExportPlatform::get_option_icon(p_index);
}

String EditorExportPlatformExtension::get_option_label(int p_device) const {
	String option_label;
	GDVIRTUAL_CALL(_get_option_label, p_device, option_label);
	return option_label;
}

String EditorExportPlatformExtension::get_option_tooltip(int p_device) const {
	String option_tooltip;
	GDVIRTUAL_CALL(_get_option_tooltip, p_device, option_tooltip);
	return option_tooltip;
}

String EditorExportPlatformExtension::get_device_architecture(int p_device) const {
	String device_architecture;
	GDVIRTUAL_CALL(_get_device_architecture, p_device, device_architecture);
	return device_architecture;
}

void EditorExportPlatformExtension::cleanup() {
	GDVIRTUAL_CALL(_cleanup);
}

Error EditorExportPlatformExtension::run(const Ref<EditorExportPreset> &p_preset, int p_device, BitField<EditorExportPlatform::DebugFlags> p_debug_flags) {
	Error run_error = OK;
	GDVIRTUAL_CALL(_run, p_preset, p_device, p_debug_flags, run_error);
	return run_error;
}

Ref<Texture2D> EditorExportPlatformExtension::get_run_icon() const {
	Ref<Texture2D> run_icon;
	if (GDVIRTUAL_CALL(_get_run_icon, run_icon)) {
		return run_icon;
	}
	return EditorExportPlatform::get_run_icon();
}

bool EditorExportPlatformExtension::can_export(const Ref<EditorExportPreset> &p_preset, String &r_error, bool &r_missing_templates, bool p_debug) const {
	bool export_allowed = false;
	config_error = r_error;
	config_missing_templates = r_missing_templates;
	if (GDVIRTUAL_CALL(_can_export, p_preset, p_debug, export_allowed)) {
		r_error = config_error;
		r_missing_templates = config_missing_templates;
		return export_allowed;
	}
	return EditorExportPlatform::can_export(p_preset, r_error, r_missing_templates, p_debug);
}

bool EditorExportPlatformExtension::has_valid_export_configuration(const Ref<EditorExportPreset> &p_preset, String &r_error, bool &r_missing_templates, bool p_debug) const {
	bool export_configuration_valid = false;
	config_error = r_error;
	config_missing_templates = r_missing_templates;
	if (GDVIRTUAL_CALL(_has_valid_export_configuration, p_preset, p_debug, export_configuration_valid)) {
		r_error = config_error;
		r_missing_templates = config_missing_templates;
	}
	return export_configuration_valid;
}

bool EditorExportPlatformExtension::has_valid_project_configuration(const Ref<EditorExportPreset> &p_preset, String &r_error) const {
	bool project_configuration_valid = false;
	config_error = r_error;
	if (GDVIRTUAL_CALL(_has_valid_project_configuration, p_preset, project_configuration_valid)) {
		r_error = config_error;
	}
	return project_configuration_valid;
}

List<String> EditorExportPlatformExtension::get_binary_extensions(const Ref<EditorExportPreset> &p_preset) const {
	List<String> ret_list;
	Vector<String> ret;
	if (GDVIRTUAL_CALL(_get_binary_extensions, p_preset, ret)) {
		for (const String &E : ret) {
			ret_list.push_back(E);
		}
	}
	return ret_list;
}

Error EditorExportPlatformExtension::export_project(const Ref<EditorExportPreset> &p_preset, bool p_debug, const String &p_path, BitField<EditorExportPlatform::DebugFlags> p_flags, bool p_notify) {
	ExportNotifier notifier(*this, p_preset, p_debug, p_path, p_flags, p_notify);

	Error export_error = FAILED;
	GDVIRTUAL_CALL(_export_project, p_preset, p_debug, p_path, p_flags, export_error);
	return export_error;
}

Error EditorExportPlatformExtension::export_pack(const Ref<EditorExportPreset> &p_preset, bool p_debug, const String &p_path, BitField<EditorExportPlatform::DebugFlags> p_flags) {
	ExportNotifier notifier(*this, p_preset, p_debug, p_path, p_flags);

	Error export_error = FAILED;
	if (GDVIRTUAL_CALL(_export_pack, p_preset, p_debug, p_path, p_flags, export_error)) {
		return export_error;
	}
	return save_pack(p_preset, p_debug, p_path);
}

Error EditorExportPlatformExtension::export_zip(const Ref<EditorExportPreset> &p_preset, bool p_debug, const String &p_path, BitField<EditorExportPlatform::DebugFlags> p_flags) {
	ExportNotifier notifier(*this, p_preset, p_debug, p_path, p_flags);

	Error export_error = FAILED;
	if (GDVIRTUAL_CALL(_export_zip, p_preset, p_debug, p_path, p_flags, export_error)) {
		return export_error;
	}
	return save_zip(p_preset, p_debug, p_path);
}

Error EditorExportPlatformExtension::export_pack_patch(const Ref<EditorExportPreset> &p_preset, bool p_debug, const String &p_path, const Vector<String> &p_patches, BitField<EditorExportPlatform::DebugFlags> p_flags) {
	ExportNotifier notifier(*this, p_preset, p_debug, p_path, p_flags);

	RETURN_IF_ERROR(_load_patches(p_preset, p_patches.is_empty() ? p_preset->get_patches() : p_patches));

	Error export_error = FAILED;
	if (GDVIRTUAL_CALL(_export_pack_patch, p_preset, p_debug, p_path, p_patches, p_flags, export_error)) {
		_unload_patches();
		return export_error;
	}

	Error error = save_pack_patch(p_preset, p_debug, p_path);
	_unload_patches();
	return error;
}

Error EditorExportPlatformExtension::export_zip_patch(const Ref<EditorExportPreset> &p_preset, bool p_debug, const String &p_path, const Vector<String> &p_patches, BitField<EditorExportPlatform::DebugFlags> p_flags) {
	ExportNotifier notifier(*this, p_preset, p_debug, p_path, p_flags);

	RETURN_IF_ERROR(_load_patches(p_preset, p_patches.is_empty() ? p_preset->get_patches() : p_patches));

	Error export_error = FAILED;
	if (GDVIRTUAL_CALL(_export_zip_patch, p_preset, p_debug, p_path, p_patches, p_flags, export_error)) {
		_unload_patches();
		return export_error;
	}

	Error error = save_zip_patch(p_preset, p_debug, p_path);
	_unload_patches();
	return error;
}

void EditorExportPlatformExtension::get_platform_features(List<String> *r_features) const {
	Vector<String> ret;
	if (GDVIRTUAL_CALL(_get_platform_features, ret) && r_features) {
		for (const String &E : ret) {
			r_features->push_back(E);
		}
	}
}

String EditorExportPlatformExtension::get_debug_protocol() const {
	String debug_protocol;
	if (GDVIRTUAL_CALL(_get_debug_protocol, debug_protocol)) {
		return debug_protocol;
	}
	return EditorExportPlatform::get_debug_protocol();
}

void EditorExportPlatformExtension::initialize() {
	GDVIRTUAL_CALL(_initialize);
}

EditorExportPlatformExtension::EditorExportPlatformExtension() {
	//NOP
}

EditorExportPlatformExtension::~EditorExportPlatformExtension() {
	//NOP
}
