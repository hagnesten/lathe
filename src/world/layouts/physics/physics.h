#pragma once

#include "world/layouts/rows/rows.h"
#include "world/layouts/own/own.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::body_kind > [ ] = { "dynamic", "kinematic", "static" };

	template < >
	inline constexpr const char* rows_words < lathe::collider_shape > [ ] = { "box", "sphere", "capsule", "cylinder", "cone" };

	template < >
	inline constexpr const char* rows_words < lathe::collider_2d_shape > [ ] = { "box", "circle", "capsule" };

	template < >
	inline constexpr const char* rows_words < lathe::collision_kind > [ ] = { "begin", "end" };

	template < >
	inline constexpr const char* rows_words < lathe::joint_kind > [ ] = { "fixed", "hinge", "slider", "ball", "distance", "spring", "cone", "pull", "gear", "wheel", "per_axis" };

	template < >
	inline constexpr const char* rows_words < lathe::joint_2d_kind > [ ] = { "fixed", "pin", "slider", "distance", "spring", "gear", "wheel" };

	template < >
	inline constexpr const char* rows_words < lathe::axis_hold > [ ] = { "loose", "ranged", "held" };

	template < >
	inline constexpr field_row rows_fields < lathe::rigid_body_3d > [ ] = {

		ROWS_FIELD ( lathe::rigid_body_3d, kind, .names = rows_names < lathe::body_kind > ( ), .tip = "Dynamic falls and is pushed, kinematic moves only at its own velocity, static never moves" ),
		ROWS_FIELD ( lathe::rigid_body_3d, mass, .tip = "Kilograms" ),
		ROWS_FIELD ( lathe::rigid_body_3d, linear_damping, .tip = "How fast moving dies away, per second" ),
		ROWS_FIELD ( lathe::rigid_body_3d, angular_damping, .tip = "How fast turning dies away, per second" ),
		ROWS_FIELD ( lathe::rigid_body_3d, gravity_scale, .tip = "0 floats, 2 falls twice as hard" ),
		ROWS_FIELD ( lathe::rigid_body_3d, velocity, .tip = "Meters a second" ),
		ROWS_FIELD ( lathe::rigid_body_3d, angular_velocity, .tip = "Radians a second about each axis" ),
		ROWS_FIELD ( lathe::rigid_body_3d, sleep_time, .tip = "How long the body has been still, in seconds" ),
		ROWS_FIELD ( lathe::rigid_body_3d, can_sleep, .tip = "Off keeps the body awake" ),
		ROWS_FIELD ( lathe::rigid_body_3d, asleep ),
		ROWS_FIELD ( lathe::rigid_body_3d, lock_rotation, .tip = "Keeps the body from turning, as for a character" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::collider_3d > [ ] = {

		ROWS_FIELD ( lathe::collider_3d, shape, .names = rows_names < lathe::collider_shape > ( ) ),
		ROWS_FIELD ( lathe::collider_3d, size, .tip = "A box's full size, in meters" ),
		ROWS_FIELD ( lathe::collider_3d, radius, .tip = "A sphere's, capsule's, cylinder's or cone's radius, in meters" ),
		ROWS_FIELD ( lathe::collider_3d, height, .tip = "The full height of a capsule, cylinder or cone, in meters" ),
		ROWS_FIELD ( lathe::collider_3d, center, .tip = "Where the shape sits from the entity's origin" ),
		ROWS_FIELD ( lathe::collider_3d, friction, .tip = "Two colliders rub with the square root of the product of their frictions" ),
		ROWS_FIELD ( lathe::collider_3d, bounce, .tip = "Two colliders bounce with the larger bounce" ),
		ROWS_FIELD ( lathe::collider_3d, layer, .least = 0.0, .most = 31.0, .tip = "The physics layer, 0 to 31" ),
		ROWS_FIELD ( lathe::collider_3d, sensor, .tip = "Reports what enters and leaves it and pushes nothing" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::rigid_body_2d > [ ] = {

		ROWS_FIELD ( lathe::rigid_body_2d, kind, .names = rows_names < lathe::body_kind > ( ), .tip = "Dynamic falls and is pushed, kinematic moves only at its own velocity, static never moves" ),
		ROWS_FIELD ( lathe::rigid_body_2d, mass, .tip = "Kilograms" ),
		ROWS_FIELD ( lathe::rigid_body_2d, linear_damping, .tip = "How fast moving dies away, per second" ),
		ROWS_FIELD ( lathe::rigid_body_2d, angular_damping, .tip = "How fast turning dies away, per second" ),
		ROWS_FIELD ( lathe::rigid_body_2d, gravity_scale, .tip = "0 floats, 2 falls twice as hard" ),
		ROWS_FIELD ( lathe::rigid_body_2d, velocity, .tip = "Units a second" ),
		ROWS_FIELD ( lathe::rigid_body_2d, angular_velocity, .tip = "Radians a second" ),
		ROWS_FIELD ( lathe::rigid_body_2d, sleep_time, .tip = "How long the body has been still, in seconds" ),
		ROWS_FIELD ( lathe::rigid_body_2d, can_sleep, .tip = "Off keeps the body awake" ),
		ROWS_FIELD ( lathe::rigid_body_2d, asleep ),
		ROWS_FIELD ( lathe::rigid_body_2d, lock_rotation, .tip = "Keeps the body from turning, as for a character" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::collider_2d > [ ] = {

		ROWS_FIELD ( lathe::collider_2d, shape, .names = rows_names < lathe::collider_2d_shape > ( ) ),
		ROWS_FIELD ( lathe::collider_2d, size, .tip = "A box's full size, in units" ),
		ROWS_FIELD ( lathe::collider_2d, radius, .tip = "A circle's or capsule's radius, in units" ),
		ROWS_FIELD ( lathe::collider_2d, height, .tip = "The full height of a capsule, in units" ),
		ROWS_FIELD ( lathe::collider_2d, center, .tip = "Where the shape sits from the entity's origin" ),
		ROWS_FIELD ( lathe::collider_2d, friction, .tip = "Two colliders rub with the square root of the product of their frictions" ),
		ROWS_FIELD ( lathe::collider_2d, bounce, .tip = "Two colliders bounce with the larger bounce" ),
		ROWS_FIELD ( lathe::collider_2d, layer, .least = 0.0, .most = 31.0, .tip = "The physics layer, 0 to 31" ),
		ROWS_FIELD ( lathe::collider_2d, sensor, .tip = "Reports what enters and leaves it and pushes nothing" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::collision_3d > [ ] = {

		ROWS_FIELD ( lathe::collision_3d, a ),
		ROWS_FIELD ( lathe::collision_3d, b ),
		ROWS_FIELD ( lathe::collision_3d, point ),
		ROWS_FIELD ( lathe::collision_3d, normal ),
		ROWS_FIELD ( lathe::collision_3d, speed ),
		ROWS_FIELD ( lathe::collision_3d, sliding ),
		ROWS_FIELD ( lathe::collision_3d, kind, .names = rows_names < lathe::collision_kind > ( ) ),
		ROWS_FIELD ( lathe::collision_3d, sensor )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::collision_2d > [ ] = {

		ROWS_FIELD ( lathe::collision_2d, a ),
		ROWS_FIELD ( lathe::collision_2d, b ),
		ROWS_FIELD ( lathe::collision_2d, point ),
		ROWS_FIELD ( lathe::collision_2d, normal ),
		ROWS_FIELD ( lathe::collision_2d, speed ),
		ROWS_FIELD ( lathe::collision_2d, sliding ),
		ROWS_FIELD ( lathe::collision_2d, kind, .names = rows_names < lathe::collision_kind > ( ) ),
		ROWS_FIELD ( lathe::collision_2d, sensor )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::joint_3d > [ ] = {

		ROWS_FIELD ( lathe::joint_3d, body ),
		ROWS_FIELD ( lathe::joint_3d, to ),
		ROWS_FIELD ( lathe::joint_3d, kind, .names = rows_names < lathe::joint_kind > ( ) ),
		ROWS_FIELD ( lathe::joint_3d, anchor ),
		ROWS_FIELD ( lathe::joint_3d, axis ),
		ROWS_FIELD ( lathe::joint_3d, side ),
		ROWS_FIELD ( lathe::joint_3d, far_end ),
		ROWS_FIELD ( lathe::joint_3d, collide ),
		ROWS_FIELD ( lathe::joint_3d, limited ),
		ROWS_FIELD ( lathe::joint_3d, motor ),
		ROWS_FIELD ( lathe::joint_3d, broken ),
		ROWS_FIELD ( lathe::joint_3d, lower ),
		ROWS_FIELD ( lathe::joint_3d, upper ),
		ROWS_FIELD ( lathe::joint_3d, swing ),
		ROWS_FIELD ( lathe::joint_3d, motor_speed ),
		ROWS_FIELD ( lathe::joint_3d, motor_strength ),
		ROWS_FIELD ( lathe::joint_3d, length ),
		ROWS_FIELD ( lathe::joint_3d, hertz ),
		ROWS_FIELD ( lathe::joint_3d, damping ),
		ROWS_FIELD ( lathe::joint_3d, teeth ),
		ROWS_FIELD ( lathe::joint_3d, strength ),
		ROWS_FIELD ( lathe::joint_3d, turn_strength ),
		ROWS_FIELD ( lathe::joint_3d, force ),
		ROWS_FIELD ( lathe::joint_3d, torque ),
		ROWS_FIELD ( lathe::joint_3d, moved )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::joint_2d > [ ] = {

		ROWS_FIELD ( lathe::joint_2d, body ),
		ROWS_FIELD ( lathe::joint_2d, to ),
		ROWS_FIELD ( lathe::joint_2d, kind, .names = rows_names < lathe::joint_2d_kind > ( ) ),
		ROWS_FIELD ( lathe::joint_2d, anchor ),
		ROWS_FIELD ( lathe::joint_2d, axis ),
		ROWS_FIELD ( lathe::joint_2d, far_end ),
		ROWS_FIELD ( lathe::joint_2d, collide ),
		ROWS_FIELD ( lathe::joint_2d, limited ),
		ROWS_FIELD ( lathe::joint_2d, motor ),
		ROWS_FIELD ( lathe::joint_2d, broken ),
		ROWS_FIELD ( lathe::joint_2d, lower ),
		ROWS_FIELD ( lathe::joint_2d, upper ),
		ROWS_FIELD ( lathe::joint_2d, motor_speed ),
		ROWS_FIELD ( lathe::joint_2d, motor_strength ),
		ROWS_FIELD ( lathe::joint_2d, length ),
		ROWS_FIELD ( lathe::joint_2d, hertz ),
		ROWS_FIELD ( lathe::joint_2d, damping ),
		ROWS_FIELD ( lathe::joint_2d, teeth ),
		ROWS_FIELD ( lathe::joint_2d, strength ),
		ROWS_FIELD ( lathe::joint_2d, turn_strength ),
		ROWS_FIELD ( lathe::joint_2d, force ),
		ROWS_FIELD ( lathe::joint_2d, torque ),
		ROWS_FIELD ( lathe::joint_2d, moved )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::joint_axes_3d > [ ] = {

		ROWS_FIELD ( lathe::joint_axes_3d, move_side, .names = rows_names < lathe::axis_hold > ( ) ),
		ROWS_FIELD ( lathe::joint_axes_3d, move_across, .names = rows_names < lathe::axis_hold > ( ) ),
		ROWS_FIELD ( lathe::joint_axes_3d, move_along, .names = rows_names < lathe::axis_hold > ( ) ),
		ROWS_FIELD ( lathe::joint_axes_3d, turn_side, .names = rows_names < lathe::axis_hold > ( ) ),
		ROWS_FIELD ( lathe::joint_axes_3d, turn_across, .names = rows_names < lathe::axis_hold > ( ) ),
		ROWS_FIELD ( lathe::joint_axes_3d, turn_along, .names = rows_names < lathe::axis_hold > ( ) ),
		ROWS_FIELD ( lathe::joint_axes_3d, lower ),
		ROWS_FIELD ( lathe::joint_axes_3d, upper ),
		ROWS_FIELD ( lathe::joint_axes_3d, target ),
		ROWS_FIELD ( lathe::joint_axes_3d, hertz ),
		ROWS_FIELD ( lathe::joint_axes_3d, damping ),
		ROWS_FIELD ( lathe::joint_axes_3d, strength )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::joint_pose_3d > [ ] = {

		ROWS_FIELD ( lathe::joint_pose_3d, target ),
		ROWS_FIELD ( lathe::joint_pose_3d, spin ),
		ROWS_FIELD ( lathe::joint_pose_3d, hertz ),
		ROWS_FIELD ( lathe::joint_pose_3d, damping ),
		ROWS_FIELD ( lathe::joint_pose_3d, strength )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::joint_break > [ ] = {

		ROWS_FIELD ( lathe::joint_break, joint ),
		ROWS_FIELD ( lathe::joint_break, force ),
		ROWS_FIELD ( lathe::joint_break, torque )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::physics_settings > [ ] = {

		ROWS_FIELD ( lathe::physics_settings, gravity ),
		ROWS_FIELD ( lathe::physics_settings, gravity_2d ),
		ROWS_FIELD ( lathe::physics_settings, substeps ),
		ROWS_FIELD ( lathe::physics_settings, layers )

	};

	template < >
	inline constexpr field_row rows_fields < own_physics_state > [ ] = {

		ROWS_FIELD ( own_physics_state, contacts_3d ),
		ROWS_FIELD ( own_physics_state, contacts_2d ),
		ROWS_FIELD ( own_physics_state, joints_3d ),
		ROWS_FIELD ( own_physics_state, joints_2d )

	};

}