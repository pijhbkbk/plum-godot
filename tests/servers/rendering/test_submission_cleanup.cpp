/**************************************************************************/
/*  test_submission_cleanup.cpp                                           */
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

TEST_FORCE_LINK(test_submission_cleanup)

#ifdef RD_ENABLED

#include "servers/rendering/rendering_device.h"

class RenderingDeviceSubmissionCleanupTest {
	using Cleanup = RenderingDevice::SubmissionCleanup;

public:
	static void check_owner_boundary() {
		RenderingDevice device;
		device.frames.resize(2);
		device.frames[0].download_buffer_get_data_requests.resize(1);
		device.frames[1].download_texture_get_data_requests.resize(1);
		device.frame_recording = true;
		device.poll_submission_cleanup();
		CHECK(device.frame_recording);
		CHECK(device.submission_cleanup.load() == Cleanup::IDLE);

		{
			RenderingDevice::SubmissionScope outer(&device);
			{
				RenderingDevice::SubmissionScope inner(&device);
				ERR_PRINT_OFF;
				const Error error = device._check_submission(FAILED);
				ERR_PRINT_ON;
				CHECK(error != OK);
				device.poll_submission_cleanup();
			}
			CHECK(device.submission_cleanup.load() == Cleanup::PENDING);
			CHECK_EQ(device.frames[0].download_buffer_get_data_requests.size(), 1u);
			CHECK_EQ(device.frames[1].download_texture_get_data_requests.size(), 1u);
		}

		CHECK_FALSE(device.frame_recording);
		CHECK(device.frames[0].download_buffer_get_data_requests.is_empty());
		CHECK(device.frames[1].download_texture_get_data_requests.is_empty());
		CHECK(device.submission_cleanup.load() == Cleanup::COMPLETE);
		device.poll_submission_cleanup();
		CHECK(device.submission_cleanup.load() == Cleanup::COMPLETE);
	}

	static void check_fallback() {
		REQUIRE(Thread::is_main_thread());
		RenderingDevice device;
		device.frames.resize(1);
		device.frames[0].download_buffer_get_data_requests.resize(1);
		// Model the state left after rejection by a full main message queue.
		device.submission_failed.store(true);
		device.submission_cleanup.store(Cleanup::PENDING);
		const ObjectID id = device.get_instance_id();
		RenderingDevice::_enqueue_submission_cleanup(id, false);
		RenderingDevice::process_pending_submission_cleanups(false);
		CHECK(device.frames[0].download_buffer_get_data_requests.is_empty());
		CHECK(device.submission_cleanup.load() == Cleanup::COMPLETE);
		RenderingDevice::_finish_submission_failure_by_id(id);
		CHECK(device.submission_cleanup.load() == Cleanup::COMPLETE);
	}
};

TEST_CASE("[RenderingDevice] Submission cleanup waits for the outer owner scope") {
	RenderingDeviceSubmissionCleanupTest::check_owner_boundary();
}

TEST_CASE("[RenderingDevice] Rejected cleanup handoffs survive until main owner maintenance") {
	RenderingDeviceSubmissionCleanupTest::check_fallback();
}

#endif // RD_ENABLED
