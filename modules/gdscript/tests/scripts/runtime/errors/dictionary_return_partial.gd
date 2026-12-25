var keys: Dictionary[int, Variant] = { 1: 2 }
var values: Dictionary[int, int] = { 1: 2 }
var plain: Dictionary[Variant, Variant] = { 1: 2 }

func test():
	(func t() -> Dictionary[int, int]: return keys).call()
	(func t() -> Dictionary[int, Variant]: return values).call()
	(func t() -> Dictionary[int, int]: return plain).call()
	print("continued")
