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

	Transform3D m_frameInA;
	Transform3D m_frameInB;

	// linear limits
	real_t m_lowerLinLimit = 1.0;
	real_t m_upperLinLimit = -1.0;
	// angular limits
	real_t m_lowerAngLimit = 0.0;
	real_t m_upperAngLimit = 0.0;
	// softness, restitution and damping for different cases
	// DirLin - moving inside linear limits
	// LimLin - hitting linear limit
	// DirAng - moving inside angular limits
	// LimAng - hitting angular limit
	// OrthoLin, OrthoAng - against constraint axis
	real_t m_softnessDirLin = SLIDER_CONSTRAINT_DEF_SOFTNESS;
	real_t m_restitutionDirLin = SLIDER_CONSTRAINT_DEF_RESTITUTION;
	real_t m_dampingDirLin = 0.0;
	real_t m_softnessDirAng = SLIDER_CONSTRAINT_DEF_SOFTNESS;
	real_t m_restitutionDirAng = SLIDER_CONSTRAINT_DEF_RESTITUTION;
	real_t m_dampingDirAng = 0.0;
	real_t m_softnessLimLin = SLIDER_CONSTRAINT_DEF_SOFTNESS;
	real_t m_restitutionLimLin = SLIDER_CONSTRAINT_DEF_RESTITUTION;
	real_t m_dampingLimLin = SLIDER_CONSTRAINT_DEF_DAMPING;
	real_t m_softnessLimAng = SLIDER_CONSTRAINT_DEF_SOFTNESS;
	real_t m_restitutionLimAng = SLIDER_CONSTRAINT_DEF_RESTITUTION;
	real_t m_dampingLimAng = SLIDER_CONSTRAINT_DEF_DAMPING;
	real_t m_softnessOrthoLin = SLIDER_CONSTRAINT_DEF_SOFTNESS;
	real_t m_restitutionOrthoLin = SLIDER_CONSTRAINT_DEF_RESTITUTION;
	real_t m_dampingOrthoLin = SLIDER_CONSTRAINT_DEF_DAMPING;
	real_t m_softnessOrthoAng = SLIDER_CONSTRAINT_DEF_SOFTNESS;
	real_t m_restitutionOrthoAng = SLIDER_CONSTRAINT_DEF_RESTITUTION;
	real_t m_dampingOrthoAng = SLIDER_CONSTRAINT_DEF_DAMPING;

	// for interlal use
	bool m_solveLinLim = false;
	bool m_solveAngLim = false;

	GodotJacobianEntry3D m_jacLin[3] = {};
	real_t m_jacLinDiagABInv[3] = {};

	GodotJacobianEntry3D m_jacAng[3] = {};

	real_t m_timeStep = 0.0;
	Transform3D m_calculatedTransformA;
	Transform3D m_calculatedTransformB;

	Vector3 m_sliderAxis;
	Vector3 m_realPivotAInW;
	Vector3 m_realPivotBInW;
	Vector3 m_projPivotInW;
	Vector3 m_delta;
	Vector3 m_depth;
	Vector3 m_relPosA;
	Vector3 m_relPosB;

	real_t m_linPos = 0.0;

	real_t m_angDepth = 0.0;
	real_t m_kAngle = 0.0;

	bool m_poweredLinMotor = false;
	real_t m_targetLinMotorVelocity = 0.0;
	real_t m_maxLinMotorForce = 0.0;
	real_t m_accumulatedLinMotorImpulse = 0.0;

	bool m_poweredAngMotor = false;
	real_t m_targetAngMotorVelocity = 0.0;
	real_t m_maxAngMotorForce = 0.0;
	real_t m_accumulatedAngMotorImpulse = 0.0;

public:
	// constructors
	GodotSliderJoint3D(GodotBody3D *p_body_a, GodotBody3D *p_body_b, const Transform3D &p_frame_in_a, const Transform3D &p_frame_in_b);
	//SliderJointSW();
	// overrides

	// access
	const GodotBody3D *getRigidBodyA() const { return A; }
	const GodotBody3D *getRigidBodyB() const { return B; }
	const Transform3D &getCalculatedTransformA() const { return m_calculatedTransformA; }
	const Transform3D &getCalculatedTransformB() const { return m_calculatedTransformB; }
	const Transform3D &getFrameOffsetA() const { return m_frameInA; }
	const Transform3D &getFrameOffsetB() const { return m_frameInB; }
	Transform3D &getFrameOffsetA() { return m_frameInA; }
	Transform3D &getFrameOffsetB() { return m_frameInB; }
	real_t getLowerLinLimit() { return m_lowerLinLimit; }
	void setLowerLinLimit(real_t p_lower_limit) { m_lowerLinLimit = p_lower_limit; }
	real_t getUpperLinLimit() { return m_upperLinLimit; }
	void setUpperLinLimit(real_t p_upper_limit) { m_upperLinLimit = p_upper_limit; }
	real_t getLowerAngLimit() { return m_lowerAngLimit; }
	void setLowerAngLimit(real_t p_lower_limit) { m_lowerAngLimit = p_lower_limit; }
	real_t getUpperAngLimit() { return m_upperAngLimit; }
	void setUpperAngLimit(real_t p_upper_limit) { m_upperAngLimit = p_upper_limit; }

	real_t getSoftnessDirLin() { return m_softnessDirLin; }
	real_t getRestitutionDirLin() { return m_restitutionDirLin; }
	real_t getDampingDirLin() { return m_dampingDirLin; }
	real_t getSoftnessDirAng() { return m_softnessDirAng; }
	real_t getRestitutionDirAng() { return m_restitutionDirAng; }
	real_t getDampingDirAng() { return m_dampingDirAng; }
	real_t getSoftnessLimLin() { return m_softnessLimLin; }
	real_t getRestitutionLimLin() { return m_restitutionLimLin; }
	real_t getDampingLimLin() { return m_dampingLimLin; }
	real_t getSoftnessLimAng() { return m_softnessLimAng; }
	real_t getRestitutionLimAng() { return m_restitutionLimAng; }
	real_t getDampingLimAng() { return m_dampingLimAng; }
	real_t getSoftnessOrthoLin() { return m_softnessOrthoLin; }
	real_t getRestitutionOrthoLin() { return m_restitutionOrthoLin; }
	real_t getDampingOrthoLin() { return m_dampingOrthoLin; }
	real_t getSoftnessOrthoAng() { return m_softnessOrthoAng; }
	real_t getRestitutionOrthoAng() { return m_restitutionOrthoAng; }
	real_t getDampingOrthoAng() { return m_dampingOrthoAng; }
	void setSoftnessDirLin(real_t p_softness_dir_lin) { m_softnessDirLin = p_softness_dir_lin; }
	void setRestitutionDirLin(real_t p_restitution_dir_lin) { m_restitutionDirLin = p_restitution_dir_lin; }
	void setDampingDirLin(real_t p_damping_dir_lin) { m_dampingDirLin = p_damping_dir_lin; }
	void setSoftnessDirAng(real_t p_softness_dir_ang) { m_softnessDirAng = p_softness_dir_ang; }
	void setRestitutionDirAng(real_t p_restitution_dir_ang) { m_restitutionDirAng = p_restitution_dir_ang; }
	void setDampingDirAng(real_t p_damping_dir_ang) { m_dampingDirAng = p_damping_dir_ang; }
	void setSoftnessLimLin(real_t p_softness_lim_lin) { m_softnessLimLin = p_softness_lim_lin; }
	void setRestitutionLimLin(real_t p_restitution_lim_lin) { m_restitutionLimLin = p_restitution_lim_lin; }
	void setDampingLimLin(real_t p_damping_lim_lin) { m_dampingLimLin = p_damping_lim_lin; }
	void setSoftnessLimAng(real_t p_softness_lim_ang) { m_softnessLimAng = p_softness_lim_ang; }
	void setRestitutionLimAng(real_t p_restitution_lim_ang) { m_restitutionLimAng = p_restitution_lim_ang; }
	void setDampingLimAng(real_t p_damping_lim_ang) { m_dampingLimAng = p_damping_lim_ang; }
	void setSoftnessOrthoLin(real_t p_softness_ortho_lin) { m_softnessOrthoLin = p_softness_ortho_lin; }
	void setRestitutionOrthoLin(real_t p_restitution_ortho_lin) { m_restitutionOrthoLin = p_restitution_ortho_lin; }
	void setDampingOrthoLin(real_t p_damping_ortho_lin) { m_dampingOrthoLin = p_damping_ortho_lin; }
	void setSoftnessOrthoAng(real_t p_softness_ortho_ang) { m_softnessOrthoAng = p_softness_ortho_ang; }
	void setRestitutionOrthoAng(real_t p_restitution_ortho_ang) { m_restitutionOrthoAng = p_restitution_ortho_ang; }
	void setDampingOrthoAng(real_t p_damping_ortho_ang) { m_dampingOrthoAng = p_damping_ortho_ang; }
	void setPoweredLinMotor(bool p_on_off) { m_poweredLinMotor = p_on_off; }
	bool getPoweredLinMotor() { return m_poweredLinMotor; }
	void setTargetLinMotorVelocity(real_t p_target_lin_motor_velocity) { m_targetLinMotorVelocity = p_target_lin_motor_velocity; }
	real_t getTargetLinMotorVelocity() { return m_targetLinMotorVelocity; }
	void setMaxLinMotorForce(real_t p_max_lin_motor_force) { m_maxLinMotorForce = p_max_lin_motor_force; }
	real_t getMaxLinMotorForce() { return m_maxLinMotorForce; }
	void setPoweredAngMotor(bool p_on_off) { m_poweredAngMotor = p_on_off; }
	bool getPoweredAngMotor() { return m_poweredAngMotor; }
	void setTargetAngMotorVelocity(real_t p_target_ang_motor_velocity) { m_targetAngMotorVelocity = p_target_ang_motor_velocity; }
	real_t getTargetAngMotorVelocity() { return m_targetAngMotorVelocity; }
	void setMaxAngMotorForce(real_t p_max_ang_motor_force) { m_maxAngMotorForce = p_max_ang_motor_force; }
	real_t getMaxAngMotorForce() { return m_maxAngMotorForce; }
	real_t getLinearPos() { return m_linPos; }

	// access for ODE solver
	bool getSolveLinLimit() { return m_solveLinLim; }
	real_t getLinDepth() { return m_depth[0]; }
	bool getSolveAngLimit() { return m_solveAngLim; }
	real_t getAngDepth() { return m_angDepth; }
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
