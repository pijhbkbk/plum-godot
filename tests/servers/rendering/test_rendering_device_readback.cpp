/**************************************************************************/
/*  test_rendering_device_readback.cpp                                    */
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

TEST_FORCE_LINK(test_rendering_device_readback)

#ifdef RD_ENABLED

#include "core/object/callable_mp.h"
#include "servers/rendering/rendering_device.h"

// Exercise the actual delivery queue without creating a GPU or a command pool.
class RenderingDeviceReadbackTest : public Object {
	RenderingDevice device;
	LocalVector<PackedByteArray> results;

	void complete(uint8_t p_value, bool p_empty = false) {
		RenderingDevice::BufferGetDataRequest request;
		request.callback = callable_mp(this, &RenderingDeviceReadbackTest::receive);
		request.size = 1;
		request.ticket.admit(&device, request.size);
		request.ready = true;
		if (!p_empty) {
			request.data.push_back(p_value);
		}
		device.frames[0].download_buffer_get_data_requests.push_back(std::move(request));
	}

	void receive(const PackedByteArray &p_data) {
		results.push_back(p_data);
		if (results.size() == 1) {
			CHECK(device.dispatching_downloads);
			CHECK_EQ(device.pending_download_bytes, 1u);
			// Model a nested staging flush completing a third request.
			complete(37);
		}
	}

public:
	void test_delivery() {
		device.frames.resize(1);
		complete(13);
		complete(23, true);

		device._dispatch_downloads();
		REQUIRE_EQ(results.size(), 2u);
		REQUIRE_EQ(results[0].size(), 1);
		CHECK_EQ(results[0][0], 13);
		CHECK(results[1].is_empty());
		CHECK_EQ(device.pending_download_bytes, 1u);
		CHECK_FALSE(device.dispatching_downloads);

		device._dispatch_downloads();
		device._dispatch_downloads();
		REQUIRE_EQ(results.size(), 3u);
		REQUIRE_EQ(results[2].size(), 1);
		CHECK_EQ(results[2][0], 37);
		CHECK_EQ(results[0][0], 13);
		CHECK_EQ(device.pending_download_bytes, 0u);
		CHECK(device.frames[0].download_buffer_get_data_requests.is_empty());
		device.frames.clear();
	}

	void test_cancel() {
		device.frames.resize(1);
		complete(13);
		auto &requests = device.frames[0].download_buffer_get_data_requests;
		RenderingDevice::BufferGetDataRequest pending;
		pending.ticket.admit(&device, 3);
		requests.push_back(std::move(pending));
		CHECK_EQ(device.pending_download_bytes, 4u);
		requests.clear();
		requests.clear();
		CHECK(results.is_empty());
		CHECK_EQ(device.pending_download_bytes, 0u);
		CHECK_EQ(device.downloads_accepted, 2u);
		CHECK_EQ(device.downloads_dispatched, 0u);
		CHECK_EQ(device.downloads_canceled, 2u);
		device.frames.clear();
	}

	void test_closed_frame() {
		device.draining_downloads = true;
		const Callable callback = callable_mp(this, &RenderingDeviceReadbackTest::receive);
		// A closed frame must reject requests even before looking up the RID.
		ERR_PRINT_OFF;
		const Error buffer_error = device.buffer_get_data_async(RID(), callback);
		const Error texture_error = device.texture_get_data_async(RID(), 0, callback);
		const Error upload_error = device.texture_update(RID(), 0, PackedByteArray());
		ERR_PRINT_ON;
		CHECK_EQ(buffer_error, ERR_UNAVAILABLE);
		CHECK_EQ(texture_error, ERR_UNAVAILABLE);
		CHECK_EQ(upload_error, ERR_UNAVAILABLE);
		CHECK_EQ(device.pending_download_bytes, 0u);
		CHECK(device.frames.is_empty());
		CHECK(results.is_empty());
	}
};

TEST_CASE("[RenderingDevice] Readback callbacks own their data and defer nested completions") {
	RenderingDeviceReadbackTest test;
	test.test_delivery();
}

TEST_CASE("[RenderingDevice] Readback requests require an open frame") {
	RenderingDeviceReadbackTest test;
	test.test_closed_frame();
}

TEST_CASE("[RenderingDevice] Discarding a frame settles both ready and pending reservations once") {
	RenderingDeviceReadbackTest test;
	test.test_cancel();
}

#endif // RD_ENABLED
