proto_mod = """
#define MODBIND$VER($RETTYPE m_name$ARG) \\
virtual $RETVAL _##m_name($FUNCARGS) $CONST; \\
_FORCE_INLINE_ virtual $RETVAL m_name($FUNCARGS) $CONST override { \\
    $RETX _##m_name($CALLARGS);\\
}
"""


def generate_mod_version(argcount, const=False, returns=False):
    wrapper = proto_mod
    macro_suffix = str(argcount)
    if returns:
        macro_suffix += "R"
        wrapper = wrapper.replace("$RETTYPE", "m_ret, ")
        wrapper = wrapper.replace("$RETVAL", "m_ret")
        wrapper = wrapper.replace("$RETX", "return")

    else:
        wrapper = wrapper.replace("$RETTYPE", "")
        wrapper = wrapper.replace("$RETVAL", "void")
        wrapper = wrapper.replace("$RETX", "")

    if const:
        macro_suffix += "C"
        wrapper = wrapper.replace("$CONST", "const")
    else:
        wrapper = wrapper.replace("$CONST", "")

    wrapper = wrapper.replace("$VER", macro_suffix)
    macro_parameters = ""
    parameter_declarations = ""
    call_arguments = ""

    for i in range(argcount):
        if i > 0:
            parameter_declarations += ", "
            call_arguments += ", "

        macro_parameters += ", m_type" + str(i + 1)
        parameter_declarations += "m_type" + str(i + 1) + " arg" + str(i + 1)
        call_arguments += "arg" + str(i + 1)

    if argcount:
        wrapper = wrapper.replace("$ARG", macro_parameters)
        wrapper = wrapper.replace("$FUNCARGS", parameter_declarations)
        wrapper = wrapper.replace("$CALLARGS", call_arguments)
    else:
        wrapper = wrapper.replace("$ARG", "")
        wrapper = wrapper.replace("$FUNCARGS", parameter_declarations)
        wrapper = wrapper.replace("$CALLARGS", call_arguments)

    return wrapper


proto_ex = """
#define EXBIND$VER($RETTYPE m_name$ARG) \\
GDVIRTUAL$VER_REQUIRED($RETTYPE_##m_name$ARG)\\
virtual $RETVAL m_name($FUNCARGS) $CONST override { \\
    $RETPRE\\
    GDVIRTUAL_CALL(_##m_name$CALLARGS$RETREF);\\
    $RETPOST\\
}
"""


def generate_ex_version(argcount, const=False, returns=False):
    wrapper = proto_ex
    macro_suffix = str(argcount)
    if returns:
        macro_suffix += "R"
        wrapper = wrapper.replace("$RETTYPE", "m_ret, ")
        wrapper = wrapper.replace("$RETVAL", "m_ret")
        wrapper = wrapper.replace("$RETPRE", "m_ret ret; ZeroInitializer<m_ret>::initialize(ret);\\\n")
        wrapper = wrapper.replace("$RETPOST", "return ret;\\\n")

    else:
        wrapper = wrapper.replace("$RETTYPE", "")
        wrapper = wrapper.replace("$RETVAL", "void")
        wrapper = wrapper.replace("$RETPRE", "")
        wrapper = wrapper.replace("$RETPOST", "return;")

    if const:
        macro_suffix += "C"
        wrapper = wrapper.replace("$CONST", "const")
    else:
        wrapper = wrapper.replace("$CONST", "")

    wrapper = wrapper.replace("$VER", macro_suffix)
    macro_parameters = ""
    parameter_declarations = ""
    call_arguments = ""

    for i in range(argcount):
        if i > 0:
            parameter_declarations += ", "

        macro_parameters += ", m_type" + str(i + 1)
        parameter_declarations += "m_type" + str(i + 1) + " arg" + str(i + 1)
        call_arguments += ", arg" + str(i + 1)

    if argcount:
        wrapper = wrapper.replace("$ARG", macro_parameters)
        wrapper = wrapper.replace("$FUNCARGS", parameter_declarations)
        wrapper = wrapper.replace("$CALLARGS", call_arguments)
    else:
        wrapper = wrapper.replace("$ARG", "")
        wrapper = wrapper.replace("$FUNCARGS", parameter_declarations)
        wrapper = wrapper.replace("$CALLARGS", call_arguments)

    if returns:
        wrapper = wrapper.replace("$RETREF", ", ret")
    else:
        wrapper = wrapper.replace("$RETREF", "")

    return wrapper


def run(target, source, env):
    max_argument_count = 12

    header_text = "#pragma once"

    for i in range(max_argument_count + 1):
        header_text += "\n/* Extension Wrapper " + str(i) + " Arguments */\n"
        header_text += generate_ex_version(i, False, False)
        header_text += generate_ex_version(i, False, True)
        header_text += generate_ex_version(i, True, False)
        header_text += generate_ex_version(i, True, True)

    for i in range(max_argument_count + 1):
        header_text += "\n/* Module Wrapper " + str(i) + " Arguments */\n"
        header_text += generate_mod_version(i, False, False)
        header_text += generate_mod_version(i, False, True)
        header_text += generate_mod_version(i, True, False)
        header_text += generate_mod_version(i, True, True)

    with open(str(target[0]), "w", encoding="utf-8", newline="\n") as f:
        f.write(header_text)
