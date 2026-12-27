/**************************************************************************/
/*  vehicle_body_3d.h                                                     */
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

#include "scene/3d/physics/physics_body_3d.h"
#include "scene/3d/physics/rigid_body_3d.h"

class VehicleBody3D;

class VehicleWheel3D : public Node3D {
	GDCLASS(VehicleWheel3D, Node3D);

	friend class VehicleBody3D;

	struct WheelXform {
		Vector3 up;
		Vector3 right;
		Vector3 origin;
		real_t steering = 0;
	};

	class FTIData {
		real_t curr_rotation = 0;
		real_t curr_rotation_delta = 0;

	public:
		WheelXform curr;
		WheelXform prev;

		// If a wheel is added on a frame, the xform will not be set until it has been physics updated at least once.
		bool unset = true;
		bool reset_queued = false;

		void rotate(real_t p_delta) {
			curr_rotation += p_delta;
			curr_rotation_delta = p_delta;

			// Wrap rotation to prevent float error.
			double wrapped = Math::fmod(curr_rotation + Math::PI, Math::TAU);
			if (wrapped < 0) {
				wrapped += Math::TAU;
			}
			curr_rotation = wrapped - Math::PI;
		}

		void pump() {
			prev = curr;
			curr_rotation_delta = 0;
		}
		void update_world_xform(Transform3D &r_xform, real_t p_interpolation_fraction);
	} fti_data;

	Transform3D wheel_transform_world;
	Transform3D local_xform;
	bool engine_traction = false;
	bool steers = false;

	Vector3 connection_point_in_chassis; //const
	Vector3 wheel_direction_in_chassis; //const
	Vector3 wheel_axle_in_chassis; // const or modified by steering

	real_t suspension_rest_length = 0.15;
	real_t max_suspension_travel = 0.2;
	real_t wheel_radius = 0.5;

	real_t suspension_stiffness = 5.88;
	real_t damping_compression = 0.83;
	real_t damping_relaxation = 0.88;
	real_t friction_slip = 10.5;
	real_t max_suspension_force = 6000.0;
	bool is_front_wheel = false;

	VehicleBody3D *body = nullptr;

	//btVector3	wheel_axle_in_chassis; // const or modified by steering ?

	real_t steering_angle = 0.0;
	real_t wheel_rotation = 0.0;
	real_t rotation_delta = 0.0;
	real_t wheel_rpm = 0.0;
	real_t roll_influence = 0.1;
	real_t engine_force = 0.0;
	real_t brake = 0.0;

	real_t clamped_inverse_contact_dot = 1.0;
	real_t suspension_relative_velocity = 0.0;
	//calculated by suspension
	real_t wheel_suspension_force = 0.0;
	real_t skid_factor = 0.0;

	struct RaycastInfo {
		//set by raycaster
		Vector3 contact_normal_world; //contactnormal
		Vector3 contact_point_world; //raycast hitpoint
		real_t suspension_length = 0.0;
		Vector3 ray_start_world; //raycast starting point
		Vector3 wheel_direction_world; //direction in worldspace
		Vector3 wheel_axle_world; // axle in worldspace
		bool in_contact = false;
		PhysicsBody3D *ground_body = nullptr; //could be general void* ptr
	} raycast_info;

	void _update(PhysicsDirectBodyState3D *p_body_state);

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void set_radius(real_t p_radius);
	real_t get_radius() const;

	void set_suspension_rest_length(real_t p_length);
	real_t get_suspension_rest_length() const;

	void set_suspension_travel(real_t p_length);
	real_t get_suspension_travel() const;

	void set_suspension_stiffness(real_t p_value);
	real_t get_suspension_stiffness() const;

	void set_suspension_max_force(real_t p_value);
	real_t get_suspension_max_force() const;

	void set_damping_compression(real_t p_value);
	real_t get_damping_compression() const;

	void set_damping_relaxation(real_t p_value);
	real_t get_damping_relaxation() const;

	void set_friction_slip(real_t p_value);
	real_t get_friction_slip() const;

	void set_use_as_traction(bool p_enable);
	bool is_used_as_traction() const;

	void set_use_as_steering(bool p_enabled);
	bool is_used_as_steering() const;

	bool is_in_contact() const;

	Vector3 get_contact_point() const;

	Vector3 get_contact_normal() const;

	Node3D *get_contact_body() const;

	void set_roll_influence(real_t p_value);
	real_t get_roll_influence() const;

	real_t get_skidinfo() const;

	real_t get_rpm() const;

	void set_engine_force(real_t p_engine_force);
	real_t get_engine_force() const;

	void set_brake(real_t p_brake);
	real_t get_brake() const;

	void set_steering(real_t p_steering);
	real_t get_steering() const;

	PackedStringArray get_configuration_warnings() const override;

	VehicleWheel3D();
};

class VehicleBody3D : public RigidBody3D {
	GDCLASS(VehicleBody3D, RigidBody3D);

	real_t engine_force = 0.0;
	real_t brake = 0.0;

	real_t pitch_control = 0.0;
	real_t steering_angle = 0.0;
	real_t vehicle_speed_kmh = 0.0;

	HashSet<RID> exclude;

	Vector<Vector3> forward_directions_world;
	Vector<Vector3> wheel_axles_world;
	Vector<real_t> forward_impulses;
	Vector<real_t> side_impulses;

	struct btVehicleWheelContactPoint {
		PhysicsDirectBodyState3D *chassis_state = nullptr;
		PhysicsBody3D *ground_body = nullptr;
		Vector3 friction_position_world;
		Vector3 friction_direction_world;
		real_t friction_impulse_factor = 0.0;
		real_t max_impulse = 0.0;

		btVehicleWheelContactPoint(PhysicsDirectBodyState3D *p_body_state, PhysicsBody3D *p_body1, const Vector3 &p_friction_pos_world, const Vector3 &p_friction_direction_world, real_t p_max_impulse);
	};

	void _resolve_single_bilateral(PhysicsDirectBodyState3D *p_body_state, const Vector3 &p_pos1, PhysicsBody3D *p_body2, const Vector3 &p_pos2, const Vector3 &p_normal, real_t &impulse, const real_t p_roll_influence);
	real_t _calc_rolling_friction(btVehicleWheelContactPoint &contactPoint);

	void _update_friction(PhysicsDirectBodyState3D *p_body_state);
	void _update_suspension(PhysicsDirectBodyState3D *p_body_state);
	real_t _ray_cast(int p_idx, PhysicsDirectBodyState3D *p_body_state);
	void _update_wheel_transform(VehicleWheel3D &wheel, PhysicsDirectBodyState3D *p_body_state);
	void _update_wheel(int p_idx, PhysicsDirectBodyState3D *p_body_state);

	void _update_process_mode();

	friend class VehicleWheel3D;
	Vector<VehicleWheel3D *> wheels;

	static void _bind_methods();

	static void _body_state_changed_callback(void *p_instance, PhysicsDirectBodyState3D *p_state);
	virtual void _body_state_changed(PhysicsDirectBodyState3D *p_state) override;

protected:
	void _notification(int p_what);

	virtual void _physics_interpolated_changed() override;
	virtual void fti_pump_xform() override;

public:
	void set_engine_force(real_t p_engine_force);
	real_t get_engine_force() const;

	void set_brake(real_t p_brake);
	real_t get_brake() const;

	void set_steering(real_t p_steering);
	real_t get_steering() const;

	VehicleBody3D();
};
