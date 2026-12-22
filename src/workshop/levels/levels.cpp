#include "workshop/levels/levels.h"
#include "workshop/browsing/browsing.h"
#include "workshop/making/making.h"
#include "workshop/sheets/sheets.h"
#include "workshop/journal/journal.h"
#include "maps/loading/loading.h"
#include "maps/tiled/tmx/tmx.h"
#include "play/tiling/tiling.h"
#include "image/decoding/decoding.h"
#include "os/files/files/files.h"
#include "world/types/types.h"
#include "stock/codecs/hex/hex.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::levels_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;

	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "A Tiled map (.tmx or .tmj) or an LDtk project (.ldtk) in the game's folder, relative to it", true, nullptr ) );
	made.arguments.push ( actions_argument ( "pixels", argument_kind::NUMBER, "How many of the map's pixels make one unit; one tile a unit when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "x", argument_kind::NUMBER, "Where across, in units", false, "0" ) );
	made.arguments.push ( actions_argument ( "y", argument_kind::NUMBER, "Where up, in units", false, "0" ) );
	made.arguments.push ( actions_argument ( "parent", argument_kind::ENTITY, "The entity to make it under, as @id; none for the top", false, "none" ) );
	made.name = stock::text ( "entity_create_map" );
	made.title = stock::text ( "Create from tile map" );
	made.description = stock::text ( "Makes a 2D entity named after a Tiled map or an LDtk project with a tile map for each tile layer and tileset, an int grid for each LDtk int grid, a sprite for each image layer and an entity for each object, placed as the map places them, the map's top left at the entity's place. It is selected and is one step." );
	made.keywords = stock::text ( "tiled tmx tmj ldtk level map tilemap tiles import objects place add" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT;
	made.journaled = true;
	made.run = levels_create;
	actions_register ( registry, made, why );

}

void workshop::levels_note ( levels_run& run, const stock::text& note ) {

	if ( run.notes.count ( ) < LEVELS_NOTES_MOST && run.notes.find ( note ) < 0 )
		run.notes.push ( note );

}

stock::text workshop::levels_place ( double x, double y, double z ) {

	return stock::text ( stock::writer ( ).real ( x ).letter ( ' ' ).real ( y ).letter ( ' ' ).real ( z ).get ( ) );

}

bool workshop::levels_picture ( levels_run& run, const maps::map_tileset& set, stock::text& out ) {

	stock::text relative;

	if ( set.collection || set.image.empty ( ) ) {

		levels_note ( run, stock::text ( stock::writer ( ).add ( "tileset " ).add ( set.name ).add ( " is a collection of pictures, which a tile map cannot show" ).get ( ) ) );

		return false;

	}

	if ( !making_relative ( run.root, set.image, relative ) ) {

		levels_note ( run, stock::text ( stock::writer ( ).add ( "the picture of tileset " ).add ( set.name ).add ( " is outside the game's folder; import it too" ).get ( ) ) );

		return false;

	}

	int32_t rows = set.columns > 0 ? ( set.count + set.columns - 1 ) / set.columns : 0;
	bool loose = set.margin != 0 || set.spacing != 0 || ( set.image_width > 0 && set.image_width != set.columns * set.tile_width ) || ( set.image_height > 0 && set.image_height != rows * set.tile_height );

	out = loose ? stock::text ( stock::writer ( ).add ( relative ).add ( "#grid=" ).number ( set.tile_width ).letter ( ',' ).number ( set.tile_height ).letter ( ',' ).number ( set.margin ).letter ( ',' ).number ( set.spacing ).get ( ) ) : relative;

	return true;

}

bool workshop::levels_value ( const world::world& in, int32_t type, const char* field, const maps::map_property& given, stock::text& out ) {

	const world::type_record* record = world::types_at ( in.types, type );

	if ( !record )
		return false;

	for ( const world::field_record& one : record->fields ) {

		if ( !( one.name == field ) )
			continue;

		if ( one.kind == world::field_kind::TEXT || one.kind == world::field_kind::ASSET ) {

			out = sheets_quoted ( given.value );

			return true;

		}

		if ( one.kind == world::field_kind::BOOLEAN ) {

			out = stock::text ( given.value == "true" || given.value == "1" ? "true" : "false" );

			return true;

		}

		if ( one.kind == world::field_kind::ENTITY || one.kind == world::field_kind::BUFFER )
			return false;

		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

		if ( one.kind == world::field_kind::RECORD && given.value.starts ( "#" ) && maps::tmx_color ( given.value.get ( ), color ) ) {

			const world::type_record* nested = world::types_at ( in.types, one.record );
			int32_t parts = nested ? stock::clamp ( nested->size / 4, 1, 4 ) : 4;
			stock::writer made;

			for ( int32_t i = 0; i < parts; i++ )
				made.add ( i ? " " : "" ).real ( static_cast < double > ( color [ i ] ) );

			out = stock::text ( made.get ( ) );

			return true;

		}

		out = given.value;

		return !out.empty ( );

	}

	return false;

}

bool workshop::levels_properties ( levels_run& run, uint64_t id, const stock::list < maps::map_property >& given ) {

	document& doc = *run.at->doc;

	for ( const maps::map_property& one : given ) {

		int32_t dot = one.name.find ( "." );

		if ( dot <= 0 )
			continue;

		stock::text type_name = one.name.part ( 0, dot );
		stock::text field = one.name.part ( dot + 1, one.name.size ( ) - dot - 1 );
		int32_t type = journal_type ( doc, type_name.get ( ) );
		stock::text value;

		if ( type < 0 )
			continue;

		if ( !levels_value ( *doc.in, type, field.get ( ), one, value ) || !journal_set ( doc, id, one.name.get ( ), value.get ( ) ) )
			run.unapplied++;

	}

	return true;

}

stock::text workshop::levels_lines ( const stock::list < maps::map_property >& given, const stock::text& words ) {

	stock::writer out;

	for ( const maps::map_property& one : given )
		out.add ( one.name ).letter ( '=' ).add ( one.value ).letter ( '\n' );

	if ( !words.empty ( ) )
		out.add ( "text=" ).add ( words ).letter ( '\n' );

	return stock::text ( out.get ( ), out.size ( ) );

}

bool workshop::levels_tiles ( levels_run& run, const maps::map_layer& layer, uint64_t holder, double z, int32_t& order ) {

	document& doc = *run.at->doc;
	const maps::map_document& map = *run.document;
	stock::list < int32_t > sets;
	int32_t wide = layer.width;
	int32_t high = layer.height;
	double cell_x = layer.cell_width > 0 ? layer.cell_width : map.tile_width;
	double cell_y = layer.cell_height > 0 ? layer.cell_height : map.tile_height;

	for ( uint32_t gid : layer.cells ) {

		int32_t set = maps::map_tileset_of ( map, gid );

		if ( set >= 0 && sets.find ( set ) < 0 )
			sets.push ( set );

	}

	if ( sets.empty ( ) )
		sets.push ( -1 );

	for ( int32_t set : sets ) {

		const maps::map_tileset* sheet = set >= 0 ? &map.tilesets [ set ] : nullptr;
		stock::text picture;
		int32_t columns = sheet ? sheet->columns : 1;
		int32_t rows = sheet && sheet->columns > 0 ? ( sheet->count + sheet->columns - 1 ) / sheet->columns : 1;

		if ( sheet && !levels_picture ( run, *sheet, picture ) ) {

			for ( uint32_t gid : layer.cells )
				if ( maps::map_tileset_of ( map, gid ) == set )
					run.skipped++;

			continue;

		}

		if ( columns < 1 || rows < 1 || columns > static_cast < int32_t > ( TYPES_SPRITE_SHEET_MOST ) || rows > static_cast < int32_t > ( TYPES_SPRITE_SHEET_MOST ) ) {

			levels_note ( run, stock::text ( stock::writer ( ).add ( "tileset " ).add ( sheet ? sheet->name : stock::text ( ) ).add ( " is more than 256 tiles across or down" ).get ( ) ) );

			continue;

		}

		if ( sheet && ( sheet->tile_width != static_cast < int32_t > ( cell_x ) || sheet->tile_height != static_cast < int32_t > ( cell_y ) ) )
			levels_note ( run, stock::text ( stock::writer ( ).add ( "tileset " ).add ( sheet->name ).add ( "'s tiles are drawn at the map's cell size" ).get ( ) ) );

		int64_t count = static_cast < int64_t > ( wide ) * high;
		stock::list < uint8_t > bytes;
		bool flipped = false;

		bytes.fill ( static_cast < int32_t > ( TILING_HEAD + count * 3 ), 0 );
		stock::write_le16 ( bytes.data ( ), static_cast < uint16_t > ( wide ) );
		stock::write_le16 ( bytes.data ( ) + 2, static_cast < uint16_t > ( high ) );

		for ( int32_t ty = 0; ty < high; ty++ ) {

			for ( int32_t tx = 0; tx < wide; tx++ ) {

				uint32_t gid = layer.cells [ ty * wide + tx ];

				if ( !sheet || maps::map_tileset_of ( map, gid ) != set )
					continue;

				int64_t local = static_cast < int64_t > ( gid & MAP_GID_MASK ) - sheet->first;

				if ( local < 0 || local >= static_cast < int64_t > ( columns ) * rows || local >= 65535 ) {

					run.skipped++;

					continue;

				}

				int64_t at = static_cast < int64_t > ( high - 1 - ty ) * wide + tx;
				uint8_t turn = static_cast < uint8_t > ( ( ( gid & MAP_FLIP_X ) != 0 ? TILING_FLIP_X : 0u ) | ( ( gid & MAP_FLIP_Y ) != 0 ? TILING_FLIP_Y : 0u ) | ( ( gid & MAP_FLIP_DIAGONAL ) != 0 ? TILING_FLIP_DIAGONAL : 0u ) );

				stock::write_le16 ( bytes.data ( ) + TILING_HEAD + at * 2, static_cast < uint16_t > ( local + 1 ) );
				bytes [ static_cast < int32_t > ( TILING_HEAD + count * 2 + at ) ] = turn;
				flipped = flipped || turn != 0;

			}

		}

		if ( !flipped )
			bytes.cut ( static_cast < int32_t > ( TILING_HEAD + count * 2 ) );

		uint64_t id = journal_create ( doc );
		stock::text named = sets.count ( ) > 1 && sheet ? stock::text ( stock::writer ( ).add ( layer.name ).add ( " (" ).add ( sheet->name ).letter ( ')' ).get ( ) ) : layer.name;
		stock::text cells = stock::text ( stock::writer ( ).letter ( '"' ).add ( stock::hex_write ( bytes.data ( ), bytes.count ( ) ) ).letter ( '"' ).get ( ) );
		stock::writer tint;
		stock::writer cell;
		stock::writer number;
		double alpha = layer.visible ? layer.opacity * layer.tint [ 3 ] : 0.0;

		tint.real ( static_cast < double > ( layer.tint [ 0 ] ) ).letter ( ' ' ).real ( static_cast < double > ( layer.tint [ 1 ] ) ).letter ( ' ' ).real ( static_cast < double > ( layer.tint [ 2 ] ) ).letter ( ' ' ).real ( alpha );
		cell.real ( cell_x / run.pixels ).letter ( ' ' ).real ( cell_y / run.pixels );

		bool fine = journal_set ( doc, id, "name.value", sheets_quoted ( named.empty ( ) ? stock::text ( "Tiles" ) : named ).get ( ) ) && journal_set ( doc, id, "position.value", levels_place ( ( layer.offset_x + layer.x * cell_x ) / run.pixels, -( layer.offset_y + ( layer.y + high ) * cell_y ) / run.pixels, z ).get ( ) );

		number.number ( wide );
		fine = fine && journal_set ( doc, id, "tile_map_2d.width", number.get ( ) );
		number.clear ( );
		number.number ( high );
		fine = fine && journal_set ( doc, id, "tile_map_2d.height", number.get ( ) ) && journal_set ( doc, id, "tile_map_2d.cell", cell.get ( ) ) && journal_set ( doc, id, "tile_map_2d.color", tint.get ( ) ) && journal_set ( doc, id, "tile_map_2d.cells", cells.get ( ) );

		if ( sheet ) {

			number.clear ( );
			number.number ( columns );
			fine = fine && journal_set ( doc, id, "tile_map_2d.picture", sheets_quoted ( picture ).get ( ) ) && journal_set ( doc, id, "tile_map_2d.columns", number.get ( ) );
			number.clear ( );
			number.number ( rows );
			fine = fine && journal_set ( doc, id, "tile_map_2d.rows", number.get ( ) );

		}

		fine = fine && journal_move ( doc, id, holder, order++ );

		if ( !fine )
			return false;

		levels_properties ( run, id, layer.properties );
		run.tile_maps++;

	}

	return true;

}

bool workshop::levels_ints ( levels_run& run, const maps::map_layer& layer, uint64_t holder, double z, int32_t& order ) {

	document& doc = *run.at->doc;
	int64_t count = static_cast < int64_t > ( layer.width ) * layer.height;
	stock::list < uint8_t > bytes;
	stock::writer cell;
	stock::writer number;

	bytes.fill ( static_cast < int32_t > ( TILING_HEAD + count * 2 ), 0 );
	stock::write_le16 ( bytes.data ( ), static_cast < uint16_t > ( layer.width ) );
	stock::write_le16 ( bytes.data ( ) + 2, static_cast < uint16_t > ( layer.height ) );

	for ( int32_t ty = 0; ty < layer.height; ty++ )
		for ( int32_t tx = 0; tx < layer.width; tx++ )
			stock::write_le16 ( bytes.data ( ) + TILING_HEAD + ( static_cast < int64_t > ( layer.height - 1 - ty ) * layer.width + tx ) * 2, static_cast < uint16_t > ( stock::min < uint32_t > ( layer.cells [ ty * layer.width + tx ], 65535u ) ) );

	uint64_t id = journal_create ( doc );
	stock::text cells = stock::text ( stock::writer ( ).letter ( '"' ).add ( stock::hex_write ( bytes.data ( ), bytes.count ( ) ) ).letter ( '"' ).get ( ) );

	cell.real ( static_cast < double > ( layer.cell_width ) / run.pixels ).letter ( ' ' ).real ( static_cast < double > ( layer.cell_height ) / run.pixels );

	bool fine = journal_set ( doc, id, "name.value", sheets_quoted ( layer.name.empty ( ) ? stock::text ( "Int grid" ) : layer.name ).get ( ) ) && journal_set ( doc, id, "position.value", levels_place ( layer.offset_x / run.pixels, -( layer.offset_y + layer.height * static_cast < double > ( layer.cell_height ) ) / run.pixels, z ).get ( ) );

	number.number ( layer.width );
	fine = fine && journal_set ( doc, id, "tile_map_2d.width", number.get ( ) );
	number.clear ( );
	number.number ( layer.height );
	fine = fine && journal_set ( doc, id, "tile_map_2d.height", number.get ( ) ) && journal_set ( doc, id, "tile_map_2d.cell", cell.get ( ) ) && journal_set ( doc, id, "tile_map_2d.cells", cells.get ( ) ) && journal_move ( doc, id, holder, order++ );

	if ( fine )
		run.tile_maps++;

	return fine;

}

bool workshop::levels_image ( levels_run& run, const maps::map_layer& layer, uint64_t holder, double z, int32_t& order ) {

	document& doc = *run.at->doc;
	stock::text relative;
	stock::list < uint8_t > bytes;
	image::picture read;
	stock::text why;

	if ( layer.image.empty ( ) )
		return true;

	if ( !making_relative ( run.root, layer.image, relative ) || os::file_load ( layer.image, bytes ) != os::file_error::NONE || !image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, read, why ) ) {

		levels_note ( run, stock::text ( stock::writer ( ).add ( "image layer " ).add ( layer.name ).add ( "'s picture is outside the game's folder or cannot be read" ).get ( ) ) );

		return true;

	}

	uint64_t id = journal_create ( doc );
	double wide = read.width / run.pixels;
	double high = read.height / run.pixels;
	stock::writer size;
	stock::writer tint;

	size.real ( wide ).letter ( ' ' ).real ( high );
	tint.add ( "1 1 1 " ).real ( layer.visible ? layer.opacity : 0.0 );

	bool fine = journal_set ( doc, id, "name.value", sheets_quoted ( layer.name.empty ( ) ? stock::text ( "Image" ) : layer.name ).get ( ) ) && journal_set ( doc, id, "position.value", levels_place ( layer.offset_x / run.pixels + wide * 0.5, -layer.offset_y / run.pixels - high * 0.5, z ).get ( ) ) && journal_set ( doc, id, "sprite_2d.picture", sheets_quoted ( relative ).get ( ) ) && journal_set ( doc, id, "sprite_2d.size", size.get ( ) ) && journal_set ( doc, id, "sprite_2d.color", tint.get ( ) ) && journal_move ( doc, id, holder, order++ );

	if ( fine ) {

		levels_properties ( run, id, layer.properties );
		run.pictures++;

	}

	return fine;

}

bool workshop::levels_object ( levels_run& run, const maps::map_object& object, uint64_t holder, int32_t order ) {

	document& doc = *run.at->doc;
	const maps::map_document& map = *run.document;
	double local_x = 0.0;
	double local_y = 0.0;

	if ( object.shape == maps::map_shape::TILE ) {

		local_x = object.width * 0.5;
		local_y = -object.height * 0.5;

	} else if ( object.shape == maps::map_shape::RECTANGLE || object.shape == maps::map_shape::ELLIPSE || object.shape == maps::map_shape::TEXT ) {

		local_x = object.width * 0.5;
		local_y = object.height * 0.5;

	}

	double turn = object.rotation * stock::radians_per_degree;
	double c = stock::cos ( turn );
	double s = stock::sin ( turn );
	double center_x = object.x + local_x * c - local_y * s;
	double center_y = object.y + local_x * s + local_y * c;
	uint64_t id = journal_create ( doc );
	stock::text named = !object.name.empty ( ) ? object.name : !object.kind.empty ( ) ? object.kind : stock::text ( stock::writer ( ).add ( "Object " ).number ( object.id ).get ( ) );
	stock::writer size;
	stock::writer shape;

	size.real ( object.width / run.pixels ).letter ( ' ' ).real ( object.height / run.pixels );
	shape.number ( static_cast < int32_t > ( object.shape ) );

	bool fine = journal_set ( doc, id, "name.value", sheets_quoted ( named ).get ( ) ) && journal_set ( doc, id, "position.value", levels_place ( center_x / run.pixels, -center_y / run.pixels, 0.0 ).get ( ) ) && journal_set ( doc, id, "object_2d.kind", sheets_quoted ( object.kind ).get ( ) ) && journal_set ( doc, id, "object_2d.size", size.get ( ) ) && journal_set ( doc, id, "object_2d.shape", shape.get ( ) ) && journal_set ( doc, id, "object_2d.properties", sheets_quoted ( levels_lines ( object.properties, object.words ) ).get ( ) );

	if ( fine && object.rotation != 0.0 ) {

		stock::writer angle;

		angle.real ( -turn );
		fine = journal_set ( doc, id, "rotation_2d.angle", angle.get ( ) );

	}

	if ( fine && !object.points.empty ( ) ) {

		stock::list < uint8_t > bytes;

		for ( const maps::map_point& point : object.points ) {

			float xy [ 2 ] = { static_cast < float > ( point.x / run.pixels ), static_cast < float > ( -point.y / run.pixels ) };

			bytes.add ( reinterpret_cast < const uint8_t* > ( xy ), 8 );

		}

		fine = journal_set ( doc, id, "object_2d.points", stock::text ( stock::writer ( ).letter ( '"' ).add ( stock::hex_write ( bytes.data ( ), bytes.count ( ) ) ).letter ( '"' ).get ( ) ).get ( ) );

	}

	int32_t set = object.shape == maps::map_shape::TILE ? maps::map_tileset_of ( map, object.gid ) : -1;
	stock::text picture;

	if ( fine && set >= 0 && levels_picture ( run, map.tilesets [ set ], picture ) ) {

		const maps::map_tileset& sheet = map.tilesets [ set ];
		int32_t rows = sheet.columns > 0 ? ( sheet.count + sheet.columns - 1 ) / sheet.columns : 1;
		stock::writer frame;
		stock::writer columns;
		stock::writer down;

		frame.number ( static_cast < int64_t > ( object.gid & MAP_GID_MASK ) - sheet.first );
		columns.number ( stock::max ( 1, sheet.columns ) );
		down.number ( stock::max ( 1, rows ) );
		fine = journal_set ( doc, id, "sprite_2d.picture", sheets_quoted ( picture ).get ( ) ) && journal_set ( doc, id, "sprite_2d.size", size.get ( ) ) && journal_set ( doc, id, "sprite_2d.columns", columns.get ( ) ) && journal_set ( doc, id, "sprite_2d.rows", down.get ( ) ) && journal_set ( doc, id, "sprite_2d.frame", frame.get ( ) ) && journal_set ( doc, id, "sprite_2d.color", object.visible ? "1 1 1 1" : "1 1 1 0" ) && journal_set ( doc, id, "sprite_2d.flip_x", ( object.gid & MAP_FLIP_X ) != 0 ? "true" : "false" ) && journal_set ( doc, id, "sprite_2d.flip_y", ( object.gid & MAP_FLIP_Y ) != 0 ? "true" : "false" );

	}

	fine = fine && journal_move ( doc, id, holder, order );

	if ( !fine )
		return false;

	if ( !object.kind.empty ( ) && journal_type ( doc, object.kind.get ( ) ) >= 0 && !world::world_has ( *doc.in, journal_entity ( doc, id ), journal_type ( doc, object.kind.get ( ) ) ) && !journal_add ( doc, id, object.kind.get ( ) ) )
		run.unapplied++;

	levels_properties ( run, id, object.properties );
	run.objects++;

	return true;

}

bool workshop::levels_layer ( levels_run& run, int32_t index, uint64_t holder, double z, int32_t& order ) {

	document& doc = *run.at->doc;
	const maps::map_layer& layer = run.document->layers [ index ];

	if ( layer.kind == maps::map_layer_kind::TILES )
		return levels_tiles ( run, layer, holder, z, order );

	if ( layer.kind == maps::map_layer_kind::INTS )
		return levels_ints ( run, layer, holder, z, order );

	if ( layer.kind == maps::map_layer_kind::IMAGE )
		return levels_image ( run, layer, holder, z, order );

	uint64_t id = journal_create ( doc );
	stock::text named = layer.name.empty ( ) ? stock::text ( layer.kind == maps::map_layer_kind::GROUP ? "Group" : "Objects" ) : layer.name;
	bool fine = journal_set ( doc, id, "name.value", sheets_quoted ( named ).get ( ) ) && journal_set ( doc, id, "position.value", levels_place ( layer.offset_x / run.pixels, -layer.offset_y / run.pixels, layer.kind == maps::map_layer_kind::GROUP ? 0.0 : z ).get ( ) ) && journal_move ( doc, id, holder, order++ );

	if ( !fine )
		return false;

	run.ids [ index ] = id;
	levels_properties ( run, id, layer.properties );

	for ( int32_t i = 0; i < layer.objects.count ( ); i++ )
		if ( !levels_object ( run, layer.objects [ i ], id, i ) )
			return false;

	return true;

}

bool workshop::levels_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	uint64_t parent = actions_id ( given.get ( "parent" ) );
	levels_run run;
	maps::map_document map;
	stock::text relative;
	stock::text why;

	run.at = &at;
	run.root = browsing_root ( *at.game );
	run.document = &map;

	if ( !path || !making_relative ( run.root, stock::text ( path ), relative ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the map must be inside the game's folder, " ).add ( run.root ).get ( ) );

		return false;

	}

	if ( !maps::map_load ( stock::path_join ( run.root, relative ), map, why ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the map cannot be read: " ).add ( why ).get ( ) );

		return false;

	}

	if ( !sheets_pixels ( given, map.tile_width > 0 ? map.tile_width : 16.0, run.pixels, out.message ) )
		return false;

	document& doc = *at.doc;
	uint64_t top = journal_create ( doc );
	stock::writer place;
	const char* x = given.get ( "x" );
	const char* y = given.get ( "y" );
	int32_t order = 0;

	place.add ( x && x [ 0 ] ? x : "0" ).letter ( ' ' ).add ( y && y [ 0 ] ? y : "0" ).add ( " 0" );
	run.ids.fill ( map.layers.count ( ), 0 );

	bool fine = journal_set ( doc, top, "name.value", sheets_quoted ( stock::path_stem ( relative ) ).get ( ) ) && journal_set ( doc, top, "position.value", place.get ( ) );

	if ( fine && parent )
		fine = journal_move ( doc, top, parent, 0 );

	if ( fine )
		levels_properties ( run, top, map.properties );

	bool leveled = map.format == "ldtk";

	for ( int32_t level = 0; level < map.levels.count ( ) && fine; level++ ) {

		uint64_t holder = top;
		int32_t step = 0;

		if ( leveled ) {

			const maps::map_level& one = map.levels [ level ];

			holder = journal_create ( doc );
			fine = journal_set ( doc, holder, "name.value", sheets_quoted ( one.name.empty ( ) ? stock::text ( "Level" ) : one.name ).get ( ) ) && journal_set ( doc, holder, "position.value", levels_place ( one.x / run.pixels, -one.y / run.pixels, 0.0 ).get ( ) ) && journal_move ( doc, holder, top, order++ );

			if ( fine )
				levels_properties ( run, holder, one.properties );

		}

		for ( int32_t i = 0; i < map.layers.count ( ) && fine; i++ ) {

			const maps::map_layer& layer = map.layers [ i ];

			if ( layer.level != level )
				continue;

			uint64_t inside = layer.parent >= 0 && run.ids [ layer.parent ] ? run.ids [ layer.parent ] : holder;

			fine = levels_layer ( run, i, inside, static_cast < double > ( step ) * LEVELS_DEPTH_STEP, order );
			step++;

		}

	}

	if ( !fine ) {

		out.message = doc.problem.empty ( ) ? stock::text ( "the map could not be laid out" ) : doc.problem;

		return false;

	}

	stock::writer said;

	said.add ( "made " ).add ( stock::path_stem ( relative ) ).add ( " with " ).number ( run.tile_maps ).add ( run.tile_maps == 1 ? " tile map, " : " tile maps, " ).number ( run.objects ).add ( run.objects == 1 ? " object and " : " objects and " ).number ( run.pictures ).add ( run.pictures == 1 ? " picture" : " pictures" );

	if ( leveled )
		said.add ( " in " ).number ( map.levels.count ( ) ).add ( map.levels.count ( ) == 1 ? " level" : " levels" );

	said.add ( " at " ).real ( run.pixels ).add ( " pixels a unit" );

	if ( run.skipped > 0 )
		said.add ( "; " ).number ( run.skipped ).add ( run.skipped == 1 ? " tile left out" : " tiles left out" );

	if ( run.unapplied > 0 )
		said.add ( "; " ).number ( run.unapplied ).add ( run.unapplied == 1 ? " property naming a field could not be set" : " properties naming fields could not be set" );

	for ( const stock::text& note : run.notes )
		said.add ( "; " ).add ( note );

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( top ).get ( ) );
	out.message = stock::text ( said.get ( ) );

	return true;

}