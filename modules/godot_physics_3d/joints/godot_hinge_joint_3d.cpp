/**************************************************************************/
/*  godot_hinge_joint_3d.cpp                                              */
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

#include "godot_hinge_joint_3d.h"

GodotHingeJoint3D::GodotHingeJoint3D(GodotBody3D *p_body_a, GodotBody3D *p_body_b, const Transform3D &p_frame_a, const Transform3D &p_frame_b) :
		GodotJoint3D(_arr, 2) {
	A = p_body_a;
	B = p_body_b;

	frame_in_a = p_frame_a;
	frame_in_b = p_frame_b;
	// flip axis
	frame_in_b.basis[0][2] *= real_t(-1.);
	frame_in_b.basis[1][2] *= real_t(-1.);
	frame_in_b.basis[2][2] *= real_t(-1.);

	A->add_constraint(this, 0);
	B->add_constraint(this, 1);
}

GodotHingeJoint3D::GodotHingeJoint3D(GodotBody3D *p_body_a, GodotBody3D *p_body_b, const Vector3 &p_pivot_in_a, const Vector3 &p_pivot_in_b,
		const Vector3 &p_axis_in_a, const Vector3 &p_axis_in_b) :
		GodotJoint3D(_arr, 2) {
	A = p_body_a;
	B = p_body_b;

	frame_in_a.origin = p_pivot_in_a;

	// since no frame is given, assume this to be zero angle and just pick rb transform axis
	Vector3 rb_axis_a1 = p_body_a->get_transform().basis.get_column(0);

	Vector3 rb_axis_a2;
	real_t projection = p_axis_in_a.dot(rb_axis_a1);
	if (projection >= 1.0f - CMP_EPSILON) {
		rb_axis_a1 = -p_body_a->get_transform().basis.get_column(2);
		rb_axis_a2 = p_body_a->get_transform().basis.get_column(1);
	} else if (projection <= -1.0f + CMP_EPSILON) {
		rb_axis_a1 = p_body_a->get_transform().basis.get_column(2);
		rb_axis_a2 = p_body_a->get_transform().basis.get_column(1);
	} else {
		rb_axis_a2 = p_axis_in_a.cross(rb_axis_a1);
		rb_axis_a1 = rb_axis_a2.cross(p_axis_in_a);
	}

	frame_in_a.basis = Basis(rb_axis_a1.x, rb_axis_a2.x, p_axis_in_a.x,
			rb_axis_a1.y, rb_axis_a2.y, p_axis_in_a.y,
			rb_axis_a1.z, rb_axis_a2.z, p_axis_in_a.z);

	Quaternion rotation_arc = Quaternion(p_axis_in_a, p_axis_in_b);
	Vector3 rb_axis_b1 = rotation_arc.xform(rb_axis_a1);
	Vector3 rb_axis_b2 = p_axis_in_b.cross(rb_axis_b1);

	frame_in_b.origin = p_pivot_in_b;
	frame_in_b.basis = Basis(rb_axis_b1.x, rb_axis_b2.x, -p_axis_in_b.x,
			rb_axis_b1.y, rb_axis_b2.y, -p_axis_in_b.y,
			rb_axis_b1.z, rb_axis_b2.z, -p_axis_in_b.z);

	A->add_constraint(this, 0);
	B->add_constraint(this, 1);
}

bool GodotHingeJoint3D::setup(real_t p_step) {
	dynamic_A = (A->get_mode() > PS3DE::BODY_MODE_KINEMATIC);
	dynamic_B = (B->get_mode() > PS3DE::BODY_MODE_KINEMATIC);

	if (!dynamic_A && !dynamic_B) {
		return false;
	}

	applied_impulse = real_t(0.);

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

	//calculate two perpendicular jointAxis, orthogonal to hingeAxis
	//these two jointAxis require equal angular velocities for both bodies

	//this is unused for now, it's a todo
	Vector3 joint_axis0local;
	Vector3 joint_axis1local;

	plane_space(frame_in_a.basis.get_column(2), joint_axis0local, joint_axis1local);

	Vector3 jointAxis0 = A->get_transform().basis.xform(joint_axis0local);
	Vector3 jointAxis1 = A->get_transform().basis.xform(joint_axis1local);
	Vector3 hingeAxisWorld = A->get_transform().basis.xform(frame_in_a.basis.get_column(2));

	memnew_placement(
			&angular_jacobians[0],
			GodotJacobianEntry3D(
					jointAxis0,
					A->get_principal_inertia_axes().transposed(),
					B->get_principal_inertia_axes().transposed(),
					A->get_inv_inertia(),
					B->get_inv_inertia()));

	memnew_placement(
			&angular_jacobians[1],
			GodotJacobianEntry3D(
					jointAxis1,
					A->get_principal_inertia_axes().transposed(),
					B->get_principal_inertia_axes().transposed(),
					A->get_inv_inertia(),
					B->get_inv_inertia()));

	memnew_placement(
			&angular_jacobians[2],
			GodotJacobianEntry3D(
					hingeAxisWorld,
					A->get_principal_inertia_axes().transposed(),
					B->get_principal_inertia_axes().transposed(),
					A->get_inv_inertia(),
					B->get_inv_inertia()));

	// Compute limit information
	real_t hinge_angle = get_hinge_angle();

	//set bias, sign, clear accumulator
	limit_correction = real_t(0.);
	limit_sign = real_t(0.);
	solve_limit = false;
	accumulated_limit_impulse = real_t(0.);

	if (limit_enabled && lower_limit <= upper_limit) {
		if (hinge_angle <= lower_limit) {
			limit_correction = (lower_limit - hinge_angle);
			limit_sign = 1.0f;
			solve_limit = true;
		} else if (hinge_angle >= upper_limit) {
			limit_correction = upper_limit - hinge_angle;
			limit_sign = -1.0f;
			solve_limit = true;
		}
	}

	//Compute K = J*W*J' for hinge axis
	Vector3 axis_a = A->get_transform().basis.xform(frame_in_a.basis.get_column(2));
	hinge_impulse_factor = 1.0f / (A->compute_angular_impulse_denominator(axis_a) + B->compute_angular_impulse_denominator(axis_a));

	return true;
}

void GodotHingeJoint3D::solve(real_t p_step) {
	Vector3 pivot_a_world = A->get_transform().xform(frame_in_a.origin);
	Vector3 pivot_b_world = B->get_transform().xform(frame_in_b.origin);

	//real_t tau = real_t(0.3);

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
			real_t impulse = depth * tau / p_step * inverse_jacobian_diagonal - rel_vel * inverse_jacobian_diagonal;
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

		// get axes in world space
		Vector3 axis_a = A->get_transform().basis.xform(frame_in_a.basis.get_column(2));
		Vector3 axis_b = B->get_transform().basis.xform(frame_in_b.basis.get_column(2));

		const Vector3 &ang_vel_a = A->get_angular_velocity();
		const Vector3 &ang_vel_b = B->get_angular_velocity();

		Vector3 ang_vel_around_hinge_axis_a = axis_a * axis_a.dot(ang_vel_a);
		Vector3 ang_vel_around_hinge_axis_b = axis_b * axis_b.dot(ang_vel_b);

		Vector3 ang_aorthog = ang_vel_a - ang_vel_around_hinge_axis_a;
		Vector3 ang_borthog = ang_vel_b - ang_vel_around_hinge_axis_b;
		Vector3 velrel_orthog = ang_aorthog - ang_borthog;
		{
			//solve orthogonal angular velocity correction
			real_t relaxation = real_t(1.);
			real_t len = velrel_orthog.length();
			if (len > real_t(0.00001)) {
				Vector3 normal = velrel_orthog.normalized();
				real_t denom = A->compute_angular_impulse_denominator(normal) +
						B->compute_angular_impulse_denominator(normal);
				// scale for mass and relaxation
				velrel_orthog *= (real_t(1.) / denom) * relaxation_factor;
			}

			//solve angular positional correction
			Vector3 angular_error = -axis_a.cross(axis_b) * (real_t(1.) / p_step);
			real_t len2 = angular_error.length();
			if (len2 > real_t(0.00001)) {
				Vector3 normal2 = angular_error.normalized();
				real_t denom2 = A->compute_angular_impulse_denominator(normal2) +
						B->compute_angular_impulse_denominator(normal2);
				angular_error *= (real_t(1.) / denom2) * relaxation;
			}

			if (dynamic_A) {
				A->apply_torque_impulse(-velrel_orthog + angular_error);
			}
			if (dynamic_B) {
				B->apply_torque_impulse(velrel_orthog - angular_error);
			}

			// solve limit
			if (solve_limit) {
				real_t amplitude = ((ang_vel_b - ang_vel_a).dot(axis_a) * relaxation_factor + limit_correction * (real_t(1.) / p_step) * bias_factor) * limit_sign;

				real_t impulse_magnitude = amplitude * hinge_impulse_factor;

				// Clamp the accumulated impulse
				real_t temp = accumulated_limit_impulse;
				accumulated_limit_impulse = MAX(accumulated_limit_impulse + impulse_magnitude, real_t(0));
				impulse_magnitude = accumulated_limit_impulse - temp;

				Vector3 impulse = axis_a * impulse_magnitude * limit_sign;
				if (dynamic_A) {
					A->apply_torque_impulse(impulse);
				}
				if (dynamic_B) {
					B->apply_torque_impulse(-impulse);
				}
			}
		}

		//apply motor
		if (angular_motor_enabled) {
			//todo: add limits too
			Vector3 angular_limit(0, 0, 0);

			Vector3 velrel = ang_vel_around_hinge_axis_a - ang_vel_around_hinge_axis_b;
			real_t projected_relative_velocity = velrel.dot(axis_a);

			real_t desired_motor_velocity = motor_target_velocity;
			real_t motor_relvel = desired_motor_velocity - projected_relative_velocity;

			real_t unclipped_motor_impulse = hinge_impulse_factor * motor_relvel;
			//todo: should clip against accumulated impulse
			real_t clipped_motor_impulse = unclipped_motor_impulse > max_motor_impulse ? max_motor_impulse : unclipped_motor_impulse;
			clipped_motor_impulse = clipped_motor_impulse < -max_motor_impulse ? -max_motor_impulse : clipped_motor_impulse;
			Vector3 motor_impulse = clipped_motor_impulse * axis_a;

			if (dynamic_A) {
				A->apply_torque_impulse(motor_impulse + angular_limit);
			}
			if (dynamic_B) {
				B->apply_torque_impulse(-motor_impulse - angular_limit);
			}
		}
	}
}

/*
void	HingeJointSW::updateRHS(real_t	timeStep)
{
	(void)timeStep;
}

*/

real_t GodotHingeJoint3D::get_hinge_angle() {
	const Vector3 ref_axis0 = A->get_transform().basis.xform(frame_in_a.basis.get_column(0));
	const Vector3 ref_axis1 = A->get_transform().basis.xform(frame_in_a.basis.get_column(1));
	const Vector3 swing_axis = B->get_transform().basis.xform(frame_in_b.basis.get_column(1));

	return atan2fast(swing_axis.dot(ref_axis0), swing_axis.dot(ref_axis1));
}

void GodotHingeJoint3D::set_param(PS3DE::HingeJointParam p_param, real_t p_value) {
	switch (p_param) {
		case PS3DE::HINGE_JOINT_BIAS:
			tau = p_value;
			break;
		case PS3DE::HINGE_JOINT_LIMIT_UPPER:
			upper_limit = p_value;
			break;
		case PS3DE::HINGE_JOINT_LIMIT_LOWER:
			lower_limit = p_value;
			break;
		case PS3DE::HINGE_JOINT_LIMIT_BIAS:
			bias_factor = p_value;
			break;
		case PS3DE::HINGE_JOINT_LIMIT_SOFTNESS:
			limit_softness = p_value;
			break;
		case PS3DE::HINGE_JOINT_LIMIT_RELAXATION:
			relaxation_factor = p_value;
			break;
		case PS3DE::HINGE_JOINT_MOTOR_TARGET_VELOCITY:
			motor_target_velocity = p_value;
			break;
		case PS3DE::HINGE_JOINT_MOTOR_MAX_IMPULSE:
			max_motor_impulse = p_value;
			break;
		case PS3DE::HINGE_JOINT_MAX:
			break; // Can't happen, but silences warning
	}
}

real_t GodotHingeJoint3D::get_param(PS3DE::HingeJointParam p_param) const {
	switch (p_param) {
		case PS3DE::HINGE_JOINT_BIAS:
			return tau;
		case PS3DE::HINGE_JOINT_LIMIT_UPPER:
			return upper_limit;
		case PS3DE::HINGE_JOINT_LIMIT_LOWER:
			return lower_limit;
		case PS3DE::HINGE_JOINT_LIMIT_BIAS:
			return bias_factor;
		case PS3DE::HINGE_JOINT_LIMIT_SOFTNESS:
			return limit_softness;
		case PS3DE::HINGE_JOINT_LIMIT_RELAXATION:
			return relaxation_factor;
		case PS3DE::HINGE_JOINT_MOTOR_TARGET_VELOCITY:
			return motor_target_velocity;
		case PS3DE::HINGE_JOINT_MOTOR_MAX_IMPULSE:
			return max_motor_impulse;
		case PS3DE::HINGE_JOINT_MAX:
			break; // Can't happen, but silences warning
	}

	return 0;
}

void GodotHingeJoint3D::set_flag(PS3DE::HingeJointFlag p_flag, bool p_value) {
	switch (p_flag) {
		case PS3DE::HINGE_JOINT_FLAG_USE_LIMIT:
			limit_enabled = p_value;
			break;
		case PS3DE::HINGE_JOINT_FLAG_ENABLE_MOTOR:
			angular_motor_enabled = p_value;
			break;
		case PS3DE::HINGE_JOINT_FLAG_MAX:
			break; // Can't happen, but silences warning
	}
}

bool GodotHingeJoint3D::get_flag(PS3DE::HingeJointFlag p_flag) const {
	switch (p_flag) {
		case PS3DE::HINGE_JOINT_FLAG_USE_LIMIT:
			return limit_enabled;
		case PS3DE::HINGE_JOINT_FLAG_ENABLE_MOTOR:
			return angular_motor_enabled;
		case PS3DE::HINGE_JOINT_FLAG_MAX:
			break; // Can't happen, but silences warning
	}

	return false;
}
