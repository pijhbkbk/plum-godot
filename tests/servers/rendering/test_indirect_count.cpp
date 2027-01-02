/**************************************************************************/
/*  test_indirect_count.cpp                                               */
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

TEST_FORCE_LINK(test_indirect_count)

#ifdef RD_ENABLED

#include "servers/rendering/rendering_device.h"

class RenderingDeviceIndirectCountTest {
public:
	static void check_scatter() {
		// Exercise recording only: no driver, queue or graphics device is created.
		RenderingDevice device;
		RenderingDeviceGraph::ResourceTracker tracker;
		uint8_t staging[128] = {};
		RenderingDevice::StagingBufferBlock block;
		block.driver_id.id = 1;
		block.data_ptr = staging;
		device.upload_staging_buffers.block_size = sizeof(staging);
		device.upload_staging_buffers.blocks.push_back(block);
		device.frame_recording = true;
		RenderingDevice::Buffer buffer;
		buffer.driver_id.id = 2;
		buffer.draw_tracker = &tracker;
		tracker.buffer_driver_id = buffer.driver_id;
		buffer.usage.set_flag(RenderingDeviceDriver::BUFFER_USAGE_INDIRECT_BIT);
		buffer.usage.set_flag(RenderingDeviceDriver::BUFFER_USAGE_TRANSFER_TO_BIT);
		buffer.size = 60;
		const RID id = device.storage_buffer_owner.make_rid(buffer);
		RenderingDeviceGraph &graph = device.draw_graph;

		ERR_PRINT_OFF;
		const Error overrun = device.buffer_update_indirect_count(id, 4, 20, 2);
		device.frame_recording = false;
		const Error closed = device.buffer_update_indirect_count(id, 3, 20, 2);
		ERR_PRINT_ON;
		CHECK(overrun == ERR_INVALID_PARAMETER);
		CHECK(closed == ERR_UNAVAILABLE);
		CHECK_EQ(graph.command_count, 0u);
		CHECK_EQ(device.upload_staging_buffers.blocks[0].fill_amount, 0u);

		device.frame_recording = true;
		const Error retry = device.buffer_update_indirect_count(id, 3, 20, 2);
		device.storage_buffer_owner.free(id);
		REQUIRE(retry == OK);
		REQUIRE_EQ(graph.command_count, 1u);
		const auto *command = reinterpret_cast<const RenderingDeviceGraph::RecordedBufferUpdateCommand *>(graph.command_data.ptr());
		REQUIRE_EQ(command->type, RenderingDeviceGraph::RecordedCommand::TYPE_BUFFER_UPDATE);
		REQUIRE_EQ(command->buffer_copies_count, 3u);
		for (uint32_t i = 0; i < 3; ++i) {
			const auto &copy = command->buffer_copies()[i];
			CHECK_EQ(copy.source.id, 1u);
			CHECK_EQ(copy.region.src_offset, 0u);
			CHECK_EQ(copy.region.dst_offset, 4u + i * 20u);
			CHECK_EQ(copy.region.size, 4u);
		}
		uint32_t value;
		memcpy(&value, staging, sizeof(value));
		CHECK_EQ(value, 2u);
	}
};

TEST_CASE("[RenderingDevice] Indirect count retry records one batch and only second words") {
	RenderingDeviceIndirectCountTest::check_scatter();
}

#endif // RD_ENABLED
