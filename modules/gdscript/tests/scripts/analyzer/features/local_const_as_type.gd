class InnerClass:
	enum InnerEnum {A = 2}
	const INNER_CONST = "INNER_CONST"

enum Enum {A = 1}

const Other = preload("./local_const_as_type.notest.gd")

func test():
	const IC = InnerClass
	const IE = IC.InnerEnum
	const E = Enum
	# Doesn't work in CI, but works in the editor. Looks like an unrelated bug. TODO: Investigate it.
	# Error: Invalid call. Nonexistent function 'new' in base 'GDScript'.
	var local_class_reference: IC = null # IC.new()
	var local_enum_value: IE = IE.A
	var local_nested_enum_value: IC.InnerEnum = IE.A
	var local_outer_enum_value: E = E.A
	print(local_class_reference.INNER_CONST)
	print(local_enum_value)
	print(local_nested_enum_value)
	print(local_outer_enum_value)

	const O = Other
	const OV: Variant = Other # Removes metatype.
	const OIC = O.InnerClass
	const OIE = OIC.InnerEnum
	const OE = O.Enum
	var external_instance: O = O.new()
	@warning_ignore("unsafe_method_access")
	var external_variant_instance: OV = OV.new()
	var external_nested_instance: OIC = OIC.new()
	var external_enum_value: OIE = OIE.A
	var external_nested_enum_value: O.InnerClass.InnerEnum = OIE.A
	var external_outer_enum_value: OE = OE.A
	print(external_instance.CONST)
	print(external_variant_instance.CONST)
	print(external_nested_instance.INNER_CONST)
	print(external_enum_value)
	print(external_nested_enum_value)
	print(external_outer_enum_value)
