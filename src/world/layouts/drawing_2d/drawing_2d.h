#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::shape_2d_kind > [ ] = { "box", "circle" };

	template < >
	inline constexpr const char* rows_words < lathe::light_2d_kind > [ ] = { "point", "global" };

	template < >
	inline constexpr const char* rows_words < lathe::object_2d_shape > [ ] = { "rectangle", "ellipse", "point", "polygon", "polyline", "tile", "text" };

	template < >
	inline constexpr field_row rows_fields < lathe::shape_2d > [ ] = {

		ROWS_FIELD ( lathe::shape_2d, kind, .names = rows_names < lathe::shape_2d_kind > ( ) ),
		ROWS_FIELD ( lathe::shape_2d, color, .color = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::camera_2d > [ ] = {

		ROWS_FIELD ( lathe::camera_2d, height ),
		ROWS_FIELD ( lathe::camera_2d, background, .color = true ),
		ROWS_FIELD ( lathe::camera_2d, pixels )

	};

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

	template < >
	inline constexpr field_row rows_fields < lathe::tile_map_2d > [ ] = {

		ROWS_FIELD ( lathe::tile_map_2d, picture, .asset = TYPES_ASSET_PICTURE ),
		ROWS_FIELD ( lathe::tile_map_2d, cells ),
		ROWS_FIELD ( lathe::tile_map_2d, color, .color = true ),
		ROWS_FIELD ( lathe::tile_map_2d, cell ),
		ROWS_FIELD ( lathe::tile_map_2d, columns ),
		ROWS_FIELD ( lathe::tile_map_2d, rows ),
		ROWS_FIELD ( lathe::tile_map_2d, width ),
		ROWS_FIELD ( lathe::tile_map_2d, height ),
		ROWS_FIELD ( lathe::tile_map_2d, smooth ),
		ROWS_FIELD ( lathe::tile_map_2d, solid ),
		ROWS_FIELD ( lathe::tile_map_2d, layer )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::light_2d > [ ] = {

		ROWS_FIELD ( lathe::light_2d, kind, .names = rows_names < lathe::light_2d_kind > ( ) ),
		ROWS_FIELD ( lathe::light_2d, color, .color = true ),
		ROWS_FIELD ( lathe::light_2d, intensity ),
		ROWS_FIELD ( lathe::light_2d, radius ),
		ROWS_FIELD ( lathe::light_2d, shadows ),
		ROWS_FIELD ( lathe::light_2d, height )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::object_2d > [ ] = {

		ROWS_FIELD ( lathe::object_2d, kind ),
		ROWS_FIELD ( lathe::object_2d, properties ),
		ROWS_FIELD ( lathe::object_2d, points ),
		ROWS_FIELD ( lathe::object_2d, size ),
		ROWS_FIELD ( lathe::object_2d, shape, .names = rows_names < lathe::object_2d_shape > ( ) ),
		ROWS_FIELD ( lathe::object_2d, spare, .spare = true )

	};

}