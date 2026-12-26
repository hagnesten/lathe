#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::shape_2d_kind > [ ] = { "box", "circle" };

	template < >
	inline constexpr const char* rows_words < lathe::light_2d_kind > [ ] = { "point", "global", "spot", "area", "sun" };

	template < >
	inline constexpr const char* rows_words < lathe::shadow_2d_source > [ ] = { "sprite", "collider", "none" };

	template < >
	inline constexpr const char* rows_words < lathe::grid_2d_kind > [ ] = { "square", "diamond", "hex_rows", "hex_columns" };

	template < >
	inline constexpr const char* rows_words < lathe::stretch_2d_fill > [ ] = { "stretch", "repeat", "whole" };

	template < >
	inline constexpr const char* rows_words < lathe::object_2d_shape > [ ] = { "rectangle", "ellipse", "point", "polygon", "polyline", "tile", "text" };

	template < >
	inline constexpr field_row rows_fields < lathe::shape_2d > [ ] = {

		ROWS_FIELD ( lathe::shape_2d, kind, .names = rows_names < lathe::shape_2d_kind > ( ) ),
		ROWS_FIELD ( lathe::shape_2d, color, .color = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::camera_2d > [ ] = {

		ROWS_FIELD ( lathe::camera_2d, height, .tip = "Units of the world shown top to bottom" ),
		ROWS_FIELD ( lathe::camera_2d, background, .color = true, .tip = "The color behind everything; clear draws nothing" ),
		ROWS_FIELD ( lathe::camera_2d, pixels, .tip = "For pixel art, how many art pixels make one unit; 0 is off" ),
		ROWS_FIELD ( lathe::camera_2d, view, .tip = "The part of the window it fills: left, top, width and height, each from 0 to 1" ),
		ROWS_FIELD ( lathe::camera_2d, coarse, .tip = "With pixels set, draws at the art's own resolution, so what is turned or stretched keeps to the art's pixels, and scrolls by whole screen pixels" ),
		ROWS_FIELD ( lathe::camera_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::sprite_2d > [ ] = {

		ROWS_FIELD ( lathe::sprite_2d, picture, .asset = TYPES_ASSET_PICTURE ),
		ROWS_FIELD ( lathe::sprite_2d, color, .color = true ),
		ROWS_FIELD ( lathe::sprite_2d, size, .tip = "Width and height, in units" ),
		ROWS_FIELD ( lathe::sprite_2d, pivot, .tip = "The point of the picture on the entity's place: 0, 0 is the bottom left, 1, 1 the top right" ),
		ROWS_FIELD ( lathe::sprite_2d, frame, .tip = "The cell of the sheet to show" ),
		ROWS_FIELD ( lathe::sprite_2d, columns, .tip = "Cells across the sheet" ),
		ROWS_FIELD ( lathe::sprite_2d, rows, .tip = "Cells down the sheet" ),
		ROWS_FIELD ( lathe::sprite_2d, flip_x ),
		ROWS_FIELD ( lathe::sprite_2d, flip_y ),
		ROWS_FIELD ( lathe::sprite_2d, smooth ),
		ROWS_FIELD ( lathe::sprite_2d, spare, .spare = true ),
		ROWS_FIELD ( lathe::sprite_2d, normals, .asset = TYPES_ASSET_PICTURE, .tip = "A normal map, so 2D lights shape the picture" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::stretch_2d > [ ] = {

		ROWS_FIELD ( lathe::stretch_2d, cut, .least = 0.0, .most = 1.0, .tip = "The shares of the picture that keep their size: left, bottom, right and top" ),
		ROWS_FIELD ( lathe::stretch_2d, art, .tip = "The size of the whole picture where nothing is stretched, in units" ),
		ROWS_FIELD ( lathe::stretch_2d, fill, .names = rows_names < lathe::stretch_2d_fill > ( ), .tip = "What fills the length between the kept parts: one piece stretched, pieces repeated and cut off, or whole pieces made to fit" ),
		ROWS_FIELD ( lathe::stretch_2d, hollow, .tip = "Leaves the middle out, for a frame" ),
		ROWS_FIELD ( lathe::stretch_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::order_2d > [ ] = {

		ROWS_FIELD ( lathe::order_2d, layer, .tip = "Higher layers draw over lower ones, whatever their depth; it adds to the layers of the parents" ),
		ROWS_FIELD ( lathe::order_2d, axis, .tip = "What lies farther this way draws behind, among things as deep: 0, 1 puts what stands lower in front; 0, 0 is off" ),
		ROWS_FIELD ( lathe::order_2d, foot, .tip = "The point the axis goes by, from the entity's place, such as the feet of a figure" ),
		ROWS_FIELD ( lathe::order_2d, together, .tip = "Draws this entity and all under it as one, with nothing else in between" ),
		ROWS_FIELD ( lathe::order_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::stencil_2d > [ ] = {

		ROWS_FIELD ( lathe::stencil_2d, edge, .least = 0.0, .most = 1.0, .tip = "0 cuts as softly as the drawing's own alpha; above 0, what is at least this opaque counts as whole and the rest as nothing" ),
		ROWS_FIELD ( lathe::stencil_2d, shown, .tip = "Whether the drawing is seen itself besides cutting others" ),
		ROWS_FIELD ( lathe::stencil_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::cut_2d > [ ] = {

		ROWS_FIELD ( lathe::cut_2d, by, .tip = "The entity with a stencil_2d whose drawing cuts this one and all under it" ),
		ROWS_FIELD ( lathe::cut_2d, outside, .tip = "Shows what lies outside the stencil instead of inside it" ),
		ROWS_FIELD ( lathe::cut_2d, trims, .tip = "The hidden parts cast no 2D shadow either; off, the whole casts as if it were not cut" ),
		ROWS_FIELD ( lathe::cut_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::ribbon_2d > [ ] = {

		ROWS_FIELD ( lathe::ribbon_2d, edge, .asset = TYPES_ASSET_PICTURE, .tip = "The picture laid along the entity's outline_2d, its top on the outside" ),
		ROWS_FIELD ( lathe::ribbon_2d, fill, .asset = TYPES_ASSET_PICTURE, .tip = "The picture repeated inside a closed outline" ),
		ROWS_FIELD ( lathe::ribbon_2d, color, .color = true ),
		ROWS_FIELD ( lathe::ribbon_2d, width, .tip = "How thick the edge is, in units" ),
		ROWS_FIELD ( lathe::ribbon_2d, length, .tip = "How far along the outline the edge's picture reaches before it starts over, in units" ),
		ROWS_FIELD ( lathe::ribbon_2d, outside, .least = 0.0, .most = 1.0, .tip = "How much of the edge lies outside the outline: 0 none, 1 all" ),
		ROWS_FIELD ( lathe::ribbon_2d, tile, .tip = "The size of one repeat of the fill, in units" ),
		ROWS_FIELD ( lathe::ribbon_2d, fits, .tip = "Whether an open edge's repeats are stretched a little to end with a whole one; a closed one's always are" ),
		ROWS_FIELD ( lathe::ribbon_2d, smooth ),
		ROWS_FIELD ( lathe::ribbon_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::flipbook > [ ] = {

		ROWS_FIELD ( lathe::flipbook, first ),
		ROWS_FIELD ( lathe::flipbook, count ),
		ROWS_FIELD ( lathe::flipbook, rate ),
		ROWS_FIELD ( lathe::flipbook, time ),
		ROWS_FIELD ( lathe::flipbook, loop ),
		ROWS_FIELD ( lathe::flipbook, playing ),
		ROWS_FIELD ( lathe::flipbook, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::cels_2d > [ ] = {

		ROWS_FIELD ( lathe::cels_2d, sheet, .asset = TYPES_ASSET_CELS, .tip = "A .cels file: the cells, looks and clips of a sprite sheet" ),
		ROWS_FIELD ( lathe::cels_2d, first, .tip = "The clip it starts with; empty is the file's first" ),
		ROWS_FIELD ( lathe::cels_2d, wears, .tip = "The look it starts with; empty is the one a parent wears, or else the file's first" ),
		ROWS_FIELD ( lathe::cels_2d, clip, .tip = "The clip a script set, as event_key of its name; 0 is the first" ),
		ROWS_FIELD ( lathe::cels_2d, look, .tip = "The look a script set, as event_key of its name; 0 is the first" ),
		ROWS_FIELD ( lathe::cels_2d, time, .tip = "Seconds into the clip" ),
		ROWS_FIELD ( lathe::cels_2d, speed, .tip = "How fast it plays; 2 is twice as fast, 0 stands still" ),
		ROWS_FIELD ( lathe::cels_2d, playing ),
		ROWS_FIELD ( lathe::cels_2d, spare, .spare = true ),
		ROWS_FIELD ( lathe::cels_2d, cell, .tip = "The cell a script shows, as event_key of its name; 0 is the one below" ),
		ROWS_FIELD ( lathe::cels_2d, leaving, .tip = "Kept by the engine: the clip that fades out" ),
		ROWS_FIELD ( lathe::cels_2d, left, .tip = "Kept by the engine: seconds into the clip that fades out" ),
		ROWS_FIELD ( lathe::cels_2d, blend, .tip = "Kept by the engine: seconds the fade from one clip to the next takes" ),
		ROWS_FIELD ( lathe::cels_2d, passed, .tip = "Kept by the engine: seconds of the fade that are over" ),
		ROWS_FIELD ( lathe::cels_2d, shows, .tip = "The one cell it shows, by its name, in place of a clip; empty plays the clip" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::peg_2d > [ ] = {

		ROWS_FIELD ( lathe::peg_2d, point, .tip = "The named point of the parent's cel sheet this entity stays on" ),
		ROWS_FIELD ( lathe::peg_2d, turns, .tip = "Whether it turns the way the point does; it needs a rotation_2d" ),
		ROWS_FIELD ( lathe::peg_2d, mirrors, .tip = "Whether its own sprite is mirrored when the parent's is flipped" ),
		ROWS_FIELD ( lathe::peg_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::cels_event_2d > [ ] = {

		ROWS_FIELD ( lathe::cels_event_2d, who ),
		ROWS_FIELD ( lathe::cels_event_2d, clip ),
		ROWS_FIELD ( lathe::cels_event_2d, key ),
		ROWS_FIELD ( lathe::cels_event_2d, time ),
		ROWS_FIELD ( lathe::cels_event_2d, ended ),
		ROWS_FIELD ( lathe::cels_event_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::tile_map_2d > [ ] = {

		ROWS_FIELD ( lathe::tile_map_2d, picture, .asset = TYPES_ASSET_PICTURE ),
		ROWS_FIELD ( lathe::tile_map_2d, cells ),
		ROWS_FIELD ( lathe::tile_map_2d, color, .color = true ),
		ROWS_FIELD ( lathe::tile_map_2d, cell, .tip = "The size of one tile, in units" ),
		ROWS_FIELD ( lathe::tile_map_2d, columns, .tip = "Tiles across the sheet" ),
		ROWS_FIELD ( lathe::tile_map_2d, rows, .tip = "Tiles down the sheet" ),
		ROWS_FIELD ( lathe::tile_map_2d, width, .tip = "Tiles across the map" ),
		ROWS_FIELD ( lathe::tile_map_2d, height, .tip = "Tiles down the map" ),
		ROWS_FIELD ( lathe::tile_map_2d, smooth ),
		ROWS_FIELD ( lathe::tile_map_2d, solid, .tip = "Bodies collide with the painted tiles" ),
		ROWS_FIELD ( lathe::tile_map_2d, joined, .tip = "A solid map collides as one outline around its tiles, so bodies slide over the places where tiles meet" ),
		ROWS_FIELD ( lathe::tile_map_2d, placed, .tip = "Kept by the engine: the patterns its tiles place stand in the world", .hidden = true ),
		ROWS_FIELD ( lathe::tile_map_2d, layer ),
		ROWS_FIELD ( lathe::tile_map_2d, rules, .asset = TYPES_ASSET_TILES, .tip = "A .tiles file that says how tiles blend, move and collide" ),
		ROWS_FIELD ( lathe::tile_map_2d, art, .tip = "The size a tile's picture is drawn at, in units; 0, 0 is the size of a cell" ),
		ROWS_FIELD ( lathe::tile_map_2d, grid, .names = rows_names < lathe::grid_2d_kind > ( ), .tip = "Square cells, diamonds seen from a corner, or hexagons in rows or in columns" ),
		ROWS_FIELD ( lathe::tile_map_2d, spare_end, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::tile_object_2d > [ ] = {

		ROWS_FIELD ( lathe::tile_object_2d, map ),
		ROWS_FIELD ( lathe::tile_object_2d, x, .tip = "The cell of the map it came from, counted from the left" ),
		ROWS_FIELD ( lathe::tile_object_2d, y, .tip = "The row of that cell, counted from the bottom" ),
		ROWS_FIELD ( lathe::tile_object_2d, tile, .tip = "The tile that placed it. It goes when the cell holds another tile" ),
		ROWS_FIELD ( lathe::tile_object_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::lay_2d > [ ] = {

		ROWS_FIELD ( lathe::lay_2d, map ),
		ROWS_FIELD ( lathe::lay_2d, x ),
		ROWS_FIELD ( lathe::lay_2d, y ),
		ROWS_FIELD ( lathe::lay_2d, tile ),
		ROWS_FIELD ( lathe::lay_2d, width ),
		ROWS_FIELD ( lathe::lay_2d, height ),
		ROWS_FIELD ( lathe::lay_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::light_2d > [ ] = {

		ROWS_FIELD ( lathe::light_2d, kind, .names = rows_names < lathe::light_2d_kind > ( ) ),
		ROWS_FIELD ( lathe::light_2d, color, .color = true ),
		ROWS_FIELD ( lathe::light_2d, intensity ),
		ROWS_FIELD ( lathe::light_2d, radius, .tip = "How far the light reaches, in units; for a sun, how long its shadows are", .shown_for = ~( 1u << lathe::LIGHT_2D_GLOBAL ) ),
		ROWS_FIELD ( lathe::light_2d, shadows, .tip = "Whether solid tile maps and 2D colliders cast shadows from this light", .shown_for = ~( 1u << lathe::LIGHT_2D_GLOBAL ) ),
		ROWS_FIELD ( lathe::light_2d, spare, .spare = true ),
		ROWS_FIELD ( lathe::light_2d, height, .tip = "How far above the picture the light stands; it matters for sprites with normals", .shown_for = ~( 1u << lathe::LIGHT_2D_GLOBAL ) ),
		ROWS_FIELD ( lathe::light_2d, soft, .tip = "The radius of the light itself, in units; larger makes softer shadow edges", .shown_for = 1u << lathe::LIGHT_2D_POINT | 1u << lathe::LIGHT_2D_SPOT | 1u << lathe::LIGHT_2D_SUN ),
		ROWS_FIELD ( lathe::light_2d, cone, .least = 1.0, .most = 360.0, .tip = "Degrees across a spot's whole cone", .shown_for = 1u << lathe::LIGHT_2D_SPOT ),
		ROWS_FIELD ( lathe::light_2d, inner, .least = 0.0, .most = 359.0, .tip = "Degrees across the part of a spot that is fully lit", .shown_for = 1u << lathe::LIGHT_2D_SPOT ),
		ROWS_FIELD ( lathe::light_2d, size, .tip = "Width and height of an area light, in units", .shown_for = 1u << lathe::LIGHT_2D_AREA ),
		ROWS_FIELD ( lathe::light_2d, picture, .asset = TYPES_ASSET_PICTURE, .tip = "A picture that shapes the light", .shown_for = 1u << lathe::LIGHT_2D_POINT | 1u << lathe::LIGHT_2D_SPOT | 1u << lathe::LIGHT_2D_AREA ),
		ROWS_FIELD ( lathe::light_2d, code, .asset = TYPES_ASSET_SHINE, .tip = "A .shade file whose shine and shadow functions say how the light falls off and how its shadows look", .shown_for = ~( 1u << lathe::LIGHT_2D_GLOBAL ) ),
		ROWS_FIELD ( lathe::light_2d, own, .tip = "Four numbers of this light alone, for its code to read", .shown_for = ~( 1u << lathe::LIGHT_2D_GLOBAL ) )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::material_2d > [ ] = {

		ROWS_FIELD ( lathe::material_2d, file, .asset = TYPES_ASSET_MATERIAL, .tip = "The .material file whose color, glow and code change how the entity is drawn" ),
		ROWS_FIELD ( lathe::material_2d, own, .tip = "Four numbers of this entity alone, for the code of its material to read" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::shadow_2d > [ ] = {

		ROWS_FIELD ( lathe::shadow_2d, from, .names = rows_names < lathe::shadow_2d_source > ( ), .tip = "What casts the shadow: the sprite's own outline, the entity's collider or tiles, or nothing" ),
		ROWS_FIELD ( lathe::shadow_2d, tolerance, .least = 0.25, .most = 64.0, .tip = "How far the outline may stray from the sprite's edge, in pixels of its picture; larger is simpler", .shown_for = 1u << lathe::SHADOW_2D_SPRITE )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::glow_2d > [ ] = {

		ROWS_FIELD ( lathe::glow_2d, color, .color = true, .tip = "The light it gives off, times its own colors" ),
		ROWS_FIELD ( lathe::glow_2d, intensity, .least = 0.0, .most = 64.0, .tip = "How bright it glows; at 0 it only stops and returns light" ),
		ROWS_FIELD ( lathe::glow_2d, bounce, .least = 0.0, .most = 1.0, .tip = "The share of the light falling on it that it returns" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::flood_2d > [ ] = {

		ROWS_FIELD ( lathe::flood_2d, strength, .least = 0.0, .most = 16.0, .tip = "Multiplies the light that spreads; at 0 none does" ),
		ROWS_FIELD ( lathe::flood_2d, sky, .color = true, .tip = "The light that comes in from outside the view, on every side" ),
		ROWS_FIELD ( lathe::flood_2d, depth, .tip = "How far light reaches into solid things before it has faded, in units" ),
		ROWS_FIELD ( lathe::flood_2d, pixels, .least = 1.0, .most = 16.0, .tip = "Light is worked out once for this many pixels each way; more is faster and softer" ),
		ROWS_FIELD ( lathe::flood_2d, bounces, .least = 1.0, .most = 2.0, .tip = "How often light comes back from what it falls on; 2 costs nearly twice as much" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::grains_2d > [ ] = {

		ROWS_FIELD ( lathe::grains_2d, kinds, .asset = TYPES_ASSET_GRAINS, .tip = "A .grains file that says what the grains are; empty uses the engine's own kinds" ),
		ROWS_FIELD ( lathe::grains_2d, start, .tip = "Kept by the editor: the grains the field starts with" ),
		ROWS_FIELD ( lathe::grains_2d, cells, .tip = "Kept by the engine: the grains as they are now" ),
		ROWS_FIELD ( lathe::grains_2d, width, .tip = "Cells across the field" ),
		ROWS_FIELD ( lathe::grains_2d, height, .tip = "Cells up the field" ),
		ROWS_FIELD ( lathe::grains_2d, pixels, .tip = "How many cells make one unit" ),
		ROWS_FIELD ( lathe::grains_2d, rate, .tip = "How many times a second the grains move" ),
		ROWS_FIELD ( lathe::grains_2d, waited, .tip = "Kept by the engine: the time since they last moved" ),
		ROWS_FIELD ( lathe::grains_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::pour_2d > [ ] = {

		ROWS_FIELD ( lathe::pour_2d, into ),
		ROWS_FIELD ( lathe::pour_2d, at ),
		ROWS_FIELD ( lathe::pour_2d, radius ),
		ROWS_FIELD ( lathe::pour_2d, kind ),
		ROWS_FIELD ( lathe::pour_2d, over ),
		ROWS_FIELD ( lathe::pour_2d, spare, .spare = true )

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