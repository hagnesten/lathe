#include "workshop/stamps/stamps.h"
#include "workshop/tiles/tiles.h"
#include "workshop/journal/journal.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/files/files.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::stamps_register ( action_registry& registry ) {

	const argument_row map = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the tile map, as @id", .required = true };
	const argument_row name = { .name = "name", .tip = "The stamp's name in the map's rules file", .required = true };
	const action_row rows [ ] = {
		{
			.name = "tiles_take",
			.title = "Take tiles",
			.description = "Takes a rectangle of a tile map's cells into the brush as a stamp, which the brush and the fill then lay as one pattern. Empty cells of a stamp leave what lies under them.",
			.keywords = "tile tilemap stamp pattern copy pick region several",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = stamps_take,
			.arguments = {
				map,
				{ .name = "x", .kind = argument_kind::WHOLE, .tip = "The first column, counted from 0 at the left", .required = true },
				{ .name = "y", .kind = argument_kind::WHOLE, .tip = "The first row, counted from 0 at the bottom", .required = true },
				{ .name = "width", .kind = argument_kind::WHOLE, .tip = "How many columns to take", .fallback = "1", .least = 1.0, .most = TILEWORK_STAMP_SIDE },
				{ .name = "height", .kind = argument_kind::WHOLE, .tip = "How many rows to take", .fallback = "1", .least = 1.0, .most = TILEWORK_STAMP_SIDE }
			}
		},
		{
			.name = "tiles_taker",
			.title = "Take tiles tool",
			.description = "Takes the cells the pointer drags over in the selected tile map into the brush as a stamp.",
			.menu = "Edit/Brushes/Take tiles",
			.shortcut = "I",
			.keywords = "tile tilemap stamp pattern copy pick region",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = stamps_tool
		},
		{
			.name = "tiles_scatter",
			.title = "Scatter tiles",
			.description = "Has the brush and the fill lay one tile of the stamp in hand in each cell, chosen by chance, instead of the stamp as a pattern, or turns that off again.",
			.menu = "Edit/Brushes/Scatter tiles",
			.keywords = "tile tilemap stamp random scatter chance variety",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = stamps_scatter
		},
		{
			.name = "stamp_keep",
			.title = "Keep stamp",
			.description = "Writes the stamp in the brush into the map's rules file under a name, so that everyone who opens the project has it in the palette.",
			.keywords = "tile tilemap stamp save pattern name",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = stamps_keep,
			.arguments = { map, name }
		},
		{
			.name = "stamp_use",
			.title = "Use stamp",
			.description = "Takes a stamp of the map's rules file into the brush.",
			.keywords = "tile tilemap stamp pattern pick choose",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = stamps_use,
			.arguments = { map, name }
		},
		{
			.name = "stamp_place",
			.title = "Place stamp",
			.description = "Lays a stamp of the map's rules file on a tile map with its lower left cell at a place. It is one step.",
			.keywords = "tile tilemap stamp pattern lay paint",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = stamps_place,
			.arguments = {
				map,
				name,
				{ .name = "x", .kind = argument_kind::WHOLE, .tip = "The column of its lower left cell", .required = true },
				{ .name = "y", .kind = argument_kind::WHOLE, .tip = "The row of its lower left cell", .required = true }
			}
		},
		{
			.name = "stamp_drop",
			.title = "Remove stamp",
			.description = "Takes a stamp out of the map's rules file; cells already laid with it stay.",
			.keywords = "tile tilemap stamp delete forget",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = stamps_drop,
			.arguments = { map, name }
		}
	};

	actions_rows ( registry, rows );

}

workshop::tile_source workshop::stamps_source ( const tile_brush& brush ) {

	tile_source made;

	made.tile = brush.tool == BRUSHES_ERASE ? 0u : brush.tile;
	made.stamp = brush.tool != BRUSHES_ERASE && !brush.stamp.cells.empty ( ) ? &brush.stamp : nullptr;
	made.scatter = brush.scatter;
	made.from_x = brush.from_x;
	made.from_y = brush.from_y;

	return made;

}

int32_t workshop::stamps_block ( int32_t at, int32_t from, int32_t size ) {

	int32_t off = ( at - from ) % size;

	return at - ( off < 0 ? off + size : off );

}

void workshop::stamps_corner ( const play::tiling_map& map, const play::tilework_stamp& stamp, int32_t& x, int32_t& y ) {

	int32_t lean = stamp.odd ? 1 : 0;

	if ( map.grid == lathe::GRID_2D_HEX_ROWS )
		y -= ( y ^ lean ) & 1;
	else if ( map.grid == lathe::GRID_2D_HEX_COLUMNS )
		x -= ( x ^ lean ) & 1;

}

uint32_t workshop::stamps_value ( const tile_source& source, int32_t x, int32_t y ) {

	if ( !source.stamp )
		return source.tile;

	const play::tilework_stamp& stamp = *source.stamp;

	if ( !source.scatter )
		return stamp.cells [ ( y - stamps_block ( y, source.from_y, stamp.height ) ) * stamp.width + x - stamps_block ( x, source.from_x, stamp.width ) ];

	int32_t full = 0;

	for ( uint32_t cell : stamp.cells )
		full += cell ? 1 : 0;

	uint64_t place = static_cast < uint64_t > ( static_cast < uint32_t > ( y ) ) << 32 | static_cast < uint32_t > ( x );
	int32_t left = full > 0 ? static_cast < int32_t > ( stock::hash_of ( place ) % static_cast < uint64_t > ( full ) ) : 0;

	for ( uint32_t cell : stamp.cells )
		if ( cell && left-- == 0 )
			return cell;

	return 0;

}

int32_t workshop::stamps_dab ( world::world& in, world::entity one, int32_t x, int32_t y, const tile_source& source ) {

	if ( source.stamp && !source.scatter )
		return stamps_lay ( in, one, stamps_block ( x, source.from_x, source.stamp->width ), stamps_block ( y, source.from_y, source.stamp->height ), *source.stamp );

	int32_t count = play::tiling_set ( in, one, x, y, stamps_value ( source, x, y ) ) ? 1 : 0;

	play::tiling_refit ( in, one, x, y, x + 1, y + 1 );

	return count;

}

int32_t workshop::stamps_lay ( world::world& in, world::entity one, int32_t x, int32_t y, const play::tilework_stamp& stamp ) {

	int32_t count = 0;

	for ( int32_t i = 0; i < stamp.cells.count ( ); i++ )
		if ( stamp.cells [ i ] )
			count += play::tiling_set ( in, one, x + i % stamp.width, y + i / stamp.width, stamp.cells [ i ] ) ? 1 : 0;

	play::tiling_refit ( in, one, x, y, x + stamp.width, y + stamp.height );

	return count;

}

bool workshop::stamps_copy ( const play::tiling_map& map, int32_t x, int32_t y, int32_t width, int32_t height, play::tilework_stamp& out ) {

	bool any = false;

	out = play::tilework_stamp ( );
	out.width = width;
	out.height = height;
	out.odd = map.grid == lathe::GRID_2D_HEX_ROWS ? ( y & 1 ) != 0 : map.grid == lathe::GRID_2D_HEX_COLUMNS && ( x & 1 ) != 0;

	for ( int32_t row = 0; row < height; row++ ) {

		for ( int32_t column = 0; column < width; column++ ) {

			uint32_t cell = play::tiling_at ( map, x + column, y + row );

			any = any || cell;
			out.cells.push ( cell );

		}

	}

	return any;

}

bool workshop::stamps_sheet ( const play::tiling_map& map, uint32_t tile, int32_t across, int32_t down, play::tilework_stamp& out ) {

	uint32_t column = ( tile - 1 ) % map.columns;
	uint32_t row = ( tile - 1 ) / map.columns;

	if ( across < 1 || down < 1 || across > TILEWORK_STAMP_SIDE || down > TILEWORK_STAMP_SIDE || column + static_cast < uint32_t > ( across ) > map.columns || row + static_cast < uint32_t > ( down ) > map.rows )
		return false;

	out = play::tilework_stamp ( );
	out.width = across;
	out.height = down;

	for ( int32_t up = down - 1; up >= 0; up-- )
		for ( int32_t i = 0; i < across; i++ )
			out.cells.push ( tile + static_cast < uint32_t > ( i ) + static_cast < uint32_t > ( up ) * map.columns );

	return true;

}

void workshop::stamps_hold ( tile_brush& brush, const play::tilework_stamp& stamp ) {

	brush.stamp = stamp;

	if ( brush.tool != BRUSHES_FILL )
		brush.tool = BRUSHES_PAINT;

}

bool workshop::stamps_rules ( action_context& at, const action_values& given, action_result& out, world::entity& one, play::tiling_map& map, stock::text& full ) {

	uint64_t id = 0;

	one = tiles_map ( at, given, out, id );

	if ( !one.valid ( ) || !play::tiling_read ( *at.doc->in, one, map ) )
		return false;

	if ( !map.rules || !map.rules [ 0 ] ) {

		out.message = stock::text ( "stamps are kept in the map's rules file, and it has none; tiles_rules makes one" );

		return false;

	}

	full = animation::shelf_full ( map.rules );

	const play::tilework_file* file = play::tilework_find ( map.rules );

	if ( file && file->problem.empty ( ) )
		return true;

	out.message = stock::writer ( ).add ( map.rules ).add ( " is not used: " ).add ( file ? file->problem : stock::text ( "it cannot be read" ) ).take ( );

	return false;

}

const play::tilework_stamp* workshop::stamps_named ( const play::tiling_map& map, const action_values& given, action_result& out ) {

	const play::tilework_stamp* found = play::tilework_stamp_find ( *play::tiling_rules ( map ), given.get ( "name" ) );

	if ( !found )
		out.message = stock::writer ( ).add ( map.rules ).add ( " has no stamp named " ).add ( given.get ( "name" ) ).take ( );

	return found;

}

bool workshop::stamps_file ( const stock::text& full, stock::list < uint8_t >& bytes, action_result& out ) {

	if ( os::file_load ( full, bytes ) == os::file_error::NONE )
		return true;

	out.message = stock::writer ( ).add ( "cannot read " ).add ( full ).take ( );

	return false;

}

bool workshop::stamps_take ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = tiles_map ( at, given, out, id );
	int64_t x = 0;
	int64_t y = 0;
	int64_t width = 1;
	int64_t height = 1;
	play::tiling_map map;
	play::tilework_stamp made;

	if ( !one.valid ( ) )
		return false;

	tiles_whole ( given, "x", 0, x );
	tiles_whole ( given, "y", 0, y );
	tiles_whole ( given, "width", 1, width );
	tiles_whole ( given, "height", 1, height );
	play::tiling_read ( *at.doc->in, one, map );

	if ( x < 0 || y < 0 || x + width > map.width || y + height > map.height ) {

		out.message = stock::writer ( ).add ( "the cells must be inside the map, " ).number ( map.width ).add ( " across and " ).number ( map.height ).add ( " up" ).take ( );

		return false;

	}

	if ( !stamps_copy ( map, static_cast < int32_t > ( x ), static_cast < int32_t > ( y ), static_cast < int32_t > ( width ), static_cast < int32_t > ( height ), made ) ) {

		out.message = stock::text ( "there is no tile in those cells" );

		return false;

	}

	at.brush->tool = BRUSHES_PAINT;
	stamps_hold ( *at.brush, made );
	out.message = stock::writer ( ).add ( "painting with " ).number ( width ).add ( " by " ).number ( height ).add ( " cells" ).take ( );

	return true;

}

bool workshop::stamps_keep ( action_context& at, const action_values& given, action_result& out ) {

	world::entity one;
	play::tiling_map map;
	stock::text full;
	stock::list < uint8_t > bytes;
	stock::lines_writer line;
	play::tilework_stamp kept = at.brush->stamp;

	if ( at.brush->stamp.cells.empty ( ) ) {

		out.message = stock::text ( "there is no stamp in the brush; take some tiles first" );

		return false;

	}

	if ( !given.get ( "name" ) [ 0 ] ) {

		out.message = stock::text ( "a stamp needs a name" );

		return false;

	}

	if ( !stamps_rules ( at, given, out, one, map, full ) )
		return false;

	if ( play::tilework_stamp_find ( *play::tiling_rules ( map ), given.get ( "name" ) ) ) {

		out.message = stock::writer ( ).add ( map.rules ).add ( " has a stamp named " ).add ( given.get ( "name" ) ).add ( " already" ).take ( );

		return false;

	}

	if ( !stamps_file ( full, bytes, out ) )
		return false;

	kept.name = stock::text ( given.get ( "name" ) );
	play::tilework_stamp_write ( kept, line );

	if ( !bytes.empty ( ) && bytes.back ( ) != '\n' )
		bytes.push ( '\n' );

	bytes.add ( reinterpret_cast < const uint8_t* > ( line.out.get ( ) ), line.out.size ( ) );

	if ( os::file_replace ( full, bytes.data ( ), bytes.count ( ) ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot write " ).add ( full ).take ( );

		return false;

	}

	play::tilework_forget ( full );
	at.brush->stamp.name = kept.name;
	out.message = stock::writer ( ).add ( "kept " ).add ( given.get ( "name" ) ).add ( " in " ).add ( map.rules ).take ( );

	return true;

}

bool workshop::stamps_use ( action_context& at, const action_values& given, action_result& out ) {

	world::entity one;
	play::tiling_map map;
	stock::text full;

	if ( !stamps_rules ( at, given, out, one, map, full ) )
		return false;

	const play::tilework_stamp* found = stamps_named ( map, given, out );

	if ( !found )
		return false;

	stamps_hold ( *at.brush, *found );
	out.message = stock::writer ( ).add ( "painting with " ).add ( found->name ).take ( );

	return true;

}

bool workshop::stamps_place ( action_context& at, const action_values& given, action_result& out ) {

	world::entity one;
	play::tiling_map map;
	stock::text full;
	int64_t x = 0;
	int64_t y = 0;

	if ( !stamps_rules ( at, given, out, one, map, full ) )
		return false;

	const play::tilework_stamp* found = stamps_named ( map, given, out );

	if ( !found )
		return false;

	tiles_whole ( given, "x", 0, x );
	tiles_whole ( given, "y", 0, y );

	int32_t left = static_cast < int32_t > ( stock::clamp < int64_t > ( x, -TILEWORK_STAMP_SIDE, map.width ) );
	int32_t bottom = static_cast < int32_t > ( stock::clamp < int64_t > ( y, -TILEWORK_STAMP_SIDE, map.height ) );
	stock::text before = journal_capture ( *at.doc->in, one, at.doc->in->types.tile_map_2d );

	stamps_corner ( map, *found, left, bottom );

	int32_t count = stamps_lay ( *at.doc->in, one, left, bottom, *found );

	if ( count == 0 ) {

		out.message = stock::text ( "none of the stamp's tiles would lie on the map" );

		return false;

	}

	journal_record ( *at.doc, actions_id ( given.get ( "id" ) ), at.doc->in->types.tile_map_2d, before, "Place stamp" );
	out.message = stock::writer ( ).add ( "laid " ).number ( count ).add ( count == 1 ? " tile" : " tiles" ).take ( );

	return true;

}

bool workshop::stamps_drop ( action_context& at, const action_values& given, action_result& out ) {

	world::entity one;
	play::tiling_map map;
	stock::text full;
	stock::list < uint8_t > bytes;
	stock::lines_document read;
	int32_t number = 0;

	if ( !stamps_rules ( at, given, out, one, map, full ) || !stamps_named ( map, given, out ) || !stamps_file ( full, bytes, out ) )
		return false;

	stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read );

	for ( int32_t line = 0; line < stock::lines_count ( read ); line++ ) {

		stock::text named;

		if ( stock::lines_word_is ( read, line, 0, "stamp" ) && stock::lines_words ( read, line, 1, named ) && named == given.get ( "name" ) )
			number = read.lines [ line ].number;

	}

	stock::list < uint8_t > kept;
	int32_t at_line = 1;

	for ( uint8_t letter : bytes ) {

		if ( at_line != number )
			kept.push ( letter );

		at_line += letter == '\n' ? 1 : 0;

	}

	if ( number == 0 || os::file_replace ( full, kept.data ( ), kept.count ( ) ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot write " ).add ( full ).take ( );

		return false;

	}

	play::tilework_forget ( full );
	out.message = stock::writer ( ).add ( "removed " ).add ( given.get ( "name" ) ).add ( " from " ).add ( map.rules ).take ( );

	return true;

}

bool workshop::stamps_scatter ( action_context& at, const action_values&, action_result& out ) {

	at.brush->scatter = !at.brush->scatter;
	out.message = stock::text ( at.brush->scatter ? "laying tiles of the stamp by chance" : "laying the stamp as a pattern" );

	return true;

}

bool workshop::stamps_tool ( action_context& at, const action_values&, action_result& out ) {

	return tiles_tool_set ( at, BRUSHES_TAKE, out );

}