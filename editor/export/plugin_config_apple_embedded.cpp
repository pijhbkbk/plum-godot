/**************************************************************************/
/*  plugin_config_apple_embedded.cpp                                      */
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

#include "plugin_config_apple_embedded.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"

String PluginConfigAppleEmbedded::resolve_local_dependency_path(String p_plugin_config_dir, String p_dependency_path) {
	String absolute_path;

	if (p_dependency_path.is_empty()) {
		return absolute_path;
	}

	if (p_dependency_path.is_absolute_path()) {
		return p_dependency_path;
	}

	String res_path = ProjectSettings::get_singleton()->globalize_path("res://");
	absolute_path = p_plugin_config_dir.path_join(p_dependency_path);

	return absolute_path.replace(res_path, "res://");
}

String PluginConfigAppleEmbedded::resolve_system_dependency_path(String p_dependency_path) {
	String absolute_path;

	if (p_dependency_path.is_empty()) {
		return absolute_path;
	}

	if (p_dependency_path.is_absolute_path()) {
		return p_dependency_path;
	}

	String system_path = "/System/Library/Frameworks";

	return system_path.path_join(p_dependency_path);
}

Vector<String> PluginConfigAppleEmbedded::resolve_local_dependencies(String p_plugin_config_dir, Vector<String> p_paths) {
	Vector<String> paths;

	for (int i = 0; i < p_paths.size(); i++) {
		String path = resolve_local_dependency_path(p_plugin_config_dir, p_paths[i]);

		if (path.is_empty()) {
			continue;
		}

		paths.push_back(path);
	}

	return paths;
}

Vector<String> PluginConfigAppleEmbedded::resolve_system_dependencies(Vector<String> p_paths) {
	Vector<String> paths;

	for (int i = 0; i < p_paths.size(); i++) {
		String path = resolve_system_dependency_path(p_paths[i]);

		if (path.is_empty()) {
			continue;
		}

		paths.push_back(path);
	}

	return paths;
}

bool PluginConfigAppleEmbedded::validate_plugin(PluginConfigAppleEmbedded &r_plugin_config) {
	bool valid_name = !r_plugin_config.name.is_empty();
	bool valid_binary_name = !r_plugin_config.binary.is_empty();
	bool valid_initialize = !r_plugin_config.initialization_method.is_empty();
	bool valid_deinitialize = !r_plugin_config.deinitialization_method.is_empty();

	bool fields_value = valid_name && valid_binary_name && valid_initialize && valid_deinitialize;

	if (!fields_value) {
		return false;
	}

	String plugin_extension = r_plugin_config.binary.get_extension().to_lower();

	if ((plugin_extension == "a" && FileAccess::exists(r_plugin_config.binary)) ||
			(plugin_extension == "xcframework" && DirAccess::exists(r_plugin_config.binary))) {
		r_plugin_config.valid_config = true;
		r_plugin_config.supports_targets = false;
	} else {
		String file_path = r_plugin_config.binary.get_base_dir();
		String file_name = r_plugin_config.binary.get_basename().get_file();
		String file_extension = r_plugin_config.binary.get_extension();
		String release_file_name = file_path.path_join(file_name + ".release." + file_extension);
		String debug_file_name = file_path.path_join(file_name + ".debug." + file_extension);

		if ((plugin_extension == "a" && FileAccess::exists(release_file_name) && FileAccess::exists(debug_file_name)) ||
				(plugin_extension == "xcframework" && DirAccess::exists(release_file_name) && DirAccess::exists(debug_file_name))) {
			r_plugin_config.valid_config = true;
			r_plugin_config.supports_targets = true;
		}
	}

	return r_plugin_config.valid_config;
}

String PluginConfigAppleEmbedded::get_plugin_main_binary(PluginConfigAppleEmbedded &p_plugin_config, bool p_debug) {
	if (!p_plugin_config.supports_targets) {
		return p_plugin_config.binary;
	}

	String plugin_binary_dir = p_plugin_config.binary.get_base_dir();
	String plugin_name_prefix = p_plugin_config.binary.get_basename().get_file();
	String plugin_extension = p_plugin_config.binary.get_extension();
	String plugin_file = plugin_name_prefix + "." + (p_debug ? "debug" : "release") + "." + plugin_extension;

	return plugin_binary_dir.path_join(plugin_file);
}

uint64_t PluginConfigAppleEmbedded::get_plugin_modification_time(const PluginConfigAppleEmbedded &p_plugin_config, const String &p_config_path) {
	uint64_t last_updated = FileAccess::get_modified_time(p_config_path);

	if (!p_plugin_config.supports_targets) {
		last_updated = MAX(last_updated, FileAccess::get_modified_time(p_plugin_config.binary));
	} else {
		String file_path = p_plugin_config.binary.get_base_dir();
		String file_name = p_plugin_config.binary.get_basename().get_file();
		String plugin_extension = p_plugin_config.binary.get_extension();
		String release_file_name = file_path.path_join(file_name + ".release." + plugin_extension);
		String debug_file_name = file_path.path_join(file_name + ".debug." + plugin_extension);

		last_updated = MAX(last_updated, FileAccess::get_modified_time(release_file_name));
		last_updated = MAX(last_updated, FileAccess::get_modified_time(debug_file_name));
	}

	return last_updated;
}

PluginConfigAppleEmbedded PluginConfigAppleEmbedded::load_plugin_config(Ref<ConfigFile> p_config_file, const String &p_path) {
	PluginConfigAppleEmbedded plugin_config = {};

	if (p_config_file.is_null()) {
		return plugin_config;
	}

	p_config_file->clear();

	Error error = p_config_file->load(p_path);

	if (error != OK) {
		return plugin_config;
	}

	String config_base_dir = p_path.get_base_dir();

	plugin_config.name = p_config_file->get_value(PluginConfigAppleEmbedded::CONFIG_SECTION, PluginConfigAppleEmbedded::CONFIG_NAME_KEY, String());
	plugin_config.initialization_method = p_config_file->get_value(PluginConfigAppleEmbedded::CONFIG_SECTION, PluginConfigAppleEmbedded::CONFIG_INITIALIZE_KEY, String());
	plugin_config.deinitialization_method = p_config_file->get_value(PluginConfigAppleEmbedded::CONFIG_SECTION, PluginConfigAppleEmbedded::CONFIG_DEINITIALIZE_KEY, String());

	String binary_path = p_config_file->get_value(PluginConfigAppleEmbedded::CONFIG_SECTION, PluginConfigAppleEmbedded::CONFIG_BINARY_KEY, String());
	plugin_config.binary = resolve_local_dependency_path(config_base_dir, binary_path);

	if (p_config_file->has_section(PluginConfigAppleEmbedded::DEPENDENCIES_SECTION)) {
		Vector<String> linked_dependencies = p_config_file->get_value(PluginConfigAppleEmbedded::DEPENDENCIES_SECTION, PluginConfigAppleEmbedded::DEPENDENCIES_LINKED_KEY, Vector<String>());
		Vector<String> embedded_dependencies = p_config_file->get_value(PluginConfigAppleEmbedded::DEPENDENCIES_SECTION, PluginConfigAppleEmbedded::DEPENDENCIES_EMBEDDED_KEY, Vector<String>());
		Vector<String> system_dependencies = p_config_file->get_value(PluginConfigAppleEmbedded::DEPENDENCIES_SECTION, PluginConfigAppleEmbedded::DEPENDENCIES_SYSTEM_KEY, Vector<String>());
		Vector<String> files = p_config_file->get_value(PluginConfigAppleEmbedded::DEPENDENCIES_SECTION, PluginConfigAppleEmbedded::DEPENDENCIES_FILES_KEY, Vector<String>());

		plugin_config.linked_dependencies = resolve_local_dependencies(config_base_dir, linked_dependencies);
		plugin_config.embedded_dependencies = resolve_local_dependencies(config_base_dir, embedded_dependencies);
		plugin_config.system_dependencies = resolve_system_dependencies(system_dependencies);

		plugin_config.files_to_copy = resolve_local_dependencies(config_base_dir, files);

		plugin_config.capabilities = p_config_file->get_value(PluginConfigAppleEmbedded::DEPENDENCIES_SECTION, PluginConfigAppleEmbedded::DEPENDENCIES_CAPABILITIES_KEY, Vector<String>());

		plugin_config.linker_flags = p_config_file->get_value(PluginConfigAppleEmbedded::DEPENDENCIES_SECTION, PluginConfigAppleEmbedded::DEPENDENCIES_LINKER_FLAGS, Vector<String>());

		Array spm_packages = p_config_file->get_value(PluginConfigAppleEmbedded::DEPENDENCIES_SECTION, PluginConfigAppleEmbedded::DEPENDENCIES_SPM_PACKAGES_KEY, Array());
		for (int i = 0; i < spm_packages.size(); i++) {
			Dictionary package_config = spm_packages[i];
			PluginConfigAppleEmbedded::SPMPackage package;
			package.url = package_config.get("url", String());
			package.version = package_config.get("version", String());

			Array products = package_config.get("products", Array());
			for (int j = 0; j < products.size(); j++) {
				package.products.push_back(products[j]);
			}
			plugin_config.spm_packages.push_back(package);
		}
	}

	if (p_config_file->has_section(PluginConfigAppleEmbedded::PLIST_SECTION)) {
		Vector<String> keys = p_config_file->get_section_keys(PluginConfigAppleEmbedded::PLIST_SECTION);

		for (const String &key : keys) {
			Vector<String> key_components = key.split(":");

			String key_value = "";
			PluginConfigAppleEmbedded::PlistItemType key_type = PluginConfigAppleEmbedded::PlistItemType::UNKNOWN;

			if (key_components.size() == 1) {
				key_value = key_components[0];
				key_type = PluginConfigAppleEmbedded::PlistItemType::STRING;
			} else if (key_components.size() == 2) {
				key_value = key_components[0];

				if (key_components[1].to_lower() == "string") {
					key_type = PluginConfigAppleEmbedded::PlistItemType::STRING;
				} else if (key_components[1].to_lower() == "integer") {
					key_type = PluginConfigAppleEmbedded::PlistItemType::INTEGER;
				} else if (key_components[1].to_lower() == "boolean") {
					key_type = PluginConfigAppleEmbedded::PlistItemType::BOOLEAN;
				} else if (key_components[1].to_lower() == "raw") {
					key_type = PluginConfigAppleEmbedded::PlistItemType::RAW;
				} else if (key_components[1].to_lower() == "string_input") {
					key_type = PluginConfigAppleEmbedded::PlistItemType::STRING_INPUT;
				}
			}

			if (key_value.is_empty() || key_type == PluginConfigAppleEmbedded::PlistItemType::UNKNOWN) {
				continue;
			}

			String value;

			switch (key_type) {
				case PluginConfigAppleEmbedded::PlistItemType::STRING: {
					String raw_value = p_config_file->get_value(PluginConfigAppleEmbedded::PLIST_SECTION, key, String());
					value = "<string>" + raw_value + "</string>";
				} break;
				case PluginConfigAppleEmbedded::PlistItemType::INTEGER: {
					int raw_value = p_config_file->get_value(PluginConfigAppleEmbedded::PLIST_SECTION, key, 0);
					Dictionary value_dictionary;
					String value_format = "<integer>$value</integer>";
					value_dictionary["value"] = raw_value;
					value = value_format.format(value_dictionary, "$_");
				} break;
				case PluginConfigAppleEmbedded::PlistItemType::BOOLEAN:
					if (p_config_file->get_value(PluginConfigAppleEmbedded::PLIST_SECTION, key, false)) {
						value = "<true/>";
					} else {
						value = "<false/>";
					}
					break;
				case PluginConfigAppleEmbedded::PlistItemType::RAW: {
					String raw_value = p_config_file->get_value(PluginConfigAppleEmbedded::PLIST_SECTION, key, String());
					value = raw_value;
				} break;
				case PluginConfigAppleEmbedded::PlistItemType::STRING_INPUT: {
					String raw_value = p_config_file->get_value(PluginConfigAppleEmbedded::PLIST_SECTION, key, String());
					value = raw_value;
				} break;
				default:
					continue;
			}

			plugin_config.plist[key_value] = PluginConfigAppleEmbedded::PlistItem{ key_type, value };
		}
	}

	if (validate_plugin(plugin_config)) {
		plugin_config.last_updated = get_plugin_modification_time(plugin_config, p_path);
	}

	return plugin_config;
}
