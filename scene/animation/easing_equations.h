/**************************************************************************/
/*  easing_equations.h                                                    */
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

#include "core/math/math_funcs.h"

/*
 * Derived from Robert Penner's easing equations: http://robertpenner.com/easing/
 *
 * Copyright (c) 2001 Robert Penner
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

namespace Linear {
inline real_t in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	return p_change * p_elapsed / p_duration + p_initial_value;
}
}; // namespace Linear

namespace Sine {
inline real_t in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	return -p_change * Math::cos(p_elapsed / p_duration * (Math::PI / 2)) + p_change + p_initial_value;
}

inline real_t out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	return p_change * Math::sin(p_elapsed / p_duration * (Math::PI / 2)) + p_initial_value;
}

inline real_t in_out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	return -p_change / 2 * (Math::cos(Math::PI * p_elapsed / p_duration) - 1) + p_initial_value;
}

inline real_t out_in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return out(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return in(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}
}; // namespace Sine

namespace Quint {
inline real_t in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	return p_change * Math::pow(p_elapsed / p_duration, 5) + p_initial_value;
}

inline real_t out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	return p_change * (Math::pow(p_elapsed / p_duration - 1, 5) + 1) + p_initial_value;
}

inline real_t in_out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	p_elapsed = p_elapsed / p_duration * 2;

	if (p_elapsed < 1) {
		return p_change / 2 * Math::pow(p_elapsed, 5) + p_initial_value;
	}
	return p_change / 2 * (Math::pow(p_elapsed - 2, 5) + 2) + p_initial_value;
}

inline real_t out_in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return out(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return in(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}
}; // namespace Quint

namespace Quart {
inline real_t in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	return p_change * Math::pow(p_elapsed / p_duration, 4) + p_initial_value;
}

inline real_t out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	return -p_change * (Math::pow(p_elapsed / p_duration - 1, 4) - 1) + p_initial_value;
}

inline real_t in_out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	p_elapsed = p_elapsed / p_duration * 2;

	if (p_elapsed < 1) {
		return p_change / 2 * Math::pow(p_elapsed, 4) + p_initial_value;
	}
	return -p_change / 2 * (Math::pow(p_elapsed - 2, 4) - 2) + p_initial_value;
}

inline real_t out_in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return out(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return in(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}
}; // namespace Quart

namespace Quad {
inline real_t in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	return p_change * Math::pow(p_elapsed / p_duration, 2) + p_initial_value;
}

inline real_t out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	p_elapsed /= p_duration;
	return -p_change * p_elapsed * (p_elapsed - 2) + p_initial_value;
}

inline real_t in_out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	p_elapsed = p_elapsed / p_duration * 2;

	if (p_elapsed < 1) {
		return p_change / 2 * Math::pow(p_elapsed, 2) + p_initial_value;
	}
	return -p_change / 2 * ((p_elapsed - 1) * (p_elapsed - 3) - 1) + p_initial_value;
}

inline real_t out_in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return out(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return in(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}
}; // namespace Quad

namespace Expo {
inline real_t in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed == 0) {
		return p_initial_value;
	}
	return p_change * Math::pow(2, 10 * (p_elapsed / p_duration - 1)) + p_initial_value - p_change * 0.001;
}

inline real_t out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed == p_duration) {
		return p_initial_value + p_change;
	}
	return p_change * 1.001 * (-Math::pow(2, -10 * p_elapsed / p_duration) + 1) + p_initial_value;
}

inline real_t in_out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed == 0) {
		return p_initial_value;
	}

	if (p_elapsed == p_duration) {
		return p_initial_value + p_change;
	}

	p_elapsed = p_elapsed / p_duration * 2;

	if (p_elapsed < 1) {
		return p_change / 2 * Math::pow(2, 10 * (p_elapsed - 1)) + p_initial_value - p_change * 0.0005;
	}
	return p_change / 2 * 1.0005 * (-Math::pow(2, -10 * (p_elapsed - 1)) + 2) + p_initial_value;
}

inline real_t out_in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return out(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return in(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}
}; // namespace Expo

namespace Elastic {
inline real_t in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed == 0) {
		return p_initial_value;
	}

	p_elapsed /= p_duration;
	if (p_elapsed == 1) {
		return p_initial_value + p_change;
	}

	p_elapsed -= 1;
	float p = p_duration * 0.3f;
	float a = p_change * Math::pow(2, 10 * p_elapsed);
	float s = p / 4;

	return -(a * Math::sin((p_elapsed * p_duration - s) * (2 * Math::PI) / p)) + p_initial_value;
}

inline real_t out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed == 0) {
		return p_initial_value;
	}

	p_elapsed /= p_duration;
	if (p_elapsed == 1) {
		return p_initial_value + p_change;
	}

	float p = p_duration * 0.3f;
	float s = p / 4;

	return (p_change * Math::pow(2, -10 * p_elapsed) * Math::sin((p_elapsed * p_duration - s) * (2 * Math::PI) / p) + p_change + p_initial_value);
}

inline real_t in_out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed == 0) {
		return p_initial_value;
	}

	if ((p_elapsed /= p_duration / 2) == 2) {
		return p_initial_value + p_change;
	}

	float p = p_duration * (0.3f * 1.5f);
	float a = p_change;
	float s = p / 4;

	if (p_elapsed < 1) {
		p_elapsed -= 1;
		a *= Math::pow(2, 10 * p_elapsed);
		return -0.5f * (a * Math::sin((p_elapsed * p_duration - s) * (2 * Math::PI) / p)) + p_initial_value;
	}

	p_elapsed -= 1;
	a *= Math::pow(2, -10 * p_elapsed);
	return a * Math::sin((p_elapsed * p_duration - s) * (2 * Math::PI) / p) * 0.5f + p_change + p_initial_value;
}

inline real_t out_in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return out(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return in(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}
}; // namespace Elastic

namespace Cubic {
inline real_t in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	p_elapsed /= p_duration;
	return p_change * p_elapsed * p_elapsed * p_elapsed + p_initial_value;
}

inline real_t out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	p_elapsed = p_elapsed / p_duration - 1;
	return p_change * (p_elapsed * p_elapsed * p_elapsed + 1) + p_initial_value;
}

inline real_t in_out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	p_elapsed /= p_duration / 2;
	if (p_elapsed < 1) {
		return p_change / 2 * p_elapsed * p_elapsed * p_elapsed + p_initial_value;
	}

	p_elapsed -= 2;
	return p_change / 2 * (p_elapsed * p_elapsed * p_elapsed + 2) + p_initial_value;
}

inline real_t out_in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return out(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return in(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}
}; // namespace Cubic

namespace Circ {
inline real_t in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	p_elapsed /= p_duration;
	return -p_change * (Math::sqrt(1 - p_elapsed * p_elapsed) - 1) + p_initial_value;
}

inline real_t out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	p_elapsed = p_elapsed / p_duration - 1;
	return p_change * Math::sqrt(1 - p_elapsed * p_elapsed) + p_initial_value;
}

inline real_t in_out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	p_elapsed /= p_duration / 2;
	if (p_elapsed < 1) {
		return -p_change / 2 * (Math::sqrt(1 - p_elapsed * p_elapsed) - 1) + p_initial_value;
	}

	p_elapsed -= 2;
	return p_change / 2 * (Math::sqrt(1 - p_elapsed * p_elapsed) + 1) + p_initial_value;
}

inline real_t out_in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return out(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return in(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}
}; // namespace Circ

namespace Bounce {
inline real_t out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	p_elapsed /= p_duration;

	if (p_elapsed < (1 / 2.75f)) {
		return p_change * (7.5625f * p_elapsed * p_elapsed) + p_initial_value;
	}

	if (p_elapsed < (2 / 2.75f)) {
		p_elapsed -= 1.5f / 2.75f;
		return p_change * (7.5625f * p_elapsed * p_elapsed + 0.75f) + p_initial_value;
	}

	if (p_elapsed < (2.5 / 2.75)) {
		p_elapsed -= 2.25f / 2.75f;
		return p_change * (7.5625f * p_elapsed * p_elapsed + 0.9375f) + p_initial_value;
	}

	p_elapsed -= 2.625f / 2.75f;
	return p_change * (7.5625f * p_elapsed * p_elapsed + 0.984375f) + p_initial_value;
}

inline real_t in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	return p_change - out(p_duration - p_elapsed, 0, p_change, p_duration) + p_initial_value;
}

inline real_t in_out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return in(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return out(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}

inline real_t out_in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return out(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return in(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}
}; // namespace Bounce

namespace Back {
inline real_t in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	float s = 1.70158f;
	p_elapsed /= p_duration;

	return p_change * p_elapsed * p_elapsed * ((s + 1) * p_elapsed - s) + p_initial_value;
}

inline real_t out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	float s = 1.70158f;
	p_elapsed = p_elapsed / p_duration - 1;

	return p_change * (p_elapsed * p_elapsed * ((s + 1) * p_elapsed + s) + 1) + p_initial_value;
}

inline real_t in_out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	float s = 1.70158f * 1.525f;
	p_elapsed /= p_duration / 2;

	if (p_elapsed < 1) {
		return p_change / 2 * (p_elapsed * p_elapsed * ((s + 1) * p_elapsed - s)) + p_initial_value;
	}

	p_elapsed -= 2;
	return p_change / 2 * (p_elapsed * p_elapsed * ((s + 1) * p_elapsed + s) + 2) + p_initial_value;
}

inline real_t out_in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return out(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return in(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}
}; // namespace Back

namespace Spring {
inline real_t out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	p_elapsed /= p_duration;
	real_t s = 1.0 - p_elapsed;
	p_elapsed = (Math::sin(p_elapsed * Math::PI * (0.2 + 2.5 * p_elapsed * p_elapsed * p_elapsed)) * Math::pow(s, (real_t)2.2) + p_elapsed) * (1.0 + (1.2 * s));
	return p_change * p_elapsed + p_initial_value;
}

inline real_t in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	return p_change - out(p_duration - p_elapsed, 0, p_change, p_duration) + p_initial_value;
}

inline real_t in_out(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return in(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return out(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}

inline real_t out_in(real_t p_elapsed, real_t p_initial_value, real_t p_change, real_t p_duration) {
	if (p_elapsed < p_duration / 2) {
		return out(p_elapsed * 2, p_initial_value, p_change / 2, p_duration);
	}
	real_t h = p_change / 2;
	return in(p_elapsed * 2 - p_duration, p_initial_value + h, h, p_duration);
}
}; // namespace Spring
