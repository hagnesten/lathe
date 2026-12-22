#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::ik_3d_kind > [ ] = { "two_bone", "aim", "look" };

	template < >
	inline constexpr field_row rows_fields < lathe::skeleton_3d > [ ] = {

		ROWS_FIELD ( lathe::skeleton_3d, pose ),
		ROWS_FIELD ( lathe::skeleton_3d, before ),
		ROWS_FIELD ( lathe::skeleton_3d, joints ),
		ROWS_FIELD ( lathe::skeleton_3d, weights ),
		ROWS_FIELD ( lathe::skeleton_3d, moved ),
		ROWS_FIELD ( lathe::skeleton_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::animator_3d > [ ] = {

		ROWS_FIELD ( lathe::animator_3d, machine ),
		ROWS_FIELD ( lathe::animator_3d, clip ),
		ROWS_FIELD ( lathe::animator_3d, next ),
		ROWS_FIELD ( lathe::animator_3d, time ),
		ROWS_FIELD ( lathe::animator_3d, speed ),
		ROWS_FIELD ( lathe::animator_3d, next_time ),
		ROWS_FIELD ( lathe::animator_3d, fade ),
		ROWS_FIELD ( lathe::animator_3d, faded ),
		ROWS_FIELD ( lathe::animator_3d, loop ),
		ROWS_FIELD ( lathe::animator_3d, playing ),
		ROWS_FIELD ( lathe::animator_3d, root_motion ),
		ROWS_FIELD ( lathe::animator_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::animator_3d, keys ),
		ROWS_FIELD ( lathe::animator_3d, values ),
		ROWS_FIELD ( lathe::animator_3d, state )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::animation_event_3d > [ ] = {

		ROWS_FIELD ( lathe::animation_event_3d, who ),
		ROWS_FIELD ( lathe::animation_event_3d, clip ),
		ROWS_FIELD ( lathe::animation_event_3d, key ),
		ROWS_FIELD ( lathe::animation_event_3d, time ),
		ROWS_FIELD ( lathe::animation_event_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::ik_3d > [ ] = {

		ROWS_FIELD ( lathe::ik_3d, kind, .names = rows_names < lathe::ik_3d_kind > ( ) ),
		ROWS_FIELD ( lathe::ik_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::ik_3d, joint ),
		ROWS_FIELD ( lathe::ik_3d, target ),
		ROWS_FIELD ( lathe::ik_3d, offset ),
		ROWS_FIELD ( lathe::ik_3d, pole ),
		ROWS_FIELD ( lathe::ik_3d, axis ),
		ROWS_FIELD ( lathe::ik_3d, weight ),
		ROWS_FIELD ( lathe::ik_3d, chain ),
		ROWS_FIELD ( lathe::ik_3d, weights ),
		ROWS_FIELD ( lathe::ik_3d, limit ),
		ROWS_FIELD ( lathe::ik_3d, order ),
		ROWS_FIELD ( lathe::ik_3d, padding, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::feet_3d > [ ] = {

		ROWS_FIELD ( lathe::feet_3d, left ),
		ROWS_FIELD ( lathe::feet_3d, right ),
		ROWS_FIELD ( lathe::feet_3d, height ),
		ROWS_FIELD ( lathe::feet_3d, above ),
		ROWS_FIELD ( lathe::feet_3d, reach ),
		ROWS_FIELD ( lathe::feet_3d, layers ),
		ROWS_FIELD ( lathe::feet_3d, weight ),
		ROWS_FIELD ( lathe::feet_3d, pole ),
		ROWS_FIELD ( lathe::feet_3d, hips ),
		ROWS_FIELD ( lathe::feet_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::ragdoll_3d > [ ] = {

		ROWS_FIELD ( lathe::ragdoll_3d, active ),
		ROWS_FIELD ( lathe::ragdoll_3d, ragdolled ),
		ROWS_FIELD ( lathe::ragdoll_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::ragdoll_3d, recover ),
		ROWS_FIELD ( lathe::ragdoll_3d, faded ),
		ROWS_FIELD ( lathe::ragdoll_3d, mass ),
		ROWS_FIELD ( lathe::ragdoll_3d, layer ),
		ROWS_FIELD ( lathe::ragdoll_3d, react ),
		ROWS_FIELD ( lathe::ragdoll_3d, stiffness ),
		ROWS_FIELD ( lathe::ragdoll_3d, damping ),
		ROWS_FIELD ( lathe::ragdoll_3d, description ),
		ROWS_FIELD ( lathe::ragdoll_3d, state ),
		ROWS_FIELD ( lathe::ragdoll_3d, back ),
		ROWS_FIELD ( lathe::ragdoll_3d, reaction )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::hit_3d > [ ] = {

		ROWS_FIELD ( lathe::hit_3d, who ),
		ROWS_FIELD ( lathe::hit_3d, point ),
		ROWS_FIELD ( lathe::hit_3d, impulse )

	};

}