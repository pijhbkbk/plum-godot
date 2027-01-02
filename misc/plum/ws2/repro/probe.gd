extends Node2D
# Separate diagnostic workload. One case per process, no system or game access.
const CASES := ["unused", "clear", "static", "repeat", "animated", "sweep"]
var test_case := ""
var step := 0
var started_usec := 0

func _ready() -> void:
	var args := OS.get_cmdline_user_args()
	if args.size() != 1 or not CASES.has(args[0]):
		push_error("Expected exactly one diagnostic case after --")
		set_process(false)
		get_tree().quit(2)
		return
	test_case = args[0]
	print("WS2_BEGIN case=", test_case, " driver=", RenderingServer.get_current_rendering_driver_name(),
			" renderer=", RenderingServer.get_current_rendering_method())
	if test_case != "unused":
		get_window().set_taskbar_progress_state(DisplayServer.PROGRESS_STATE_NORMAL)
		get_window().set_taskbar_progress_value(0.5)
	started_usec = Time.get_ticks_usec()

func _draw() -> void:
	draw_rect(Rect2(160, 254, 640, 32), Color(0.12, 0.28, 0.30))
	draw_rect(Rect2(160, 254, 320, 32), Color(0.32, 0.79, 0.66))

func _process(_delta: float) -> void:
	step += 1
	if step == 300:
		if test_case == "clear":
			get_window().set_taskbar_progress_state(DisplayServer.PROGRESS_STATE_NOPROGRESS)
		elif test_case == "animated":
			get_window().set_taskbar_progress_state(DisplayServer.PROGRESS_STATE_INDETERMINATE)
		print("WS2_WINDOW_BEGIN usec=", Time.get_ticks_usec())
	if step >= 300 and step < 3900:
		if test_case == "repeat":
			get_window().set_taskbar_progress_state(DisplayServer.PROGRESS_STATE_NORMAL)
			get_window().set_taskbar_progress_value(0.5)
		elif test_case == "sweep":
			get_window().set_taskbar_progress_value(float(step % 120) / 119.0)
	if step == 3900:
		print("WS2_WINDOW_END usec=", Time.get_ticks_usec())
		if test_case != "unused":
			get_window().set_taskbar_progress_state(DisplayServer.PROGRESS_STATE_NOPROGRESS)
	if step == 3960:
		print("WS2_END steps=", step, " elapsed_usec=", Time.get_ticks_usec() - started_usec)
		get_tree().quit()
