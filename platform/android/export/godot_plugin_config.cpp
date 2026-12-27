/**************************************************************************/
/*  godot_plugin_config.cpp                                               */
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

#include "godot_plugin_config.h"

#ifndef DISABLE_DEPRECATED

#include "core/config/project_settings.h"

/*
 * Set of prebuilt plugins.
 * Currently unused, this is just for future reference:
 */
// static const PluginConfigAndroid MY_PREBUILT_PLUGIN = {
//    /*.valid_config =*/true,
//    /*.last_updated =*/0,
//    /*.name =*/"GodotPayment",
//    /*.binary_type =*/"local",
//    /*.binary =*/"res://android/build/libs/plugins/GodotPayment.release.aar",
//    /*.local_dependencies =*/{},
//     /*.remote_dependencies =*/String("com.android.billingclient:billing:2.2.1").split("|"),
//     /*.custom_maven_repos =*/{}
// };

String PluginConfigAndroid::resolve_local_dependency_path(String p_plugin_config_dir, String p_dependency_path) {
	String absolute_path;
	if (!p_dependency_path.is_empty()) {
		if (p_dependency_path.is_absolute_path()) {
			absolute_path = ProjectSettings::get_singleton()->globalize_path(p_dependency_path);
		} else {
			absolute_path = p_plugin_config_dir.path_join(p_dependency_path);
		}
	}

	return absolute_path;
}

PluginConfigAndroid PluginConfigAndroid::resolve_prebuilt_plugin(PluginConfigAndroid p_prebuilt_plugin, String p_plugin_config_dir) {
	PluginConfigAndroid resolved = p_prebuilt_plugin;
	resolved.binary = resolved.binary_type == PluginConfigAndroid::BINARY_TYPE_LOCAL ? resolve_local_dependency_path(p_plugin_config_dir, p_prebuilt_plugin.binary) : p_prebuilt_plugin.binary;
	if (!p_prebuilt_plugin.local_dependencies.is_empty()) {
		resolved.local_dependencies.clear();
		for (int i = 0; i < p_prebuilt_plugin.local_dependencies.size(); i++) {
			resolved.local_dependencies.push_back(resolve_local_dependency_path(p_plugin_config_dir, p_prebuilt_plugin.local_dependencies[i]));
		}
	}
	return resolved;
}

Vector<PluginConfigAndroid> PluginConfigAndroid::get_prebuilt_plugins(String p_plugins_base_dir) {
	Vector<PluginConfigAndroid> prebuilt_plugins;
	return prebuilt_plugins;
}

bool PluginConfigAndroid::is_plugin_config_valid(PluginConfigAndroid p_plugin_config) {
	bool valid_name = !p_plugin_config.name.is_empty();
	bool valid_binary_type = p_plugin_config.binary_type == PluginConfigAndroid::BINARY_TYPE_LOCAL ||
			p_plugin_config.binary_type == PluginConfigAndroid::BINARY_TYPE_REMOTE;

	bool valid_binary = false;
	if (valid_binary_type) {
		valid_binary = !p_plugin_config.binary.is_empty() &&
				(p_plugin_config.binary_type == PluginConfigAndroid::BINARY_TYPE_REMOTE ||
						FileAccess::exists(p_plugin_config.binary));
	}

	bool valid_local_dependencies = true;
	if (!p_plugin_config.local_dependencies.is_empty()) {
		for (int i = 0; i < p_plugin_config.local_dependencies.size(); i++) {
			if (!FileAccess::exists(p_plugin_config.local_dependencies[i])) {
				valid_local_dependencies = false;
				break;
			}
		}
	}
	return valid_name && valid_binary && valid_binary_type && valid_local_dependencies;
}

uint64_t PluginConfigAndroid::get_plugin_modification_time(const PluginConfigAndroid &p_plugin_config, const String &p_config_path) {
	uint64_t last_updated = FileAccess::get_modified_time(p_config_path);
	last_updated = MAX(last_updated, FileAccess::get_modified_time(p_plugin_config.binary));

	for (int i = 0; i < p_plugin_config.local_dependencies.size(); i++) {
		String binary = p_plugin_config.local_dependencies.get(i);
		last_updated = MAX(last_updated, FileAccess::get_modified_time(binary));
	}

	return last_updated;
}

PluginConfigAndroid PluginConfigAndroid::load_plugin_config(Ref<ConfigFile> p_config_file, const String &p_path) {
	PluginConfigAndroid plugin_config = {};

	if (p_config_file.is_valid()) {
		Error error = p_config_file->load(p_path);
		if (error == OK) {
			String config_base_dir = p_path.get_base_dir();

			plugin_config.name = p_config_file->get_value(PluginConfigAndroid::CONFIG_SECTION, PluginConfigAndroid::CONFIG_NAME_KEY, String());
			plugin_config.binary_type = p_config_file->get_value(PluginConfigAndroid::CONFIG_SECTION, PluginConfigAndroid::CONFIG_BINARY_TYPE_KEY, String());

			String binary_path = p_config_file->get_value(PluginConfigAndroid::CONFIG_SECTION, PluginConfigAndroid::CONFIG_BINARY_KEY, String());
			plugin_config.binary = plugin_config.binary_type == PluginConfigAndroid::BINARY_TYPE_LOCAL ? resolve_local_dependency_path(config_base_dir, binary_path) : binary_path;

			if (p_config_file->has_section(PluginConfigAndroid::DEPENDENCIES_SECTION)) {
				Vector<String> local_dependencies_paths = p_config_file->get_value(PluginConfigAndroid::DEPENDENCIES_SECTION, PluginConfigAndroid::DEPENDENCIES_LOCAL_KEY, Vector<String>());
				if (!local_dependencies_paths.is_empty()) {
					for (int i = 0; i < local_dependencies_paths.size(); i++) {
						plugin_config.local_dependencies.push_back(resolve_local_dependency_path(config_base_dir, local_dependencies_paths[i]));
					}
				}

				plugin_config.remote_dependencies = p_config_file->get_value(PluginConfigAndroid::DEPENDENCIES_SECTION, PluginConfigAndroid::DEPENDENCIES_REMOTE_KEY, Vector<String>());
				plugin_config.custom_maven_repos = p_config_file->get_value(PluginConfigAndroid::DEPENDENCIES_SECTION, PluginConfigAndroid::DEPENDENCIES_CUSTOM_MAVEN_REPOS_KEY, Vector<String>());
			}

			plugin_config.valid_config = is_plugin_config_valid(plugin_config);
			plugin_config.last_updated = get_plugin_modification_time(plugin_config, p_path);
		}
	}

	return plugin_config;
}

void PluginConfigAndroid::get_plugins_binaries(String p_binary_type, Vector<PluginConfigAndroid> p_plugins_configs, Vector<String> &r_result) {
	if (!p_plugins_configs.is_empty()) {
		for (int i = 0; i < p_plugins_configs.size(); i++) {
			PluginConfigAndroid config = p_plugins_configs[i];
			if (!config.valid_config) {
				continue;
			}

			if (config.binary_type == p_binary_type) {
				r_result.push_back(config.binary);
			}

			if (p_binary_type == PluginConfigAndroid::BINARY_TYPE_LOCAL) {
				r_result.append_array(config.local_dependencies);
			}

			if (p_binary_type == PluginConfigAndroid::BINARY_TYPE_REMOTE) {
				r_result.append_array(config.remote_dependencies);
			}
		}
	}
}

void PluginConfigAndroid::get_plugins_custom_maven_repos(Vector<PluginConfigAndroid> p_plugins_configs, Vector<String> &r_result) {
	if (!p_plugins_configs.is_empty()) {
		for (int i = 0; i < p_plugins_configs.size(); i++) {
			PluginConfigAndroid config = p_plugins_configs[i];
			if (!config.valid_config) {
				continue;
			}

			r_result.append_array(config.custom_maven_repos);
		}
	}
}

void PluginConfigAndroid::get_plugins_names(Vector<PluginConfigAndroid> p_plugins_configs, Vector<String> &r_result) {
	if (!p_plugins_configs.is_empty()) {
		for (int i = 0; i < p_plugins_configs.size(); i++) {
			PluginConfigAndroid config = p_plugins_configs[i];
			if (!config.valid_config) {
				continue;
			}

			r_result.push_back(config.name);
		}
	}
}

#endif // DISABLE_DEPRECATED
