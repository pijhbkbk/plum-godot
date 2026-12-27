/**************************************************************************/
/*  rgb2yuv.h                                                             */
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

#include "core/typedefs.h"

// For reference, see:
// - https://stackoverflow.com/a/9467305
// - https://en.wikipedia.org/wiki/YCbCr#Approximate_8-bit_matrices_for_BT.601

static void _rgb2yuv420(uint8_t *r_y_plane, uint8_t *r_u_plane, uint8_t *r_v_plane, uint8_t *p_pixels, size_t p_width, size_t p_height, size_t p_pixel_size) {
	size_t uvpos = 0;
	size_t i = 0;
	for (size_t line = 0; line < p_height; line += 2) {
		for (size_t x = 0; x < p_width; x += 2) {
			uint8_t r = p_pixels[p_pixel_size * i];
			uint8_t g = p_pixels[p_pixel_size * i + 1];
			uint8_t b = p_pixels[p_pixel_size * i + 2];

			r_y_plane[i++] = ((66 * r + 129 * g + 25 * b) >> 8) + 16;

			r_u_plane[uvpos] = ((-38 * r + -74 * g + 112 * b) >> 8) + 128;
			r_v_plane[uvpos] = ((112 * r + -94 * g + -18 * b) >> 8) + 128;
			uvpos++;

			r = p_pixels[p_pixel_size * i];
			g = p_pixels[p_pixel_size * i + 1];
			b = p_pixels[p_pixel_size * i + 2];

			r_y_plane[i++] = ((66 * r + 129 * g + 25 * b) >> 8) + 16;
		}
		for (size_t x = 0; x < p_width; x += 1) {
			uint8_t r = p_pixels[p_pixel_size * i];
			uint8_t g = p_pixels[p_pixel_size * i + 1];
			uint8_t b = p_pixels[p_pixel_size * i + 2];

			r_y_plane[i++] = ((66 * r + 129 * g + 25 * b) >> 8) + 16;
		}
	}
}

static void rgb2yuv420(uint8_t *r_y_plane, uint8_t *r_u_plane, uint8_t *r_v_plane, uint8_t *p_rgb_pixels, size_t p_width, size_t p_height) {
	_rgb2yuv420(r_y_plane, r_u_plane, r_v_plane, p_rgb_pixels, p_width, p_height, 3);
}

static void rgba2yuv420(uint8_t *r_y_plane, uint8_t *r_u_plane, uint8_t *r_v_plane, uint8_t *p_rgba_pixels, size_t p_width, size_t p_height) {
	_rgb2yuv420(r_y_plane, r_u_plane, r_v_plane, p_rgba_pixels, p_width, p_height, 4);
}
