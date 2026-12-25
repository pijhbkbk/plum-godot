/**************************************************************************/
/*  test_metal_fence.cpp                                                  */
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

TEST_FORCE_LINK(test_metal_fence)

#ifdef METAL_ENABLED

#include "drivers/metal/metal_fence.h"

namespace TestMetalFence {

TEST_CASE("[MetalFence] Empty and completed submissions can be reused only after a successful wait") {
	MTL3::MetalFence fence;
	CHECK(fence.wait() == OK);
	for (int i = 0; i < 8; i++) {
		REQUIRE(fence.begin() == OK);
		if (i % 2) {
			auto first = fence.track();
			auto last = fence.track();
			first->complete(true);
			CHECK(first->result.load() == ERR_BUSY);
			fence.seal();
			CHECK(fence.begin() == ERR_BUSY);
			last->complete(true);
		} else {
			fence.seal();
		}
		CHECK(fence.wait() == OK);
		CHECK(fence.wait() == OK);
	}
}

TEST_CASE("[MetalFence] Intermediate failure survives a successful tail") {
	MTL3::MetalFence fence;
	REQUIRE(fence.begin() == OK);
	auto first = fence.track();
	auto last = fence.track();
	fence.seal();
	first->complete(false, 71);
	CHECK(first->result.load() == ERR_BUSY);
	last->complete(true);
	CHECK(last->error_code.load() == 71);
	ERR_PRINT_OFF
	Error result = fence.wait();
	ERR_PRINT_ON
	CHECK(result == FAILED);
	CHECK(fence.begin() == ERR_BUSY);
}

TEST_CASE("[MetalFence] The first auxiliary error survives a second failure before an empty tail") {
	MTL3::MetalFence fence;
	REQUIRE(fence.begin() == OK);
	auto wait = fence.track();
	auto signal = fence.track();
	wait->complete(false, 71);
	signal->complete(false, 72);
	CHECK(wait->result.load() == ERR_BUSY);
	fence.seal();
	CHECK(signal->error_code.load() == 71);
	ERR_PRINT_OFF
	const Error result = fence.wait();
	ERR_PRINT_ON
	CHECK(result == FAILED);
	CHECK(fence.wait() == FAILED);
	CHECK(fence.begin() == ERR_BUSY);
}

TEST_CASE("[MetalFence] A late completion cannot revive a timed out submission") {
	std::shared_ptr<MTL3::MetalFence::Submission> late;
	{
		MTL3::MetalFence fence;
		REQUIRE(fence.begin() == OK);
		late = fence.track();
		fence.seal();
		CHECK(fence.wait(0) == ERR_TIMEOUT);
		CHECK(fence.wait() == ERR_TIMEOUT);
		CHECK(fence.begin() == ERR_BUSY);
	}

	MTL3::MetalFence next;
	REQUIRE(next.begin() == OK);
	auto current = next.track();
	next.seal();
	late->complete(true);
	CHECK(late->result.load() == ERR_TIMEOUT);
	CHECK(current->result.load() == ERR_BUSY);
	current->complete(true);
	CHECK(next.wait() == OK);
}

} // namespace TestMetalFence

#endif // METAL_ENABLED
