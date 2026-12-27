# We could use @export_custom to really test every property usage, but we know for good
# that duplicating scripted properties flows through the same code already thoroughly tested
# in the [Resource] test cases. The same goes for all the potential deep duplicate modes.
# Therefore, it's enough to ensure the exported scriped properties are copied when invoking
# duplication by each entry point.
class TestResource:
	extends Resource
	@export var text: String = "holaaa"
	@export var arr: Array = [1, 2, 3]
	@export var dict: Dictionary = { "a": 1, "b": 2 }

func test():
	# Via Resource type.
	var typed_source := TestResource.new()
	var typed_copy: TestResource

	typed_copy = typed_source.duplicate()
	print(typed_copy.text)
	print(typed_copy.arr)
	print(typed_copy.dict)

	typed_copy = typed_source.duplicate_deep()
	print(typed_copy.text)
	print(typed_copy.arr)
	print(typed_copy.dict)

	# Via Variant type.

	var variant_source = TestResource.new()
	var variant_copy

	variant_copy = variant_source.duplicate()
	print(variant_copy.text)
	print(variant_copy.arr)
	print(variant_copy.dict)

	variant_copy = variant_source.duplicate_deep()
	print(variant_copy.text)
	print(variant_copy.arr)
	print(variant_copy.dict)
