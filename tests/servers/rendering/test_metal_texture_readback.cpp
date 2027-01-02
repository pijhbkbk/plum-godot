/**************************************************************************/
/*  test_metal_texture_readback.cpp                                       */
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

#include "drivers/metal/metal_texture_readback.h"
#include "tests/test_macros.h"

TEST_FORCE_LINK(test_metal_texture_readback)

namespace TestMetalTextureReadback {

TEST_CASE("[MetalTextureReadback] Linear RGBA8 strips offset and inter-row padding") {
	MetalTextureReadback layout;
	REQUIRE(layout.init(3, 2, 1, 1, 1, 1, 4));
	REQUIRE(layout.size == 24);
	uint8_t backing[84] = {}; // 8-byte offset + 64-byte pitch + 12-byte final row.
	uint8_t result[24] = {};
	for (int i = 0; i < 12; i++) {
		backing[8 + i] = i + 1;
		backing[72 + i] = i + 13;
	}
	REQUIRE(layout.copy_linear(backing, sizeof(backing), 8, 64, result, sizeof(result)));
	for (int i = 0; i < 24; i++) {
		CHECK(result[i] == i + 1);
	}
	CHECK_FALSE(layout.copy_linear(backing, sizeof(backing) - 1, 8, 64, result, sizeof(result)));
	CHECK_FALSE(layout.copy_linear(backing, sizeof(backing), 8, 11, result, sizeof(result)));
	CHECK_FALSE(layout.copy_linear(backing, sizeof(backing), SIZE_MAX, 64, result, sizeof(result)));
	CHECK_FALSE(layout.copy_linear(backing, sizeof(backing), 8, SIZE_MAX, result, sizeof(result)));
	CHECK_FALSE(layout.copy_linear(backing, sizeof(backing), 8, 64, result, sizeof(result) - 1));
}

TEST_CASE("[MetalTextureReadback] BC7 uses block-row strides and logical mip regions") {
	MetalTextureReadback layout;
	REQUIRE(layout.init(8, 8, 1, 1, 4, 4, 16));
	CHECK(layout.mips[0].row_bytes == 32);
	CHECK(layout.mips[0].image_bytes == 64);
	REQUIRE(layout.init(11, 7, 1, 4, 4, 4, 16));
	CHECK(layout.mips[0].row_bytes == 48);
	CHECK(layout.mips[0].image_bytes == 96);
	CHECK(layout.mips[1].width == 5);
	CHECK(layout.mips[1].height == 3);
	CHECK(layout.mips[1].row_bytes == 32);
	CHECK(layout.mips[2].offset == 128);
	CHECK(layout.mips[3].width == 1);
	CHECK(layout.mips[3].height == 1);
	CHECK(layout.mips[3].offset == 144);
	CHECK(layout.size == 160);
}

TEST_CASE("[MetalTextureReadback] Depth planes advance offsets and oversized layouts fail") {
	MetalTextureReadback layout;
	REQUIRE(layout.init(3, 2, 4, 3, 1, 1, 4));
	CHECK(layout.mips[1].offset == 96);
	CHECK(layout.mips[1].depth == 2);
	CHECK(layout.size == 108);
	CHECK_FALSE(layout.init(0, 1, 1, 1, 1, 1, 4));
	CHECK_FALSE(layout.init(1, 1, 1, 2, 1, 1, 4));
	CHECK_FALSE(layout.init(UINT32_MAX, 1, 1, 1, 1, 1, 4));
	CHECK_FALSE(layout.init(65536, 65536, 1, 1, 1, 1, 1));
	CHECK_FALSE(layout.init(65535, 65535, 1, 2, 1, 1, 1));
}

} // namespace TestMetalTextureReadback
