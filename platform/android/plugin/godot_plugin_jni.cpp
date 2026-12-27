/**************************************************************************/
/*  godot_plugin_jni.cpp                                                  */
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

#include "godot_plugin_jni.h"

#include "api/java_class_wrapper.h"
#include "api/jni_singleton.h"
#include "jni_utils.h"

#include "core/config/engine.h"
#include "core/error/error_macros.h"

static HashMap<String, JNISingleton *> jni_singletons;

void unregister_plugins_singletons() {
	for (const KeyValue<String, JNISingleton *> &E : jni_singletons) {
		Engine::get_singleton()->remove_singleton(E.key);

		memdelete(E.value);
	}
	jni_singletons.clear();
}

extern "C" {

JNIEXPORT jboolean JNICALL Java_org_godotengine_godot_plugin_GodotPlugin_nativeRegisterSingleton(JNIEnv *p_env, jclass p_java_class, jstring p_name, jobject p_object) {
	String singname = jstring_to_string(p_name, p_env);

	ERR_FAIL_COND_V(jni_singletons.has(singname), false);

	jclass java_class = p_env->GetObjectClass(p_object);
	Ref<JavaClass> java_class_wrapped = JavaClassWrapper::get_singleton()->wrap_jclass(java_class, true);
	p_env->DeleteLocalRef(java_class);

	Ref<JavaObject> plugin_object = memnew(JavaObject(java_class_wrapped, p_object));
	JNISingleton *plugin_singleton = memnew(JNISingleton(plugin_object));
	jni_singletons[singname] = plugin_singleton;

	Engine::get_singleton()->add_singleton(Engine::Singleton(singname, plugin_singleton));
	return true;
}

JNIEXPORT void JNICALL Java_org_godotengine_godot_plugin_GodotPlugin_nativeRegisterMethod(JNIEnv *p_env, jclass p_java_class, jstring p_singleton_name, jstring p_name, jstring p_return_type, jobjectArray p_argument_types) {
	String singname = jstring_to_string(p_singleton_name, p_env);

	ERR_FAIL_COND(!jni_singletons.has(singname));

	JNISingleton *s = jni_singletons.get(singname);

	String mname = jstring_to_string(p_name, p_env);
	String retval = jstring_to_string(p_return_type, p_env);
	Vector<Variant::Type> types;

	int string_count = p_env->GetArrayLength(p_argument_types);

	for (int i = 0; i < string_count; i++) {
		jstring string = (jstring)p_env->GetObjectArrayElement(p_argument_types, i);
		const String argument_type = jstring_to_string(string, p_env);
		types.push_back(get_jni_type(argument_type));
	}

	s->add_method(mname, types, get_jni_type(retval));
}

JNIEXPORT void JNICALL Java_org_godotengine_godot_plugin_GodotPlugin_nativeRegisterSignal(JNIEnv *p_env, jclass p_java_class, jstring p_plugin_name, jstring p_signal_name, jobjectArray p_signal_parameter_types) {
	String singleton_name = jstring_to_string(p_plugin_name, p_env);

	ERR_FAIL_COND(!jni_singletons.has(singleton_name));

	JNISingleton *singleton = jni_singletons.get(singleton_name);

	String signal_name = jstring_to_string(p_signal_name, p_env);
	Vector<Variant::Type> types;

	int string_count = p_env->GetArrayLength(p_signal_parameter_types);

	for (int i = 0; i < string_count; i++) {
		jstring j_signal_param_type = (jstring)p_env->GetObjectArrayElement(p_signal_parameter_types, i);
		const String signal_param_type = jstring_to_string(j_signal_param_type, p_env);
		types.push_back(get_jni_type(signal_param_type));
	}

	singleton->add_signal(signal_name, types);
}

JNIEXPORT void JNICALL Java_org_godotengine_godot_plugin_GodotPlugin_nativeEmitSignal(JNIEnv *p_env, jclass p_java_class, jstring p_plugin_name, jstring p_signal_name, jobjectArray p_signal_parameters) {
	String singleton_name = jstring_to_string(p_plugin_name, p_env);

	ERR_FAIL_COND(!jni_singletons.has(singleton_name));

	JNISingleton *singleton = jni_singletons.get(singleton_name);

	String signal_name = jstring_to_string(p_signal_name, p_env);

	int count = p_env->GetArrayLength(p_signal_parameters);

	Variant *variant_params = (Variant *)alloca(sizeof(Variant) * count);
	const Variant **variant_arguments = (const Variant **)alloca(sizeof(Variant *) * count);

	for (int i = 0; i < count; i++) {
		jobject j_param = p_env->GetObjectArrayElement(p_signal_parameters, i);
		memnew_placement(&variant_params[i], Variant(_jobject_to_variant(p_env, j_param)));
		variant_arguments[i] = &variant_params[i];
		p_env->DeleteLocalRef(j_param);
	}

	singleton->emit_signalp(StringName(signal_name), variant_arguments, count);

	// Manually invoke the destructor to decrease the reference counts for the variant arguments.
	for (int i = 0; i < count; i++) {
		variant_params[i].~Variant();
	}
}
}
