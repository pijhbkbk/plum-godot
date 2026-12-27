/**************************************************************************/
/*  vulkan_texture_readback.h                                             */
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

#include <cstdint>
#include <cstring>

// Linear VkImage subresources need not be contiguous or tightly packed. Offsets
// are relative to the allocation binding, not to the underlying VkDeviceMemory.
struct VulkanTextureReadback {
	struct Mip {
		uint64_t offset, row_pitch, depth_pitch;
		uint32_t row_bytes, rows, depth;
	};

	Mip mips[32];
	uint32_t levels = 0;
	uint32_t size = 0;

	bool append(uint64_t p_allocation_bytes, uint64_t p_binding_offset_bytes, uint64_t p_row_pitch_bytes, uint64_t p_depth_pitch_bytes, uint64_t p_row_bytes, uint32_t p_rows, uint32_t p_depth) {
		if (levels >= 32 || !p_row_bytes || !p_rows || !p_depth || p_row_bytes > (UINT32_MAX - size) / p_rows / p_depth) {
			return false;
		}
		if (p_allocation_bytes > SIZE_MAX || p_binding_offset_bytes > p_allocation_bytes || p_row_bytes > p_allocation_bytes - p_binding_offset_bytes || p_row_pitch_bytes < p_row_bytes) {
			return false;
		}

		// Check each stride before multiplying. depthPitch is undefined for non-3D images.
		const uint64_t remaining_bytes = p_allocation_bytes - p_binding_offset_bytes - p_row_bytes;
		if (p_rows - 1 > remaining_bytes / p_row_pitch_bytes) {
			return false;
		}
		const uint64_t row_span_bytes = (p_rows - 1) * p_row_pitch_bytes;
		if (p_depth > 1 && (p_depth_pitch_bytes < row_span_bytes + p_row_bytes || p_depth - 1 > (remaining_bytes - row_span_bytes) / p_depth_pitch_bytes)) {
			return false;
		}

		mips[levels++] = { p_binding_offset_bytes, p_row_pitch_bytes, p_depth > 1 ? p_depth_pitch_bytes : 0, uint32_t(p_row_bytes), p_rows, p_depth };
		size += uint32_t(p_row_bytes) * p_rows * p_depth;
		return true;
	}

	void copy(const uint8_t *p_source, uint8_t *r_destination) const {
		for (uint32_t i = 0; i < levels; i++) {
			const Mip &mip = mips[i];
			for (uint32_t z = 0; z < mip.depth; z++) {
				const uint8_t *source_slice = p_source + mip.offset + z * mip.depth_pitch;
				for (uint32_t y = 0; y < mip.rows; y++) {
					memcpy(r_destination, source_slice + y * mip.row_pitch, mip.row_bytes);
					r_destination += mip.row_bytes;
				}
			}
		}
	}
};
