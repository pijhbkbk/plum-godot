/**************************************************************************/
/*  godot_generic_6dof_joint_3d.h                                         */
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

#include "../godot_joint_3d.h"
#include "godot_jacobian_entry_3d.h"

#include <cfloat>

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

//! Rotation Limit structure for generic joints
class GodotG6DOFRotationalLimitMotor3D {
public:
	//! limit_parameters
	//!@{
	real_t lower_limit = -1e30; //!< joint limit
	real_t upper_limit = 1e30; //!< joint limit
	real_t motor_target_velocity = 0.0; //!< target motor velocity
	real_t motor_force_limit = 0.1; //!< max force on motor
	real_t max_limit_force = 300.0; //!< max force on limit
	real_t damping = 1.0; //!< Damping.
	real_t limit_softness = 0.5; //! Relaxation factor
	real_t error_reduction_factor = 0.5; //!< Error tolerance factor when joint is at limit
	real_t bounce = 0.0; //!< restitution factor
	bool motor_enabled = false;
	bool limit_enabled = false;

	//!@}

	//! temp_variables
	//!@{
	real_t limit_error = 0.0; //!< How much is violated this limit
	int active_limit = 0; //!< 0=free, 1=at lo limit, 2=at hi limit
	real_t accumulated_impulse = 0.0;
	//!@}

	GodotG6DOFRotationalLimitMotor3D() {}

	bool isLimited() {
		return (lower_limit < upper_limit);
	}

	// Need apply correction.
	bool needApplyTorques() {
		return (motor_enabled || active_limit != 0);
	}

	// Calculates active_limit and limit_error.
	int testLimitValue(real_t p_test_value);

	// Apply the correction impulses for two bodies.
	real_t solveAngularLimits(real_t p_time_step, Vector3 &p_axis, real_t p_jac_diag_ab_inv, GodotBody3D *p_body0, GodotBody3D *p_body1, bool p_body0_dynamic, bool p_body1_dynamic);
};

class GodotG6DOFTranslationalLimitMotor3D {
public:
	Vector3 lower_limit = Vector3(0.0, 0.0, 0.0); //!< the constraint lower limits
	Vector3 upper_limit = Vector3(0.0, 0.0, 0.0); //!< the constraint upper limits
	Vector3 accumulated_impulse = Vector3(0.0, 0.0, 0.0);
	//! Linear_Limit_parameters
	//!@{
	Vector3 limit_softness = Vector3(0.7, 0.7, 0.7); //!< Softness for linear limit
	Vector3 damping = Vector3(1.0, 1.0, 1.0); //!< Damping for linear limit
	Vector3 restitution = Vector3(0.5, 0.5, 0.5); //! Bounce parameter for linear limit
	//!@}
	bool enable_limit[3] = { true, true, true };

	//! Test limit
	/*!
	 * - free means upper < lower,
	 * - locked means upper == lower
	 * - limited means upper > lower
	 * - limitIndex: first 3 are linear, next 3 are angular
	 */
	inline bool isLimited(int p_limit_index) {
		return (upper_limit[p_limit_index] >= lower_limit[p_limit_index]);
	}

	real_t solveLinearAxis(
			real_t p_time_step,
			real_t p_jac_diag_ab_inv,
			GodotBody3D *p_body1, const Vector3 &p_point_in_a,
			GodotBody3D *p_body2, const Vector3 &p_point_in_b,
			bool p_body1_dynamic, bool p_body2_dynamic,
			int p_limit_index,
			const Vector3 &p_axis_normal_on_a,
			const Vector3 &p_anchor_pos);
};

class GodotGeneric6DOFJoint3D : public GodotJoint3D {
protected:
	union {
		struct {
			GodotBody3D *A;
			GodotBody3D *B;
		};

		GodotBody3D *_arr[2] = { nullptr, nullptr };
	};

	//! relative_frames
	//!@{
	Transform3D frame_in_a; //!< the constraint space w.r.t body A
	Transform3D frame_in_b; //!< the constraint space w.r.t body B
	//!@}

	//! Jacobians
	//!@{
	GodotJacobianEntry3D linear_jacobians[3]; //!< 3 orthogonal linear constraints
	GodotJacobianEntry3D angular_jacobians[3]; //!< 3 orthogonal angular constraints
	//!@}

	//! Linear_Limit_parameters
	//!@{
	GodotG6DOFTranslationalLimitMotor3D linear_limits;
	real_t linear_drive_force_limit[3] = { FLT_MAX, FLT_MAX, FLT_MAX };
	//!@}

	//! hinge_parameters
	//!@{
	GodotG6DOFRotationalLimitMotor3D angular_limits[3];
	real_t angular_drive_torque_limit[3] = { FLT_MAX, FLT_MAX, FLT_MAX };
	//!@}

protected:
	//! temporal variables
	//!@{
	real_t time_step = 0.0;
	Transform3D calculated_transform_a;
	Transform3D calculated_transform_b;
	Vector3 relative_euler_angles;
	Vector3 calculated_axes[3];

	Vector3 anchor_world; // point between pivots of bodies A and B to solve linear axes

	bool use_linear_reference_frame_a = false;

	//!@}

	GodotGeneric6DOFJoint3D(const GodotGeneric6DOFJoint3D &) = delete;
	void operator=(const GodotGeneric6DOFJoint3D &) = delete;

	void buildLinearJacobian(
			GodotJacobianEntry3D &jacLinear, const Vector3 &p_normal_world,
			const Vector3 &p_pivot_a_in_w, const Vector3 &p_pivot_b_in_w);

	void buildAngularJacobian(GodotJacobianEntry3D &jacAngular, const Vector3 &p_joint_axis_w);

	//! calcs the euler angles between the two bodies.
	void calculateAngleInfo();

public:
	GodotGeneric6DOFJoint3D(GodotBody3D *p_body_a, GodotBody3D *p_body_b, const Transform3D &p_frame_in_a, const Transform3D &p_frame_in_b, bool p_use_linear_reference_frame_a);

	virtual PS3DE::JointType get_type() const override { return PS3DE::JOINT_TYPE_6DOF; }

	virtual bool setup(real_t p_step) override;
	virtual void solve(real_t p_step) override;

	// Calcs the global transform for the joint offset for body A an B, and also calcs the angle differences between the bodies.
	void calculateTransforms();

	// Gets the global transform of the offset for body A.
	const Transform3D &getCalculatedTransformA() const {
		return calculated_transform_a;
	}

	// Gets the global transform of the offset for body B.
	const Transform3D &getCalculatedTransformB() const {
		return calculated_transform_b;
	}

	const Transform3D &getFrameOffsetA() const {
		return frame_in_a;
	}

	const Transform3D &getFrameOffsetB() const {
		return frame_in_b;
	}

	Transform3D &getFrameOffsetA() {
		return frame_in_a;
	}

	Transform3D &getFrameOffsetB() {
		return frame_in_b;
	}

	// Performs Jacobian calculation, and also calculates angle differences and axis.
	void updateRHS(real_t p_time_step);

	// Get the rotation axis in global coordinates.
	Vector3 getAxis(int p_axis_index) const;

	// Get the relative Euler angle.
	real_t getAngle(int p_axis_index) const;

	// Calculates angular correction and returns true if limit needs to be corrected.
	bool testAngularLimitMotor(int p_axis_index);

	void setLinearLowerLimit(const Vector3 &p_linear_lower) {
		linear_limits.lower_limit = p_linear_lower;
	}

	void setLinearUpperLimit(const Vector3 &p_linear_upper) {
		linear_limits.upper_limit = p_linear_upper;
	}

	void setAngularLowerLimit(const Vector3 &p_angular_lower) {
		angular_limits[0].lower_limit = p_angular_lower.x;
		angular_limits[1].lower_limit = p_angular_lower.y;
		angular_limits[2].lower_limit = p_angular_lower.z;
	}

	void setAngularUpperLimit(const Vector3 &p_angular_upper) {
		angular_limits[0].upper_limit = p_angular_upper.x;
		angular_limits[1].upper_limit = p_angular_upper.y;
		angular_limits[2].upper_limit = p_angular_upper.z;
	}

	// Retrieves the angular limit information.
	GodotG6DOFRotationalLimitMotor3D *getRotationalLimitMotor(int p_index) {
		return &angular_limits[p_index];
	}

	// Retrieves the limit information.
	GodotG6DOFTranslationalLimitMotor3D *getTranslationalLimitMotor() {
		return &linear_limits;
	}

	// First 3 are linear, next 3 are angular.
	void setLimit(int p_axis, real_t p_lo, real_t p_hi) {
		if (p_axis < 3) {
			linear_limits.lower_limit[p_axis] = p_lo;
			linear_limits.upper_limit[p_axis] = p_hi;
		} else {
			angular_limits[p_axis - 3].lower_limit = p_lo;
			angular_limits[p_axis - 3].upper_limit = p_hi;
		}
	}

	//! Test limit
	/*!
	 * - free means upper < lower,
	 * - locked means upper == lower
	 * - limited means upper > lower
	 * - limitIndex: first 3 are linear, next 3 are angular
	 */
	bool isLimited(int p_limit_index) {
		if (p_limit_index < 3) {
			return linear_limits.isLimited(p_limit_index);
		}
		return angular_limits[p_limit_index - 3].isLimited();
	}

	const GodotBody3D *getRigidBodyA() const {
		return A;
	}
	const GodotBody3D *getRigidBodyB() const {
		return B;
	}

	virtual void calcAnchorPos(); // overridable

	void set_param(Vector3::Axis p_axis, PS3DE::G6DOFJointAxisParam p_param, real_t p_value);
	real_t get_param(Vector3::Axis p_axis, PS3DE::G6DOFJointAxisParam p_param) const;

	void set_flag(Vector3::Axis p_axis, PS3DE::G6DOFJointAxisFlag p_flag, bool p_value);
	bool get_flag(Vector3::Axis p_axis, PS3DE::G6DOFJointAxisFlag p_flag) const;
};
