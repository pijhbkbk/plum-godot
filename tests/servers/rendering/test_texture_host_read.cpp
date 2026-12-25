/**************************************************************************/
/*  test_texture_host_read.cpp                                            */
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

#include "drivers/vulkan/vulkan_texture_readback.h"
#include "tests/test_macros.h"

TEST_FORCE_LINK(test_texture_host_read)

namespace TestTextureHostRead {

TEST_CASE("[VulkanTextureReadback] A view packs selected mip rows and depth planes without padding") {
	VulkanTextureReadback layout;
	uint8_t backing[100] = {};
	for (uint32_t i = 0; i < sizeof(backing); i++) {
		backing[i] = uint8_t(i);
	}
	REQUIRE(layout.append(sizeof(backing), 8, 16, 48, 4, 2, 2));
	REQUIRE(layout.append(sizeof(backing), 98, 32, 0, 2, 1, 1));
	const uint8_t expected[] = { 8, 9, 10, 11, 24, 25, 26, 27, 56, 57, 58, 59, 72, 73, 74, 75, 98, 99 };
	REQUIRE_EQ(layout.size, sizeof(expected));
	uint8_t bytes[sizeof(expected)];
	layout.copy(backing, bytes);
	for (uint32_t i = 0; i < sizeof(bytes); i++) {
		CHECK_EQ(bytes[i], expected[i]);
	}
}

TEST_CASE("[VulkanTextureReadback] Invalid subresources never extend the validated result") {
	VulkanTextureReadback layout;
	REQUIRE(layout.append(84, 8, 64, 0, 12, 2, 1));
	CHECK_FALSE(layout.append(83, 8, 64, 0, 12, 2, 1));
	CHECK_FALSE(layout.append(84, 8, 11, 0, 12, 2, 1));
	CHECK_FALSE(layout.append(84, UINT64_MAX, 64, 0, 12, 2, 1));
	CHECK_FALSE(layout.append(84, 8, UINT64_MAX, 0, 12, 2, 1));
	CHECK_FALSE(layout.append(84, 8, 16, 27, 12, 2, 2));
	CHECK_FALSE(layout.append(84, 8, 16, UINT64_MAX, 12, 2, 2));
	CHECK_FALSE(layout.append(UINT32_MAX, 0, UINT32_MAX, 0, UINT32_MAX, 1, 1));
	CHECK_EQ(layout.size, 24u);
	CHECK_EQ(layout.levels, 1u);
}

} // namespace TestTextureHostRead
