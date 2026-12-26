#pragma once

#include "world/layouts/placing/placing.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::path_kind > [ ] = { "line", "road", "river", "pieces", "bent" };

	template < >
	inline constexpr field_row rows_fields < lathe::path_3d > [ ] = {

		ROWS_FIELD ( lathe::path_3d, points, .tip = "The points it runs through, in the entity's frame" ),
		ROWS_FIELD ( lathe::path_3d, count, .least = 2.0, .most = 64.0, .tip = "How many of the points are used" ),
		ROWS_FIELD ( lathe::path_3d, kind, .names = rows_names < lathe::path_kind > ( ), .tip = "What is built along it: nothing, a road, the water of a river, pieces side by side such as a fence, or a model bent along it" ),
		ROWS_FIELD ( lathe::path_3d, width, .least = 0.01, .tip = "How wide a road or river is" ),
		ROWS_FIELD ( lathe::path_3d, thick, .least = 0.0, .tip = "How deep a road's sides go, and how tall the plain boards of pieces without a file are" ),
		ROWS_FIELD ( lathe::path_3d, spacing, .least = 0.05, .tip = "How far apart pieces stand and how long each stretch of a road is; it gives a little so that they fit" ),
		ROWS_FIELD ( lathe::path_3d, lift, .tip = "How far above the path or the ground it lies" ),
		ROWS_FIELD ( lathe::path_3d, file, .asset = TYPES_ASSET_MODEL, .tip = "The model of a piece or of what is bent, long along x. Pieces can also be a .pattern" ),
		ROWS_FIELD ( lathe::path_3d, post, .asset = TYPES_ASSET_MODEL, .tip = "A model or .pattern that stands between the pieces and at both ends" ),
		ROWS_FIELD ( lathe::path_3d, material, .asset = TYPES_ASSET_MATERIAL, .tip = "The material of what is built; empty keeps the model's own" ),
		ROWS_FIELD ( lathe::path_3d, closed, .tip = "Joins the last point to the first" ),
		ROWS_FIELD ( lathe::path_3d, smooth, .tip = "Bends through the points instead of turning at each" ),
		ROWS_FIELD ( lathe::path_3d, ground, .tip = "Lies on the terrain below or above it" ),
		ROWS_FIELD ( lathe::path_3d, solid, .tip = "Things stand on it and run into it; water never is" ),
		ROWS_FIELD ( lathe::path_3d, upright, .tip = "Pieces stand straight up on slopes" ),
		ROWS_FIELD ( lathe::path_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::snap_3d > [ ] = {

		ROWS_FIELD ( lathe::snap_3d, kind, .tip = "What it is, such as wall or pipe" ),
		ROWS_FIELD ( lathe::snap_3d, fits, .tip = "The kinds it joins, with a space between them; empty joins its own kind" ),
		ROWS_FIELD ( lathe::snap_3d, reach, .least = 0.0, .tip = "How near another one must come to be joined, in meters" ),
		ROWS_FIELD ( lathe::snap_3d, turn, .tip = "Turns what is joined so that both fronts face each other; off moves it only" ),
		ROWS_FIELD ( lathe::snap_3d, spare, .spare = true )

	};

	template < >
	inline constexpr const char* rows_words < lathe::block_shape > [ ] = { "box", "ramp", "cylinder", "cone", "stairs" };

	template < >
	inline constexpr field_row rows_fields < lathe::blockout_3d > [ ] = {

		ROWS_FIELD ( lathe::blockout_3d, material, .asset = TYPES_ASSET_MATERIAL, .tip = "The material of the blocks that name none" ),
		ROWS_FIELD ( lathe::blockout_3d, stamp, .tip = "What the blocks looked like when it was last built; the editor keeps it" ),
		ROWS_FIELD ( lathe::blockout_3d, solid, .tip = "Things stand on it and run into it" ),
		ROWS_FIELD ( lathe::blockout_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::block_3d > [ ] = {

		ROWS_FIELD ( lathe::block_3d, shape, .names = rows_names < lathe::block_shape > ( ) ),
		ROWS_FIELD ( lathe::block_3d, sides, .least = 3.0, .most = 32.0, .tip = "How many sides a cylinder or cone has, and how many steps stairs have" ),
		ROWS_FIELD ( lathe::block_3d, material, .asset = TYPES_ASSET_MATERIAL, .tip = "The material of its faces, also of the walls it cuts; empty takes the blockout's" ),
		ROWS_FIELD ( lathe::block_3d, cut, .tip = "Takes its shape out of the blocks before it instead of adding to them" ),
		ROWS_FIELD ( lathe::block_3d, spare, .spare = true )

	};

}