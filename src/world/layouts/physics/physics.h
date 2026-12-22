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
	inline constexpr field_row rows_fields < lathe::rigid_body_3d > [ ] = {

		ROWS_FIELD ( lathe::rigid_body_3d, kind, .names = rows_names < lathe::body_kind > ( ) ),
		ROWS_FIELD ( lathe::rigid_body_3d, mass ),
		ROWS_FIELD ( lathe::rigid_body_3d, linear_damping ),
		ROWS_FIELD ( lathe::rigid_body_3d, angular_damping ),
		ROWS_FIELD ( lathe::rigid_body_3d, gravity_scale ),
		ROWS_FIELD ( lathe::rigid_body_3d, velocity ),
		ROWS_FIELD ( lathe::rigid_body_3d, angular_velocity ),
		ROWS_FIELD ( lathe::rigid_body_3d, sleep_time ),
		ROWS_FIELD ( lathe::rigid_body_3d, can_sleep ),
		ROWS_FIELD ( lathe::rigid_body_3d, asleep ),
		ROWS_FIELD ( lathe::rigid_body_3d, lock_rotation )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::collider_3d > [ ] = {

		ROWS_FIELD ( lathe::collider_3d, shape, .names = rows_names < lathe::collider_shape > ( ) ),
		ROWS_FIELD ( lathe::collider_3d, size ),
		ROWS_FIELD ( lathe::collider_3d, radius ),
		ROWS_FIELD ( lathe::collider_3d, height ),
		ROWS_FIELD ( lathe::collider_3d, center ),
		ROWS_FIELD ( lathe::collider_3d, friction ),
		ROWS_FIELD ( lathe::collider_3d, bounce ),
		ROWS_FIELD ( lathe::collider_3d, layer ),
		ROWS_FIELD ( lathe::collider_3d, sensor )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::rigid_body_2d > [ ] = {

		ROWS_FIELD ( lathe::rigid_body_2d, kind, .names = rows_names < lathe::body_kind > ( ) ),
		ROWS_FIELD ( lathe::rigid_body_2d, mass ),
		ROWS_FIELD ( lathe::rigid_body_2d, linear_damping ),
		ROWS_FIELD ( lathe::rigid_body_2d, angular_damping ),
		ROWS_FIELD ( lathe::rigid_body_2d, gravity_scale ),
		ROWS_FIELD ( lathe::rigid_body_2d, velocity ),
		ROWS_FIELD ( lathe::rigid_body_2d, angular_velocity ),
		ROWS_FIELD ( lathe::rigid_body_2d, sleep_time ),
		ROWS_FIELD ( lathe::rigid_body_2d, can_sleep ),
		ROWS_FIELD ( lathe::rigid_body_2d, asleep ),
		ROWS_FIELD ( lathe::rigid_body_2d, lock_rotation )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::collider_2d > [ ] = {

		ROWS_FIELD ( lathe::collider_2d, shape, .names = rows_names < lathe::collider_2d_shape > ( ) ),
		ROWS_FIELD ( lathe::collider_2d, size ),
		ROWS_FIELD ( lathe::collider_2d, radius ),
		ROWS_FIELD ( lathe::collider_2d, height ),
		ROWS_FIELD ( lathe::collider_2d, center ),
		ROWS_FIELD ( lathe::collider_2d, friction ),
		ROWS_FIELD ( lathe::collider_2d, bounce ),
		ROWS_FIELD ( lathe::collider_2d, layer ),
		ROWS_FIELD ( lathe::collider_2d, sensor )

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
	inline constexpr field_row rows_fields < lathe::physics_settings > [ ] = {

		ROWS_FIELD ( lathe::physics_settings, gravity ),
		ROWS_FIELD ( lathe::physics_settings, gravity_2d ),
		ROWS_FIELD ( lathe::physics_settings, substeps ),
		ROWS_FIELD ( lathe::physics_settings, layers )

	};

	template < >
	inline constexpr field_row rows_fields < own_physics_state > [ ] = {

		ROWS_FIELD ( own_physics_state, contacts_3d ),
		ROWS_FIELD ( own_physics_state, contacts_2d )

	};

}