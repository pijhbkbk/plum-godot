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
			const Basis &world2A,
			const Basis &world2B,
			const Vector3 &rel_pos1, const Vector3 &rel_pos2,
			const Vector3 &jointAxis,
			const Vector3 &inertiaInvA,
			const real_t massInvA,
			const Vector3 &inertiaInvB,
			const real_t massInvB) :
			linear_joint_axis(jointAxis) {
		angular_jacobian_a = world2A.xform(rel_pos1.cross(linear_joint_axis));
		angular_jacobian_b = world2B.xform(rel_pos2.cross(-linear_joint_axis));
		inverse_inertia_jacobian_a = inertiaInvA * angular_jacobian_a;
		inverse_inertia_jacobian_b = inertiaInvB * angular_jacobian_b;
		m_Adiag = massInvA + inverse_inertia_jacobian_a.dot(angular_jacobian_a) + massInvB + inverse_inertia_jacobian_b.dot(angular_jacobian_b);

		ERR_FAIL_COND(m_Adiag <= real_t(0.0));
	}

	//angular constraint between two different rigidbodies
	GodotJacobianEntry3D(const Vector3 &jointAxis,
			const Basis &world2A,
			const Basis &world2B,
			const Vector3 &inertiaInvA,
			const Vector3 &inertiaInvB) :
			linear_joint_axis(Vector3(real_t(0.), real_t(0.), real_t(0.))) {
		angular_jacobian_a = world2A.xform(jointAxis);
		angular_jacobian_b = world2B.xform(-jointAxis);
		inverse_inertia_jacobian_a = inertiaInvA * angular_jacobian_a;
		inverse_inertia_jacobian_b = inertiaInvB * angular_jacobian_b;
		m_Adiag = inverse_inertia_jacobian_a.dot(angular_jacobian_a) + inverse_inertia_jacobian_b.dot(angular_jacobian_b);

		ERR_FAIL_COND(m_Adiag <= real_t(0.0));
	}

	//angular constraint between two different rigidbodies
	GodotJacobianEntry3D(const Vector3 &axisInA,
			const Vector3 &axisInB,
			const Vector3 &inertiaInvA,
			const Vector3 &inertiaInvB) :
			linear_joint_axis(Vector3(real_t(0.), real_t(0.), real_t(0.))),
			angular_jacobian_a(axisInA),
			angular_jacobian_b(-axisInB) {
		inverse_inertia_jacobian_a = inertiaInvA * angular_jacobian_a;
		inverse_inertia_jacobian_b = inertiaInvB * angular_jacobian_b;
		m_Adiag = inverse_inertia_jacobian_a.dot(angular_jacobian_a) + inverse_inertia_jacobian_b.dot(angular_jacobian_b);

		ERR_FAIL_COND(m_Adiag <= real_t(0.0));
	}

	//constraint on one rigidbody
	GodotJacobianEntry3D(
			const Basis &world2A,
			const Vector3 &rel_pos1, const Vector3 &rel_pos2,
			const Vector3 &jointAxis,
			const Vector3 &inertiaInvA,
			const real_t massInvA) :
			linear_joint_axis(jointAxis) {
		angular_jacobian_a = world2A.xform(rel_pos1.cross(jointAxis));
		angular_jacobian_b = world2A.xform(rel_pos2.cross(-jointAxis));
		inverse_inertia_jacobian_a = inertiaInvA * angular_jacobian_a;
		inverse_inertia_jacobian_b = Vector3(real_t(0.), real_t(0.), real_t(0.));
		m_Adiag = massInvA + inverse_inertia_jacobian_a.dot(angular_jacobian_a);

		ERR_FAIL_COND(m_Adiag <= real_t(0.0));
	}

	real_t getDiagonal() const { return m_Adiag; }

	// for two constraints on the same rigidbody (for example vehicle friction)
	real_t getNonDiagonal(const GodotJacobianEntry3D &jacB, const real_t massInvA) const {
		const GodotJacobianEntry3D &jacA = *this;
		real_t lin = massInvA * jacA.linear_joint_axis.dot(jacB.linear_joint_axis);
		real_t ang = jacA.inverse_inertia_jacobian_a.dot(jacB.angular_jacobian_a);
		return lin + ang;
	}

	// for two constraints on sharing two same rigidbodies (for example two contact points between two rigidbodies)
	real_t getNonDiagonal(const GodotJacobianEntry3D &jacB, const real_t massInvA, const real_t massInvB) const {
		const GodotJacobianEntry3D &jacA = *this;
		Vector3 lin = jacA.linear_joint_axis * jacB.linear_joint_axis;
		Vector3 ang0 = jacA.inverse_inertia_jacobian_a * jacB.angular_jacobian_a;
		Vector3 ang1 = jacA.inverse_inertia_jacobian_b * jacB.angular_jacobian_b;
		Vector3 lin0 = massInvA * lin;
		Vector3 lin1 = massInvB * lin;
		Vector3 sum = ang0 + ang1 + lin0 + lin1;
		return sum[0] + sum[1] + sum[2];
	}

	real_t getRelativeVelocity(const Vector3 &linvelA, const Vector3 &angvelA, const Vector3 &linvelB, const Vector3 &angvelB) {
		Vector3 linrel = linvelA - linvelB;
		Vector3 angvela = angvelA * angular_jacobian_a;
		Vector3 angvelb = angvelB * angular_jacobian_b;
		linrel *= linear_joint_axis;
		angvela += angvelb;
		angvela += linrel;
		real_t rel_vel2 = angvela[0] + angvela[1] + angvela[2];
		return rel_vel2 + CMP_EPSILON;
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
