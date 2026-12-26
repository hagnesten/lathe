#include "workshop/tilesheets/tilesheets.h"
#include "workshop/browsing/browsing.h"
#include "workshop/filling/filling.h"
#include "workshop/making/making.h"
#include "workshop/sheets/sheets.h"
#include "workshop/tiles/tiles.h"
#include "image/decoding/decoding.h"
#include "image/tilesheet/tilesheet.h"
#include "play/tiling/tiling.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"
#include "world/store/store.h"

void workshop::tilesheets_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "tiles_sheet",
			.title = "Cut tile sheet",
			.description = "Gives a tile map the tiles of a picture and works out its columns and rows. An Aseprite tileset gives its own tiles; the layers of an Aseprite or Photoshop file are cut one below the other, the lowest layer first; any other picture is cut as it lies, with a margin and gaps when they are given. It is one step.",
			.keywords = "tile tilemap tileset sheet picture slice cut columns rows layers aseprite photoshop psd",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = tilesheets_cut,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the tile map, as @id", .required = true },
				{ .name = "path", .tip = "The picture in the game's folder; without it, the one the map has. An Aseprite tileset is picked by its name after #tiles=" },
				{ .name = "width", .kind = argument_kind::WHOLE, .tip = "How wide a tile is, in pixels; without it, an Aseprite tileset's own size", .least = 1.0, .most = TILESHEETS_PIXELS_MOST },
				{ .name = "height", .kind = argument_kind::WHOLE, .tip = "How high a tile is, in pixels; without it, as high as wide", .least = 1.0, .most = TILESHEETS_PIXELS_MOST },
				{ .name = "margin", .kind = argument_kind::WHOLE, .tip = "Pixels around the tiles at the edge of the picture", .fallback = "0", .least = 0.0, .most = TILESHEETS_PIXELS_MOST },
				{ .name = "spacing", .kind = argument_kind::WHOLE, .tip = "Pixels between two tiles", .fallback = "0", .least = 0.0, .most = TILESHEETS_PIXELS_MOST }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::tilesheets_cut ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = tiles_map ( at, given, out, id );
	play::tiling_map map;
	tilesheet_ask asked;
	tilesheet_shape made;
	stock::text relative;
	stock::text why;
	const char* path = given.get ( "path" );

	if ( !one.valid ( ) || !play::tiling_read ( *at.doc->in, one, map ) )
		return false;

	stock::text root = browsing_root ( *at.game );
	stock::text wanted ( path && path [ 0 ] ? path : map.picture ? map.picture : "" );

	if ( wanted.empty ( ) || !making_relative ( root, wanted, relative ) ) {

		out.message = wanted.empty ( ) ? stock::text ( "the map has no picture yet; say which with path" ) : stock::writer ( ).add ( "the picture must be a file inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	image::decoding_split ( relative, asked.file, asked.part );
	tiles_whole ( given, "width", 0, asked.width );
	tiles_whole ( given, "height", asked.width, asked.height );
	tiles_whole ( given, "margin", 0, asked.margin );
	tiles_whole ( given, "spacing", 0, asked.spacing );

	if ( !tilesheets_shape ( root, asked, made, why ) ) {

		out.message = stock::writer ( ).add ( asked.file ).add ( ": " ).add ( why ).take ( );

		return false;

	}

	entity_filler filled ( *at.doc, id );

	filled.text ( "tile_map_2d.picture", made.picture ).number ( "tile_map_2d.columns", made.columns ).number ( "tile_map_2d.rows", made.rows );

	if ( !filled.fine ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = made.picture;
	out.message = stock::writer ( ).number ( made.columns * made.rows ).add ( " tiles of " ).number ( made.width ).add ( " by " ).number ( made.height ).add ( " pixels, " ).number ( made.columns ).add ( " across and " ).number ( made.rows ).add ( " down" ).take ( );

	return true;

}

bool workshop::tilesheets_shape ( const stock::text& root, const tilesheet_ask& asked, tilesheet_shape& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !sheets_bytes ( stock::path_join ( root, asked.file ), bytes, why ) )
		return false;

	image::decoding_kind kind = image::decoding_sniff ( bytes.data ( ), bytes.count ( ) );
	bool named = asked.part.starts ( "tiles=" );

	if ( named || kind == image::decoding_kind::ASEPRITE || kind == image::decoding_kind::PSD )
		return tilesheets_layered ( bytes, asked, out, why );

	return tilesheets_plain ( bytes, asked, out, why );

}

bool workshop::tilesheets_layered ( const stock::list < uint8_t >& bytes, const tilesheet_ask& asked, tilesheet_shape& out, stock::text& why ) {

	stock::text value = asked.part.starts ( "tiles=" ) ? asked.part.part ( 6, asked.part.size ( ) - 6 ) : stock::text ( );
	image::tilesheet sheet;

	if ( asked.width > 0 )
		value = stock::writer ( ).number ( asked.width ).letter ( ',' ).number ( asked.height ).take ( );

	if ( !image::tilesheet_read ( bytes.data ( ), bytes.count ( ), value.get ( ), sheet, why ) )
		return false;

	out.picture = stock::writer ( ).add ( asked.file ).add ( "#tiles=" ).add ( value ).take ( );
	out.columns = sheet.columns;
	out.rows = sheet.rows;
	out.width = sheet.width;
	out.height = sheet.height;

	return true;

}

bool workshop::tilesheets_plain ( const stock::list < uint8_t >& bytes, const tilesheet_ask& asked, tilesheet_shape& out, stock::text& why ) {

	bool loose = asked.margin > 0 || asked.spacing > 0;
	image::picture whole;
	image::picture tight;

	if ( asked.width < 1 || asked.height < 1 ) {

		why = stock::text ( "say how large a tile is, in pixels, with width and height" );

		return false;

	}

	stock::text grid = stock::writer ( ).number ( asked.width ).letter ( ',' ).number ( asked.height ).letter ( ',' ).number ( asked.margin ).letter ( ',' ).number ( asked.spacing ).take ( );

	if ( !image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, whole, why ) )
		return false;

	loose = loose || whole.width % asked.width != 0 || whole.height % asked.height != 0;

	if ( loose && !image::decoding_read ( bytes.data ( ), bytes.count ( ), stock::writer ( ).add ( "grid=" ).add ( grid ).take ( ).get ( ), tight, why ) )
		return false;

	const image::picture& cut = loose ? tight : whole;

	out.picture = loose ? stock::writer ( ).add ( asked.file ).add ( "#grid=" ).add ( grid ).take ( ) : asked.file;
	out.width = static_cast < int32_t > ( asked.width );
	out.height = static_cast < int32_t > ( asked.height );
	out.columns = cut.width / out.width;
	out.rows = cut.height / out.height;

	if ( out.columns > static_cast < int32_t > ( TYPES_SPRITE_SHEET_MOST ) || out.rows > static_cast < int32_t > ( TYPES_SPRITE_SHEET_MOST ) ) {

		why = stock::writer ( ).add ( "a sheet has at most " ).number ( TYPES_SPRITE_SHEET_MOST ).add ( " tiles across and down, and this one would have " ).number ( out.columns ).add ( " and " ).number ( out.rows ).take ( );

		return false;

	}

	return true;

}

int32_t workshop::tilesheets_follow ( document& doc, const stock::text& root, const stock::text& changed ) {

	stock::list < uint64_t > found;
	stock::list < tilesheet_shape > shapes;
	int32_t done = 0;

	if ( !doc.in || doc.in->types.tile_map_2d < 0 )
		return 0;

	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_each ( *doc.in, doc.in->types.tile_map_2d, walk, chunk ) ) {

		for ( int32_t i = 0; i < chunk.count; i++ ) {

			play::tiling_map map;
			tilesheet_ask asked;
			tilesheet_shape made;
			stock::text why;

			if ( !play::tiling_read ( *doc.in, chunk.ids [ i ], map ) || !map.picture || !image::decoding_split ( stock::text ( map.picture ), asked.file, asked.part ) || !asked.part.starts ( "tiles=" ) || !( stock::path_normalize ( stock::path_join ( root, asked.file ) ) == stock::path_normalize ( changed ) ) )
				continue;

			if ( !tilesheets_shape ( root, asked, made, why ) || ( static_cast < uint32_t > ( made.columns ) == map.columns && static_cast < uint32_t > ( made.rows ) == map.rows ) )
				continue;

			found.push ( world::scene_key ( *doc.in, chunk.ids [ i ] ) );
			shapes.push ( made );

		}

	}

	if ( found.empty ( ) || doc.open )
		return 0;

	journal_begin ( doc, "Follow a tile sheet", "" );

	for ( int32_t i = 0; i < found.count ( ); i++ )
		done += entity_filler ( doc, found [ i ] ).number ( "tile_map_2d.columns", shapes [ i ].columns ).number ( "tile_map_2d.rows", shapes [ i ].rows ).fine ? 1 : 0;

	journal_end ( doc );

	return done;

}