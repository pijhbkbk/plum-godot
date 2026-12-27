/**************************************************************************/
/*  godot_cone_twist_joint_3d.h                                           */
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

/*
Adapted to Godot from the Bullet library.
*/

/*
Bullet Continuous Collision Detection and Physics Library
GodotConeTwistJoint3D is Copyright (c) 2007 Starbreeze Studios

This software is provided 'as-is', without any express or implied warranty.
In no event will the authors be held liable for any damages arising from the use of this software.
Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it freely,
subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.

Written by: Marcus Hennix
*/

#include "../godot_joint_3d.h"
#include "godot_jacobian_entry_3d.h"

// GodotConeTwistJoint3D can be used to simulate ragdoll joints (upper arm, leg etc).
class GodotConeTwistJoint3D : public GodotJoint3D {
#ifdef IN_PARALLELL_SOLVER
public:
#endif

	union {
		struct {
			GodotBody3D *A;
			GodotBody3D *B;
		};

		GodotBody3D *_arr[2] = { nullptr, nullptr };
	};

	GodotJacobianEntry3D linear_jacobians[3] = {}; //3 orthogonal linear constraints

	real_t applied_impulse = 0.0;
	Transform3D frame_in_a;
	Transform3D frame_in_b;

	real_t limit_softness = 0.0;
	real_t bias_factor = 0.3;
	real_t relaxation_factor = 1.0;

	real_t swing_span_xy = Math::TAU / 8.0;
	real_t swing_span_xz = 0.0;
	real_t twist_span = 0.0;

	Vector3 swing_axis;
	Vector3 twist_axis;

	real_t swing_impulse_factor = 0.0;
	real_t twist_impulse_factor = 0.0;

	real_t twist_limit_sign = 0.0;
	real_t swing_correction = 0.0;
	real_t twist_correction = 0.0;

	real_t accumulated_swing_limit_impulse = 0.0;
	real_t accumulated_twist_limit_impulse = 0.0;

	bool angular_only = false;
	bool solve_twist_limit = false;
	bool solve_swing_limit = false;

public:
	virtual PS3DE::JointType get_type() const override { return PS3DE::JOINT_TYPE_CONE_TWIST; }

	virtual bool setup(real_t p_step) override;
	virtual void solve(real_t p_step) override;

	GodotConeTwistJoint3D(GodotBody3D *p_body_a, GodotBody3D *p_body_b, const Transform3D &p_rb_a_frame, const Transform3D &p_rb_b_frame);

	void setAngularOnly(bool p_angular_only) {
		angular_only = p_angular_only;
	}

	void setLimit(real_t p_swing_span1, real_t p_swing_span2, real_t p_twist_span, real_t p_softness = 0.8f, real_t p_bias_factor = 0.3f, real_t p_relaxation_factor = 1.0f) {
		swing_span_xy = p_swing_span1;
		swing_span_xz = p_swing_span2;
		twist_span = p_twist_span;

		limit_softness = p_softness;
		bias_factor = p_bias_factor;
		relaxation_factor = p_relaxation_factor;
	}

	inline int getSolveTwistLimit() {
		return solve_twist_limit;
	}

	inline int getSolveSwingLimit() {
		return solve_twist_limit;
	}

	inline real_t getTwistLimitSign() {
		return twist_limit_sign;
	}

	void set_param(PS3DE::ConeTwistJointParam p_param, real_t p_value);
	real_t get_param(PS3DE::ConeTwistJointParam p_param) const;
};
