@abstract class_name BaseTest

var _test_started := 0
var _test_completed := 0
var _test_assert_passes := 0
var _test_assert_failures := 0

@abstract func run_tests()

func __exec_test(test_func: Callable):
	_test_started += 1
	var test_result = await test_func.call()
	if test_result == true:
		_test_completed += 1

func __reset_tests():
	_test_started = 0
	_test_completed = 0
	_test_assert_passes = 0
	_test_assert_failures = 0

func __get_stack_frame():
	for stack_frame in get_stack():
		if not stack_frame.function.begins_with('__') and stack_frame.function != "assert_equal":
			return stack_frame
	return null

func __assert_pass():
	_test_assert_passes += 1
	pass

func __assert_fail():
	_test_assert_failures += 1
	var stack_frame = __get_stack_frame()
	if stack_frame != null:
		print_rich ("[color=red] == FAILURE: In function %s() from '%s' on line %s[/color]" % [stack_frame.function, stack_frame.source, stack_frame.line])
	else:
		print_rich ("[color=red] == FAILURE (run with --debug to get more information!) ==[/color]")

func assert_equal(actual, expected):
	if actual == expected:
		__assert_pass()
	else:
		__assert_fail()
		print ("    |-> Expected '%s' but got '%s'" % [expected, actual])

func assert_true(value):
	if value:
		__assert_pass()
	else:
		__assert_fail()
		print ("    |-> Expected '%s' to be truthy" % value)
