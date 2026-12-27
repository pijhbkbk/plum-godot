func test():
	var variant_dictionary: Variant = {1:Vector2()}
	variant_dictionary[1].x = 2
	var dictionary_container: Dictionary = {3:Vector2()}
	dictionary_container[3].x = 4
	var variant_array: Variant = [[Vector2()]]
	variant_array[0][0].x = 5
	var array_container: Array = [[Vector2()]]
	array_container[0][0].x = 6
	var array_of_arrays: Array[Array] = [[Vector2()]]
	array_of_arrays[0][0].x = 7
	var transform = Transform3D()
	transform.basis.x = Vector3(8.0, 9.0, 7.0)
	print(variant_dictionary)
	print(dictionary_container)
	print(variant_array)
	print(array_container)
	print(array_of_arrays)
	print(transform)
