#include "workshop/tiles/tiles.h"
#include "workshop/journal/journal.h"
#include "workshop/making/making.h"
#include "play/tiling/tiling.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::tiles_register ( action_registry& registry ) {

	const argument_row map = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the tile map, as @id", .required = true };
	const argument_row tile = { .name = "tile", .kind = argument_kind::WHOLE, .tip = "The tile to lay: n shows cell n - 1 of the map's sheet, 0 erases", .required = true, .least = 0.0, .most = 65535.0 };
	const action_row rows [ ] = {
		{
			.name = "tiles_paint",
			.title = "Paint tiles",
			.description = "Lays one tile over a rectangle of a tile map's cells, or erases them with tile 0. It is one step.",
			.keywords = "tile tilemap paint draw lay place brush rectangle erase",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = tiles_paint,
			.arguments = {
				map,
				{ .name = "x", .kind = argument_kind::WHOLE, .tip = "The first column, counted from 0 at the left", .required = true },
				{ .name = "y", .kind = argument_kind::WHOLE, .tip = "The first row, counted from 0 at the bottom", .required = true },
				tile,
				{ .name = "width", .kind = argument_kind::WHOLE, .tip = "How many columns to lay it across", .fallback = "1" },
				{ .name = "height", .kind = argument_kind::WHOLE, .tip = "How many rows to lay it up", .fallback = "1" }
			}
		},
		{
			.name = "tiles_fill",
			.title = "Fill tiles",
			.description = "Lays one tile over every cell joined to the starting one, side by side, that holds the same tile as it, empty cells included. It is one step.",
			.keywords = "tile tilemap fill flood bucket area region",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = tiles_fill,
			.arguments = {
				map,
				{ .name = "x", .kind = argument_kind::WHOLE, .tip = "The column to start from", .required = true },
				{ .name = "y", .kind = argument_kind::WHOLE, .tip = "The row to start from", .required = true },
				tile
			}
		},
		{
			.name = "tiles_rules",
			.title = "Make tile rules",
			.description = "Writes a new .tiles file, which says how tiles blend, move and collide, and has a tile map use it.",
			.keywords = "tile tilemap rule autotile blend animated collision file new",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = tiles_rules,
			.arguments = {
				map,
				{ .name = "path", .tip = "The .tiles file to write in the game's folder, relative to it; it must not exist yet", .required = true }
			}
		},
		{
			.name = "tiles_pick",
			.title = "Pick tile",
			.description = "Chooses the tile the brush and the fill lay in the 2D scene view, and takes up the brush if the eraser was in hand.",
			.keywords = "tile palette choose select swatch",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = tiles_pick,
			.arguments = {
				{ .name = "tile", .kind = argument_kind::WHOLE, .tip = "The tile to paint with, from 1", .required = true, .least = 1.0, .most = 65535.0 },
				{ .name = "across", .kind = argument_kind::WHOLE, .tip = "How many tiles of the sheet to take side by side as a stamp", .fallback = "1", .least = 1.0, .most = TILEWORK_STAMP_SIDE },
				{ .name = "down", .kind = argument_kind::WHOLE, .tip = "How many of the sheet's rows to take, downward from the tile", .fallback = "1", .least = 1.0, .most = TILEWORK_STAMP_SIDE },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity whose sheet it is, needed for more than one tile" }
			}
		},
		{
			.name = "tiles_brush",
			.title = "Tile brush",
			.description = "Paints the picked tile into the selected tile map where the pointer drags in the 2D scene view.",
			.menu = "Edit/Brushes/Tile brush",
			.shortcut = "B",
			.keywords = "tile tilemap paint brush pencil draw",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = tiles_tool_paint
		},
		{
			.name = "tiles_eraser",
			.title = "Tile eraser",
			.description = "Empties the cells of the selected tile map where the pointer drags in the 2D scene view.",
			.menu = "Edit/Brushes/Tile eraser",
			.shortcut = "D",
			.keywords = "tile tilemap erase eraser clear remove",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = tiles_tool_erase
		},
		{
			.name = "tiles_bucket",
			.title = "Tile fill",
			.description = "Fills the joined cells under a click with the picked tile in the selected tile map in the 2D scene view.",
			.menu = "Edit/Brushes/Tile fill",
			.shortcut = "G",
			.keywords = "tile tilemap fill flood bucket",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = tiles_tool_fill
		}
	};

	actions_rows ( registry, rows );

}

world::entity workshop::tiles_map ( action_context& at, const action_values& given, action_result& out, uint64_t& id ) {

	id = actions_id ( given.get ( "id" ) );

	world::entity one = journal_entity ( *at.doc, id );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return world::entity ( );

	}

	if ( at.doc->in->types.tile_map_2d < 0 || !world::world_has ( *at.doc->in, one, at.doc->in->types.tile_map_2d ) ) {

		out.message = stock::text ( "the entity has no tile_map_2d" );

		return world::entity ( );

	}

	return one;

}

bool workshop::tiles_whole ( const action_values& given, const char* name, int64_t fallback, int64_t& out ) {

	const char* value = given.get ( name );

	out = fallback;

	if ( !value || !value [ 0 ] )
		return true;

	return stock::scan_number ( value, stock::text ( value ).size ( ), out ).fine;

}

bool workshop::tiles_paint ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = tiles_map ( at, given, out, id );
	int64_t x = 0;
	int64_t y = 0;
	int64_t tile = 0;
	int64_t wide = 1;
	int64_t high = 1;
	play::tiling_map map;

	if ( !one.valid ( ) )
		return false;

	if ( !tiles_whole ( given, "x", 0, x ) || !tiles_whole ( given, "y", 0, y ) || !tiles_whole ( given, "tile", 0, tile ) || !tiles_whole ( given, "width", 1, wide ) || !tiles_whole ( given, "height", 1, high ) || wide < 1 || high < 1 || wide * high > TILES_RECT_MOST ) {

		out.message = stock::text ( "x, y, width and height must be whole numbers, the width and height at least 1" );

		return false;

	}

	play::tiling_read ( *at.doc->in, one, map );

	if ( x < 0 || y < 0 || x + wide > map.width || y + high > map.height ) {

		out.message = stock::writer ( ).add ( "the cells must be inside the map, " ).number ( map.width ).add ( " across and " ).number ( map.height ).add ( " up" ).take ( );

		return false;

	}

	stock::text before = journal_capture ( *at.doc->in, one, at.doc->in->types.tile_map_2d );

	play::tiling_lay ( *at.doc->in, one, static_cast < int32_t > ( x ), static_cast < int32_t > ( y ), static_cast < uint32_t > ( wide ), static_cast < uint32_t > ( high ), static_cast < uint32_t > ( tile ) );
	journal_record ( *at.doc, id, at.doc->in->types.tile_map_2d, before, "Paint tiles" );
	out.message = stock::writer ( ).add ( tile == 0 ? "erased " : "painted " ).number ( wide * high ).add ( wide * high == 1 ? " cell" : " cells" ).take ( );

	return true;

}

bool workshop::tiles_fill ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = tiles_map ( at, given, out, id );
	int64_t x = 0;
	int64_t y = 0;
	int64_t tile = 0;
	play::tiling_map map;

	if ( !one.valid ( ) )
		return false;

	if ( !tiles_whole ( given, "x", 0, x ) || !tiles_whole ( given, "y", 0, y ) || !tiles_whole ( given, "tile", 0, tile ) ) {

		out.message = stock::text ( "x, y and tile must be whole numbers" );

		return false;

	}

	play::tiling_read ( *at.doc->in, one, map );

	if ( x < 0 || y < 0 || x >= map.width || y >= map.height ) {

		out.message = stock::writer ( ).add ( "the cell must be inside the map, " ).number ( map.width ).add ( " across and " ).number ( map.height ).add ( " up" ).take ( );

		return false;

	}

	stock::text before = journal_capture ( *at.doc->in, one, at.doc->in->types.tile_map_2d );
	int32_t count = tiles_flood ( *at.doc->in, one, static_cast < int32_t > ( x ), static_cast < int32_t > ( y ), { static_cast < uint32_t > ( tile ) } );

	journal_record ( *at.doc, id, at.doc->in->types.tile_map_2d, before, "Fill tiles" );
	out.message = stock::writer ( ).add ( "filled " ).number ( count ).add ( count == 1 ? " cell" : " cells" ).take ( );

	return true;

}

bool workshop::tiles_rules ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	stock::text relative;
	stock::text full;

	if ( !tiles_map ( at, given, out, id ).valid ( ) || !making_file ( at, given.get ( "path" ), ".tiles", "lathe tiles 1\n", relative, full, out ) )
		return false;

	play::tilework_forget ( full );

	return journal_set ( *at.doc, id, "tile_map_2d.rules", actions_quoted ( relative ).get ( ) );

}

bool workshop::tiles_pick ( action_context& at, const action_values& given, action_result& out ) {

	int64_t tile = 0;
	int64_t across = 1;
	int64_t down = 1;
	uint64_t id = 0;
	play::tiling_map map;
	play::tilework_stamp made;

	tiles_whole ( given, "tile", 1, tile );
	tiles_whole ( given, "across", 1, across );
	tiles_whole ( given, "down", 1, down );

	if ( across > 1 || down > 1 ) {

		world::entity one = at.doc ? tiles_map ( at, given, out, id ) : world::entity ( );

		if ( !one.valid ( ) || !play::tiling_read ( *at.doc->in, one, map ) )
			return false;

		if ( !stamps_sheet ( map, static_cast < uint32_t > ( tile ), static_cast < int32_t > ( across ), static_cast < int32_t > ( down ), made ) ) {

			out.message = stock::writer ( ).add ( "the tiles must be on the sheet, " ).number ( map.columns ).add ( " across and " ).number ( map.rows ).add ( " down" ).take ( );

			return false;

		}

		stamps_hold ( *at.brush, made );
		out.message = stock::writer ( ).add ( "painting with " ).number ( across ).add ( " by " ).number ( down ).add ( " tiles" ).take ( );

		return true;

	}

	at.brush->tile = static_cast < uint32_t > ( tile );
	at.brush->stamp = play::tilework_stamp ( );

	if ( at.brush->tool != BRUSHES_FILL )
		at.brush->tool = BRUSHES_PAINT;

	out.message = stock::writer ( ).add ( "painting with tile " ).number ( tile ).take ( );

	return true;

}

bool workshop::tiles_tool_paint ( action_context& at, const action_values& given, action_result& out ) {

	return tiles_tool_set ( at, BRUSHES_PAINT, out );

}

bool workshop::tiles_tool_erase ( action_context& at, const action_values& given, action_result& out ) {

	return tiles_tool_set ( at, BRUSHES_ERASE, out );

}

bool workshop::tiles_tool_fill ( action_context& at, const action_values& given, action_result& out ) {

	return tiles_tool_set ( at, BRUSHES_FILL, out );

}

bool workshop::tiles_tool_set ( action_context& at, int32_t tool, action_result& out ) {

	const char* names [ 5 ] = { "", "the tile brush", "the tile eraser", "the tile fill", "the take tool" };

	at.brush->tool = at.brush->tool == tool ? BRUSHES_NONE : tool;
	out.message = stock::text ( at.brush->tool == BRUSHES_NONE ? "back to selecting and moving" : stock::writer ( ).add ( "holding " ).add ( names [ tool ] ).get ( ) );

	return true;

}

int32_t workshop::tiles_flood ( world::world& in, world::entity one, int32_t x, int32_t y, const tile_source& source ) {

	play::tiling_map map;

	if ( !play::tiling_read ( in, one, map ) )
		return 0;

	const play::tilework_rules* rules = play::tiling_rules ( map );
	uint32_t target = play::tiling_at ( map, x, y );
	int32_t blend = rules ? play::tilework_of ( *rules, target ).blend : TILEWORK_NONE;
	bool laid = rules && blend != TILEWORK_NONE && !source.stamp && play::tilework_of ( *rules, source.tile ).blend == blend;
	stock::list < int32_t > waiting;
	stock::list < uint8_t > seen;
	int32_t wide = static_cast < int32_t > ( map.width );
	int32_t high = static_cast < int32_t > ( map.height );
	int32_t count = 0;
	int32_t low_x = x;
	int32_t low_y = y;
	int32_t high_x = x;
	int32_t high_y = y;

	if ( ( !source.stamp && target == source.tile ) || laid || x < 0 || y < 0 || x >= wide || y >= high )
		return 0;

	seen.fill ( wide * high, 0 );
	waiting.push ( y * wide + x );
	seen [ y * wide + x ] = 1;

	while ( !waiting.empty ( ) && count < TILES_FILL_MOST ) {

		int32_t at = waiting.back ( );
		int32_t cx = at % wide;
		int32_t cy = at / wide;

		waiting.pop ( );

		uint32_t value = stamps_value ( source, cx, cy );

		if ( value || !source.stamp )
			count += play::tiling_set ( in, one, cx, cy, value ) ? 1 : 0;

		low_x = stock::min ( low_x, cx );
		low_y = stock::min ( low_y, cy );
		high_x = stock::max ( high_x, cx );
		high_y = stock::max ( high_y, cy );
		play::tiling_read ( in, one, map );

		for ( int32_t s = 0; s < TILEWORK_ROWS * TILEWORK_ACROSS_MOST; s++ ) {

			int32_t row = s / TILEWORK_ACROSS_MOST;
			int32_t column = s % TILEWORK_ACROSS_MOST;
			int32_t nx = cx;
			int32_t ny = cy;
			bool corner = row != 1 && column != 1 && !play::tiling_hex ( map );

			if ( corner || !play::tiling_neighbor ( map, row, column, nx, ny ) || nx < 0 || ny < 0 || nx >= wide || ny >= high || seen [ ny * wide + nx ] )
				continue;

			uint32_t held = play::tiling_at ( map, nx, ny );

			if ( held != target && ( blend == TILEWORK_NONE || play::tilework_of ( *rules, held ).blend != blend ) )
				continue;

			seen [ ny * wide + nx ] = 1;
			waiting.push ( ny * wide + nx );

		}

	}

	play::tiling_refit ( in, one, low_x, low_y, high_x + 1, high_y + 1 );

	return count;

}

int32_t workshop::tiles_line ( world::world& in, world::entity one, int32_t from_x, int32_t from_y, int32_t to_x, int32_t to_y, const tile_source& source ) {

	int32_t steps = stock::max ( stock::abs ( to_x - from_x ), stock::abs ( to_y - from_y ) );
	int32_t count = 0;

	for ( int32_t i = 0; i <= steps; i++ ) {

		double share = steps > 0 ? static_cast < double > ( i ) / static_cast < double > ( steps ) : 0.0;
		int32_t x = static_cast < int32_t > ( stock::round ( from_x + ( to_x - from_x ) * share ) );
		int32_t y = static_cast < int32_t > ( stock::round ( from_y + ( to_y - from_y ) * share ) );

		count += stamps_dab ( in, one, x, y, source );

	}

	return count;

}