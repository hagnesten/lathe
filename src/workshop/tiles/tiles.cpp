#include "workshop/tiles/tiles.h"
#include "workshop/journal/journal.h"
#include "play/tiling/tiling.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::tiles_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;
	action_argument tile = actions_argument ( "tile", argument_kind::WHOLE, "The tile to lay: n shows cell n - 1 of the map's sheet, 0 erases", true, nullptr );

	tile.least = 0.0;
	tile.most = 65535.0;
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.journaled = true;
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity with the tile map, as @id", true, nullptr ) );
	made.arguments.push ( actions_argument ( "x", argument_kind::WHOLE, "The first column, counted from 0 at the left", true, nullptr ) );
	made.arguments.push ( actions_argument ( "y", argument_kind::WHOLE, "The first row, counted from 0 at the bottom", true, nullptr ) );
	made.arguments.push ( tile );
	made.arguments.push ( actions_argument ( "width", argument_kind::WHOLE, "How many columns to lay it across", false, "1" ) );
	made.arguments.push ( actions_argument ( "height", argument_kind::WHOLE, "How many rows to lay it up", false, "1" ) );
	made.name = stock::text ( "tiles_paint" );
	made.title = stock::text ( "Paint tiles" );
	made.description = stock::text ( "Lays one tile over a rectangle of a tile map's cells, or erases them with tile 0. It is one step." );
	made.keywords = stock::text ( "tile tilemap paint draw lay place brush rectangle erase" );
	made.run = tiles_paint;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity with the tile map, as @id", true, nullptr ) );
	made.arguments.push ( actions_argument ( "x", argument_kind::WHOLE, "The column to start from", true, nullptr ) );
	made.arguments.push ( actions_argument ( "y", argument_kind::WHOLE, "The row to start from", true, nullptr ) );
	made.arguments.push ( tile );
	made.name = stock::text ( "tiles_fill" );
	made.title = stock::text ( "Fill tiles" );
	made.description = stock::text ( "Lays one tile over every cell joined to the starting one, side by side, that holds the same tile as it, empty cells included. It is one step." );
	made.keywords = stock::text ( "tile tilemap fill flood bucket area region" );
	made.run = tiles_fill;
	actions_register ( registry, made, why );

	action_argument picked = actions_argument ( "tile", argument_kind::WHOLE, "The tile to paint with, from 1", true, nullptr );

	picked.least = 1.0;
	picked.most = 65535.0;
	made.arguments.clear ( );
	made.arguments.push ( picked );
	made.needs = ACTION_NEEDS_WINDOW;
	made.journaled = false;
	made.name = stock::text ( "tiles_pick" );
	made.title = stock::text ( "Pick tile" );
	made.description = stock::text ( "Chooses the tile the brush and the fill lay in the 2D scene view, and takes up the brush if the eraser was in hand." );
	made.keywords = stock::text ( "tile palette choose select swatch" );
	made.run = tiles_pick;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "tiles_brush" );
	made.title = stock::text ( "Tile brush" );
	made.description = stock::text ( "Paints the picked tile into the selected tile map where the pointer drags in the 2D scene view." );
	made.menu = stock::text ( "Edit/Tile brush" );
	made.keywords = stock::text ( "tile tilemap paint brush pencil draw" );
	made.shortcut = stock::text ( "B" );
	made.run = tiles_tool_paint;
	actions_register ( registry, made, why );

	made.name = stock::text ( "tiles_eraser" );
	made.title = stock::text ( "Tile eraser" );
	made.description = stock::text ( "Empties the cells of the selected tile map where the pointer drags in the 2D scene view." );
	made.menu = stock::text ( "Edit/Tile eraser" );
	made.keywords = stock::text ( "tile tilemap erase eraser clear remove" );
	made.shortcut = stock::text ( "D" );
	made.run = tiles_tool_erase;
	actions_register ( registry, made, why );

	made.name = stock::text ( "tiles_bucket" );
	made.title = stock::text ( "Tile fill" );
	made.description = stock::text ( "Fills the joined cells under a click with the picked tile in the selected tile map in the 2D scene view." );
	made.menu = stock::text ( "Edit/Tile fill" );
	made.keywords = stock::text ( "tile tilemap fill flood bucket" );
	made.shortcut = stock::text ( "G" );
	made.run = tiles_tool_fill;
	actions_register ( registry, made, why );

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

		out.message = stock::text ( stock::writer ( ).add ( "the cells must be inside the map, " ).number ( map.width ).add ( " across and " ).number ( map.height ).add ( " up" ).get ( ) );

		return false;

	}

	stock::text before = journal_capture ( *at.doc->in, one, at.doc->in->types.tile_map_2d );

	for ( int64_t row = y; row < y + high; row++ )
		for ( int64_t column = x; column < x + wide; column++ )
			play::tiling_set ( *at.doc->in, one, static_cast < int32_t > ( column ), static_cast < int32_t > ( row ), static_cast < uint32_t > ( tile ) );

	journal_record ( *at.doc, id, at.doc->in->types.tile_map_2d, before, "Paint tiles" );
	out.message = stock::text ( stock::writer ( ).add ( tile == 0 ? "erased " : "painted " ).number ( wide * high ).add ( wide * high == 1 ? " cell" : " cells" ).get ( ) );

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

		out.message = stock::text ( stock::writer ( ).add ( "the cell must be inside the map, " ).number ( map.width ).add ( " across and " ).number ( map.height ).add ( " up" ).get ( ) );

		return false;

	}

	stock::text before = journal_capture ( *at.doc->in, one, at.doc->in->types.tile_map_2d );
	int32_t count = tiles_flood ( *at.doc->in, one, static_cast < int32_t > ( x ), static_cast < int32_t > ( y ), static_cast < uint32_t > ( tile ) );

	journal_record ( *at.doc, id, at.doc->in->types.tile_map_2d, before, "Fill tiles" );
	out.message = stock::text ( stock::writer ( ).add ( "filled " ).number ( count ).add ( count == 1 ? " cell" : " cells" ).get ( ) );

	return true;

}

bool workshop::tiles_pick ( action_context& at, const action_values& given, action_result& out ) {

	int64_t tile = 0;

	if ( !at.brush || !tiles_whole ( given, "tile", 1, tile ) || tile < 1 || tile > 65535 ) {

		out.message = stock::text ( at.brush ? "the tile is a whole number from 1" : "there is no 2D scene view here" );

		return false;

	}

	at.brush->tile = static_cast < uint32_t > ( tile );

	if ( at.brush->tool == BRUSHES_ERASE || at.brush->tool == BRUSHES_NONE )
		at.brush->tool = BRUSHES_PAINT;

	out.message = stock::text ( stock::writer ( ).add ( "painting with tile " ).number ( tile ).get ( ) );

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

	const char* names [ 4 ] = { "", "the tile brush", "the tile eraser", "the tile fill" };

	if ( !at.brush ) {

		out.message = stock::text ( "there is no 2D scene view here" );

		return false;

	}

	at.brush->tool = at.brush->tool == tool ? BRUSHES_NONE : tool;
	out.message = stock::text ( at.brush->tool == BRUSHES_NONE ? "back to selecting and moving" : stock::writer ( ).add ( "holding " ).add ( names [ tool ] ).get ( ) );

	return true;

}

int32_t workshop::tiles_flood ( world::world& in, world::entity one, int32_t x, int32_t y, uint32_t value ) {

	play::tiling_map map;

	if ( !play::tiling_read ( in, one, map ) )
		return 0;

	uint32_t target = play::tiling_at ( map, x, y );
	stock::list < int32_t > waiting;
	stock::list < uint8_t > seen;
	int32_t wide = static_cast < int32_t > ( map.width );
	int32_t high = static_cast < int32_t > ( map.height );
	int32_t count = 0;
	const int32_t steps [ 4 ] [ 2 ] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };

	if ( target == value || x < 0 || y < 0 || x >= wide || y >= high )
		return 0;

	seen.fill ( wide * high, 0 );
	waiting.push ( y * wide + x );
	seen [ y * wide + x ] = 1;

	while ( !waiting.empty ( ) && count < TILES_FILL_MOST ) {

		int32_t at = waiting.back ( );
		int32_t cx = at % wide;
		int32_t cy = at / wide;

		waiting.pop ( );
		play::tiling_set ( in, one, cx, cy, value );
		count++;
		play::tiling_read ( in, one, map );

		for ( int32_t s = 0; s < 4; s++ ) {

			int32_t nx = cx + steps [ s ] [ 0 ];
			int32_t ny = cy + steps [ s ] [ 1 ];

			if ( nx < 0 || ny < 0 || nx >= wide || ny >= high || seen [ ny * wide + nx ] || play::tiling_at ( map, nx, ny ) != target )
				continue;

			seen [ ny * wide + nx ] = 1;
			waiting.push ( ny * wide + nx );

		}

	}

	return count;

}

int32_t workshop::tiles_line ( world::world& in, world::entity one, int32_t from_x, int32_t from_y, int32_t to_x, int32_t to_y, uint32_t value ) {

	int32_t steps = stock::max ( stock::abs ( to_x - from_x ), stock::abs ( to_y - from_y ) );
	int32_t count = 0;

	for ( int32_t i = 0; i <= steps; i++ ) {

		double share = steps > 0 ? static_cast < double > ( i ) / static_cast < double > ( steps ) : 0.0;
		int32_t x = static_cast < int32_t > ( stock::round ( from_x + ( to_x - from_x ) * share ) );
		int32_t y = static_cast < int32_t > ( stock::round ( from_y + ( to_y - from_y ) * share ) );

		if ( play::tiling_set ( in, one, x, y, value ) )
			count++;

	}

	return count;

}