var keys: Dictionary[int, Variant] = { 1: 2 }
var values: Dictionary[int, int] = { 1: 2 }
var plain: Dictionary[Variant, Variant] = { 1: 2 }

func test():
	var direct: Variant = (func t() -> Dictionary[int, int]: return keys).call()
	var reverse: Variant = (func t() -> Dictionary[int, Variant]: return values).call()
	var untyped: Variant = (func t() -> Dictionary[int, int]: return plain).call()
	var dynamic_keys: Variant = keys
	var dynamic_values: Variant = values
	var via_variant: Variant = (func t() -> Dictionary[int, int]: return dynamic_keys).call()
	var reverse_via_variant: Variant = (func t() -> Dictionary[int, Variant]: return dynamic_values).call()
	check_empty(direct, TYPE_INT)
	check_empty(reverse, TYPE_NIL)
	check_empty(untyped, TYPE_INT)
	check_empty(via_variant, TYPE_INT)
	check_empty(reverse_via_variant, TYPE_NIL)
	print(keys[1] == 2 and values[1] == 2 and plain[1] == 2)
	print("continued")

# Debug builds return an empty dictionary with the declared metadata on failure.
func check_empty(result: Variant, value_type: int) -> void:
	if not (result is Dictionary):
		print(false)
		return
	var value: Dictionary = result
	print(value.is_empty() and value.get_typed_key_builtin() == TYPE_INT and value.get_typed_value_builtin() == value_type)
