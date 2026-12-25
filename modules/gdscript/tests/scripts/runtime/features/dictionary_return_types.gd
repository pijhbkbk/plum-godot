class Parent:
	pass

class Child extends Parent:
	pass

const VALUES: Dictionary[int, int] = { 1: 2 }

func via_variant(value: Variant) -> Dictionary[int, int]:
	return value

func via_dictionary(value: Dictionary) -> Dictionary[int, int]:
	return value

func as_parent() -> Parent:
	return Child.new()

func check(result: Variant) -> void:
	if not (result is Dictionary):
		print(false)
		return
	var value: Dictionary = result
	print(value.get_typed_key_builtin() == TYPE_INT and value.get_typed_value_builtin() == TYPE_INT and value[1] == 2)

func test():
	var typed: Dictionary[int, int] = { 1: 2 }
	var keys: Dictionary[int, Variant] = { 1: 2 }
	var values: Dictionary[Variant, int] = { 1: 2 }
	check((func() -> Dictionary[int, int]: return typed).call())
	check((func() -> Dictionary[int, int]: return { 1: 2 }).call())
	check((func() -> Dictionary[int, int]: return VALUES).call())
	check(via_variant(typed))
	check(via_dictionary(typed))
	var by_key: Dictionary = (func() -> Dictionary[int, Variant]: return keys).call()
	var by_value: Dictionary = (func() -> Dictionary[Variant, int]: return values).call()
	print(by_key.is_typed_key() and not by_key.is_typed_value() and by_key[1] == 2)
	print(by_value.is_typed_value() and not by_value.is_typed_key() and by_value[1] == 2)
	var empty: Dictionary = (func() -> Dictionary[int, int]: return {}).call()
	print(empty.is_empty() and empty.get_typed_value_builtin() == TYPE_INT)
	var numbers: Array[int] = [1, 2]
	var untyped: Array = numbers
	print((func() -> Array[int]: return untyped).call() == numbers)
	print(as_parent() is Child)
	var dynamic: Variant = typed
	print(dynamic is Dictionary[int, int])

	# Matching partial types must preserve both the container and its nested values.
	var inner: Dictionary[int, int] = { 1: 2 }
	var outer: Dictionary[int, Variant] = { 3: inner }
	var dynamic_outer: Variant = outer
	var result: Dictionary = (func() -> Dictionary[int, Variant]: return dynamic_outer).call()
	print(is_same(result, outer) and result.get_typed_key_builtin() == TYPE_INT and result.get_typed_value_builtin() == TYPE_NIL)
	var nested: Dictionary = result[3]
	print(is_same(nested, inner) and nested.is_same_typed(inner) and nested[1] == 2)
	nested[1] = 4
	print(inner[1] == 4)
	var dynamic_values: Variant = values
	var same_values: Dictionary = (func() -> Dictionary[Variant, int]: return dynamic_values).call()
	print(is_same(same_values, values) and same_values.is_same_typed(values) and same_values[1] == 2)
