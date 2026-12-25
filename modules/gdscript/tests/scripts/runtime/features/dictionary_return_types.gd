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
