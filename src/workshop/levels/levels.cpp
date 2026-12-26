#include "workshop/levels/levels.h"
#include "sdk/lathe/lathe.h"
#include "content/joining/joining.h"
#include "workshop/browsing/browsing.h"
#include "workshop/gridding/gridding.h"
#include "workshop/making/making.h"
#include "workshop/retaking/retaking.h"
#include "workshop/sheets/sheets.h"
#include "workshop/tileprops/tileprops.h"
#include "workshop/tilerules/tilerules.h"
#include "workshop/journal/journal.h"
#include "maps/loading/loading.h"
#include "maps/tiled/tmx/tmx.h"
#include "play/tiling/tiling.h"
#include "image/decoding/decoding.h"
#include "os/files/files/files.h"
#include "world/types/types.h"
#include "workshop/filling/filling.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::levels_register ( action_registry& registry ) {

	actions_row ( registry, {
		.name = "entity_create_map",
		.title = "Create from tile map",
		.description = "Makes a 2D entity named after a Tiled map or an LDtk project with a tile map for each tile layer and tileset, an int grid for each LDtk int grid, a sprite for each image layer and an entity for each object, placed as the map places them, the map's top left at the entity's place. It is selected and is one step.",
		.keywords = "tiled tmx tmj ldtk level map tilemap tiles import objects place add",
		.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
		.run = retaking_map,
		.arguments = {
			{ .name = "path", .tip = "A Tiled map (.tmx or .tmj) or an LDtk project (.ldtk) in the game's folder, relative to it", .required = true },
			{ .name = "pixels", .kind = argument_kind::NUMBER, .tip = "How many of the map's pixels make one unit; one tile a unit when left out" },
			{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
			{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
			{ .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity to make it under, as @id; none for the top", .fallback = "none" }
		}
	} );

}

void workshop::levels_note ( levels_run& run, const stock::text& note ) {

	if ( run.notes.count ( ) < LEVELS_NOTES_MOST && run.notes.find ( note ) < 0 )
		run.notes.push ( note );

}

bool workshop::levels_picture ( levels_run& run, const maps::map_tileset& set, stock::text& out ) {

	stock::text relative;

	if ( set.image.empty ( ) ) {

		levels_note ( run, stock::writer ( ).add ( "tileset " ).add ( set.name ).add ( " has no picture" ).take ( ) );

		return false;

	}

	if ( !making_relative ( run.root, set.image, relative ) ) {

		levels_note ( run, stock::writer ( ).add ( "the picture of tileset " ).add ( set.name ).add ( " is outside the game's folder; import it too" ).take ( ) );

		return false;

	}

	int32_t rows = set.columns > 0 ? ( set.count + set.columns - 1 ) / set.columns : 0;
	bool loose = set.margin != 0 || set.spacing != 0 || ( set.image_width > 0 && set.image_width != set.columns * set.tile_width ) || ( set.image_height > 0 && set.image_height != rows * set.tile_height );

	out = loose ? stock::writer ( ).add ( relative ).add ( "#grid=" ).number ( set.tile_width ).letter ( ',' ).number ( set.tile_height ).letter ( ',' ).number ( set.margin ).letter ( ',' ).number ( set.spacing ).take ( ) : relative;

	return true;

}

bool workshop::levels_rules ( levels_run& run, const maps::map_tileset& set, const gridding_layout& laid, double aside, stock::text& out ) {

	play::tilework_rules rules;
	stock::lines_writer lines;
	stock::list < uint8_t > before;
	stock::text from = set.file.empty ( ) ? run.path : set.file;
	stock::writer name;
	bool rough = false;

	if ( !tilerules_make ( set, laid.cell, aside, rules, rough ) )
		return false;

	name.add ( stock::path_stem ( from ) );

	if ( set.file.empty ( ) )
		name.letter ( '-' ).add ( tilerules_name ( set.name ) );

	stock::text full = stock::path_join ( stock::path_parent ( from ), name.add ( ".tiles" ).take ( ) );

	if ( !making_relative ( run.root, full, out ) ) {

		levels_note ( run, stock::writer ( ).add ( "tileset " ).add ( set.name ).add ( " is outside the game's folder, so the shapes and animations of its tiles are left out" ).take ( ) );

		return false;

	}

	play::tilework_write ( rules, lines );

	stock::text made ( lines.out.get ( ), lines.out.size ( ) );

	content::import_site site = { run.root };
	content::joined_outcome joined;
	stock::list < uint8_t > letters;

	letters.add ( reinterpret_cast < const uint8_t* > ( made.get ( ) ), made.size ( ) );

	if ( os::file_exists ( full ) && os::file_load ( full, before ) == os::file_error::NONE && content::joining_judge ( site, full, before, letters, joined ) == content::parcel_state::NEWER )
		before.clear ( );

	if ( !before.empty ( ) && !( stock::text ( reinterpret_cast < const char* > ( before.data ( ) ), before.count ( ) ) == made ) ) {

		levels_note ( run, stock::writer ( ).add ( out ).add ( " was there already and is used as it is" ).take ( ) );

		return true;

	}

	if ( before.empty ( ) && os::file_replace ( full, made.get ( ), made.size ( ) ) != os::file_error::NONE ) {

		levels_note ( run, stock::writer ( ).add ( "cannot write " ).add ( out ).take ( ) );

		return false;

	}

	content::joining_keep ( site, full, letters );

	if ( rough )
		levels_note ( run, stock::writer ( ).add ( "some tiles of " ).add ( set.name ).add ( " collide as one simple outline around their shapes" ).take ( ) );

	play::tilework_forget ( full );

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
	gridding_layout laid = gridding_of ( map, layer );

	if ( laid.width > MAP_SIDE_MOST || laid.height > MAP_SIDE_MOST ) {

		levels_note ( run, stock::writer ( ).add ( "layer " ).add ( layer.name ).add ( " takes more than " ).number ( MAP_SIDE_MOST ).add ( " cells a side once its rows are laid as diamonds" ).take ( ) );

		return true;

	}

	bool hexagons = laid.grid == lathe::GRID_2D_HEX_ROWS || laid.grid == lathe::GRID_2D_HEX_COLUMNS;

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

		if ( sheet && sheet->collection && !sheet->pictures.empty ( ) ) {

			if ( !levels_props ( run, layer, set, holder, z, order ) )
				return false;

			continue;

		}

		int32_t columns = sheet ? sheet->columns : 1;
		int32_t rows = sheet && sheet->columns > 0 ? ( sheet->count + sheet->columns - 1 ) / sheet->columns : 1;

		if ( sheet && !levels_picture ( run, *sheet, picture ) ) {

			for ( uint32_t gid : layer.cells )
				if ( maps::map_tileset_of ( map, gid ) == set )
					run.skipped++;

			continue;

		}

		if ( columns < 1 || rows < 1 || columns > static_cast < int32_t > ( TYPES_SPRITE_SHEET_MOST ) || rows > static_cast < int32_t > ( TYPES_SPRITE_SHEET_MOST ) ) {

			levels_note ( run, stock::writer ( ).add ( "tileset " ).add ( sheet ? sheet->name : stock::text ( ) ).add ( " is more than " ).number ( static_cast < int32_t > ( TYPES_SPRITE_SHEET_MOST ) ).add ( " tiles across or down" ).take ( ) );

			continue;

		}

		bool sized = sheet && ( sheet->tile_width != laid.cell [ 0 ] || sheet->tile_height != laid.cell [ 1 ] );
		double aside = sized ? ( sheet->tile_width - cell_x ) * 0.5 : 0.0;
		int64_t count = static_cast < int64_t > ( laid.width ) * laid.height;
		stock::list < uint8_t > bytes;
		bool flipped = false;

		bytes.fill ( static_cast < int32_t > ( TILING_HEAD + count * 3 ), 0 );
		stock::write_le16 ( bytes.data ( ), static_cast < uint16_t > ( laid.width ) );
		stock::write_le16 ( bytes.data ( ) + 2, static_cast < uint16_t > ( laid.height ) );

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

				if ( hexagons && ( gid & ( MAP_FLIP_DIAGONAL | MAP_FLIP_HEX ) ) != 0 ) {

					levels_note ( run, stock::text ( LEVELS_UNTURNED ) );
					gid &= ~( MAP_FLIP_DIAGONAL | MAP_FLIP_HEX );

				}

				int64_t at = gridding_at ( laid, tx, ty );
				uint8_t turn = static_cast < uint8_t > ( ( ( gid & MAP_FLIP_X ) != 0 ? TILING_FLIP_X : 0u ) | ( ( gid & MAP_FLIP_Y ) != 0 ? TILING_FLIP_Y : 0u ) | ( ( gid & MAP_FLIP_DIAGONAL ) != 0 ? TILING_FLIP_DIAGONAL : 0u ) );

				stock::write_le16 ( bytes.data ( ) + TILING_HEAD + at * 2, static_cast < uint16_t > ( local + 1 ) );
				bytes [ static_cast < int32_t > ( TILING_HEAD + count * 2 + at ) ] = turn;
				flipped = flipped || turn != 0;

			}

		}

		if ( !flipped )
			bytes.cut ( static_cast < int32_t > ( TILING_HEAD + count * 2 ) );

		uint64_t id = journal_create ( doc );
		stock::text named = sets.count ( ) > 1 && sheet ? stock::writer ( ).add ( layer.name ).add ( " (" ).add ( sheet->name ).letter ( ')' ).take ( ) : layer.name;
		stock::writer tint;
		entity_filler made ( doc, id );

		tint.real ( static_cast < double > ( layer.tint [ 0 ] ) ).letter ( ' ' ).real ( static_cast < double > ( layer.tint [ 1 ] ) ).letter ( ' ' ).real ( static_cast < double > ( layer.tint [ 2 ] ) ).letter ( ' ' ).real ( layer.visible ? layer.opacity * layer.tint [ 3 ] : 0.0 );
		made.text ( "name.value", named.empty ( ) ? stock::text ( "Tiles" ) : named );
		made.place ( "position.value", ( layer.offset_x + laid.x + aside ) / run.pixels, -( layer.offset_y + laid.y ) / run.pixels, z );
		tileprops_parallax ( run, layer, layer.offset_x + laid.x + aside, layer.offset_y + laid.y, made );
		made.number ( "tile_map_2d.width", laid.width ).number ( "tile_map_2d.height", laid.height );
		made.pair ( "tile_map_2d.cell", laid.cell [ 0 ] / run.pixels, laid.cell [ 1 ] / run.pixels );

		if ( laid.grid != lathe::GRID_2D_SQUARE )
			made.number ( "tile_map_2d.grid", laid.grid );

		if ( sized )
			made.pair ( "tile_map_2d.art", sheet->tile_width / run.pixels, sheet->tile_height / run.pixels );

		made.set ( "tile_map_2d.color", tint.get ( ) ).bytes ( "tile_map_2d.cells", bytes );

		if ( sheet )
			made.text ( "tile_map_2d.picture", picture ).number ( "tile_map_2d.columns", columns ).number ( "tile_map_2d.rows", rows );

		stock::text rules;

		if ( sheet && levels_rules ( run, *sheet, laid, aside, rules ) )
			made.text ( "tile_map_2d.rules", rules ).truth ( "tile_map_2d.solid", tilerules_solid ( *sheet, layer.cells ) );

		if ( !made.under ( holder, order++ ).fine )
			return false;

		levels_properties ( run, id, layer.properties );
		run.tile_maps++;

	}

	return true;

}

bool workshop::levels_props ( levels_run& run, const maps::map_layer& layer, int32_t set, uint64_t holder, double z, int32_t& order ) {

	document& doc = *run.at->doc;
	const maps::map_document& map = *run.document;
	const maps::map_tileset& sheet = map.tilesets [ set ];
	uint64_t id = journal_create ( doc );
	int32_t inside = 0;
	entity_filler made ( doc, id );

	made.text ( "name.value", layer.name.empty ( ) ? sheet.name : layer.name ).place ( "position.value", layer.offset_x / run.pixels, -layer.offset_y / run.pixels, z );
	tileprops_parallax ( run, layer, layer.offset_x, layer.offset_y, made );
	made.under ( holder, order++ );

	bool fine = made.fine;

	for ( int32_t cell = 0; fine && cell < layer.cells.count ( ); cell++ ) {

		uint32_t gid = layer.cells [ cell ];

		if ( maps::map_tileset_of ( map, gid ) != set )
			continue;

		const maps::map_tile_picture* shown = maps::map_tile_picture_of ( map, set, gid );
		stock::text picture;

		if ( run.sprites >= LEVELS_SPRITES_MOST || !shown || shown->width <= 0 || shown->height <= 0 || !tileprops_picture ( run, *shown, picture ) ) {

			run.skipped++;
			levels_note ( run, stock::writer ( ).add ( "tileset " ).add ( sheet.name ).add ( run.sprites >= LEVELS_SPRITES_MOST ? " would take more sprites than a map may have" : " has a tile whose picture is outside the game's folder or without a size" ).take ( ) );

			continue;

		}

		fine = levels_prop ( run, layer, cell, set, *shown, picture, id, inside++ );

	}

	if ( fine )
		levels_properties ( run, id, layer.properties );

	return fine;

}

bool workshop::levels_prop ( levels_run& run, const maps::map_layer& layer, int32_t cell, int32_t set, const maps::map_tile_picture& shown, const stock::text& picture, uint64_t holder, int32_t order ) {

	document& doc = *run.at->doc;
	uint32_t gid = layer.cells [ cell ];
	bool across = ( gid & MAP_FLIP_X ) != 0;
	bool down = ( gid & MAP_FLIP_Y ) != 0;
	bool hexagons = run.document->orientation == "hexagonal";
	bool turned = !hexagons && ( gid & MAP_FLIP_DIAGONAL ) != 0;
	double wide = turned ? shown.height : shown.width;
	double high = turned ? shown.width : shown.height;
	double left = 0.0;
	double bottom = 0.0;
	uint64_t id = journal_create ( doc );
	stock::writer tint;
	entity_filler made ( doc, id );

	tint.real ( static_cast < double > ( layer.tint [ 0 ] ) ).letter ( ' ' ).real ( static_cast < double > ( layer.tint [ 1 ] ) ).letter ( ' ' ).real ( static_cast < double > ( layer.tint [ 2 ] ) ).letter ( ' ' ).real ( layer.visible ? layer.opacity * layer.tint [ 3 ] : 0.0 );
	gridding_corner ( *run.document, layer, cell % layer.width, cell / layer.width, left, bottom );

	if ( hexagons && ( gid & ( MAP_FLIP_DIAGONAL | MAP_FLIP_HEX ) ) != 0 )
		levels_note ( run, stock::text ( LEVELS_UNTURNED ) );

	made.text ( "name.value", stock::path_stem ( shown.image ) ).place ( "position.value", ( left + wide * 0.5 ) / run.pixels, ( high * 0.5 - bottom ) / run.pixels, 0.0 );
	made.text ( "sprite_2d.picture", picture ).pair ( "sprite_2d.size", shown.width / run.pixels, shown.height / run.pixels ).set ( "sprite_2d.color", tint.get ( ) );
	made.truth ( "sprite_2d.flip_x", turned ? down : across ).truth ( "sprite_2d.flip_y", turned ? !across : down );

	if ( turned )
		made.real ( "rotation_2d.angle", -90.0 * stock::radians_per_degree );

	run.sprites++;
	tileprops_moves ( run, set, gid, made );

	return made.under ( holder, order ).fine && tileprops_shapes ( run, set, gid, turned ? down : across, turned ? !across : down, made );

}

bool workshop::levels_ints ( levels_run& run, const maps::map_layer& layer, uint64_t holder, double z, int32_t& order ) {

	document& doc = *run.at->doc;
	int64_t count = static_cast < int64_t > ( layer.width ) * layer.height;
	stock::list < uint8_t > bytes;

	bytes.fill ( static_cast < int32_t > ( TILING_HEAD + count * 2 ), 0 );
	stock::write_le16 ( bytes.data ( ), static_cast < uint16_t > ( layer.width ) );
	stock::write_le16 ( bytes.data ( ) + 2, static_cast < uint16_t > ( layer.height ) );

	for ( int32_t ty = 0; ty < layer.height; ty++ )
		for ( int32_t tx = 0; tx < layer.width; tx++ )
			stock::write_le16 ( bytes.data ( ) + TILING_HEAD + ( static_cast < int64_t > ( layer.height - 1 - ty ) * layer.width + tx ) * 2, static_cast < uint16_t > ( stock::min < uint32_t > ( layer.cells [ ty * layer.width + tx ], 65535u ) ) );

	entity_filler made ( doc, journal_create ( doc ) );

	made.text ( "name.value", layer.name.empty ( ) ? stock::text ( "Int grid" ) : layer.name );
	made.place ( "position.value", layer.offset_x / run.pixels, -( layer.offset_y + layer.height * static_cast < double > ( layer.cell_height ) ) / run.pixels, z );
	made.number ( "tile_map_2d.width", layer.width ).number ( "tile_map_2d.height", layer.height );
	made.pair ( "tile_map_2d.cell", static_cast < double > ( layer.cell_width ) / run.pixels, static_cast < double > ( layer.cell_height ) / run.pixels );
	made.bytes ( "tile_map_2d.cells", bytes ).under ( holder, order++ );

	if ( made.fine )
		run.tile_maps++;

	return made.fine;

}

bool workshop::levels_image ( levels_run& run, const maps::map_layer& layer, uint64_t holder, double z, int32_t& order ) {

	document& doc = *run.at->doc;
	stock::text relative;
	stock::list < uint8_t > bytes;
	image::picture read;
	stock::text why;
	double wide = 0.0;
	double high = 0.0;

	if ( layer.image.empty ( ) && !( layer.wide > 0.0 && layer.high > 0.0 ) )
		return true;

	if ( layer.wide > 0.0 && layer.high > 0.0 ) {

		maps::map_tile_picture shown = layer.shown;

		shown.image = layer.image;
		wide = layer.wide / run.pixels;
		high = layer.high / run.pixels;

		if ( !layer.image.empty ( ) && !tileprops_picture ( run, shown, relative ) ) {

			levels_note ( run, stock::writer ( ).add ( "the picture of layer " ).add ( layer.name ).add ( " is outside the game's folder; import it too" ).take ( ) );

			return true;

		}

	} else if ( !making_relative ( run.root, layer.image, relative ) || os::file_load ( layer.image, bytes ) != os::file_error::NONE || !image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, read, why ) ) {

		levels_note ( run, stock::writer ( ).add ( "image layer " ).add ( layer.name ).add ( "'s picture is outside the game's folder or cannot be read" ).take ( ) );

		return true;

	} else {

		wide = read.width / run.pixels;
		high = read.height / run.pixels;

	}

	uint64_t id = journal_create ( doc );
	stock::writer tint;
	entity_filler made ( doc, id );

	tint.real ( static_cast < double > ( layer.tint [ 0 ] ) ).letter ( ' ' ).real ( static_cast < double > ( layer.tint [ 1 ] ) ).letter ( ' ' ).real ( static_cast < double > ( layer.tint [ 2 ] ) ).letter ( ' ' ).real ( layer.visible ? layer.opacity * layer.tint [ 3 ] : 0.0 );
	made.text ( "name.value", layer.name.empty ( ) ? stock::text ( "Image" ) : layer.name );
	made.place ( "position.value", layer.offset_x / run.pixels + wide * 0.5, -layer.offset_y / run.pixels - high * 0.5, z );
	tileprops_parallax ( run, layer, layer.offset_x + wide * run.pixels * 0.5, layer.offset_y + high * run.pixels * 0.5, made );

	if ( layer.image.empty ( ) )
		made.pair ( "scale_2d.value", wide, high ).set ( "shape_2d.color", tint.get ( ) );
	else
		made.text ( "sprite_2d.picture", relative ).pair ( "sprite_2d.size", wide, high ).set ( "sprite_2d.color", tint.get ( ) );

	made.under ( holder, order++ );

	if ( !made.fine )
		return false;

	levels_properties ( run, id, layer.properties );
	run.pictures++;

	return true;

}

bool workshop::levels_object ( levels_run& run, const maps::map_object& given, uint64_t holder, int32_t order ) {

	document& doc = *run.at->doc;
	const maps::map_document& map = *run.document;
	maps::map_object object = gridding_object ( map, given );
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
	stock::text named = !object.name.empty ( ) ? object.name : !object.kind.empty ( ) ? object.kind : stock::writer ( ).add ( "Object " ).number ( object.id ).take ( );
	entity_filler made ( doc, id );

	made.text ( "name.value", named ).place ( "position.value", center_x / run.pixels, -center_y / run.pixels, 0.0 );
	made.text ( "object_2d.kind", object.kind ).pair ( "object_2d.size", object.width / run.pixels, object.height / run.pixels );
	made.number ( "object_2d.shape", static_cast < int32_t > ( object.shape ) ).text ( "object_2d.properties", levels_lines ( object.properties, object.words ) );

	if ( object.rotation != 0.0 )
		made.real ( "rotation_2d.angle", -turn );

	if ( !object.points.empty ( ) ) {

		stock::list < uint8_t > bytes;

		for ( const maps::map_point& point : object.points ) {

			float xy [ 2 ] = { static_cast < float > ( point.x / run.pixels ), static_cast < float > ( -point.y / run.pixels ) };

			bytes.add ( reinterpret_cast < const uint8_t* > ( xy ), 8 );

		}

		made.bytes ( "object_2d.points", bytes );

	}

	int32_t set = object.shape == maps::map_shape::TILE ? maps::map_tileset_of ( map, object.gid ) : -1;
	const maps::map_tile_picture* own = set >= 0 ? maps::map_tile_picture_of ( map, set, object.gid ) : nullptr;
	stock::text picture;

	if ( made.fine && own && tileprops_picture ( run, *own, picture ) ) {

		made.text ( "sprite_2d.picture", picture ).pair ( "sprite_2d.size", object.width / run.pixels, object.height / run.pixels );
		made.set ( "sprite_2d.color", object.visible ? "1 1 1 1" : "1 1 1 0" );
		made.truth ( "sprite_2d.flip_x", ( object.gid & MAP_FLIP_X ) != 0 ).truth ( "sprite_2d.flip_y", ( object.gid & MAP_FLIP_Y ) != 0 );
		tileprops_moves ( run, set, object.gid, made );

	} else if ( made.fine && set >= 0 && levels_picture ( run, map.tilesets [ set ], picture ) ) {

		const maps::map_tileset& sheet = map.tilesets [ set ];
		int32_t rows = sheet.columns > 0 ? ( sheet.count + sheet.columns - 1 ) / sheet.columns : 1;

		made.text ( "sprite_2d.picture", picture ).pair ( "sprite_2d.size", object.width / run.pixels, object.height / run.pixels );
		made.number ( "sprite_2d.columns", stock::max ( 1, sheet.columns ) ).number ( "sprite_2d.rows", stock::max ( 1, rows ) );
		made.number ( "sprite_2d.frame", static_cast < int64_t > ( object.gid & MAP_GID_MASK ) - sheet.first );
		made.set ( "sprite_2d.color", object.visible ? "1 1 1 1" : "1 1 1 0" );
		made.truth ( "sprite_2d.flip_x", ( object.gid & MAP_FLIP_X ) != 0 ).truth ( "sprite_2d.flip_y", ( object.gid & MAP_FLIP_Y ) != 0 );

	}

	if ( !made.under ( holder, order ).fine )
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
	entity_filler made ( doc, id );

	made.text ( "name.value", named );
	made.place ( "position.value", layer.offset_x / run.pixels, -layer.offset_y / run.pixels, layer.kind == maps::map_layer_kind::GROUP ? 0.0 : z );
	tileprops_parallax ( run, layer, layer.offset_x, layer.offset_y, made );

	if ( !made.under ( holder, order++ ).fine )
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

		out.message = stock::writer ( ).add ( "the map must be inside the game's folder, " ).add ( run.root ).take ( );

		return false;

	}

	run.path = stock::path_join ( run.root, relative );

	if ( !maps::map_load ( run.path, map, why ) ) {

		out.message = stock::writer ( ).add ( "the map cannot be read: " ).add ( why ).take ( );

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
	run.top = top;

	bool fine = entity_filler ( doc, top ).text ( "name.value", stock::path_stem ( relative ) ).set ( "position.value", place.get ( ) ).fine;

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
			fine = entity_filler ( doc, holder ).text ( "name.value", one.name.empty ( ) ? stock::text ( "Level" ) : one.name ).place ( "position.value", one.x / run.pixels, -one.y / run.pixels, 0.0 ).under ( top, order++ ).fine;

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

	if ( run.sprites > 0 )
		said.add ( ", " ).number ( run.sprites ).add ( run.sprites == 1 ? " tile as a sprite" : " tiles as sprites" );

	if ( leveled )
		said.add ( " in " ).number ( map.levels.count ( ) ).add ( map.levels.count ( ) == 1 ? " level" : " levels" );

	said.add ( " at " ).real ( run.pixels ).add ( " pixels a unit" );

	if ( run.skipped > 0 )
		said.add ( "; " ).number ( run.skipped ).add ( run.skipped == 1 ? " tile left out" : " tiles left out" );

	if ( map.left_out > 0 )
		said.add ( "; " ).number ( map.left_out ).add ( map.left_out == 1 ? " tile of a stack left out" : " tiles of stacks left out" );

	if ( map.shrinks )
		said.add ( "; layers that shrink with their parallax keep their full size" );

	if ( run.unapplied > 0 )
		said.add ( "; " ).number ( run.unapplied ).add ( run.unapplied == 1 ? " property naming a field could not be set" : " properties naming fields could not be set" );

	for ( const stock::text& note : run.notes )
		said.add ( "; " ).add ( note );

	out.value = stock::writer ( ).letter ( '@' ).natural ( top ).take ( );
	out.message = stock::text ( said.get ( ) );

	return true;

}