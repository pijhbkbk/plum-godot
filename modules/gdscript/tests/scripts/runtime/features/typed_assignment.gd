func test():
	var integer_target: int = 2
	var variant_source = 3.14
	var float_source := 2.72
	print(typeof(integer_target))
	integer_target = variant_source
	print(typeof(integer_target))
	integer_target = float_source
	print(typeof(integer_target))
