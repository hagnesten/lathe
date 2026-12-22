#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr field_row rows_fields < lathe::sprite_2d > [ ] = {

		ROWS_FIELD ( lathe::sprite_2d, picture, .asset = TYPES_ASSET_PICTURE ),
		ROWS_FIELD ( lathe::sprite_2d, color, .color = true ),
		ROWS_FIELD ( lathe::sprite_2d, size ),
		ROWS_FIELD ( lathe::sprite_2d, pivot ),
		ROWS_FIELD ( lathe::sprite_2d, frame ),
		ROWS_FIELD ( lathe::sprite_2d, columns ),
		ROWS_FIELD ( lathe::sprite_2d, rows ),
		ROWS_FIELD ( lathe::sprite_2d, flip_x ),
		ROWS_FIELD ( lathe::sprite_2d, flip_y ),
		ROWS_FIELD ( lathe::sprite_2d, smooth ),
		ROWS_FIELD ( lathe::sprite_2d, normals, .asset = TYPES_ASSET_PICTURE )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::flipbook > [ ] = {

		ROWS_FIELD ( lathe::flipbook, first ),
		ROWS_FIELD ( lathe::flipbook, count ),
		ROWS_FIELD ( lathe::flipbook, rate ),
		ROWS_FIELD ( lathe::flipbook, time ),
		ROWS_FIELD ( lathe::flipbook, loop ),
		ROWS_FIELD ( lathe::flipbook, playing )

	};

}