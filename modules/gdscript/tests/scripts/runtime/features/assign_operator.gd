# https://github.com/godotengine/godot/issues/75832

@warning_ignore_start("narrowing_conversion")
func test():
	var typed_multiplier := 2.0
	var variant_multiplier = 2.0

	var i := 2
	i *= typed_multiplier
	i *= variant_multiplier
	i *= 2.0
	print(i)
	var v2 := Vector2i(1, 2)
	v2 *= typed_multiplier
	v2 *= variant_multiplier
	v2 *= 2.0
	print(v2)
	var v3 := Vector3i(1, 2, 3)
	v3 *= typed_multiplier
	v3 *= variant_multiplier
	v3 *= 2.0
	print(v3)
	var v4 := Vector4i(1, 2, 3, 4)
	v4 *= typed_multiplier
	v4 *= variant_multiplier
	v4 *= 2.0
	print(v4)

	var concatenated_values := [1, 2, 3]
	concatenated_values += [4, 5]
	print(concatenated_values)
