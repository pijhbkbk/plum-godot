func test():
	# GH-114299
	var assigned_array: Array[PackedInt32Array] = [[1]]
	var cast_array = [[2]] as Array[PackedInt32Array]
	print(var_to_str(assigned_array))
	print(var_to_str(cast_array))
