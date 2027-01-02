/**************************************************************************/
/*  doc_probe.c                                                           */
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

#include "gdextension_interface.h"

#include <stdio.h>
#include <string.h>

static GDExtensionInterfaceGetProcAddress get_proc_address;
static GDExtensionClassLibraryPtr library;

#ifndef EMPTY_EXTENSION
// Each StringName occupies one pointer in the 64-bit 4.8 ABI.
static void *probe_name;
static void *parent_name;

static void free_instance(void *p_userdata, GDExtensionClassInstancePtr p_instance) {
	// The probe is abstract.
}
#endif

static void initialize(void *p_userdata, GDExtensionInitializationLevel p_level) {
	if (p_level != GDEXTENSION_INITIALIZATION_SCENE) {
		return;
	}

#ifdef EMPTY_EXTENSION
	fprintf(stderr, "Empty documentation probe loaded.\n");
#else
	GDExtensionInterfaceStringNameNewWithLatin1Chars make_name = (GDExtensionInterfaceStringNameNewWithLatin1Chars)get_proc_address("string_name_new_with_latin1_chars");
	GDExtensionInterfaceClassdbRegisterExtensionClass6 register_class = (GDExtensionInterfaceClassdbRegisterExtensionClass6)get_proc_address("classdb_register_extension_class6");
	make_name(&probe_name, "DocumentationProbe", 0);
	make_name(&parent_name, "RefCounted", 0);
	GDExtensionClassCreationInfo6 info = { 0 };
	info.is_abstract = 1;
	info.is_exposed = 1;
	info.free_instance_func = free_instance;
	register_class(library, &probe_name, &parent_name, &info);
	fprintf(stderr, "DocumentationProbe registered.\n");
#endif
}

static void deinitialize(void *p_userdata, GDExtensionInitializationLevel p_level) {
	if (p_level != GDEXTENSION_INITIALIZATION_SCENE) {
		return;
	}

#ifdef EMPTY_EXTENSION
	fprintf(stderr, "Empty documentation probe unloaded.\n");
#else
	GDExtensionInterfaceClassdbUnregisterExtensionClass unregister_class = (GDExtensionInterfaceClassdbUnregisterExtensionClass)get_proc_address("classdb_unregister_extension_class");
	// The 64-bit extension ABI returns an opaque function pointer. Restore
	// its declared signature before calling the destructor lookup.
	GDExtensionInterfaceFunctionPtr destructor_lookup = get_proc_address("variant_get_ptr_destructor");
	GDExtensionInterfaceVariantGetPtrDestructor get_destructor;
	_Static_assert(sizeof(get_destructor) == sizeof(destructor_lookup), "Unsupported extension ABI");
	memcpy(&get_destructor, &destructor_lookup, sizeof(get_destructor));
	GDExtensionPtrDestructor destroy_name = get_destructor(GDEXTENSION_VARIANT_TYPE_STRING_NAME);
	unregister_class(library, &probe_name);
	destroy_name(&probe_name);
	destroy_name(&parent_name);
	fprintf(stderr, "DocumentationProbe unregistered.\n");
#endif
}

GDExtensionBool documentation_probe_init(GDExtensionInterfaceGetProcAddress p_get_proc_address, GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
	get_proc_address = p_get_proc_address;
	library = p_library;
	r_initialization->minimum_initialization_level = GDEXTENSION_INITIALIZATION_SCENE;
	r_initialization->initialize = initialize;
	r_initialization->deinitialize = deinitialize;
	return 1;
}
