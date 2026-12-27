enum Enum {V1, V2}

func test():
	var dictionary_copy: Dictionary = Enum.duplicate()
	var variant_copy = Enum.duplicate()
	print(Enum.has("V1"))
	print(dictionary_copy.has("V1"))
	print(variant_copy.has("V1"))
	dictionary_copy.clear()
	variant_copy.clear()
	print(Enum.has("V1"))
	print(dictionary_copy.has("V1"))
	print(variant_copy.has("V1"))
