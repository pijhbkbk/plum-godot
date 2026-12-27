/**************************************************************************/
/*  godot_cone_twist_joint_3d.cpp                                         */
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

/*
Adapted to Godot from the Bullet library.
*/

/*
Bullet Continuous Collision Detection and Physics Library
ConeTwistJointSW is Copyright (c) 2007 Starbreeze Studios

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

#include "godot_cone_twist_joint_3d.h"

GodotConeTwistJoint3D::GodotConeTwistJoint3D(GodotBody3D *p_body_a, GodotBody3D *p_body_b, const Transform3D &p_rb_a_frame, const Transform3D &p_rb_b_frame) :
		GodotJoint3D(_arr, 2) {
	A = p_body_a;
	B = p_body_b;

	frame_in_a = p_rb_a_frame;
	frame_in_b = p_rb_b_frame;

	A->add_constraint(this, 0);
	B->add_constraint(this, 1);
}

bool GodotConeTwistJoint3D::setup(real_t p_timestep) {
	dynamic_A = (A->get_mode() > PS3DE::BODY_MODE_KINEMATIC);
	dynamic_B = (B->get_mode() > PS3DE::BODY_MODE_KINEMATIC);

	if (!dynamic_A && !dynamic_B) {
		return false;
	}

	applied_impulse = real_t(0.);

	//set bias, sign, clear accumulator
	swing_correction = real_t(0.);
	twist_limit_sign = real_t(0.);
	solve_twist_limit = false;
	solve_swing_limit = false;
	accumulated_twist_limit_impulse = real_t(0.);
	accumulated_swing_limit_impulse = real_t(0.);

	if (!angular_only) {
		Vector3 pivotAInW = A->get_transform().xform(frame_in_a.origin);
		Vector3 pivotBInW = B->get_transform().xform(frame_in_b.origin);
		Vector3 relative_position = pivotBInW - pivotAInW;

		Vector3 normal[3];
		if (Math::is_zero_approx(relative_position.length_squared())) {
			normal[0] = Vector3(real_t(1.0), 0, 0);
		} else {
			normal[0] = relative_position.normalized();
		}

		plane_space(normal[0], normal[1], normal[2]);

		for (int i = 0; i < 3; i++) {
			memnew_placement(
					&linear_jacobians[i],
					GodotJacobianEntry3D(
							A->get_principal_inertia_axes().transposed(),
							B->get_principal_inertia_axes().transposed(),
							pivotAInW - A->get_transform().origin - A->get_center_of_mass(),
							pivotBInW - B->get_transform().origin - B->get_center_of_mass(),
							normal[i],
							A->get_inv_inertia(),
							A->get_inv_mass(),
							B->get_inv_inertia(),
							B->get_inv_mass()));
		}
	}

	Vector3 b1_axis1, b1_axis2, b1_axis3;
	Vector3 b2_axis1;

	b1_axis1 = A->get_transform().basis.xform(frame_in_a.basis.get_column(0));
	b2_axis1 = B->get_transform().basis.xform(frame_in_b.basis.get_column(0));

	real_t swing1 = real_t(0.), swing2 = real_t(0.);

	real_t swx = real_t(0.), swy = real_t(0.);
	real_t thresh = real_t(10.);
	real_t fact;

	// Get Frame into world space
	if (swing_span_xy >= real_t(0.05f)) {
		b1_axis2 = A->get_transform().basis.xform(frame_in_a.basis.get_column(1));
		//swing1  = btAtan2Fast( b2Axis1.dot(b1Axis2),b2Axis1.dot(b1Axis1) );
		swx = b2_axis1.dot(b1_axis1);
		swy = b2_axis1.dot(b1_axis2);
		swing1 = atan2fast(swy, swx);
		fact = (swy * swy + swx * swx) * thresh * thresh;
		fact = fact / (fact + real_t(1.0));
		swing1 *= fact;
	}

	if (swing_span_xz >= real_t(0.05f)) {
		b1_axis3 = A->get_transform().basis.xform(frame_in_a.basis.get_column(2));
		//swing2 = btAtan2Fast( b2Axis1.dot(b1Axis3),b2Axis1.dot(b1Axis1) );
		swx = b2_axis1.dot(b1_axis1);
		swy = b2_axis1.dot(b1_axis3);
		swing2 = atan2fast(swy, swx);
		fact = (swy * swy + swx * swx) * thresh * thresh;
		fact = fact / (fact + real_t(1.0));
		swing2 *= fact;
	}

	real_t r_max_angle1_sq = 1.0f / (swing_span_xy * swing_span_xy);
	real_t r_max_angle2_sq = 1.0f / (swing_span_xz * swing_span_xz);
	real_t ellipse_angle = Math::abs(swing1 * swing1) * r_max_angle1_sq + Math::abs(swing2 * swing2) * r_max_angle2_sq;

	if (ellipse_angle > 1.0f) {
		swing_correction = ellipse_angle - 1.0f;
		solve_swing_limit = true;

		// Calculate necessary axis & factors
		swing_axis = b2_axis1.cross(b1_axis2 * b2_axis1.dot(b1_axis2) + b1_axis3 * b2_axis1.dot(b1_axis3));
		swing_axis.normalize();

		real_t swing_axis_sign = (b2_axis1.dot(b1_axis1) >= 0.0f) ? 1.0f : -1.0f;
		swing_axis *= swing_axis_sign;

		swing_impulse_factor = real_t(1.) / (A->compute_angular_impulse_denominator(swing_axis) + B->compute_angular_impulse_denominator(swing_axis));
	}

	// Twist limits
	if (twist_span >= real_t(0.)) {
		Vector3 b2_axis22 = B->get_transform().basis.xform(frame_in_b.basis.get_column(1));
		Quaternion rotation_arc = Quaternion(b2_axis1, b1_axis1);
		Vector3 twist_ref = rotation_arc.xform(b2_axis22);
		real_t twist = atan2fast(twist_ref.dot(b1_axis3), twist_ref.dot(b1_axis2));

		real_t locked_free_factor = (twist_span > real_t(0.05f)) ? limit_softness : real_t(0.);
		if (twist <= -twist_span * locked_free_factor) {
			twist_correction = -(twist + twist_span);
			solve_twist_limit = true;

			twist_axis = (b2_axis1 + b1_axis1) * 0.5f;
			twist_axis.normalize();
			twist_axis *= -1.0f;

			twist_impulse_factor = real_t(1.) / (A->compute_angular_impulse_denominator(twist_axis) + B->compute_angular_impulse_denominator(twist_axis));

		} else if (twist > twist_span * locked_free_factor) {
			twist_correction = (twist - twist_span);
			solve_twist_limit = true;

			twist_axis = (b2_axis1 + b1_axis1) * 0.5f;
			twist_axis.normalize();

			twist_impulse_factor = real_t(1.) / (A->compute_angular_impulse_denominator(twist_axis) + B->compute_angular_impulse_denominator(twist_axis));
		}
	}

	return true;
}

void GodotConeTwistJoint3D::solve(real_t p_timestep) {
	Vector3 pivot_a_world = A->get_transform().xform(frame_in_a.origin);
	Vector3 pivot_b_world = B->get_transform().xform(frame_in_b.origin);

	real_t tau = real_t(0.3);

	//linear part
	if (!angular_only) {
		Vector3 rel_pos1 = pivot_a_world - A->get_transform().origin;
		Vector3 rel_pos2 = pivot_b_world - B->get_transform().origin;

		Vector3 vel1 = A->get_velocity_in_local_point(rel_pos1);
		Vector3 vel2 = B->get_velocity_in_local_point(rel_pos2);
		Vector3 vel = vel1 - vel2;

		for (int i = 0; i < 3; i++) {
			const Vector3 &normal = linear_jacobians[i].linear_joint_axis;
			real_t inverse_jacobian_diagonal = real_t(1.) / linear_jacobians[i].getDiagonal();

			real_t rel_vel;
			rel_vel = normal.dot(vel);
			//positional error (zeroth order error)
			real_t depth = -(pivot_a_world - pivot_b_world).dot(normal); //this is the error projected on the normal
			real_t impulse = depth * tau / p_timestep * inverse_jacobian_diagonal - rel_vel * inverse_jacobian_diagonal;
			applied_impulse += impulse;
			Vector3 impulse_vector = normal * impulse;
			if (dynamic_A) {
				A->apply_impulse(impulse_vector, pivot_a_world - A->get_transform().origin);
			}
			if (dynamic_B) {
				B->apply_impulse(-impulse_vector, pivot_b_world - B->get_transform().origin);
			}
		}
	}

	{
		///solve angular part
		const Vector3 &ang_vel_a = A->get_angular_velocity();
		const Vector3 &ang_vel_b = B->get_angular_velocity();

		// solve swing limit
		if (solve_swing_limit) {
			real_t amplitude = ((ang_vel_b - ang_vel_a).dot(swing_axis) * relaxation_factor * relaxation_factor + swing_correction * (real_t(1.) / p_timestep) * bias_factor);
			real_t impulseMag = amplitude * swing_impulse_factor;

			// Clamp the accumulated impulse
			real_t temp = accumulated_swing_limit_impulse;
			accumulated_swing_limit_impulse = MAX(accumulated_swing_limit_impulse + impulseMag, real_t(0.0));
			impulseMag = accumulated_swing_limit_impulse - temp;

			Vector3 impulse = swing_axis * impulseMag;

			if (dynamic_A) {
				A->apply_torque_impulse(impulse);
			}
			if (dynamic_B) {
				B->apply_torque_impulse(-impulse);
			}
		}

		// solve twist limit
		if (solve_twist_limit) {
			real_t amplitude = ((ang_vel_b - ang_vel_a).dot(twist_axis) * relaxation_factor * relaxation_factor + twist_correction * (real_t(1.) / p_timestep) * bias_factor);
			real_t impulseMag = amplitude * twist_impulse_factor;

			// Clamp the accumulated impulse
			real_t temp = accumulated_twist_limit_impulse;
			accumulated_twist_limit_impulse = MAX(accumulated_twist_limit_impulse + impulseMag, real_t(0.0));
			impulseMag = accumulated_twist_limit_impulse - temp;

			Vector3 impulse = twist_axis * impulseMag;

			if (dynamic_A) {
				A->apply_torque_impulse(impulse);
			}
			if (dynamic_B) {
				B->apply_torque_impulse(-impulse);
			}
		}
	}
}

void GodotConeTwistJoint3D::set_param(PS3DE::ConeTwistJointParam p_param, real_t p_value) {
	switch (p_param) {
		case PS3DE::CONE_TWIST_JOINT_SWING_SPAN: {
			swing_span_xy = p_value;
			swing_span_xz = p_value;
		} break;
		case PS3DE::CONE_TWIST_JOINT_TWIST_SPAN: {
			twist_span = p_value;
		} break;
		case PS3DE::CONE_TWIST_JOINT_BIAS: {
			bias_factor = p_value;
		} break;
		case PS3DE::CONE_TWIST_JOINT_SOFTNESS: {
			limit_softness = p_value;
		} break;
		case PS3DE::CONE_TWIST_JOINT_RELAXATION: {
			relaxation_factor = p_value;
		} break;
		case PS3DE::CONE_TWIST_MAX:
			break; // Can't happen, but silences warning
	}
}

real_t GodotConeTwistJoint3D::get_param(PS3DE::ConeTwistJointParam p_param) const {
	switch (p_param) {
		case PS3DE::CONE_TWIST_JOINT_SWING_SPAN: {
			return swing_span_xy;
		} break;
		case PS3DE::CONE_TWIST_JOINT_TWIST_SPAN: {
			return twist_span;
		} break;
		case PS3DE::CONE_TWIST_JOINT_BIAS: {
			return bias_factor;
		} break;
		case PS3DE::CONE_TWIST_JOINT_SOFTNESS: {
			return limit_softness;
		} break;
		case PS3DE::CONE_TWIST_JOINT_RELAXATION: {
			return relaxation_factor;
		} break;
		case PS3DE::CONE_TWIST_MAX:
			break; // Can't happen, but silences warning
	}

	return 0;
}
