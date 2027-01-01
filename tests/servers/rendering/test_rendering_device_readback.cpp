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

	void enqueue_dispatchable_request(uint8_t p_value, bool p_empty = false) {
		RenderingDevice::BufferGetDataRequest request;
		request.callback = callable_mp(this, &RenderingDeviceReadbackTest::receive);
		request.size = 1;
		request.ticket.admit(&device, request.size);
		request.ready_for_dispatch = true;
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
			enqueue_dispatchable_request(37);
		}
	}

public:
	void test_delivery() {
		device.frames.resize(1);
		enqueue_dispatchable_request(13);
		enqueue_dispatchable_request(23, true);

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
		enqueue_dispatchable_request(13);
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

	void test_slice_geometry() {
		struct Case {
			RD::DataFormat format;
			uint32_t width, height, depth, mip;
			uint32_t view_width, view_height, view_depth, bytes;
		};
		const Case cases[] = {
			{ RD::DATA_FORMAT_R8G8B8A8_UNORM, 16, 8, 8, 0, 16, 8, 8, 4096 },
			{ RD::DATA_FORMAT_R8G8B8A8_UNORM, 16, 8, 8, 1, 8, 4, 4, 512 },
			{ RD::DATA_FORMAT_R8G8B8A8_UNORM, 1, 17, 9, 2, 1, 4, 2, 32 },
			{ RD::DATA_FORMAT_BC7_UNORM_BLOCK, 16, 16, 1, 1, 8, 8, 1, 64 },
			{ RD::DATA_FORMAT_BC7_UNORM_BLOCK, 20, 12, 1, 1, 10, 6, 1, 96 },
			{ RD::DATA_FORMAT_BC7_UNORM_BLOCK, 20, 12, 1, 2, 5, 3, 1, 32 },
			{ RD::DATA_FORMAT_ASTC_6x6_UNORM_BLOCK, 26, 14, 1, 1, 13, 7, 1, 96 },
		};
		for (const Case &c : cases) {
			RD::Texture view;
			view.type = c.depth > 1 ? RD::TEXTURE_TYPE_3D : RD::TEXTURE_TYPE_2D;
			view.format = c.format;
			view.width = c.width;
			view.height = c.height;
			view.depth = c.depth;
			view.layers = 1;
			view.mipmaps = 4;
			REQUIRE(RD::_texture_set_slice(view, 0, c.mip, 1, c.depth > 1 ? RD::TEXTURE_SLICE_3D : RD::TEXTURE_SLICE_2D, 0));
			const RD::TextureFormat format = view.texture_format();
			CHECK_EQ(format.width, c.view_width);
			CHECK_EQ(format.height, c.view_height);
			CHECK_EQ(format.depth, c.view_depth);
			CHECK_EQ(format.mipmaps, 1u);
			CHECK_EQ(view.barrier_range().base_mipmap, c.mip);
			CHECK(device._texture_staging_size_valid(format, c.bytes, false));
		}
	}

	void test_slice_ranges() {
		RD::Texture source;
		source.type = RD::TEXTURE_TYPE_2D_ARRAY;
		source.width = source.height = 16;
		source.depth = 1;
		source.layers = 12;
		source.mipmaps = 5;
		RD::Texture view = source;
		CHECK_FALSE(RD::_texture_set_slice(view, 1, 0, 1, RD::TEXTURE_SLICE_2D_ARRAY, 0));
		CHECK_FALSE(RD::_texture_set_slice(view, 1, 0, 1, RD::TEXTURE_SLICE_2D_ARRAY, UINT32_MAX));
		CHECK_FALSE(RD::_texture_set_slice(view, 0, 1, UINT32_MAX, RD::TEXTURE_SLICE_2D, 0));
		CHECK_FALSE(RD::_texture_set_slice(view, 0, 5, 1, RD::TEXTURE_SLICE_2D, 0));
		CHECK_FALSE(RD::_texture_set_slice(view, 0, 0, 0, RD::TEXTURE_SLICE_2D, 0));
		REQUIRE(RD::_texture_set_slice(view, 0, 4, 1, RD::TEXTURE_SLICE_2D_ARRAY, 0));
		CHECK_EQ(view.width, 1u);
		CHECK_EQ(view.layers, 12u);

		view = source;
		REQUIRE(RD::_texture_set_slice(view, 7, 2, 3, RD::TEXTURE_SLICE_2D_ARRAY, 5));
		CHECK_EQ(view.barrier_range().base_layer, 7u);
		CHECK_EQ(view.barrier_range().layer_count, 5u);
		CHECK_EQ(view.barrier_range().mipmap_count, 3u);

		view = source;
		view.type = RD::TEXTURE_TYPE_CUBE_ARRAY;
		CHECK_FALSE(RD::_texture_set_slice(view, 1, 0, 1, RD::TEXTURE_SLICE_CUBEMAP, 0));
		REQUIRE(RD::_texture_set_slice(view, 6, 2, 1, RD::TEXTURE_SLICE_CUBEMAP, 0));
		CHECK_EQ(view.type, RD::TEXTURE_TYPE_CUBE);
		CHECK_EQ(view.base_layer, 6u);
		CHECK_EQ(device._texture_layer_count(&view), 6u);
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

TEST_CASE("[RenderingDevice] Texture slices preserve logical texels and use physical block footprints") {
	RenderingDeviceReadbackTest test;
	test.test_slice_geometry();
}

TEST_CASE("[RenderingDevice] Texture slice ranges count array layers and cubemap faces once") {
	RenderingDeviceReadbackTest test;
	test.test_slice_ranges();
}

#endif // RD_ENABLED
