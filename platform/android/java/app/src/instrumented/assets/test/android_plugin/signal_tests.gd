class_name AndroidPluginSignalTests
extends BaseTest

var _plugin: JNISingleton
const EMISSION_TEST_SIGNAL = "emission_test_signal"
const LAUNCH_TEST_SIGNAL = "launch_tests"

signal emission_test_signal_emitted

func _init(plugin: JNISingleton) -> void:
	_plugin = plugin

func run_tests():
	print("Android plugin signal tests starting...")

	__exec_test(test_plugin_exists)
	__exec_test(test_signal_registration)
	__exec_test(test_signal_connection)
	await __exec_test(test_signal_emission)

	print("Android plugin signal tests completed.")

func test_plugin_exists() -> bool:
	if _plugin == null:
		printerr("ERROR: Couldn't find SignalTestPlugin plugin; _plugin is null")
		return false

	return true

func test_signal_registration() -> bool:
	var signal_registered = _plugin.has_signal(EMISSION_TEST_SIGNAL)
	assert_true(signal_registered)

	var launch_signal_registered = _plugin.has_signal(LAUNCH_TEST_SIGNAL)
	assert_true(launch_signal_registered)

	return true

func test_signal_connection() -> bool:
	_plugin.connect(EMISSION_TEST_SIGNAL, _on_emission_test_signal_emitted)
	assert_equal(_plugin.has_connections(EMISSION_TEST_SIGNAL), true)

	_plugin.disconnect(EMISSION_TEST_SIGNAL, _on_emission_test_signal_emitted)
	assert_equal(_plugin.has_connections(EMISSION_TEST_SIGNAL), false)

	_plugin.emission_test_signal.connect(_on_emission_test_signal_emitted)
	assert_equal(_plugin.has_connections(EMISSION_TEST_SIGNAL), true)

	_plugin.emission_test_signal.disconnect(_on_emission_test_signal_emitted)
	assert_equal(_plugin.has_connections(EMISSION_TEST_SIGNAL), false)

	return true

func test_signal_emission() -> bool:
	var emission_connection_error = _plugin.connect(EMISSION_TEST_SIGNAL, _on_emission_test_signal_emitted)
	assert_equal(emission_connection_error, OK)
	_plugin.triggerTestSignal1()
	await emission_test_signal_emitted

	# Test case: Same signal name, but different type and number of parameters
	# The "launch_tests" signal is registered by both GodotAppInstrumentedTestPlugin and SignalTestPlugin.
	# SignalTestPlugin emits it with a boolean and a string arguments, while GodotAppInstrumentedTestPlugin emits it with one string.
	var launch_connection_error = _plugin.connect(LAUNCH_TEST_SIGNAL, _on_launch_tests_emitted)
	assert_equal(launch_connection_error, OK)
	_plugin.triggerLaunchTestSignal()
	await emission_test_signal_emitted

	return true

func _on_emission_test_signal_emitted() -> void:
	emission_test_signal_emitted.emit()

func _on_launch_tests_emitted(received_boolean: bool, received_message: String) -> void:
	assert_true(received_boolean)
	assert_equal(received_message, "second message")
	emission_test_signal_emitted.emit()
