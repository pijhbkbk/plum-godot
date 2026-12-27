/**************************************************************************/
/*  godot_slider_joint_3d.h                                               */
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

#define SLIDER_CONSTRAINT_DEF_SOFTNESS (real_t(1.0))
#define SLIDER_CONSTRAINT_DEF_DAMPING (real_t(1.0))
#define SLIDER_CONSTRAINT_DEF_RESTITUTION (real_t(0.7))

//-----------------------------------------------------------------------------

class GodotSliderJoint3D : public GodotJoint3D {
protected:
	union {
		struct {
			GodotBody3D *A;
			GodotBody3D *B;
		};

		GodotBody3D *_arr[2] = { nullptr, nullptr };
	};

	Transform3D frame_in_a;
	Transform3D frame_in_b;

	// linear limits
	real_t lower_linear_limit = 1.0;
	real_t upper_linear_limit = -1.0;
	// angular limits
	real_t lower_angular_limit = 0.0;
	real_t upper_angular_limit = 0.0;
	// softness, restitution and damping for different cases
	// DirLin - moving inside linear limits
	// LimLin - hitting linear limit
	// DirAng - moving inside angular limits
	// LimAng - hitting angular limit
	// OrthoLin, OrthoAng - against constraint axis
	real_t linear_direction_softness = SLIDER_CONSTRAINT_DEF_SOFTNESS;
	real_t linear_direction_restitution = SLIDER_CONSTRAINT_DEF_RESTITUTION;
	real_t linear_direction_damping = 0.0;
	real_t angular_direction_softness = SLIDER_CONSTRAINT_DEF_SOFTNESS;
	real_t angular_direction_restitution = SLIDER_CONSTRAINT_DEF_RESTITUTION;
	real_t angular_direction_damping = 0.0;
	real_t linear_limit_softness = SLIDER_CONSTRAINT_DEF_SOFTNESS;
	real_t linear_limit_restitution = SLIDER_CONSTRAINT_DEF_RESTITUTION;
	real_t linear_limit_damping = SLIDER_CONSTRAINT_DEF_DAMPING;
	real_t angular_limit_softness = SLIDER_CONSTRAINT_DEF_SOFTNESS;
	real_t angular_limit_restitution = SLIDER_CONSTRAINT_DEF_RESTITUTION;
	real_t angular_limit_damping = SLIDER_CONSTRAINT_DEF_DAMPING;
	real_t linear_orthogonal_softness = SLIDER_CONSTRAINT_DEF_SOFTNESS;
	real_t linear_orthogonal_restitution = SLIDER_CONSTRAINT_DEF_RESTITUTION;
	real_t linear_orthogonal_damping = SLIDER_CONSTRAINT_DEF_DAMPING;
	real_t angular_orthogonal_softness = SLIDER_CONSTRAINT_DEF_SOFTNESS;
	real_t angular_orthogonal_restitution = SLIDER_CONSTRAINT_DEF_RESTITUTION;
	real_t angular_orthogonal_damping = SLIDER_CONSTRAINT_DEF_DAMPING;

	// for interlal use
	bool solve_linear_limit = false;
	bool solve_angular_limit = false;

	GodotJacobianEntry3D linear_jacobians[3] = {};
	real_t inverse_linear_jacobian_diagonals[3] = {};

	GodotJacobianEntry3D angular_jacobians[3] = {};

	real_t time_step = 0.0;
	Transform3D calculated_transform_a;
	Transform3D calculated_transform_b;

	Vector3 slider_axis_world;
	Vector3 pivot_a_world;
	Vector3 pivot_b_world;
	Vector3 projected_pivot_world;
	Vector3 pivot_delta_world;
	Vector3 axis_depth;
	Vector3 offset_from_body_a;
	Vector3 offset_from_body_b;

	real_t linear_position = 0.0;

	real_t angular_limit_depth = 0.0;
	real_t angular_impulse_factor = 0.0;

	bool linear_motor_enabled = false;
	real_t target_linear_motor_velocity = 0.0;
	real_t max_linear_motor_force = 0.0;
	real_t accumulated_linear_motor_impulse = 0.0;

	bool angular_motor_enabled = false;
	real_t target_angular_motor_velocity = 0.0;
	real_t max_angular_motor_force = 0.0;
	real_t accumulated_angular_motor_impulse = 0.0;

public:
	// constructors
	GodotSliderJoint3D(GodotBody3D *p_body_a, GodotBody3D *p_body_b, const Transform3D &p_frame_in_a, const Transform3D &p_frame_in_b);
	//SliderJointSW();
	// overrides

	// access
	const GodotBody3D *getRigidBodyA() const { return A; }
	const GodotBody3D *getRigidBodyB() const { return B; }
	const Transform3D &getCalculatedTransformA() const { return calculated_transform_a; }
	const Transform3D &getCalculatedTransformB() const { return calculated_transform_b; }
	const Transform3D &getFrameOffsetA() const { return frame_in_a; }
	const Transform3D &getFrameOffsetB() const { return frame_in_b; }
	Transform3D &getFrameOffsetA() { return frame_in_a; }
	Transform3D &getFrameOffsetB() { return frame_in_b; }
	real_t getLowerLinLimit() { return lower_linear_limit; }
	void setLowerLinLimit(real_t p_lower_limit) { lower_linear_limit = p_lower_limit; }
	real_t getUpperLinLimit() { return upper_linear_limit; }
	void setUpperLinLimit(real_t p_upper_limit) { upper_linear_limit = p_upper_limit; }
	real_t getLowerAngLimit() { return lower_angular_limit; }
	void setLowerAngLimit(real_t p_lower_limit) { lower_angular_limit = p_lower_limit; }
	real_t getUpperAngLimit() { return upper_angular_limit; }
	void setUpperAngLimit(real_t p_upper_limit) { upper_angular_limit = p_upper_limit; }

	real_t getSoftnessDirLin() { return linear_direction_softness; }
	real_t getRestitutionDirLin() { return linear_direction_restitution; }
	real_t getDampingDirLin() { return linear_direction_damping; }
	real_t getSoftnessDirAng() { return angular_direction_softness; }
	real_t getRestitutionDirAng() { return angular_direction_restitution; }
	real_t getDampingDirAng() { return angular_direction_damping; }
	real_t getSoftnessLimLin() { return linear_limit_softness; }
	real_t getRestitutionLimLin() { return linear_limit_restitution; }
	real_t getDampingLimLin() { return linear_limit_damping; }
	real_t getSoftnessLimAng() { return angular_limit_softness; }
	real_t getRestitutionLimAng() { return angular_limit_restitution; }
	real_t getDampingLimAng() { return angular_limit_damping; }
	real_t getSoftnessOrthoLin() { return linear_orthogonal_softness; }
	real_t getRestitutionOrthoLin() { return linear_orthogonal_restitution; }
	real_t getDampingOrthoLin() { return linear_orthogonal_damping; }
	real_t getSoftnessOrthoAng() { return angular_orthogonal_softness; }
	real_t getRestitutionOrthoAng() { return angular_orthogonal_restitution; }
	real_t getDampingOrthoAng() { return angular_orthogonal_damping; }
	void setSoftnessDirLin(real_t p_softness_dir_lin) { linear_direction_softness = p_softness_dir_lin; }
	void setRestitutionDirLin(real_t p_restitution_dir_lin) { linear_direction_restitution = p_restitution_dir_lin; }
	void setDampingDirLin(real_t p_damping_dir_lin) { linear_direction_damping = p_damping_dir_lin; }
	void setSoftnessDirAng(real_t p_softness_dir_ang) { angular_direction_softness = p_softness_dir_ang; }
	void setRestitutionDirAng(real_t p_restitution_dir_ang) { angular_direction_restitution = p_restitution_dir_ang; }
	void setDampingDirAng(real_t p_damping_dir_ang) { angular_direction_damping = p_damping_dir_ang; }
	void setSoftnessLimLin(real_t p_softness_lim_lin) { linear_limit_softness = p_softness_lim_lin; }
	void setRestitutionLimLin(real_t p_restitution_lim_lin) { linear_limit_restitution = p_restitution_lim_lin; }
	void setDampingLimLin(real_t p_damping_lim_lin) { linear_limit_damping = p_damping_lim_lin; }
	void setSoftnessLimAng(real_t p_softness_lim_ang) { angular_limit_softness = p_softness_lim_ang; }
	void setRestitutionLimAng(real_t p_restitution_lim_ang) { angular_limit_restitution = p_restitution_lim_ang; }
	void setDampingLimAng(real_t p_damping_lim_ang) { angular_limit_damping = p_damping_lim_ang; }
	void setSoftnessOrthoLin(real_t p_softness_ortho_lin) { linear_orthogonal_softness = p_softness_ortho_lin; }
	void setRestitutionOrthoLin(real_t p_restitution_ortho_lin) { linear_orthogonal_restitution = p_restitution_ortho_lin; }
	void setDampingOrthoLin(real_t p_damping_ortho_lin) { linear_orthogonal_damping = p_damping_ortho_lin; }
	void setSoftnessOrthoAng(real_t p_softness_ortho_ang) { angular_orthogonal_softness = p_softness_ortho_ang; }
	void setRestitutionOrthoAng(real_t p_restitution_ortho_ang) { angular_orthogonal_restitution = p_restitution_ortho_ang; }
	void setDampingOrthoAng(real_t p_damping_ortho_ang) { angular_orthogonal_damping = p_damping_ortho_ang; }
	void setPoweredLinMotor(bool p_enabled) { linear_motor_enabled = p_enabled; }
	bool getPoweredLinMotor() { return linear_motor_enabled; }
	void setTargetLinMotorVelocity(real_t p_target_lin_motor_velocity) { target_linear_motor_velocity = p_target_lin_motor_velocity; }
	real_t getTargetLinMotorVelocity() { return target_linear_motor_velocity; }
	void setMaxLinMotorForce(real_t p_max_lin_motor_force) { max_linear_motor_force = p_max_lin_motor_force; }
	real_t getMaxLinMotorForce() { return max_linear_motor_force; }
	void setPoweredAngMotor(bool p_enabled) { angular_motor_enabled = p_enabled; }
	bool getPoweredAngMotor() { return angular_motor_enabled; }
	void setTargetAngMotorVelocity(real_t p_target_ang_motor_velocity) { target_angular_motor_velocity = p_target_ang_motor_velocity; }
	real_t getTargetAngMotorVelocity() { return target_angular_motor_velocity; }
	void setMaxAngMotorForce(real_t p_max_ang_motor_force) { max_angular_motor_force = p_max_ang_motor_force; }
	real_t getMaxAngMotorForce() { return max_angular_motor_force; }
	real_t getLinearPos() { return linear_position; }

	// access for ODE solver
	bool getSolveLinLimit() { return solve_linear_limit; }
	real_t getLinDepth() { return axis_depth[0]; }
	bool getSolveAngLimit() { return solve_angular_limit; }
	real_t getAngDepth() { return angular_limit_depth; }
	// shared code used by ODE solver
	void calculateTransforms();
	void testLinLimits();
	void testAngLimits();
	// access for PE Solver
	Vector3 getAncorInA();
	Vector3 getAncorInB();

	void set_param(PS3DE::SliderJointParam p_param, real_t p_value);
	real_t get_param(PS3DE::SliderJointParam p_param) const;

	virtual bool setup(real_t p_step) override;
	virtual void solve(real_t p_step) override;

	virtual PS3DE::JointType get_type() const override { return PS3DE::JOINT_TYPE_SLIDER; }
};
