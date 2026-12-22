#pragma once

#include "world/layouts/rows/rows.h"
#include "world/layouts/own/own.h"
#include "world/links/transforms/transforms.h"

namespace world {

	template < >
	inline constexpr row_shape rows_shape < entity > = { field_kind::ENTITY };

	template < >
	inline constexpr row_shape rows_shape < stock::vector3 > = { field_kind::RECORD, &type_registry::vector3 };

	template < >
	inline constexpr row_shape rows_shape < stock::vector3d > = { field_kind::RECORD, &type_registry::vector3d };

	template < >
	inline constexpr row_shape rows_shape < stock::quaternion > = { field_kind::RECORD, &type_registry::quaternion };

	template < >
	inline constexpr field_row rows_fields < own_parent > [ ] = {

		ROWS_FIELD ( own_parent, entity ),
		ROWS_FIELD ( own_parent, order ),
		ROWS_FIELD ( own_parent, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < own_children > [ ] = {

		ROWS_FIELD ( own_children, list )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::position > [ ] = {

		ROWS_FIELD ( lathe::position, value, .step = 0.001f )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::rotation > [ ] = {

		ROWS_FIELD ( lathe::rotation, value )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::scale > [ ] = {

		ROWS_FIELD ( lathe::scale, value )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::position_2d > [ ] = {

		ROWS_FIELD ( lathe::position_2d, value, .step = 0.001f )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::rotation_2d > [ ] = {

		ROWS_FIELD ( lathe::rotation_2d, angle, .step = 0.0001f )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::scale_2d > [ ] = {

		ROWS_FIELD ( lathe::scale_2d, value )

	};

	template < >
	inline constexpr field_row rows_fields < placed_transform > [ ] = {

		ROWS_FIELD ( placed_transform, position ),
		ROWS_FIELD ( placed_transform, rotation ),
		ROWS_FIELD ( placed_transform, scale ),
		ROWS_FIELD ( placed_transform, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < own_scene_entry > [ ] = {

		ROWS_FIELD ( own_scene_entry, id ),
		ROWS_FIELD ( own_scene_entry, scene ),
		ROWS_FIELD ( own_scene_entry, order, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < own_pattern_member > [ ] = {

		ROWS_FIELD ( own_pattern_member, pattern ),
		ROWS_FIELD ( own_pattern_member, source ),
		ROWS_FIELD ( own_pattern_member, instance ),
		ROWS_FIELD ( own_pattern_member, overrides )

	};

	template < >
	inline constexpr field_row rows_fields < own_name > [ ] = {

		ROWS_FIELD ( own_name, value )

	};

}