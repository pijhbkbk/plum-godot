/**************************************************************************/
/*  godot_slider_joint_3d.cpp                                             */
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
Copyright (c) 2003-2006 Erwin Coumans  http://continuousphysics.com/Bullet/

This software is provided 'as-is', without any express or implied warranty.
In no event will the authors be held liable for any damages arising from the use of this software.
Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it freely,
subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
*/

/*
Added by Roman Ponomarev (rponom@gmail.com)
April 04, 2008

*/

#include "godot_slider_joint_3d.h"

//-----------------------------------------------------------------------------

GodotSliderJoint3D::GodotSliderJoint3D(GodotBody3D *p_body_a, GodotBody3D *p_body_b, const Transform3D &p_frame_in_a, const Transform3D &p_frame_in_b) :
		GodotJoint3D(_arr, 2),
		frame_in_a(p_frame_in_a),
		frame_in_b(p_frame_in_b) {
	A = p_body_a;
	B = p_body_b;

	A->add_constraint(this, 0);
	B->add_constraint(this, 1);
}

//-----------------------------------------------------------------------------

bool GodotSliderJoint3D::setup(real_t p_step) {
	dynamic_A = (A->get_mode() > PS3DE::BODY_MODE_KINEMATIC);
	dynamic_B = (B->get_mode() > PS3DE::BODY_MODE_KINEMATIC);

	if (!dynamic_A && !dynamic_B) {
		return false;
	}

	//calculate transforms
	calculated_transform_a = A->get_transform() * frame_in_a;
	calculated_transform_b = B->get_transform() * frame_in_b;
	pivot_a_world = calculated_transform_a.origin;
	pivot_b_world = calculated_transform_b.origin;
	slider_axis_world = calculated_transform_a.basis.get_column(0); // along X
	pivot_delta_world = pivot_b_world - pivot_a_world;
	projected_pivot_world = pivot_a_world + slider_axis_world.dot(pivot_delta_world) * slider_axis_world;
	offset_from_body_a = projected_pivot_world - A->get_transform().origin;
	offset_from_body_b = pivot_b_world - B->get_transform().origin;
	Vector3 normalWorld;
	int i;
	//linear part
	for (i = 0; i < 3; i++) {
		normalWorld = calculated_transform_a.basis.get_column(i);
		memnew_placement(
				&linear_jacobians[i],
				GodotJacobianEntry3D(
						A->get_principal_inertia_axes().transposed(),
						B->get_principal_inertia_axes().transposed(),
						offset_from_body_a - A->get_center_of_mass(),
						offset_from_body_b - B->get_center_of_mass(),
						normalWorld,
						A->get_inv_inertia(),
						A->get_inv_mass(),
						B->get_inv_inertia(),
						B->get_inv_mass()));
		inverse_linear_jacobian_diagonals[i] = real_t(1.) / linear_jacobians[i].getDiagonal();
		axis_depth[i] = pivot_delta_world.dot(normalWorld);
	}
	testLinLimits();
	// angular part
	for (i = 0; i < 3; i++) {
		normalWorld = calculated_transform_a.basis.get_column(i);
		memnew_placement(
				&angular_jacobians[i],
				GodotJacobianEntry3D(
						normalWorld,
						A->get_principal_inertia_axes().transposed(),
						B->get_principal_inertia_axes().transposed(),
						A->get_inv_inertia(),
						B->get_inv_inertia()));
	}
	testAngLimits();
	Vector3 axis_a = calculated_transform_a.basis.get_column(0);
	angular_impulse_factor = real_t(1.0) / (A->compute_angular_impulse_denominator(axis_a) + B->compute_angular_impulse_denominator(axis_a));
	// clear accumulator for motors
	accumulated_linear_motor_impulse = real_t(0.0);
	accumulated_angular_motor_impulse = real_t(0.0);

	return true;
}

//-----------------------------------------------------------------------------

void GodotSliderJoint3D::solve(real_t p_step) {
	int i;
	// linear
	Vector3 velocity_a = A->get_velocity_in_local_point(offset_from_body_a);
	Vector3 velocity_b = B->get_velocity_in_local_point(offset_from_body_b);
	Vector3 vel = velocity_a - velocity_b;
	for (i = 0; i < 3; i++) {
		const Vector3 &normal = linear_jacobians[i].linear_joint_axis;
		real_t rel_vel = normal.dot(vel);
		// calculate positional error
		real_t depth = axis_depth[i];
		// get parameters
		real_t softness = (i) ? linear_orthogonal_softness : (solve_linear_limit ? linear_limit_softness : linear_direction_softness);
		real_t restitution = (i) ? linear_orthogonal_restitution : (solve_linear_limit ? linear_limit_restitution : linear_direction_restitution);
		real_t damping = (i) ? linear_orthogonal_damping : (solve_linear_limit ? linear_limit_damping : linear_direction_damping);
		// Calculate and apply impulse.
		real_t normal_impulse = softness * (restitution * depth / p_step - damping * rel_vel) * inverse_linear_jacobian_diagonals[i];
		Vector3 impulse_vector = normal * normal_impulse;
		if (dynamic_A) {
			A->apply_impulse(impulse_vector, offset_from_body_a);
		}
		if (dynamic_B) {
			B->apply_impulse(-impulse_vector, offset_from_body_b);
		}
		if (linear_motor_enabled && (!i)) { // apply linear motor
			if (accumulated_linear_motor_impulse < max_linear_motor_force) {
				real_t desiredMotorVel = target_linear_motor_velocity;
				real_t motor_relvel = desiredMotorVel + rel_vel;
				normal_impulse = -motor_relvel * inverse_linear_jacobian_diagonals[i];
				// clamp accumulated impulse
				real_t new_acc = accumulated_linear_motor_impulse + Math::abs(normal_impulse);
				if (new_acc > max_linear_motor_force) {
					new_acc = max_linear_motor_force;
				}
				real_t del = new_acc - accumulated_linear_motor_impulse;
				if (normal_impulse < real_t(0.0)) {
					normal_impulse = -del;
				} else {
					normal_impulse = del;
				}
				accumulated_linear_motor_impulse = new_acc;
				// apply clamped impulse
				impulse_vector = normal * normal_impulse;
				if (dynamic_A) {
					A->apply_impulse(impulse_vector, offset_from_body_a);
				}
				if (dynamic_B) {
					B->apply_impulse(-impulse_vector, offset_from_body_b);
				}
			}
		}
	}
	// angular
	// get axes in world space
	Vector3 axis_a = calculated_transform_a.basis.get_column(0);
	Vector3 axis_b = calculated_transform_b.basis.get_column(0);

	const Vector3 &ang_vel_a = A->get_angular_velocity();
	const Vector3 &ang_vel_b = B->get_angular_velocity();

	Vector3 ang_vel_around_axis_a = axis_a * axis_a.dot(ang_vel_a);
	Vector3 ang_vel_around_axis_b = axis_b * axis_b.dot(ang_vel_b);

	Vector3 ang_aorthog = ang_vel_a - ang_vel_around_axis_a;
	Vector3 ang_borthog = ang_vel_b - ang_vel_around_axis_b;
	Vector3 velrel_orthog = ang_aorthog - ang_borthog;
	//solve orthogonal angular velocity correction
	real_t len = velrel_orthog.length();
	if (len > real_t(0.00001)) {
		Vector3 normal = velrel_orthog.normalized();
		real_t denom = A->compute_angular_impulse_denominator(normal) + B->compute_angular_impulse_denominator(normal);
		velrel_orthog *= (real_t(1.) / denom) * angular_orthogonal_damping * angular_orthogonal_softness;
	}
	//solve angular positional correction
	Vector3 angular_error = axis_a.cross(axis_b) * (real_t(1.) / p_step);
	real_t len2 = angular_error.length();
	if (len2 > real_t(0.00001)) {
		Vector3 normal2 = angular_error.normalized();
		real_t denom2 = A->compute_angular_impulse_denominator(normal2) + B->compute_angular_impulse_denominator(normal2);
		angular_error *= (real_t(1.) / denom2) * angular_orthogonal_restitution * angular_orthogonal_softness;
	}
	// apply impulse
	if (dynamic_A) {
		A->apply_torque_impulse(-velrel_orthog + angular_error);
	}
	if (dynamic_B) {
		B->apply_torque_impulse(velrel_orthog - angular_error);
	}
	real_t impulse_magnitude;
	//solve angular limits
	if (solve_angular_limit) {
		impulse_magnitude = (ang_vel_b - ang_vel_a).dot(axis_a) * angular_limit_damping + angular_limit_depth * angular_limit_restitution / p_step;
		impulse_magnitude *= angular_impulse_factor * angular_limit_softness;
	} else {
		impulse_magnitude = (ang_vel_b - ang_vel_a).dot(axis_a) * angular_direction_damping + angular_limit_depth * angular_direction_restitution / p_step;
		impulse_magnitude *= angular_impulse_factor * angular_direction_softness;
	}
	Vector3 impulse = axis_a * impulse_magnitude;
	if (dynamic_A) {
		A->apply_torque_impulse(impulse);
	}
	if (dynamic_B) {
		B->apply_torque_impulse(-impulse);
	}
	//apply angular motor
	if (angular_motor_enabled) {
		if (accumulated_angular_motor_impulse < max_angular_motor_force) {
			Vector3 velrel = ang_vel_around_axis_a - ang_vel_around_axis_b;
			real_t projected_relative_velocity = velrel.dot(axis_a);

			real_t desiredMotorVel = target_angular_motor_velocity;
			real_t motor_relvel = desiredMotorVel - projected_relative_velocity;

			real_t ang_impulse = angular_impulse_factor * motor_relvel;
			// clamp accumulated impulse
			real_t new_acc = accumulated_angular_motor_impulse + Math::abs(ang_impulse);
			if (new_acc > max_angular_motor_force) {
				new_acc = max_angular_motor_force;
			}
			real_t del = new_acc - accumulated_angular_motor_impulse;
			if (ang_impulse < real_t(0.0)) {
				ang_impulse = -del;
			} else {
				ang_impulse = del;
			}
			accumulated_angular_motor_impulse = new_acc;
			// apply clamped impulse
			Vector3 motor_impulse = ang_impulse * axis_a;
			if (dynamic_A) {
				A->apply_torque_impulse(motor_impulse);
			}
			if (dynamic_B) {
				B->apply_torque_impulse(-motor_impulse);
			}
		}
	}
}

//-----------------------------------------------------------------------------

void GodotSliderJoint3D::calculateTransforms() {
	calculated_transform_a = A->get_transform() * frame_in_a;
	calculated_transform_b = B->get_transform() * frame_in_b;
	pivot_a_world = calculated_transform_a.origin;
	pivot_b_world = calculated_transform_b.origin;
	slider_axis_world = calculated_transform_a.basis.get_column(0); // along X
	pivot_delta_world = pivot_b_world - pivot_a_world;
	projected_pivot_world = pivot_a_world + slider_axis_world.dot(pivot_delta_world) * slider_axis_world;
	Vector3 normal_world;
	int i;
	//linear part
	for (i = 0; i < 3; i++) {
		normal_world = calculated_transform_a.basis.get_column(i);
		axis_depth[i] = pivot_delta_world.dot(normal_world);
	}
}

//-----------------------------------------------------------------------------

void GodotSliderJoint3D::testLinLimits() {
	solve_linear_limit = false;
	linear_position = axis_depth[0];
	if (lower_linear_limit <= upper_linear_limit) {
		if (axis_depth[0] > upper_linear_limit) {
			axis_depth[0] -= upper_linear_limit;
			solve_linear_limit = true;
		} else if (axis_depth[0] < lower_linear_limit) {
			axis_depth[0] -= lower_linear_limit;
			solve_linear_limit = true;
		} else {
			axis_depth[0] = real_t(0.);
		}
	} else {
		axis_depth[0] = real_t(0.);
	}
}

//-----------------------------------------------------------------------------

void GodotSliderJoint3D::testAngLimits() {
	angular_limit_depth = real_t(0.);
	solve_angular_limit = false;
	if (lower_angular_limit <= upper_angular_limit) {
		const Vector3 axis_a0 = calculated_transform_a.basis.get_column(1);
		const Vector3 axis_a1 = calculated_transform_a.basis.get_column(2);
		const Vector3 axis_b0 = calculated_transform_b.basis.get_column(1);
		real_t rot = atan2fast(axis_b0.dot(axis_a1), axis_b0.dot(axis_a0));
		if (rot < lower_angular_limit) {
			angular_limit_depth = rot - lower_angular_limit;
			solve_angular_limit = true;
		} else if (rot > upper_angular_limit) {
			angular_limit_depth = rot - upper_angular_limit;
			solve_angular_limit = true;
		}
	}
}

//-----------------------------------------------------------------------------

Vector3 GodotSliderJoint3D::getAncorInA() {
	Vector3 anchor_in_a;
	anchor_in_a = pivot_a_world + (lower_linear_limit + upper_linear_limit) * real_t(0.5) * slider_axis_world;
	anchor_in_a = A->get_transform().inverse().xform(anchor_in_a);
	return anchor_in_a;
}

//-----------------------------------------------------------------------------

Vector3 GodotSliderJoint3D::getAncorInB() {
	Vector3 anchor_in_b;
	anchor_in_b = frame_in_b.origin;
	return anchor_in_b;
}

void GodotSliderJoint3D::set_param(PS3DE::SliderJointParam p_param, real_t p_value) {
	switch (p_param) {
		case PS3DE::SLIDER_JOINT_LINEAR_LIMIT_UPPER:
			upper_linear_limit = p_value;
			break;
		case PS3DE::SLIDER_JOINT_LINEAR_LIMIT_LOWER:
			lower_linear_limit = p_value;
			break;
		case PS3DE::SLIDER_JOINT_LINEAR_LIMIT_SOFTNESS:
			linear_limit_softness = p_value;
			break;
		case PS3DE::SLIDER_JOINT_LINEAR_LIMIT_RESTITUTION:
			linear_limit_restitution = p_value;
			break;
		case PS3DE::SLIDER_JOINT_LINEAR_LIMIT_DAMPING:
			linear_limit_damping = p_value;
			break;
		case PS3DE::SLIDER_JOINT_LINEAR_MOTION_SOFTNESS:
			linear_direction_softness = p_value;
			break;
		case PS3DE::SLIDER_JOINT_LINEAR_MOTION_RESTITUTION:
			linear_direction_restitution = p_value;
			break;
		case PS3DE::SLIDER_JOINT_LINEAR_MOTION_DAMPING:
			linear_direction_damping = p_value;
			break;
		case PS3DE::SLIDER_JOINT_LINEAR_ORTHOGONAL_SOFTNESS:
			linear_orthogonal_softness = p_value;
			break;
		case PS3DE::SLIDER_JOINT_LINEAR_ORTHOGONAL_RESTITUTION:
			linear_orthogonal_restitution = p_value;
			break;
		case PS3DE::SLIDER_JOINT_LINEAR_ORTHOGONAL_DAMPING:
			linear_orthogonal_damping = p_value;
			break;

		case PS3DE::SLIDER_JOINT_ANGULAR_LIMIT_UPPER:
			upper_angular_limit = p_value;
			break;
		case PS3DE::SLIDER_JOINT_ANGULAR_LIMIT_LOWER:
			lower_angular_limit = p_value;
			break;
		case PS3DE::SLIDER_JOINT_ANGULAR_LIMIT_SOFTNESS:
			angular_limit_softness = p_value;
			break;
		case PS3DE::SLIDER_JOINT_ANGULAR_LIMIT_RESTITUTION:
			angular_limit_restitution = p_value;
			break;
		case PS3DE::SLIDER_JOINT_ANGULAR_LIMIT_DAMPING:
			angular_limit_damping = p_value;
			break;
		case PS3DE::SLIDER_JOINT_ANGULAR_MOTION_SOFTNESS:
			angular_direction_softness = p_value;
			break;
		case PS3DE::SLIDER_JOINT_ANGULAR_MOTION_RESTITUTION:
			angular_direction_restitution = p_value;
			break;
		case PS3DE::SLIDER_JOINT_ANGULAR_MOTION_DAMPING:
			angular_direction_damping = p_value;
			break;
		case PS3DE::SLIDER_JOINT_ANGULAR_ORTHOGONAL_SOFTNESS:
			angular_orthogonal_softness = p_value;
			break;
		case PS3DE::SLIDER_JOINT_ANGULAR_ORTHOGONAL_RESTITUTION:
			angular_orthogonal_restitution = p_value;
			break;
		case PS3DE::SLIDER_JOINT_ANGULAR_ORTHOGONAL_DAMPING:
			angular_orthogonal_damping = p_value;
			break;

		case PS3DE::SLIDER_JOINT_MAX:
			break; // Can't happen, but silences warning
	}
}

real_t GodotSliderJoint3D::get_param(PS3DE::SliderJointParam p_param) const {
	switch (p_param) {
		case PS3DE::SLIDER_JOINT_LINEAR_LIMIT_UPPER:
			return upper_linear_limit;
		case PS3DE::SLIDER_JOINT_LINEAR_LIMIT_LOWER:
			return lower_linear_limit;
		case PS3DE::SLIDER_JOINT_LINEAR_LIMIT_SOFTNESS:
			return linear_limit_softness;
		case PS3DE::SLIDER_JOINT_LINEAR_LIMIT_RESTITUTION:
			return linear_limit_restitution;
		case PS3DE::SLIDER_JOINT_LINEAR_LIMIT_DAMPING:
			return linear_limit_damping;
		case PS3DE::SLIDER_JOINT_LINEAR_MOTION_SOFTNESS:
			return linear_direction_softness;
		case PS3DE::SLIDER_JOINT_LINEAR_MOTION_RESTITUTION:
			return linear_direction_restitution;
		case PS3DE::SLIDER_JOINT_LINEAR_MOTION_DAMPING:
			return linear_direction_damping;
		case PS3DE::SLIDER_JOINT_LINEAR_ORTHOGONAL_SOFTNESS:
			return linear_orthogonal_softness;
		case PS3DE::SLIDER_JOINT_LINEAR_ORTHOGONAL_RESTITUTION:
			return linear_orthogonal_restitution;
		case PS3DE::SLIDER_JOINT_LINEAR_ORTHOGONAL_DAMPING:
			return linear_orthogonal_damping;

		case PS3DE::SLIDER_JOINT_ANGULAR_LIMIT_UPPER:
			return upper_angular_limit;
		case PS3DE::SLIDER_JOINT_ANGULAR_LIMIT_LOWER:
			return lower_angular_limit;
		case PS3DE::SLIDER_JOINT_ANGULAR_LIMIT_SOFTNESS:
			return angular_limit_softness;
		case PS3DE::SLIDER_JOINT_ANGULAR_LIMIT_RESTITUTION:
			return angular_limit_restitution;
		case PS3DE::SLIDER_JOINT_ANGULAR_LIMIT_DAMPING:
			return angular_limit_damping;
		case PS3DE::SLIDER_JOINT_ANGULAR_MOTION_SOFTNESS:
			return angular_direction_softness;
		case PS3DE::SLIDER_JOINT_ANGULAR_MOTION_RESTITUTION:
			return angular_direction_restitution;
		case PS3DE::SLIDER_JOINT_ANGULAR_MOTION_DAMPING:
			return angular_direction_damping;
		case PS3DE::SLIDER_JOINT_ANGULAR_ORTHOGONAL_SOFTNESS:
			return angular_orthogonal_softness;
		case PS3DE::SLIDER_JOINT_ANGULAR_ORTHOGONAL_RESTITUTION:
			return angular_orthogonal_restitution;
		case PS3DE::SLIDER_JOINT_ANGULAR_ORTHOGONAL_DAMPING:
			return angular_orthogonal_damping;

		case PS3DE::SLIDER_JOINT_MAX:
			break; // Can't happen, but silences warning
	}

	return 0;
}
