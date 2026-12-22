#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr field_row rows_fields < lathe::flatten_3d > [ ] = {

		ROWS_FIELD ( lathe::flatten_3d, turn ),
		ROWS_FIELD ( lathe::flatten_3d, step ),
		ROWS_FIELD ( lathe::flatten_3d, layers ),
		ROWS_FIELD ( lathe::flatten_3d, meshes ),
		ROWS_FIELD ( lathe::flatten_3d, height ),
		ROWS_FIELD ( lathe::flatten_3d, ease ),
		ROWS_FIELD ( lathe::flatten_3d, follow ),
		ROWS_FIELD ( lathe::flatten_3d, distance ),
		ROWS_FIELD ( lathe::flatten_3d, request ),
		ROWS_FIELD ( lathe::flatten_3d, turning ),
		ROWS_FIELD ( lathe::flatten_3d, from ),
		ROWS_FIELD ( lathe::flatten_3d, right ),
		ROWS_FIELD ( lathe::flatten_3d, toward ),
		ROWS_FIELD ( lathe::flatten_3d, contacts )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::plane_3d > [ ] = {

		ROWS_FIELD ( lathe::plane_3d, across ),
		ROWS_FIELD ( lathe::plane_3d, up ),
		ROWS_FIELD ( lathe::plane_3d, spin )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::handover_2d > [ ] = {

		ROWS_FIELD ( lathe::handover_2d, leave ),
		ROWS_FIELD ( lathe::handover_2d, reach ),
		ROWS_FIELD ( lathe::handover_2d, back ),
		ROWS_FIELD ( lathe::handover_2d, free ),
		ROWS_FIELD ( lathe::handover_2d, away ),
		ROWS_FIELD ( lathe::handover_2d, flattened ),
		ROWS_FIELD ( lathe::handover_2d, side ),
		ROWS_FIELD ( lathe::handover_2d, normal ),
		ROWS_FIELD ( lathe::handover_2d, depth )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::flat_3d > [ ] = {

		ROWS_FIELD ( lathe::flat_3d, thickness ),
		ROWS_FIELD ( lathe::flat_3d, layers ),
		ROWS_FIELD ( lathe::flat_3d, relief, .asset = TYPES_ASSET_PICTURE ),
		ROWS_FIELD ( lathe::flat_3d, cutout ),
		ROWS_FIELD ( lathe::flat_3d, shadows )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::depth_3d > [ ] = {

		ROWS_FIELD ( lathe::depth_3d, picture, .asset = TYPES_ASSET_PICTURE ),
		ROWS_FIELD ( lathe::depth_3d, near ),
		ROWS_FIELD ( lathe::depth_3d, far ),
		ROWS_FIELD ( lathe::depth_3d, thickness ),
		ROWS_FIELD ( lathe::depth_3d, spare, .spare = true )

	};

}