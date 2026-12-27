/**************************************************************************/
/*  godot_joint_3d.h                                                      */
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

#include "godot_body_3d.h"
#include "godot_constraint_3d.h"

class GodotJoint3D : public GodotConstraint3D {
protected:
	bool dynamic_A = false;
	bool dynamic_B = false;

	void plane_space(const Vector3 &p_normal, Vector3 &r_tangent, Vector3 &r_bitangent) {
		if (Math::abs(p_normal.z) > Math::SQRT12) {
			// Choose the tangent in the YZ plane.
			real_t a = p_normal[1] * p_normal[1] + p_normal[2] * p_normal[2];
			real_t k = 1.0 / Math::sqrt(a);
			r_tangent = Vector3(0, -p_normal[2] * k, p_normal[1] * k);
			// Compute the bitangent as the normal crossed with the tangent.
			r_bitangent = Vector3(a * k, -p_normal[0] * r_tangent[2], p_normal[0] * r_tangent[1]);
		} else {
			// Choose the tangent in the XY plane.
			real_t a = p_normal.x * p_normal.x + p_normal.y * p_normal.y;
			real_t k = 1.0 / Math::sqrt(a);
			r_tangent = Vector3(-p_normal.y * k, p_normal.x * k, 0);
			// Compute the bitangent as the normal crossed with the tangent.
			r_bitangent = Vector3(-p_normal.z * r_tangent.y, p_normal.z * r_tangent.x, a * k);
		}
	}

	_FORCE_INLINE_ real_t atan2fast(real_t p_y, real_t p_x) {
		real_t coeff_1 = Math::PI / 4.0f;
		real_t coeff_2 = 3.0f * coeff_1;
		real_t abs_y = Math::abs(p_y);
		real_t angle;
		if (p_x >= 0.0f) {
			real_t r = (p_x - abs_y) / (p_x + abs_y);
			angle = coeff_1 - coeff_1 * r;
		} else {
			real_t r = (p_x + abs_y) / (abs_y - p_x);
			angle = coeff_2 - coeff_1 * r;
		}
		return (p_y < 0.0f) ? -angle : angle;
	}

public:
	virtual bool setup(real_t p_step) override { return false; }
	virtual bool pre_solve(real_t p_step) override { return true; }
	virtual void solve(real_t p_step) override {}

	void copy_settings_from(GodotJoint3D *p_joint) {
		set_self(p_joint->get_self());
		set_priority(p_joint->get_priority());
		disable_collisions_between_bodies(p_joint->is_disabled_collisions_between_bodies());
	}

	virtual PS3DE::JointType get_type() const { return PS3DE::JOINT_TYPE_MAX; }
	_FORCE_INLINE_ GodotJoint3D(GodotBody3D **p_body_ptr = nullptr, int p_body_count = 0) :
			GodotConstraint3D(p_body_ptr, p_body_count) {
	}

	virtual ~GodotJoint3D() {
		for (int i = 0; i < get_body_count(); i++) {
			GodotBody3D *body = get_body_ptr()[i];
			if (body) {
				body->remove_constraint(this);
			}
		}
	}
};
