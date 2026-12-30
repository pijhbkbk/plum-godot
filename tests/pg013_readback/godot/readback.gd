# SPDX-License-Identifier: MIT
extends Node2D

# Every run uses the same monochrome tile animation. Eight tiles on row two
# encode the phase so that phases remain distinguishable across the cycle.
const TILE := 40
const SIZE := Vector2i(1280, 800)
const LAST := 240
const ABOVE := 50
const PULSE := [0, 60, 63, 64, 65, 120, 180, 239, 240]
const EARLY := [0, 43, 46, 47, 48, 103, 163, 222, 240]

enum Stamp {
	FRAME, GET_START, GET_END, READY, SAVE_FRAME, SAVE_START, SAVE_END,
	DATA_START, DATA_END, EQUAL_START, EQUAL_END, SCAN_START, SCAN_END,
	HASH_START, HASH_END, CHANGES, COUNT,
}
const COLUMNS := [
	"frame", "get_start", "get_end", "ready", "save_frame", "save_start", "save_end",
	"data_start", "data_end", "equal_start", "equal_end", "scan_start", "scan_end",
	"hash_start", "hash_end", "changes",
]

var arm := ""
var folder := ""
var stopped := false
var awaiting_draw := false
var frame := 0
var captures := 0
var channels := 0
var times := PackedInt64Array()
var calls := PackedInt32Array()
var marks := PackedInt64Array()
var buffered: Array[Image] = []
var digests := PackedStringArray()
var baseline := PackedByteArray()


func _ready() -> void:
	var args := OS.get_cmdline_user_args()
	if args.size() != 1 or args[0] not in ["--arm=D0", "--arm=D1", "--arm=D2", "--arm=D3"]:
		printerr("Select one arm with -- --arm=D0, D1, D2 or D3.")
		stopped = true
		get_tree().quit(64)
		return
	arm = args[0].trim_prefix("--arm=")
	if (times.resize(3 * (LAST + 1)) != OK or calls.resize(LAST + 1) != OK
			or marks.resize(Stamp.COUNT * PULSE.size()) != OK
			or buffered.resize(PULSE.size()) != OK or digests.resize(PULSE.size()) != OK):
		stopped = true
		get_tree().quit(65)
		return
	times.fill(-1)
	marks.fill(-1)
	calls.fill(0)
	var name := "%s-%d-%d" % [arm, OS.get_process_id(), Time.get_ticks_usec()]
	folder = ProjectSettings.globalize_path("user://").path_join(name)
	if DirAccess.make_dir_absolute(folder) != OK:
		printerr("Could not create a new result directory.")
		stopped = true
		get_tree().quit(66)
		return
	if (DisplayServer.window_get_vsync_mode() != DisplayServer.VSYNC_DISABLED
			or Engine.max_fps != 0 or DisplayServer.get_name() == "headless"):
		_finish("A window, disabled VSync and unlimited FPS are required.")
		return
	RenderingServer.frame_post_draw.connect(_on_drawn)


func _process(_delta: float) -> void:
	if stopped:
		return
	if awaiting_draw:
		_finish("A draw callback was missed.")
		return
	times[3 * frame] = Time.get_ticks_usec()
	awaiting_draw = true
	queue_redraw()


func _draw() -> void:
	if stopped or not awaiting_draw:
		return
	var phase := frame % LAST
	for y: int in 20:
		for x: int in 32:
			var shift := phase if y % 6 == 3 else 0
			var white := (13 * x + 17 * y + shift) % 23 < 9
			if y == 2 and x < 8:
				white = (phase & (1 << x)) != 0
			var tile := Rect2(x * TILE, y * TILE, TILE, TILE)
			draw_rect(tile, Color.WHITE if white else Color.BLACK)


func _wanted(i: int) -> bool:
	if arm == "D1":
		return i in EARLY
	if arm == "D3":
		return i == LAST
	return i in PULSE


func _on_drawn() -> void:
	var tick := Time.get_ticks_usec()
	if stopped or not awaiting_draw:
		return
	awaiting_draw = false
	times[3 * frame + 1] = tick
	if frame > 0 and tick <= times[3 * (frame - 1) + 1]:
		_finish("Frame timestamps did not increase.")
		return
	if _wanted(frame) and not _sample():
		_finish("Readback or output failed.")
		return
	if frame == LAST:
		_finish("")
		return
	frame += 1
	times[3 * (frame - 1) + 2] = Time.get_ticks_usec()


func _sample() -> bool:
	if captures == buffered.size():
		return false
	var slot := captures
	var at := slot * Stamp.COUNT
	captures += 1
	marks[at + Stamp.FRAME] = frame
	calls[frame] += 1
	marks[at + Stamp.GET_START] = Time.get_ticks_usec()
	var photo := get_viewport().get_texture().get_image()
	marks[at + Stamp.GET_END] = Time.get_ticks_usec()
	if photo == null or photo.is_empty() or photo.get_size() != SIZE or photo.has_mipmaps():
		return false
	if photo.get_format() not in [Image.FORMAT_RGB8, Image.FORMAT_RGBA8]:
		return false
	var width := 3 if photo.get_format() == Image.FORMAT_RGB8 else 4
	if channels != 0 and channels != width:
		return false
	channels = width
	if photo.get_data_size() != SIZE.x * SIZE.y * channels:
		return false
	if arm == "D2":
		# Image is a CPU object. Keep the original strong references alive.
		if buffered.has(photo):
			return false
		buffered[slot] = photo
		marks[at + Stamp.READY] = Time.get_ticks_usec()
		if frame == LAST:
			for k: int in captures:
				if not _store(buffered[k], k):
					return false
		return true
	marks[at + Stamp.READY] = Time.get_ticks_usec()
	return _store(photo, slot)


func _store(photo: Image, slot: int) -> bool:
	var at := slot * Stamp.COUNT
	var index := marks[at + Stamp.FRAME]
	var file := folder.path_join("tile-%03d.png" % index)
	marks[at + Stamp.SAVE_FRAME] = frame
	marks[at + Stamp.SAVE_START] = Time.get_ticks_usec()
	var result := photo.save_png(file)
	marks[at + Stamp.SAVE_END] = Time.get_ticks_usec()
	if result != OK:
		return false
	marks[at + Stamp.DATA_START] = Time.get_ticks_usec()
	var data := photo.get_data()
	marks[at + Stamp.DATA_END] = Time.get_ticks_usec()
	if data.size() != SIZE.x * SIZE.y * channels:
		return false
	if index == 0:
		baseline = data
		marks[at + Stamp.CHANGES] = 0
	elif arm != "D3":
		marks[at + Stamp.EQUAL_START] = Time.get_ticks_usec()
		var same := baseline == data
		marks[at + Stamp.EQUAL_END] = Time.get_ticks_usec()
		marks[at + Stamp.SCAN_START] = Time.get_ticks_usec()
		var different := 0
		for offset: int in range(ABOVE * SIZE.x * channels, data.size()):
			if data[offset] != baseline[offset]:
				different += 1
		marks[at + Stamp.SCAN_END] = Time.get_ticks_usec()
		marks[at + Stamp.CHANGES] = different
		if same != (index == LAST):
			return false
	marks[at + Stamp.HASH_START] = Time.get_ticks_usec()
	digests[slot] = FileAccess.get_sha256(file)
	marks[at + Stamp.HASH_END] = Time.get_ticks_usec()
	return digests[slot].length() == 64


func _finish(error: String) -> void:
	if stopped:
		return
	stopped = true
	if RenderingServer.frame_post_draw.is_connected(_on_drawn):
		RenderingServer.frame_post_draw.disconnect(_on_drawn)
	var end_tick := Time.get_ticks_usec()
	var events := []
	for i: int in range(LAST + 1):
		if times[3 * i + 1] < 0:
			break
		events.append([i, times[3 * i], times[3 * i + 1], times[3 * i + 2], calls[i]])
	var outputs := []
	for j: int in captures:
		var row := {"png_sha256": digests[j]}
		for k: int in Stamp.COUNT:
			var value := marks[j * Stamp.COUNT + k]
			if value < 0:
				row[COLUMNS[k]] = null
			else:
				row[COLUMNS[k]] = value
		outputs.append(row)
	var report := {
		"schema": 1, "arm": arm, "error": error, "events": events, "outputs": outputs,
		"end_us": end_tick, "channels": channels, "size": [SIZE.x, SIZE.y],
		"driver": RenderingServer.get_current_rendering_driver_name(),
		"renderer": RenderingServer.get_current_rendering_method(),
		"engine": Engine.get_version_info()["string"],
		"vsync": DisplayServer.window_get_vsync_mode(), "fps_limit": Engine.max_fps,
	}
	var target := folder.path_join("trace.json")
	var log_file := FileAccess.open(target, FileAccess.WRITE)
	var saved: bool = log_file != null and log_file.store_line(JSON.stringify(report))
	if log_file != null:
		log_file.flush()
		saved = saved and log_file.get_error() == OK
		log_file.close()
	print("Viewport trace ", target)
	if not error.is_empty():
		printerr(error)
	get_tree().quit(0 if saved and error.is_empty() else 1)
