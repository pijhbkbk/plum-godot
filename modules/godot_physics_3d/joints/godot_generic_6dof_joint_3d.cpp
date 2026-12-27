/**************************************************************************/
/*  godot_generic_6dof_joint_3d.cpp                                       */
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
2007-09-09
GodotGeneric6DOFJoint3D Refactored by Francisco Le?n
email: projectileman@yahoo.com
http://gimpact.sf.net
*/

#include "godot_generic_6dof_joint_3d.h"

#define GENERIC_D6_DISABLE_WARMSTARTING 1

//////////////////////////// GodotG6DOFRotationalLimitMotor3D ////////////////////////////////////

int GodotG6DOFRotationalLimitMotor3D::testLimitValue(real_t p_test_value) {
	if (lower_limit > upper_limit) {
		active_limit = 0; //Free from violation
		return 0;
	}

	if (p_test_value < lower_limit) {
		active_limit = 1; //low limit violation
		limit_error = p_test_value - lower_limit;
		return 1;
	} else if (p_test_value > upper_limit) {
		active_limit = 2; //High limit violation
		limit_error = p_test_value - upper_limit;
		return 2;
	};

	active_limit = 0; //Free from violation
	return 0;
}

real_t GodotG6DOFRotationalLimitMotor3D::solveAngularLimits(
		real_t p_time_step, Vector3 &p_axis, real_t p_jac_diag_ab_inv,
		GodotBody3D *p_body0, GodotBody3D *p_body1, bool p_body0_dynamic, bool p_body1_dynamic) {
	if (!needApplyTorques()) {
		return 0.0f;
	}

	real_t target_velocity = motor_target_velocity;
	real_t max_motor_force = motor_force_limit;

	//current error correction
	if (active_limit != 0) {
		target_velocity = -error_reduction_factor * limit_error / (p_time_step);
		max_motor_force = max_limit_force;
	}

	max_motor_force *= p_time_step;

	// current velocity difference
	Vector3 vel_diff = p_body0->get_angular_velocity();
	if (p_body1) {
		vel_diff -= p_body1->get_angular_velocity();
	}

	real_t rel_vel = p_axis.dot(vel_diff);

	// correction velocity
	real_t motor_relvel = limit_softness * (target_velocity - damping * rel_vel);

	if (Math::is_zero_approx(motor_relvel)) {
		return 0.0f; //no need for applying force
	}

	// correction impulse
	real_t unclipped_motor_impulse = (1 + bounce) * motor_relvel * p_jac_diag_ab_inv;

	// clip correction impulse
	real_t clipped_motor_impulse;

	///@todo: should clip against accumulated impulse
	if (unclipped_motor_impulse > 0.0f) {
		clipped_motor_impulse = unclipped_motor_impulse > max_motor_force ? max_motor_force : unclipped_motor_impulse;
	} else {
		clipped_motor_impulse = unclipped_motor_impulse < -max_motor_force ? -max_motor_force : unclipped_motor_impulse;
	}

	// sort with accumulated impulses
	real_t lo = real_t(-1e30);
	real_t hi = real_t(1e30);

	real_t oldaccum_impulse = accumulated_impulse;
	real_t sum = oldaccum_impulse + clipped_motor_impulse;
	accumulated_impulse = sum > hi ? real_t(0.) : (sum < lo ? real_t(0.) : sum);

	clipped_motor_impulse = accumulated_impulse - oldaccum_impulse;

	Vector3 motor_impulse = clipped_motor_impulse * p_axis;

	if (p_body0_dynamic) {
		p_body0->apply_torque_impulse(motor_impulse);
	}
	if (p_body1 && p_body1_dynamic) {
		p_body1->apply_torque_impulse(-motor_impulse);
	}

	return clipped_motor_impulse;
}

//////////////////////////// GodotG6DOFTranslationalLimitMotor3D ////////////////////////////////////

real_t GodotG6DOFTranslationalLimitMotor3D::solveLinearAxis(
		real_t p_time_step,
		real_t p_jac_diag_ab_inv,
		GodotBody3D *p_body1, const Vector3 &p_point_in_a,
		GodotBody3D *p_body2, const Vector3 &p_point_in_b,
		bool p_body1_dynamic, bool p_body2_dynamic,
		int p_limit_index,
		const Vector3 &p_axis_normal_on_a,
		const Vector3 &p_anchor_pos) {
	///find relative velocity
	//    Vector3 rel_pos1 = pointInA - body1->get_transform().origin;
	//    Vector3 rel_pos2 = pointInB - body2->get_transform().origin;
	Vector3 rel_pos1 = p_anchor_pos - p_body1->get_transform().origin;
	Vector3 rel_pos2 = p_anchor_pos - p_body2->get_transform().origin;

	Vector3 vel1 = p_body1->get_velocity_in_local_point(rel_pos1);
	Vector3 vel2 = p_body2->get_velocity_in_local_point(rel_pos2);
	Vector3 vel = vel1 - vel2;

	real_t rel_vel = p_axis_normal_on_a.dot(vel);

	/// apply displacement correction

	//positional error (zeroth order error)
	real_t depth = -(p_point_in_a - p_point_in_b).dot(p_axis_normal_on_a);
	real_t lo = real_t(-1e30);
	real_t hi = real_t(1e30);

	real_t min_limit = lower_limit[p_limit_index];
	real_t max_limit = upper_limit[p_limit_index];

	//handle the limits
	if (min_limit < max_limit) {
		{
			if (depth > max_limit) {
				depth -= max_limit;
				lo = real_t(0.);

			} else {
				if (depth < min_limit) {
					depth -= min_limit;
					hi = real_t(0.);
				} else {
					return 0.0f;
				}
			}
		}
	}

	real_t normal_impulse = limit_softness[p_limit_index] * (restitution[p_limit_index] * depth / p_time_step - damping[p_limit_index] * rel_vel) * p_jac_diag_ab_inv;

	real_t old_normal_impulse = accumulated_impulse[p_limit_index];
	real_t sum = old_normal_impulse + normal_impulse;
	accumulated_impulse[p_limit_index] = sum > hi ? real_t(0.) : (sum < lo ? real_t(0.) : sum);
	normal_impulse = accumulated_impulse[p_limit_index] - old_normal_impulse;

	Vector3 impulse_vector = p_axis_normal_on_a * normal_impulse;
	if (p_body1_dynamic) {
		p_body1->apply_impulse(impulse_vector, rel_pos1);
	}
	if (p_body2_dynamic) {
		p_body2->apply_impulse(-impulse_vector, rel_pos2);
	}
	return normal_impulse;
}

//////////////////////////// GodotGeneric6DOFJoint3D ////////////////////////////////////

GodotGeneric6DOFJoint3D::GodotGeneric6DOFJoint3D(GodotBody3D *p_body_a, GodotBody3D *p_body_b, const Transform3D &p_frame_in_a, const Transform3D &p_frame_in_b, bool p_use_linear_reference_frame_a) :
		GodotJoint3D(_arr, 2),
		frame_in_a(p_frame_in_a),
		frame_in_b(p_frame_in_b),
		use_linear_reference_frame_a(p_use_linear_reference_frame_a) {
	A = p_body_a;
	B = p_body_b;
	A->add_constraint(this, 0);
	B->add_constraint(this, 1);
}

void GodotGeneric6DOFJoint3D::calculateAngleInfo() {
	Basis relative_frame = calculated_transform_b.basis.inverse() * calculated_transform_a.basis;

	relative_euler_angles = relative_frame.get_euler(EulerOrder::XYZ);

	// in euler angle mode we do not actually constrain the angular velocity
	// along the axes axis[0] and axis[2] (although we do use axis[1]) :
	//
	//    to get			constrain w2-w1 along		...not
	//    ------			---------------------		------
	//    d(angle[0])/dt = 0	ax[1] x ax[2]			ax[0]
	//    d(angle[1])/dt = 0	ax[1]
	//    d(angle[2])/dt = 0	ax[0] x ax[1]			ax[2]
	//
	// constraining w2-w1 along an axis 'a' means that a'*(w2-w1)=0.
	// to prove the result for angle[0], write the expression for angle[0] from
	// GetInfo1 then take the derivative. to prove this for angle[2] it is
	// easier to take the euler rate expression for d(angle[2])/dt with respect
	// to the components of w and set that to 0.

	Vector3 axis0 = calculated_transform_b.basis.get_column(0);
	Vector3 axis2 = calculated_transform_a.basis.get_column(2);

	calculated_axes[1] = axis2.cross(axis0);
	calculated_axes[0] = calculated_axes[1].cross(axis2);
	calculated_axes[2] = axis0.cross(calculated_axes[1]);

	/*
	if(m_debugDrawer)
	{
		char buff[300];
		sprintf(buff,"\n X: %.2f ; Y: %.2f ; Z: %.2f ",
		relative_euler_angles[0],
		relative_euler_angles[1],
		relative_euler_angles[2]);
		m_debugDrawer->reportErrorWarning(buff);
	}
	*/
}

void GodotGeneric6DOFJoint3D::calculateTransforms() {
	calculated_transform_a = A->get_transform() * frame_in_a;
	calculated_transform_b = B->get_transform() * frame_in_b;

	calculateAngleInfo();
}

void GodotGeneric6DOFJoint3D::buildLinearJacobian(
		GodotJacobianEntry3D &jacLinear, const Vector3 &normalWorld,
		const Vector3 &pivotAInW, const Vector3 &pivotBInW) {
	memnew_placement(
			&jacLinear,
			GodotJacobianEntry3D(
					A->get_principal_inertia_axes().transposed(),
					B->get_principal_inertia_axes().transposed(),
					pivotAInW - A->get_transform().origin - A->get_center_of_mass(),
					pivotBInW - B->get_transform().origin - B->get_center_of_mass(),
					normalWorld,
					A->get_inv_inertia(),
					A->get_inv_mass(),
					B->get_inv_inertia(),
					B->get_inv_mass()));
}

void GodotGeneric6DOFJoint3D::buildAngularJacobian(
		GodotJacobianEntry3D &jacAngular, const Vector3 &jointAxisW) {
	memnew_placement(
			&jacAngular,
			GodotJacobianEntry3D(
					jointAxisW,
					A->get_principal_inertia_axes().transposed(),
					B->get_principal_inertia_axes().transposed(),
					A->get_inv_inertia(),
					B->get_inv_inertia()));
}

bool GodotGeneric6DOFJoint3D::testAngularLimitMotor(int p_axis_index) {
	real_t angle = relative_euler_angles[p_axis_index];

	//test limits
	angular_limits[p_axis_index].testLimitValue(angle);
	return angular_limits[p_axis_index].needApplyTorques();
}

bool GodotGeneric6DOFJoint3D::setup(real_t p_timestep) {
	dynamic_A = (A->get_mode() > PS3DE::BODY_MODE_KINEMATIC);
	dynamic_B = (B->get_mode() > PS3DE::BODY_MODE_KINEMATIC);

	if (!dynamic_A && !dynamic_B) {
		return false;
	}

	// Clear accumulated impulses for the next simulation step
	linear_limits.accumulated_impulse = Vector3(real_t(0.), real_t(0.), real_t(0.));
	int i;
	for (i = 0; i < 3; i++) {
		angular_limits[i].accumulated_impulse = real_t(0.);
	}
	//calculates transform
	calculateTransforms();

	//  const Vector3& pivotAInW = calculated_transform_a.origin;
	//  const Vector3& pivotBInW = calculated_transform_b.origin;
	calcAnchorPos();
	Vector3 pivot_a_world = anchor_world;
	Vector3 pivot_b_world = anchor_world;

	// not used here
	//    Vector3 rel_pos1 = pivotAInW - A->get_transform().origin;
	//    Vector3 rel_pos2 = pivotBInW - B->get_transform().origin;

	Vector3 normal_world;
	//linear part
	for (i = 0; i < 3; i++) {
		if (linear_limits.enable_limit[i] && linear_limits.isLimited(i)) {
			if (use_linear_reference_frame_a) {
				normal_world = calculated_transform_a.basis.get_column(i);
			} else {
				normal_world = calculated_transform_b.basis.get_column(i);
			}

			buildLinearJacobian(
					linear_jacobians[i], normal_world,
					pivot_a_world, pivot_b_world);
		}
	}

	// angular part
	for (i = 0; i < 3; i++) {
		//calculates error angle
		if (angular_limits[i].limit_enabled && testAngularLimitMotor(i)) {
			normal_world = getAxis(i);
			// Create angular atom
			buildAngularJacobian(angular_jacobians[i], normal_world);
		}
	}

	return true;
}

void GodotGeneric6DOFJoint3D::solve(real_t p_timestep) {
	time_step = p_timestep;

	//calculateTransforms();

	int i;

	// linear

	Vector3 point_in_a = calculated_transform_a.origin;
	Vector3 point_in_b = calculated_transform_b.origin;

	real_t inverse_jacobian_diagonal;
	Vector3 linear_axis;
	for (i = 0; i < 3; i++) {
		if (linear_limits.enable_limit[i] && linear_limits.isLimited(i)) {
			inverse_jacobian_diagonal = real_t(1.) / linear_jacobians[i].getDiagonal();

			if (use_linear_reference_frame_a) {
				linear_axis = calculated_transform_a.basis.get_column(i);
			} else {
				linear_axis = calculated_transform_b.basis.get_column(i);
			}

			linear_limits.solveLinearAxis(
					time_step,
					inverse_jacobian_diagonal,
					A, point_in_a,
					B, point_in_b,
					dynamic_A, dynamic_B,
					i, linear_axis, anchor_world);
		}
	}

	// angular
	Vector3 angular_axis;
	real_t angular_jac_diag_ab_inv;
	for (i = 0; i < 3; i++) {
		if (angular_limits[i].limit_enabled && angular_limits[i].needApplyTorques()) {
			// get axis
			angular_axis = getAxis(i);

			angular_jac_diag_ab_inv = real_t(1.) / angular_jacobians[i].getDiagonal();

			angular_limits[i].solveAngularLimits(time_step, angular_axis, angular_jac_diag_ab_inv, A, B, dynamic_A, dynamic_B);
		}
	}
}

void GodotGeneric6DOFJoint3D::updateRHS(real_t p_time_step) {
	(void)p_time_step;
}

Vector3 GodotGeneric6DOFJoint3D::getAxis(int p_axis_index) const {
	return calculated_axes[p_axis_index];
}

real_t GodotGeneric6DOFJoint3D::getAngle(int p_axis_index) const {
	return relative_euler_angles[p_axis_index];
}

void GodotGeneric6DOFJoint3D::calcAnchorPos() {
	real_t inverse_mass_a = A->get_inv_mass();
	real_t inverse_mass_b = B->get_inv_mass();
	real_t weight;
	if (inverse_mass_b == real_t(0.0)) {
		weight = real_t(1.0);
	} else {
		weight = inverse_mass_a / (inverse_mass_a + inverse_mass_b);
	}
	const Vector3 &pA = calculated_transform_a.origin;
	const Vector3 &pB = calculated_transform_b.origin;
	anchor_world = pA * weight + pB * (real_t(1.0) - weight);
}

void GodotGeneric6DOFJoint3D::set_param(Vector3::Axis p_axis, PS3DE::G6DOFJointAxisParam p_param, real_t p_value) {
	ERR_FAIL_INDEX(p_axis, 3);
	switch (p_param) {
		case PS3DE::G6DOF_JOINT_LINEAR_LOWER_LIMIT: {
			linear_limits.lower_limit[p_axis] = p_value;
		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_UPPER_LIMIT: {
			linear_limits.upper_limit[p_axis] = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_LIMIT_SOFTNESS: {
			linear_limits.limit_softness[p_axis] = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_RESTITUTION: {
			linear_limits.restitution[p_axis] = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_DAMPING: {
			linear_limits.damping[p_axis] = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_LOWER_LIMIT: {
			angular_limits[p_axis].lower_limit = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_UPPER_LIMIT: {
			angular_limits[p_axis].upper_limit = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_LIMIT_SOFTNESS: {
			angular_limits[p_axis].limit_softness = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_DAMPING: {
			angular_limits[p_axis].damping = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_RESTITUTION: {
			angular_limits[p_axis].bounce = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_FORCE_LIMIT: {
			angular_limits[p_axis].max_limit_force = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_ERP: {
			angular_limits[p_axis].error_reduction_factor = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_MOTOR_TARGET_VELOCITY: {
			angular_limits[p_axis].motor_target_velocity = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_MOTOR_FORCE_LIMIT: {
			angular_limits[p_axis].max_limit_force = p_value;

		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_MOTOR_TARGET_VELOCITY: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_MOTOR_FORCE_LIMIT: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_SPRING_STIFFNESS: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_SPRING_DAMPING: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_SPRING_EQUILIBRIUM_POINT: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_SPRING_STIFFNESS: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_SPRING_DAMPING: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_SPRING_EQUILIBRIUM_POINT: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_DRIVE_FORCE_LIMIT: {
			linear_drive_force_limit[p_axis] = p_value;
		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_DRIVE_TORQUE_LIMIT: {
			angular_drive_torque_limit[p_axis] = p_value;
		} break;
		case PS3DE::G6DOF_JOINT_MAX:
			break; // Can't happen, but silences warning
	}
}

real_t GodotGeneric6DOFJoint3D::get_param(Vector3::Axis p_axis, PS3DE::G6DOFJointAxisParam p_param) const {
	ERR_FAIL_INDEX_V(p_axis, 3, 0);
	switch (p_param) {
		case PS3DE::G6DOF_JOINT_LINEAR_LOWER_LIMIT: {
			return linear_limits.lower_limit[p_axis];
		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_UPPER_LIMIT: {
			return linear_limits.upper_limit[p_axis];

		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_LIMIT_SOFTNESS: {
			return linear_limits.limit_softness[p_axis];

		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_RESTITUTION: {
			return linear_limits.restitution[p_axis];

		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_DAMPING: {
			return linear_limits.damping[p_axis];

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_LOWER_LIMIT: {
			return angular_limits[p_axis].lower_limit;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_UPPER_LIMIT: {
			return angular_limits[p_axis].upper_limit;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_LIMIT_SOFTNESS: {
			return angular_limits[p_axis].limit_softness;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_DAMPING: {
			return angular_limits[p_axis].damping;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_RESTITUTION: {
			return angular_limits[p_axis].bounce;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_FORCE_LIMIT: {
			return angular_limits[p_axis].max_limit_force;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_ERP: {
			return angular_limits[p_axis].error_reduction_factor;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_MOTOR_TARGET_VELOCITY: {
			return angular_limits[p_axis].motor_target_velocity;

		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_MOTOR_FORCE_LIMIT: {
			return angular_limits[p_axis].motor_force_limit;

		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_MOTOR_TARGET_VELOCITY: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_MOTOR_FORCE_LIMIT: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_SPRING_STIFFNESS: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_SPRING_DAMPING: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_SPRING_EQUILIBRIUM_POINT: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_SPRING_STIFFNESS: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_SPRING_DAMPING: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_SPRING_EQUILIBRIUM_POINT: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_LINEAR_DRIVE_FORCE_LIMIT: {
			return linear_drive_force_limit[p_axis];
		} break;
		case PS3DE::G6DOF_JOINT_ANGULAR_DRIVE_TORQUE_LIMIT: {
			return angular_drive_torque_limit[p_axis];
		} break;
		case PS3DE::G6DOF_JOINT_MAX:
			break; // Can't happen, but silences warning
	}
	return 0;
}

void GodotGeneric6DOFJoint3D::set_flag(Vector3::Axis p_axis, PS3DE::G6DOFJointAxisFlag p_flag, bool p_value) {
	ERR_FAIL_INDEX(p_axis, 3);

	switch (p_flag) {
		case PS3DE::G6DOF_JOINT_FLAG_ENABLE_LINEAR_LIMIT: {
			linear_limits.enable_limit[p_axis] = p_value;
		} break;
		case PS3DE::G6DOF_JOINT_FLAG_ENABLE_ANGULAR_LIMIT: {
			angular_limits[p_axis].limit_enabled = p_value;
		} break;
		case PS3DE::G6DOF_JOINT_FLAG_ENABLE_ANGULAR_MOTOR: {
			angular_limits[p_axis].motor_enabled = p_value;
		} break;
		case PS3DE::G6DOF_JOINT_FLAG_ENABLE_LINEAR_MOTOR: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_FLAG_ENABLE_LINEAR_SPRING: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_FLAG_ENABLE_ANGULAR_SPRING: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_FLAG_MAX:
			break; // Can't happen, but silences warning
	}
}

bool GodotGeneric6DOFJoint3D::get_flag(Vector3::Axis p_axis, PS3DE::G6DOFJointAxisFlag p_flag) const {
	ERR_FAIL_INDEX_V(p_axis, 3, false);
	switch (p_flag) {
		case PS3DE::G6DOF_JOINT_FLAG_ENABLE_LINEAR_LIMIT: {
			return linear_limits.enable_limit[p_axis];
		} break;
		case PS3DE::G6DOF_JOINT_FLAG_ENABLE_ANGULAR_LIMIT: {
			return angular_limits[p_axis].limit_enabled;
		} break;
		case PS3DE::G6DOF_JOINT_FLAG_ENABLE_ANGULAR_MOTOR: {
			return angular_limits[p_axis].motor_enabled;
		} break;
		case PS3DE::G6DOF_JOINT_FLAG_ENABLE_LINEAR_MOTOR: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_FLAG_ENABLE_LINEAR_SPRING: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_FLAG_ENABLE_ANGULAR_SPRING: {
			// Not implemented in GodotPhysics3D backend
		} break;
		case PS3DE::G6DOF_JOINT_FLAG_MAX:
			break; // Can't happen, but silences warning
	}

	return false;
}
