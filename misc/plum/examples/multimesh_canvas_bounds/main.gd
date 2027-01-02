extends Node

const VIEW_SIZE := Vector2i(96, 64)
const OFFSCREEN := -72

var report: Dictionary = {}

var _views: Array[SubViewport] = []
var _parents: Array[Node2D] = []
var _items: Array[MultiMeshInstance2D] = []
var _failed := 0
var _checks: Array[Dictionary] = []


func _upload(batch: MultiMesh, x: int) -> void:
	batch.buffer = PackedFloat32Array([1, 0, 0, x, 0, 1, 0, 8])


func _make_batch(x: int) -> MultiMesh:
	var arrays := []
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX] = PackedVector2Array([
		Vector2.ZERO, Vector2(12, 0), Vector2(12, 12), Vector2(0, 12),
	])
	arrays[Mesh.ARRAY_INDEX] = PackedInt32Array([0, 1, 2, 0, 2, 3])
	var mesh := ArrayMesh.new()
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arrays)
	var batch := MultiMesh.new()
	batch.transform_format = MultiMesh.TRANSFORM_2D
	batch.mesh = mesh
	batch.instance_count = 1
	_upload(batch, x)
	return batch


func _add_view(batch: MultiMesh) -> void:
	var view := SubViewport.new()
	view.size = VIEW_SIZE
	view.transparent_bg = true
	view.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	add_child(view)
	var parent := Node2D.new()
	view.add_child(parent)
	var item := MultiMeshInstance2D.new()
	item.multimesh = batch
	parent.add_child(item)
	var preview := TextureRect.new()
	preview.position.x = 288 * _views.size()
	preview.size = Vector2(VIEW_SIZE) * 3
	preview.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	preview.texture = view.get_texture()
	add_child(preview)
	_views.append(view)
	_parents.append(parent)
	_items.append(item)


func _check(first_x: int, second_x: int) -> void:
	for _frame in 3:
		await RenderingServer.frame_post_draw
	var stage := _checks.size() >> 1
	for i in _views.size():
		var view := _views[i]
		var x := first_x if i == 0 else second_x
		var rect := Rect2i(Vector2i(_parents[i].position) + Vector2i(x, 8), Vector2i(12, 12))
		var expected := Rect2i(Vector2i.ZERO, VIEW_SIZE).intersection(rect)
		var batch := _items[i].multimesh
		var instances := batch.instance_count if batch != null else 0
		var primitives := view.get_render_info(
			Viewport.RENDER_INFO_TYPE_CANVAS, Viewport.RENDER_INFO_PRIMITIVES_IN_FRAME
		)
		var image := view.get_texture().get_image()
		var actual := Rect2i()
		var pixels := -1
		var center_ok := false
		if image != null and image.get_size() == VIEW_SIZE:
			actual = image.get_used_rect()
			pixels = 0
			for y in VIEW_SIZE.y:
				for column in VIEW_SIZE.x:
					if image.get_pixel(column, y).a > 0.0:
						pixels += 1
			center_ok = not expected.has_area() or image.get_pixelv(expected.get_center()).a > 0.99

		var passed := actual == expected and pixels == expected.get_area() and center_ok
		if rect.end.x < 0:
			# Incorrectly submitting a fully clipped quad also produces blank pixels.
			passed = passed and primitives == 0
		_checks.append({
			"stage": stage,
			"view": i,
			"expected": [expected.position.x, expected.position.y, expected.size.x, expected.size.y],
			"actual": [actual.position.x, actual.position.y, actual.size.x, actual.size.y],
			"pixels": pixels,
			"primitives": primitives,
			"instances": instances,
			"center_ok": center_ok,
			"passed": passed,
		})
		if not passed:
			_failed += 1


func _deliver() -> void:
	print(JSON.stringify(report))
	get_tree().quit(0 if _failed == 0 and _checks.size() == 18 else 1)


func _ready() -> void:
	if DisplayServer.get_name() == "headless":
		push_error("A rendering driver is required.")
		get_tree().quit(2)
		return
	var batch := _make_batch(OFFSCREEN)
	_add_view(batch)
	_add_view(batch)
	await _check(OFFSCREEN, OFFSCREEN)
	_parents[0].position = Vector2(8, 8)
	_parents[1].position = Vector2(24, 16)
	_upload(batch, 16)
	await _check(16, 16)
	_upload(batch, OFFSCREEN)
	await _check(OFFSCREEN, OFFSCREEN)
	_upload(batch, -19)
	await _check(-19, -19)
	_upload(batch, 16)
	await _check(16, 16)

	batch.custom_aabb = AABB(Vector3(16, 8, -1), Vector3(12, 12, 2))
	await _check(16, 16)
	batch.custom_aabb = AABB()
	await _check(16, 16)
	_items[1].multimesh = _make_batch(40)
	_upload(batch, OFFSCREEN)
	await _check(OFFSCREEN, 40)
	_items[1].multimesh = null
	_upload(batch, 16)
	await _check(16, OFFSCREEN)
	report = {"schema": 1, "checks": _checks.size(), "failed": _failed, "rows": _checks}
	_deliver()
