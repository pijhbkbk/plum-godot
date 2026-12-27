/**************************************************************************/
/*  godot_jacobian_entry_3d.h                                             */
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

#include "core/math/basis.h"
#include "core/math/vector3.h"

class GodotJacobianEntry3D {
public:
	GodotJacobianEntry3D() {}
	//constraint between two different rigidbodies
	GodotJacobianEntry3D(
			const Basis &p_world_to_a,
			const Basis &p_world_to_b,
			const Vector3 &p_relative_position_a, const Vector3 &p_relative_position_b,
			const Vector3 &p_joint_axis,
			const Vector3 &p_inverse_inertia_a,
			const real_t p_inverse_mass_a,
			const Vector3 &p_inverse_inertia_b,
			const real_t p_inverse_mass_b) :
			linear_joint_axis(p_joint_axis) {
		angular_jacobian_a = p_world_to_a.xform(p_relative_position_a.cross(linear_joint_axis));
		angular_jacobian_b = p_world_to_b.xform(p_relative_position_b.cross(-linear_joint_axis));
		inverse_inertia_jacobian_a = p_inverse_inertia_a * angular_jacobian_a;
		inverse_inertia_jacobian_b = p_inverse_inertia_b * angular_jacobian_b;
		m_Adiag = p_inverse_mass_a + inverse_inertia_jacobian_a.dot(angular_jacobian_a) + p_inverse_mass_b + inverse_inertia_jacobian_b.dot(angular_jacobian_b);

		ERR_FAIL_COND(m_Adiag <= real_t(0.0));
	}

	//angular constraint between two different rigidbodies
	GodotJacobianEntry3D(const Vector3 &p_joint_axis,
			const Basis &p_world_to_a,
			const Basis &p_world_to_b,
			const Vector3 &p_inverse_inertia_a,
			const Vector3 &p_inverse_inertia_b) :
			linear_joint_axis(Vector3(real_t(0.), real_t(0.), real_t(0.))) {
		angular_jacobian_a = p_world_to_a.xform(p_joint_axis);
		angular_jacobian_b = p_world_to_b.xform(-p_joint_axis);
		inverse_inertia_jacobian_a = p_inverse_inertia_a * angular_jacobian_a;
		inverse_inertia_jacobian_b = p_inverse_inertia_b * angular_jacobian_b;
		m_Adiag = inverse_inertia_jacobian_a.dot(angular_jacobian_a) + inverse_inertia_jacobian_b.dot(angular_jacobian_b);

		ERR_FAIL_COND(m_Adiag <= real_t(0.0));
	}

	//angular constraint between two different rigidbodies
	GodotJacobianEntry3D(const Vector3 &p_axis_in_a,
			const Vector3 &p_axis_in_b,
			const Vector3 &p_inverse_inertia_a,
			const Vector3 &p_inverse_inertia_b) :
			linear_joint_axis(Vector3(real_t(0.), real_t(0.), real_t(0.))),
			angular_jacobian_a(p_axis_in_a),
			angular_jacobian_b(-p_axis_in_b) {
		inverse_inertia_jacobian_a = p_inverse_inertia_a * angular_jacobian_a;
		inverse_inertia_jacobian_b = p_inverse_inertia_b * angular_jacobian_b;
		m_Adiag = inverse_inertia_jacobian_a.dot(angular_jacobian_a) + inverse_inertia_jacobian_b.dot(angular_jacobian_b);

		ERR_FAIL_COND(m_Adiag <= real_t(0.0));
	}

	//constraint on one rigidbody
	GodotJacobianEntry3D(
			const Basis &p_world_to_a,
			const Vector3 &p_relative_position_a, const Vector3 &p_relative_position_b,
			const Vector3 &p_joint_axis,
			const Vector3 &p_inverse_inertia_a,
			const real_t p_inverse_mass_a) :
			linear_joint_axis(p_joint_axis) {
		angular_jacobian_a = p_world_to_a.xform(p_relative_position_a.cross(p_joint_axis));
		angular_jacobian_b = p_world_to_a.xform(p_relative_position_b.cross(-p_joint_axis));
		inverse_inertia_jacobian_a = p_inverse_inertia_a * angular_jacobian_a;
		inverse_inertia_jacobian_b = Vector3(real_t(0.), real_t(0.), real_t(0.));
		m_Adiag = p_inverse_mass_a + inverse_inertia_jacobian_a.dot(angular_jacobian_a);

		ERR_FAIL_COND(m_Adiag <= real_t(0.0));
	}

	real_t getDiagonal() const { return m_Adiag; }

	// for two constraints on the same rigidbody (for example vehicle friction)
	real_t getNonDiagonal(const GodotJacobianEntry3D &p_jacobian_b, const real_t p_inverse_mass_a) const {
		const GodotJacobianEntry3D &jacobian_a = *this;
		real_t lin = p_inverse_mass_a * jacobian_a.linear_joint_axis.dot(p_jacobian_b.linear_joint_axis);
		real_t ang = jacobian_a.inverse_inertia_jacobian_a.dot(p_jacobian_b.angular_jacobian_a);
		return lin + ang;
	}

	// for two constraints on sharing two same rigidbodies (for example two contact points between two rigidbodies)
	real_t getNonDiagonal(const GodotJacobianEntry3D &p_jacobian_b, const real_t p_inverse_mass_a, const real_t p_inverse_mass_b) const {
		const GodotJacobianEntry3D &jacobian_a = *this;
		Vector3 lin = jacobian_a.linear_joint_axis * p_jacobian_b.linear_joint_axis;
		Vector3 ang0 = jacobian_a.inverse_inertia_jacobian_a * p_jacobian_b.angular_jacobian_a;
		Vector3 ang1 = jacobian_a.inverse_inertia_jacobian_b * p_jacobian_b.angular_jacobian_b;
		Vector3 lin0 = p_inverse_mass_a * lin;
		Vector3 lin1 = p_inverse_mass_b * lin;
		Vector3 sum = ang0 + ang1 + lin0 + lin1;
		return sum[0] + sum[1] + sum[2];
	}

	real_t getRelativeVelocity(const Vector3 &p_linear_velocity_a, const Vector3 &p_angular_velocity_a, const Vector3 &p_linear_velocity_b, const Vector3 &p_angular_velocity_b) {
		Vector3 relative_linear_velocity = p_linear_velocity_a - p_linear_velocity_b;
		Vector3 angular_contribution_a = p_angular_velocity_a * angular_jacobian_a;
		Vector3 angular_contribution_b = p_angular_velocity_b * angular_jacobian_b;
		relative_linear_velocity *= linear_joint_axis;
		angular_contribution_a += angular_contribution_b;
		angular_contribution_a += relative_linear_velocity;
		real_t projected_velocity = angular_contribution_a[0] + angular_contribution_a[1] + angular_contribution_a[2];
		return projected_velocity + CMP_EPSILON;
	}
	//private:

	Vector3 linear_joint_axis;
	Vector3 angular_jacobian_a;
	Vector3 angular_jacobian_b;
	Vector3 inverse_inertia_jacobian_a;
	Vector3 inverse_inertia_jacobian_b;
	//Optimization: can be stored in the w/last component of one of the vectors
	real_t m_Adiag = 1.0;
};
