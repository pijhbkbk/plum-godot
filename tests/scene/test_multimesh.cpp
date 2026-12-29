/**************************************************************************/
/*  test_multimesh.cpp                                                    */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "tests/test_macros.h"

TEST_FORCE_LINK(test_multimesh)

#include "core/object/callable_mp.h"
#include "core/object/message_queue.h"
#include "core/os/thread.h"
#include "scene/2d/multimesh_instance_2d.h"
#include "scene/main/scene_tree.h"
#include "scene/main/window.h"
#include "scene/resources/multimesh.h"
#include "tests/signal_watcher.h"

namespace TestMultiMesh {

static Array one_emission() {
	Array events;
	events.push_back(Array());
	return events;
}

static Vector<float> buffer_at(float p_x) {
	// Two non-overlapping 2D instances, with row-major padded transforms.
	return { 1, 0, 0, p_x, 0, 1, 0, 8, 1, 0, 0, p_x + 16, 0, 1, 0, 8 };
}

TEST_CASE("[SceneTree][MultiMesh] Bulk 2D transforms redraw every current consumer") {
	Ref<MultiMesh> data;
	data.instantiate();
	data->set_transform_format(MultiMesh::TRANSFORM_2D);
	data->set_instance_count(2);

	MultiMeshInstance2D *a = memnew(MultiMeshInstance2D);
	MultiMeshInstance2D *b = memnew(MultiMeshInstance2D);
	a->set_multimesh(data);
	b->set_multimesh(data);
	data->set_buffer(buffer_at(-80));
	Window *root = SceneTree::get_singleton()->get_root();
	root->add_child(a);
	root->add_child(b);
	MessageQueue::get_singleton()->flush();
	SIGNAL_WATCH(a, "draw");
	SIGNAL_WATCH(b, "draw");

	// The same-frame updates should coalesce on each item, with the last
	// payload in storage by the time the scene redraws.
	data->set_buffer(buffer_at(24));
	data->set_buffer(buffer_at(80));
	CHECK(data->get_buffer() == buffer_at(80));
	SIGNAL_CHECK_FALSE("draw");
	MessageQueue::get_singleton()->flush();
	SIGNAL_CHECK("draw", Array({ Array(), Array() }));
	MessageQueue::get_singleton()->flush();
	SIGNAL_CHECK_FALSE("draw");

	Ref<MultiMesh> replacement;
	replacement.instantiate();
	b->set_multimesh(replacement);
	MessageQueue::get_singleton()->flush();
	SIGNAL_DISCARD("draw");
	data->set_buffer(buffer_at(-80));
	MessageQueue::get_singleton()->flush();
	SIGNAL_CHECK("draw", one_emission());
	CHECK(data->get_buffer() == buffer_at(-80));
	CHECK(b->get_multimesh() == replacement);

	a->hide();
	MessageQueue::get_singleton()->flush();
	SIGNAL_DISCARD("draw");
	data->set_buffer(buffer_at(48));
	MessageQueue::get_singleton()->flush();
	SIGNAL_CHECK_FALSE("draw");
	a->show();
	MessageQueue::get_singleton()->flush();
	SIGNAL_CHECK("draw", one_emission());
	CHECK(a->get_multimesh()->get_buffer() == buffer_at(48));

	b->set_multimesh(data);
	MessageQueue::get_singleton()->flush();
	SIGNAL_DISCARD("draw");
	memdelete(a);
	data->set_buffer(buffer_at(32));
	MessageQueue::get_singleton()->flush();
	SIGNAL_CHECK("draw", one_emission());
	b->set_multimesh(Ref<MultiMesh>());
	MessageQueue::get_singleton()->flush();
	SIGNAL_DISCARD("draw");
	data->set_buffer(buffer_at(64));
	MessageQueue::get_singleton()->flush();
	SIGNAL_CHECK_FALSE("draw");
	memdelete(b);
}

TEST_CASE("[SceneTree][MultiMesh] Only valid 2D bulk writes invalidate consumers") {
	Ref<MultiMesh> data;
	data.instantiate();
	data->set_transform_format(MultiMesh::TRANSFORM_2D);
	SIGNAL_WATCH(data.ptr(), "changed");
	data->set_buffer(Vector<float>());
	SIGNAL_CHECK_FALSE("changed");
	data->set_instance_count(2);
	data->set_buffer(buffer_at(-40));
	SIGNAL_CHECK("changed", one_emission());
	ERR_PRINT_OFF;
	data->set_buffer({ 1, 0, 0, 0 });
	ERR_PRINT_ON;
	SIGNAL_CHECK_FALSE("changed");
	CHECK(data->get_buffer() == buffer_at(-40));
	for (int visible : { 0, 1, -1 }) {
		data->set_visible_instance_count(visible);
		SIGNAL_CHECK_FALSE("changed");
		data->set_buffer(buffer_at(40 + visible));
		CHECK(data->get_visible_instance_count() == visible);
		CHECK(data->get_buffer() == buffer_at(40 + visible));
		SIGNAL_CHECK("changed", one_emission());
	}
	const AABB custom(Vector3(2, 3, 0), Vector3(8, 8, 1));
	data->set_custom_aabb(custom);
	SIGNAL_DISCARD("changed");
	data->set_buffer(buffer_at(44));
	CHECK(data->get_custom_aabb() == custom);
	data->set_custom_aabb(AABB());
	CHECK(data->get_custom_aabb() == AABB());
	SIGNAL_DISCARD("changed");
	data->set_instance_transform_2d(0, Transform2D());
	SIGNAL_CHECK("changed", one_emission());

	Ref<MultiMesh> other;
	other.instantiate();
	other->set_transform_format(MultiMesh::TRANSFORM_3D);
	other->set_use_colors(true);
	other->set_use_custom_data(true);
	other->set_instance_count(1);
	SIGNAL_WATCH(other.ptr(), "changed");
	Vector<float> payload;
	payload.resize(20);
	payload.fill(0.0f);
	other->set_buffer(payload);
	other->set_instance_color(0, Color(1, 0, 0));
	other->set_instance_custom_data(0, Color(0, 1, 0));
	CHECK(other->get_buffer() == payload);
	SIGNAL_CHECK_FALSE("changed");
}

class WriteObserver : public RefCounted {
public:
	Ref<MultiMesh> data;
	int calls = 0;

	void on_change() {
		calls++;
		CHECK(Thread::is_main_thread());
		CHECK(data->get_buffer() == buffer_at(24));
		data->disconnect_changed(callable_mp(this, &WriteObserver::on_change));
		data->set_buffer(buffer_at(64));
	}
};

TEST_CASE("[SceneTree][MultiMesh] A listener can detach before a nested bulk write") {
	Ref<WriteObserver> observer;
	observer.instantiate();
	observer->data.instantiate();
	observer->data->set_transform_format(MultiMesh::TRANSFORM_2D);
	observer->data->set_instance_count(2);
	observer->data->connect_changed(callable_mp(observer.ptr(), &WriteObserver::on_change));
	observer->data->set_buffer(buffer_at(24));
	CHECK(observer->calls == 1);
	CHECK(observer->data->get_buffer() == buffer_at(64));
}

} // namespace TestMultiMesh
