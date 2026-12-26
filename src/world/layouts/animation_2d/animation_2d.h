#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::ik_2d_kind > [ ] = { "two_bone", "ccd" };

	template < >
	inline constexpr field_row rows_fields < lathe::bone_2d > [ ] = {

		ROWS_FIELD ( lathe::bone_2d, length ),
		ROWS_FIELD ( lathe::bone_2d, rest_position ),
		ROWS_FIELD ( lathe::bone_2d, rest_angle ),
		ROWS_FIELD ( lathe::bone_2d, rest_scale )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::skin_2d > [ ] = {

		ROWS_FIELD ( lathe::skin_2d, bones ),
		ROWS_FIELD ( lathe::skin_2d, weights ),
		ROWS_FIELD ( lathe::skin_2d, binds ),
		ROWS_FIELD ( lathe::skin_2d, columns ),
		ROWS_FIELD ( lathe::skin_2d, rows ),
		ROWS_FIELD ( lathe::skin_2d, mesh, .hidden = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::morph_2d > [ ] = {

		ROWS_FIELD ( lathe::morph_2d, shapes ),
		ROWS_FIELD ( lathe::morph_2d, names ),
		ROWS_FIELD ( lathe::morph_2d, amount, .least = 0.0, .most = 1.0, .tip = "How much of all the shapes is used" ),
		ROWS_FIELD ( lathe::morph_2d, spare, .spare = true ),
		ROWS_FIELD ( lathe::morph_2d, keys ),
		ROWS_FIELD ( lathe::morph_2d, values )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::ik_2d > [ ] = {

		ROWS_FIELD ( lathe::ik_2d, target, .tip = "The entity whose place the tip reaches for" ),
		ROWS_FIELD ( lathe::ik_2d, kind, .names = rows_names < lathe::ik_2d_kind > ( ), .tip = "Two bone bends like an arm or a leg, ccd turns a chain of bones one at a time" ),
		ROWS_FIELD ( lathe::ik_2d, chain, .least = 1.0, .most = 16.0, .tip = "For ccd, how many bones from this one up take part" ),
		ROWS_FIELD ( lathe::ik_2d, iterations, .least = 0.0, .most = 64.0, .tip = "For ccd, the most rounds over the chain" ),
		ROWS_FIELD ( lathe::ik_2d, weight, .least = 0.0, .most = 1.0, .tip = "How much of the solution is used" ),
		ROWS_FIELD ( lathe::ik_2d, order, .tip = "Lower orders are solved first" ),
		ROWS_FIELD ( lathe::ik_2d, flip, .tip = "Which side a two-bone limb bends to" ),
		ROWS_FIELD ( lathe::ik_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::clip_2d > [ ] = {

		ROWS_FIELD ( lathe::clip_2d, tracks ),
		ROWS_FIELD ( lathe::clip_2d, names ),
		ROWS_FIELD ( lathe::clip_2d, length ),
		ROWS_FIELD ( lathe::clip_2d, rate ),
		ROWS_FIELD ( lathe::clip_2d, loop ),
		ROWS_FIELD ( lathe::clip_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::animator_2d > [ ] = {

		ROWS_FIELD ( lathe::animator_2d, clip ),
		ROWS_FIELD ( lathe::animator_2d, next ),
		ROWS_FIELD ( lathe::animator_2d, time ),
		ROWS_FIELD ( lathe::animator_2d, speed ),
		ROWS_FIELD ( lathe::animator_2d, next_time ),
		ROWS_FIELD ( lathe::animator_2d, fade ),
		ROWS_FIELD ( lathe::animator_2d, faded ),
		ROWS_FIELD ( lathe::animator_2d, playing ),
		ROWS_FIELD ( lathe::animator_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::animation_event_2d > [ ] = {

		ROWS_FIELD ( lathe::animation_event_2d, who ),
		ROWS_FIELD ( lathe::animation_event_2d, clip ),
		ROWS_FIELD ( lathe::animation_event_2d, key ),
		ROWS_FIELD ( lathe::animation_event_2d, time )

	};

}