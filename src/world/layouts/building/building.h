#pragma once

#include "world/layouts/drawing/drawing.h"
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
	inline constexpr const char* rows_words < lathe::rows_kind > [ ] = { "line", "grid", "ring", "path" };

	template < >
	inline constexpr field_row rows_fields < lathe::rows_3d > [ ] = {

		ROWS_FIELD ( lathe::rows_3d, file, .asset = TYPES_ASSET_MODEL, .tip = "The model that is repeated; empty takes the plain shape" ),
		ROWS_FIELD ( lathe::rows_3d, along, .tip = "The entity whose path_3d the copies follow in the path kind; none takes the path on this entity" ),
		ROWS_FIELD ( lathe::rows_3d, kind, .names = rows_names < lathe::rows_kind > ( ), .tip = "How the copies stand: in a line, a grid, a ring or along a path" ),
		ROWS_FIELD ( lathe::rows_3d, count, .least = 0.0, .most = 8192.0, .tip = "How many copies a line, ring or path has" ),
		ROWS_FIELD ( lathe::rows_3d, across, .least = 1.0, .most = 1024.0, .tip = "How many copies a grid has across, up and deep; at most 8192 in all" ),
		ROWS_FIELD ( lathe::rows_3d, shape, .names = rows_names < lathe::mesh_3d_shape > ( ), .tip = "The plain shape that is repeated when there is no file" ),
		ROWS_FIELD ( lathe::rows_3d, step, .tip = "From one copy of a line to the next, and the room between the copies of a grid" ),
		ROWS_FIELD ( lathe::rows_3d, turn_step, .tip = "How far each copy is turned beyond the one before it, in degrees about x, y and z" ),
		ROWS_FIELD ( lathe::rows_3d, grow, .least = 0.01, .tip = "How large each copy is beside the one before it; 1 keeps them the same" ),
		ROWS_FIELD ( lathe::rows_3d, radius, .least = 0.0, .tip = "How far the copies of a ring stand from the entity" ),
		ROWS_FIELD ( lathe::rows_3d, arc, .least = -360.0, .most = 360.0, .tip = "How much of a full ring they fill, in degrees" ),
		ROWS_FIELD ( lathe::rows_3d, mess, .tip = "How far each copy is moved at random at most" ),
		ROWS_FIELD ( lathe::rows_3d, mess_turn, .tip = "How far each copy is turned at random at most, in degrees" ),
		ROWS_FIELD ( lathe::rows_3d, mess_size, .least = 0.0, .most = 1.0, .tip = "How much larger or smaller each copy is at random at most" ),
		ROWS_FIELD ( lathe::rows_3d, seed, .tip = "Another number places the random part another way" ),
		ROWS_FIELD ( lathe::rows_3d, color, .color = true, .tip = "The color of the first copy" ),
		ROWS_FIELD ( lathe::rows_3d, color_end, .color = true, .tip = "The color of the last copy; the ones between are mixed" ),
		ROWS_FIELD ( lathe::rows_3d, middle, .tip = "Lines and grids have the entity in their middle instead of at their first copy" ),
		ROWS_FIELD ( lathe::rows_3d, face, .tip = "The copies of a ring look outward and those along a path look along it" ),
		ROWS_FIELD ( lathe::rows_3d, spare, .spare = true )

	};

	template < >
	inline constexpr const char* rows_words < lathe::push_shape > [ ] = { "ball", "box", "all" };

	template < >
	inline constexpr field_row rows_fields < lathe::push_3d > [ ] = {

		ROWS_FIELD ( lathe::push_3d, only, .tip = "The one entity with rows_3d it acts on; none acts on every one it reaches" ),
		ROWS_FIELD ( lathe::push_3d, shape, .names = rows_names < lathe::push_shape > ( ), .tip = "Where it acts: inside a ball, inside a box or everywhere" ),
		ROWS_FIELD ( lathe::push_3d, size, .least = 0.01, .tip = "How wide, tall and deep the ball or box is, turned and sized with the entity" ),
		ROWS_FIELD ( lathe::push_3d, soft, .least = 0.0, .most = 1.0, .tip = "How much of the way to its middle it fades in; 0 acts in full up to its edge" ),
		ROWS_FIELD ( lathe::push_3d, wave, .least = 0.0, .tip = "How many waves for each meter along its x it acts in; 0 acts evenly" ),
		ROWS_FIELD ( lathe::push_3d, speed, .tip = "How many waves pass each second" ),
		ROWS_FIELD ( lathe::push_3d, mess, .least = 0.0, .most = 1.0, .tip = "How much its strength differs from copy to copy" ),
		ROWS_FIELD ( lathe::push_3d, move, .tip = "How far it moves the copies, in its own directions" ),
		ROWS_FIELD ( lathe::push_3d, away, .tip = "How far it moves them away from its middle; below 0 pulls them in" ),
		ROWS_FIELD ( lathe::push_3d, turn, .tip = "How far it turns them, in degrees about its x, y and z" ),
		ROWS_FIELD ( lathe::push_3d, grow, .least = 0.0, .tip = "How large it makes them; 1 leaves their size, 0 hides them" ),
		ROWS_FIELD ( lathe::push_3d, tint, .color = true, .tip = "The color it gives them; the last number says how much of it" )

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