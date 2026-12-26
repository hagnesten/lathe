#include "workshop/tileplaces/tileplaces.h"
#include "workshop/browsing/browsing.h"
#include "workshop/making/making.h"
#include "workshop/stamps/stamps.h"
#include "workshop/tiles/tiles.h"
#include "os/files/files/files.h"
#include "play/tilework/tilework.h"
#include "play/tiling/tiling.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::tileplaces_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "tiles_place",
			.title = "Place a pattern with a tile",
			.description = "Has a tile put a copy of a pattern at every cell it is painted in once the game runs, such as a chest, a lamp or an enemy. It is written to the map's rules file.",
			.keywords = "tile tilemap pattern prefab entity object place spawn chest enemy",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = tileplaces_place,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the tile map, as @id", .required = true },
				{ .name = "tile", .kind = argument_kind::WHOLE, .tip = "The tile, counted from 1 along the sheet", .required = true, .least = 1.0, .most = TILEWORK_TILE_MOST },
				{ .name = "pattern", .tip = "The .pattern file in the game's folder; without it, the tile places nothing" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::tileplaces_place ( action_context& at, const action_values& given, action_result& out ) {

	world::entity one;
	play::tiling_map map;
	play::tilework_rules read;
	stock::text full;
	stock::text pattern;
	stock::text why;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > made;
	int64_t tile = 0;

	tiles_whole ( given, "tile", 1, tile );

	if ( given.get ( "pattern" ) [ 0 ] ) {

		if ( !making_relative ( browsing_root ( *at.game ), given.get ( "pattern" ), pattern ) || !pattern.ends ( ".pattern" ) || !os::file_exists ( stock::path_join ( browsing_root ( *at.game ), pattern ) ) ) {

			out.message = stock::writer ( ).add ( "there is no pattern " ).add ( given.get ( "pattern" ) ).add ( " in the game's folder" ).take ( );

			return false;

		}

	}

	if ( !stamps_rules ( at, given, out, one, map, full ) || !stamps_file ( full, bytes, out ) )
		return false;

	tileplaces_write ( bytes, tile, pattern.get ( ), made );

	if ( !play::tilework_parse ( reinterpret_cast < const char* > ( made.data ( ) ), made.count ( ), read, why ) ) {

		out.message = stock::writer ( ).add ( map.rules ).add ( " would not read: " ).add ( why ).take ( );

		return false;

	}

	if ( os::file_replace ( full, made.data ( ), made.count ( ) ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot write " ).add ( full ).take ( );

		return false;

	}

	play::tilework_forget ( full );
	out.message = pattern.empty ( ) ? stock::writer ( ).add ( "tile " ).number ( tile ).add ( " places nothing" ).take ( ) : stock::writer ( ).add ( "tile " ).number ( tile ).add ( " places " ).add ( pattern ).take ( );

	return true;

}

void workshop::tileplaces_write ( const stock::list < uint8_t >& bytes, int64_t tile, const char* pattern, stock::list < uint8_t >& out ) {

	stock::lines_document read;
	stock::list < int32_t > dropped;
	int32_t at_line = 1;

	stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), read );

	for ( int32_t line = 0; line < stock::lines_count ( read ); line++ ) {

		int64_t named = 0;

		if ( stock::lines_word_is ( read, line, 0, "place" ) && stock::lines_whole ( read, line, 1, 1, TILEWORK_TILE_MOST, named ) && named == tile )
			dropped.push ( read.lines [ line ].number );

	}

	for ( uint8_t letter : bytes ) {

		if ( dropped.find ( at_line ) < 0 )
			out.push ( letter );

		at_line += letter == '\n' ? 1 : 0;

	}

	if ( !pattern [ 0 ] )
		return;

	stock::lines_writer line;

	if ( !out.empty ( ) && out.back ( ) != '\n' )
		out.push ( '\n' );

	stock::lines_word ( line, "place" );
	stock::lines_integer ( line, tile );
	stock::lines_text ( line, pattern );
	stock::lines_end ( line );
	out.add ( reinterpret_cast < const uint8_t* > ( line.out.get ( ) ), line.out.size ( ) );

}