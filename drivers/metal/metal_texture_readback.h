/**************************************************************************/
/*  metal_texture_readback.h                                              */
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

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

// Layout of one array slice, including every mip and all depth planes.
struct MetalTextureReadback {
	struct Mip {
		uint32_t width, height, depth;
		uint32_t row_bytes, image_bytes, offset;
	};

	Mip mips[32]; // At most 32 levels for 32-bit dimensions.
	uint32_t size = 0;

	bool init(uint32_t p_width, uint32_t p_height, uint32_t p_depth, uint32_t p_levels, uint32_t p_block_width, uint32_t p_block_height, uint32_t p_block_bytes) {
		if (!p_width || !p_height || !p_depth || !p_levels || p_levels > 32 || !p_block_width || !p_block_height || !p_block_bytes) {
			return false;
		}

		size = 0;
		for (uint32_t i = 0; i < p_levels; i++) {
			// Only strides include partial blocks. The Metal region stays in logical texels.
			const uint32_t columns = 1 + (p_width - 1) / p_block_width;
			const uint32_t rows = 1 + (p_height - 1) / p_block_height;
			if (columns > UINT32_MAX / p_block_bytes || columns * p_block_bytes > (UINT32_MAX - size) / rows / p_depth) {
				return false;
			}
			const uint32_t row_bytes = columns * p_block_bytes;
			mips[i] = { p_width, p_height, p_depth, row_bytes, row_bytes * rows, size };
			size += mips[i].image_bytes * p_depth;

			if (p_width == 1 && p_height == 1 && p_depth == 1 && i + 1 < p_levels) {
				return false;
			}
			p_width = p_width > 1 ? p_width >> 1 : 1;
			p_height = p_height > 1 ? p_height >> 1 : 1;
			p_depth = p_depth > 1 ? p_depth >> 1 : 1;
		}
		return true;
	}

	bool copy_linear(const uint8_t *p_source, size_t p_source_bytes, size_t p_source_offset_bytes, size_t p_row_pitch_bytes, uint8_t *r_destination, size_t p_destination_capacity_bytes) const {
		if (!p_source || !r_destination || !size || p_destination_capacity_bytes < size || p_source_offset_bytes > p_source_bytes || size != mips[0].image_bytes) {
			return false;
		}
		const size_t row_bytes = mips[0].row_bytes;
		const size_t available_bytes = p_source_bytes - p_source_offset_bytes;
		// The last row need not include trailing padding. Avoid overflowing offset + pitch * row.
		if (p_row_pitch_bytes < row_bytes || available_bytes < row_bytes || mips[0].height - 1 > (available_bytes - row_bytes) / p_row_pitch_bytes || size / row_bytes != mips[0].height) {
			return false;
		}
		for (size_t y = 0; y < mips[0].height; y++) {
			memcpy(r_destination + y * row_bytes, p_source + p_source_offset_bytes + y * p_row_pitch_bytes, row_bytes);
		}
		return true;
	}
};
