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
	inline constexpr const char* rows_words < lathe::scatter_layer > [ ] = { "anywhere", "lowest", "layer_1", "layer_2", "layer_3" };

	template < >
	inline constexpr field_row rows_fields < lathe::scatter_3d > [ ] = {

		ROWS_FIELD ( lathe::scatter_3d, files, .asset = TYPES_ASSET_MODEL, .tip = "What is placed: up to four models, or .pattern files" ),
		ROWS_FIELD ( lathe::scatter_3d, shares, .least = 0.0, .tip = "How often each file is taken beside the others" ),
		ROWS_FIELD ( lathe::scatter_3d, area, .least = 0.0, .tip = "How wide and deep the ground it covers is, around the entity" ),
		ROWS_FIELD ( lathe::scatter_3d, apart, .least = 0.05, .tip = "The least distance between two of them" ),
		ROWS_FIELD ( lathe::scatter_3d, most, .least = 0.0, .most = 2000.0, .tip = "How many are placed at most; fewer when they do not fit" ),
		ROWS_FIELD ( lathe::scatter_3d, seed, .tip = "Another number places them another way" ),
		ROWS_FIELD ( lathe::scatter_3d, layer, .names = rows_names < lathe::scatter_layer > ( ), .tip = "Only where this layer of the terrain is painted most" ),
		ROWS_FIELD ( lathe::scatter_3d, slope, .least = 0.0, .most = 90.0, .tip = "The flattest and the steepest ground they stand on, in degrees" ),
		ROWS_FIELD ( lathe::scatter_3d, heights, .tip = "The lowest and the highest place they stand at, in the world" ),
		ROWS_FIELD ( lathe::scatter_3d, size, .least = 0.001, .tip = "The smallest and the largest they are made, as a share of the file's size" ),
		ROWS_FIELD ( lathe::scatter_3d, turn, .least = 0.0, .most = 360.0, .tip = "How far each is turned about its height at most, in degrees" ),
		ROWS_FIELD ( lathe::scatter_3d, lean, .least = 0.0, .most = 1.0, .tip = "0 stands straight up, 1 stands square on the slope" ),
		ROWS_FIELD ( lathe::scatter_3d, sink, .tip = "How deep they stand in the ground" ),
		ROWS_FIELD ( lathe::scatter_3d, clear, .least = 0.0, .tip = "How far they stay from the edge of every path" ),
		ROWS_FIELD ( lathe::scatter_3d, round, .tip = "Covers a round area instead of a square one" ),
		ROWS_FIELD ( lathe::scatter_3d, ground, .tip = "Stands on the terrain only; off also places them level with the entity where there is none" ),
		ROWS_FIELD ( lathe::scatter_3d, solid, .tip = "Models are solid" ),
		ROWS_FIELD ( lathe::scatter_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::overhead_3d > [ ] = {

		ROWS_FIELD ( lathe::overhead_3d, file, .asset = TYPES_ASSET_PICTURE, .tip = "The picture the editor draws it into" ),
		ROWS_FIELD ( lathe::overhead_3d, size, .least = 1.0, .tip = "How wide and how deep the area is, with this entity in its middle" ),
		ROWS_FIELD ( lathe::overhead_3d, height, .least = 0.1, .tip = "How far below this entity it still sees; what is above the entity is left out, so each floor can have a picture" ),
		ROWS_FIELD ( lathe::overhead_3d, pixels, .least = 16.0, .most = 4096.0, .tip = "How many pixels the longer side of the picture has" )

	};

	template < >
	inline constexpr const char* rows_words < lathe::letters_side > [ ] = { "left", "center", "right" };

	template < >
	inline constexpr field_row rows_fields < lathe::text_3d > [ ] = {

		ROWS_FIELD ( lathe::text_3d, words, .tip = "What it says; \\n starts a new line" ),
		ROWS_FIELD ( lathe::text_3d, font, .asset = TYPES_ASSET_FONT, .tip = "A TrueType or OpenType font; empty takes Lathe's own letters of squares" ),
		ROWS_FIELD ( lathe::text_3d, material, .asset = TYPES_ASSET_MATERIAL, .tip = "The material of the letters" ),
		ROWS_FIELD ( lathe::text_3d, edge_material, .asset = TYPES_ASSET_MATERIAL, .tip = "The material of their sides and edges; empty takes that of the letters" ),
		ROWS_FIELD ( lathe::text_3d, size, .least = 0.01, .tip = "How tall the letters are, from the lowest to the highest" ),
		ROWS_FIELD ( lathe::text_3d, depth, .least = 0.001, .tip = "How thick they are" ),
		ROWS_FIELD ( lathe::text_3d, edge, .least = 0.0, .tip = "How wide the slanted edge around their faces is" ),
		ROWS_FIELD ( lathe::text_3d, spacing, .least = 0.1, .tip = "How far apart lines are, as a share of what the font wants" ),
		ROWS_FIELD ( lathe::text_3d, gap, .tip = "Extra room between letters" ),
		ROWS_FIELD ( lathe::text_3d, wrap, .least = 0.0, .tip = "How wide a line may be before it breaks; 0 never breaks it" ),
		ROWS_FIELD ( lathe::text_3d, align, .names = rows_names < lathe::letters_side > ( ), .tip = "Where the entity is on each line" ),
		ROWS_FIELD ( lathe::text_3d, solid, .tip = "Things stand on it and run into it" ),
		ROWS_FIELD ( lathe::text_3d, spare, .spare = true )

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