# https://github.com/godotengine/godot/issues/53640

func test():
	var mutable_values := [0]
	mutable_values[0] = 1
	print(mutable_values[0])
