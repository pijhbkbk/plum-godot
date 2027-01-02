/**************************************************************************/
/*  test_texture_initialization.cpp                                       */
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

TEST_FORCE_LINK(test_texture_initialization)

#ifdef RD_ENABLED

#include "servers/rendering/rendering_device.h"

class RenderingDeviceTextureInitializationTest {
public:
	static void check_layers(uint32_t p_count, bool p_immediate, uint32_t p_failure_layer, bool p_recorded) {
		RenderingDevice::Texture texture;
		texture.layers = p_count;
		uint32_t calls = 0;
		const Error result = RenderingDevice::_texture_initialize_layers(texture, p_immediate, [&](uint32_t p_layer, bool p_flush) {
			CHECK_EQ(p_layer, calls);
			CHECK_EQ(texture.transfer_worker_index, -1);
			CHECK_EQ(p_flush, (p_immediate || p_layer + 1 < p_count));
			calls++;
			if (p_layer == p_failure_layer && !p_recorded) {
				return ERR_CANT_CREATE;
			}
			texture.transfer_worker_index = p_layer % 2;
			return p_layer == p_failure_layer ? FAILED : OK;
		});

		if (p_failure_layer == p_count) {
			CHECK_EQ(result, OK);
			CHECK_EQ(calls, p_count);
			CHECK_EQ(texture.transfer_worker_index, int32_t((p_count - 1) % 2));
		} else {
			CHECK_EQ(result, (p_recorded ? FAILED : ERR_CANT_CREATE));
			CHECK_EQ(calls, p_failure_layer + 1);
			CHECK_EQ(texture.transfer_worker_index, (p_recorded ? int32_t(p_failure_layer % 2) : -1));
		}
	}
};

TEST_CASE("[RenderingDevice] Texture layers preserve the first failure and outstanding worker") {
	for (uint32_t count : { 1u, 3u, 4u }) {
		for (bool immediate : { false, true }) {
			for (uint32_t layer = 0; layer < count; layer++) {
				RenderingDeviceTextureInitializationTest::check_layers(count, immediate, layer, false);
				RenderingDeviceTextureInitializationTest::check_layers(count, immediate, layer, true);
			}
			RenderingDeviceTextureInitializationTest::check_layers(count, immediate, count, false);
		}
	}
}

#endif // RD_ENABLED
