func test():
	print("Test range.")
	for e: float in range(2, 5):
		var elem := e
		prints(var_to_str(e), var_to_str(elem))

	print("Test int.")
	for e: float in 3:
		var elem := e
		prints(var_to_str(e), var_to_str(elem))

	print("Test untyped int array.")
	var untyped_integers := [10, 20, 30]
	for e: float in untyped_integers:
		var elem := e
		prints(var_to_str(e), var_to_str(elem))

	print("Test typed int array.")
	var typed_integers: Array[int] = [10, 20, 30]
	for e: float in typed_integers:
		var elem := e
		prints(var_to_str(e), var_to_str(elem))

	# GH-82021
	print("Test implicitly typed array literal.")
	for e: float in [100, 200, 300]:
		var elem := e
		prints(var_to_str(e), var_to_str(elem))

	print("Test String-keys dictionary.")
	var string_keyed := { a = 1, b = 2, c = 3 }
	for k: StringName in string_keyed:
		var key := k
		prints(var_to_str(k), var_to_str(key))

	print("Test RefCounted-keys dictionary.")
	var object_keyed := { RefCounted.new(): 1, Resource.new(): 2, ConfigFile.new(): 3 }
	for k: RefCounted in object_keyed:
		var key := k
		prints(k.get_class(), key.get_class())

	print("Test implicitly typed dictionary literal.")
	for k: StringName in { x = 123, y = 456, z = 789 }:
		var key := k
		prints(var_to_str(k), var_to_str(key))
