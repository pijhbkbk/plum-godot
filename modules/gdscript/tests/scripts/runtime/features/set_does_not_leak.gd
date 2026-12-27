# https://github.com/godotengine/godot/issues/90086

class MyObj:
	var obj : WeakRef

func test():
	var property_owner = MyObj.new()
	var assigned_object = MyObj.new()
	Utils.check(assigned_object.get_reference_count() == 1)
	property_owner.set(&"obj", assigned_object)
	Utils.check(assigned_object.get_reference_count() == 1)
