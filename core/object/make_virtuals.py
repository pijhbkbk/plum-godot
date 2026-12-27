script_call = """ScriptInstance *_script_instance = ((Object *)(this))->get_script_instance();\\
		if (_script_instance) {\\
			Callable::CallError ce;\\
			$CALLSIARGS\\
			$CALLSIBEGIN_script_instance->callp(_gdvirtual_##$VARNAME##_sn, $CALLSIARGPASS, ce);\\
			if (ce.error == Callable::CallError::CALL_OK) {\\
				$CALLSIRET\\
				return true;\\
			}\\
		}"""

script_has_method = """ScriptInstance *_script_instance = ((Object *)(this))->get_script_instance();\\
		if (_script_instance && _script_instance->has_method(_gdvirtual_##$VARNAME##_sn)) {\\
			return true;\\
		}"""

proto = """#define GDVIRTUAL$VER($ALIAS $RET m_name $ARG)\\
	mutable void *_gdvirtual_##$VARNAME = nullptr;\\
	_FORCE_INLINE_ bool _gdvirtual_##$VARNAME##_call($CALLARGS) $CONST {\\
		static const StringName _gdvirtual_##$VARNAME##_sn = StringName(#m_name, true);\\
		$SCRIPTCALL\\
		if (_get_extension()) {\\
			if (unlikely(!_gdvirtual_##$VARNAME)) {\\
			    _gdvirtual_init_method_ptr(_gdvirtual_##$VARNAME##_get_method_info().get_compatibility_hash(), _gdvirtual_##$VARNAME, _gdvirtual_##$VARNAME##_sn, $COMPAT);\\
			}\\
			if (_gdvirtual_##$VARNAME != reinterpret_cast<void*>(_INVALID_GDVIRTUAL_FUNC_ADDR)) {\\
				$CALLPTRARGS\\
				$CALLPTRRETDEF\\
				if (_get_extension()->call_virtual_with_data) {\\
					_get_extension()->call_virtual_with_data(_get_extension_instance(), &_gdvirtual_##$VARNAME##_sn, _gdvirtual_##$VARNAME, $CALLPTRARGPASS, $CALLPTRRETPASS);\\
					$CALLPTRRET\\
				} else {\\
					((GDExtensionClassCallVirtual)_gdvirtual_##$VARNAME)(_get_extension_instance(), $CALLPTRARGPASS, $CALLPTRRETPASS);\\
					$CALLPTRRET\\
				}\\
				return true;\\
			}\\
		}\\
		$REQCHECK\\
		$RVOID\\
		return false;\\
	}\\
	_FORCE_INLINE_ bool _gdvirtual_##$VARNAME##_overridden() const {\\
		static const StringName _gdvirtual_##$VARNAME##_sn = StringName(#m_name, true);\\
		$SCRIPTHASMETHOD\\
		if (_get_extension()) {\\
			if (unlikely(!_gdvirtual_##$VARNAME)) {\\
			    _gdvirtual_init_method_ptr(_gdvirtual_##$VARNAME##_get_method_info().get_compatibility_hash(), _gdvirtual_##$VARNAME, _gdvirtual_##$VARNAME##_sn, $COMPAT);\\
			}\\
			if (_gdvirtual_##$VARNAME != reinterpret_cast<void*>(_INVALID_GDVIRTUAL_FUNC_ADDR)) {\\
				return true;\\
			}\\
		}\\
		return false;\\
	}\\
	_FORCE_INLINE_ static MethodInfo _gdvirtual_##$VARNAME##_get_method_info() {\\
		MethodInfo method_info;\\
		method_info.name = #m_name;\\
		method_info.flags = $METHOD_FLAGS;\\
		$FILL_METHOD_INFO\\
		return method_info;\\
	}

"""


def generate_version(argcount, const=False, returns=False, required=False, compat=False):
    wrapper = proto
    if compat:
        wrapper = wrapper.replace("$SCRIPTCALL", "")
        wrapper = wrapper.replace("$SCRIPTHASMETHOD", "")
    else:
        wrapper = wrapper.replace("$SCRIPTCALL", script_call)
        wrapper = wrapper.replace("$SCRIPTHASMETHOD", script_has_method)

    macro_suffix = str(argcount)
    method_info = ""
    method_flags = "METHOD_FLAG_VIRTUAL"
    if returns:
        macro_suffix += "R"
        wrapper = wrapper.replace("$RET", "m_ret,")
        wrapper = wrapper.replace("$RVOID", "(void)r_ret;")  # If required, may lead to uninitialized errors
        wrapper = wrapper.replace("$CALLPTRRETDEF", "PtrToArg<m_ret>::EncodeT ret;")
        method_info += "method_info.return_val = GetTypeInfo<m_ret>::get_class_info();\\\n"
        method_info += "\t\tmethod_info.return_val_metadata = GetTypeInfo<m_ret>::METADATA;"
    else:
        wrapper = wrapper.replace("$RET ", "")
        wrapper = wrapper.replace("\t\t$RVOID\\\n", "")
        wrapper = wrapper.replace("\t\t\t$CALLPTRRETDEF\\\n", "")

    if const:
        macro_suffix += "C"
        method_flags += " | METHOD_FLAG_CONST"
        wrapper = wrapper.replace("$CONST", "const")
    else:
        wrapper = wrapper.replace("$CONST ", "")

    if required:
        macro_suffix += "_REQUIRED"
        method_flags += " | METHOD_FLAG_VIRTUAL_REQUIRED"
        wrapper = wrapper.replace(
            "$REQCHECK",
            "static bool _gdvirtual_required_error_shown = false;\\\n\t\t_gdvirtual_print_required_error(this, _gdvirtual_##m_name##_sn, _gdvirtual_required_error_shown);",
        )
    else:
        wrapper = wrapper.replace("\t\t$REQCHECK\\\n", "")

    if compat:
        macro_suffix += "_COMPAT"
        wrapper = wrapper.replace("$COMPAT", "true")
        wrapper = wrapper.replace("$ALIAS", "m_alias,")
        wrapper = wrapper.replace("$VARNAME", "m_alias")
    else:
        wrapper = wrapper.replace("$COMPAT", "false")
        wrapper = wrapper.replace("$ALIAS ", "")
        wrapper = wrapper.replace("$VARNAME", "m_name")

    wrapper = wrapper.replace("$METHOD_FLAGS", method_flags)
    wrapper = wrapper.replace("$VER", macro_suffix)
    macro_parameters = ""
    parameter_declarations = ""
    script_arguments = ""
    script_argument_pointers = ""
    encoded_argument_pointers = ""
    if argcount > 0:
        macro_parameters += ", "
        script_arguments = f"Variant vargs[{argcount}] = {{ "
        script_argument_pointers = f"\t\t\tconst Variant *vargptrs[{argcount}] = {{ "
        encoded_argument_pointers = f"\t\t\tGDExtensionConstTypePtr argptrs[{argcount}] = {{ "

        if method_info:
            method_info += "\\\n\t\t"
        method_info += (
            "_gdvirtual_set_method_info_args<"
            + ", ".join(f"m_type{i + 1}" for i in range(argcount))
            + ">(method_info);"
        )

    argument_encoding = ""
    for i in range(argcount):
        if i > 0:
            macro_parameters += ", "
            parameter_declarations += ", "
            script_arguments += ", "
            script_argument_pointers += ", "
            argument_encoding += "\t\t\t"
            encoded_argument_pointers += ", "
        macro_parameters += f"m_type{i + 1}"
        parameter_declarations += f"m_type{i + 1} arg{i + 1}"
        script_arguments += f"VariantInternal::make(arg{i + 1})"
        script_argument_pointers += f"&vargs[{i}]"
        argument_encoding += f"PtrToArg<m_type{i + 1}>::EncodeT argval{i + 1}; PtrToArg<m_type{i + 1}>::encode(arg{i + 1}, &argval{i + 1});\\\n"
        encoded_argument_pointers += f"&argval{i + 1}"

    if argcount:
        script_arguments += " };\\\n"
        script_argument_pointers += " };"
        wrapper = wrapper.replace("$CALLSIARGS", script_arguments + script_argument_pointers)
        wrapper = wrapper.replace("$CALLSIARGPASS", f"(const Variant **)vargptrs, {argcount}")
        encoded_argument_pointers += " };"
        wrapper = wrapper.replace("$CALLPTRARGS", argument_encoding + encoded_argument_pointers)
        wrapper = wrapper.replace("$CALLPTRARGPASS", "reinterpret_cast<GDExtensionConstTypePtr *>(argptrs)")
    else:
        wrapper = wrapper.replace("\t\t\t$CALLSIARGS\\\n", "")
        wrapper = wrapper.replace("$CALLSIARGPASS", "nullptr, 0")
        wrapper = wrapper.replace("\t\t\t$CALLPTRARGS\\\n", "")
        wrapper = wrapper.replace("$CALLPTRARGPASS", "nullptr")

    if returns:
        if argcount > 0:
            parameter_declarations += ", "
        parameter_declarations += "m_ret &r_ret"
        wrapper = wrapper.replace("$CALLSIBEGIN", "Variant ret = ")
        wrapper = wrapper.replace("$CALLSIRET", "r_ret = VariantCaster<m_ret>::cast(ret);")
        wrapper = wrapper.replace("$CALLPTRRETPASS", "&ret")
        wrapper = wrapper.replace("$CALLPTRRET", "r_ret = (m_ret)ret;")
    else:
        wrapper = wrapper.replace("$CALLSIBEGIN", "")
        wrapper = wrapper.replace("\t\t\t\t$CALLSIRET\\\n", "")
        wrapper = wrapper.replace("$CALLPTRRETPASS", "nullptr")
        wrapper = wrapper.replace("\t\t\t\t$CALLPTRRET\\\n", "")

    wrapper = wrapper.replace(" $ARG", macro_parameters)
    wrapper = wrapper.replace("$CALLARGS", parameter_declarations)
    if method_info:
        wrapper = wrapper.replace("$FILL_METHOD_INFO", method_info)
    else:
        wrapper = wrapper.replace("\t\t$FILL_METHOD_INFO\\\n", method_info)

    return wrapper


def run(target, source, env):
    max_argument_count = 12

    header_text = """/* THIS FILE IS GENERATED DO NOT EDIT */
#pragma once

// IWYU pragma: begin_keep
#include "core/object/script_instance.h"
#include "core/variant/method_ptrcall.h"
#include "core/variant/variant_caster.h"
#include "core/variant/variant_internal.h"
// IWYU pragma: end_keep

inline constexpr uintptr_t _INVALID_GDVIRTUAL_FUNC_ADDR = static_cast<uintptr_t>(-1);

template <typename... Args>
_NO_INLINE_ void _gdvirtual_set_method_info_args(MethodInfo &p_method_info) {
	p_method_info.arguments = { GetTypeInfo<Args>::get_class_info()... };
	p_method_info.arguments_metadata = { GetTypeInfo<Args>::METADATA... };
}

_NO_INLINE_ inline void _gdvirtual_print_required_error(const Object *p_object, const StringName &p_method_name, bool &r_error_shown) {
	// Like ERR_PRINT_ONCE but outlined, to save on binary space.
	if (!r_error_shown) {
		r_error_shown = true;
		ERR_PRINT(vformat("Required virtual method %s::%s must be overridden before calling.", p_object->get_class_name(), p_method_name));
	}
}

"""

    for i in range(max_argument_count + 1):
        header_text += f"/* {i} Arguments */\n\n"
        header_text += generate_version(i, False, False)
        header_text += generate_version(i, False, True)
        header_text += generate_version(i, True, False)
        header_text += generate_version(i, True, True)
        header_text += generate_version(i, False, False, True)
        header_text += generate_version(i, False, True, True)
        header_text += generate_version(i, True, False, True)
        header_text += generate_version(i, True, True, True)
        header_text += generate_version(i, False, False, False, True)
        header_text += generate_version(i, False, True, False, True)
        header_text += generate_version(i, True, False, False, True)
        header_text += generate_version(i, True, True, False, True)

    with open(str(target[0]), "w", encoding="utf-8", newline="\n") as f:
        f.write(header_text)
