#include "maps/ldtk/ldtk.h"
#include "maps/tiled/tmj/tmj.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

int32_t maps::ldtk_tileset_uid ( const map_document& document, int64_t uid ) {

	for ( int32_t i = 0; i < document.tilesets.count ( ); i++ )
		if ( document.tilesets [ i ].uid == uid )
			return i;

	return -1;

}

void maps::ldtk_fields ( const stock::json_document& json, int32_t list, stock::list < map_property >& out ) {

	if ( stock::json_kind_of ( json, list ) != stock::json_kind::LIST )
		return;

	for ( int32_t one = json.nodes [ list ].first; one != JSON_NO_NODE; one = json.nodes [ one ].next ) {

		const char* name = tmj_text ( json, one, "__identifier" );
		const char* kind = tmj_text ( json, one, "__type" );

		map_property_add ( out, name, kind, tmj_value ( json, stock::json_member ( json, one, "__value" ) ).get ( ) );

	}

}

bool maps::ldtk_tiles ( const stock::json_document& json, int32_t list, const map_layer& base, int32_t tileset, map_document& out, stock::text& why ) {

	if ( stock::json_kind_of ( json, list ) != stock::json_kind::LIST || json.nodes [ list ].count == 0 )
		return true;

	if ( tileset < 0 ) {

		why = stock::text ( stock::writer ( ).add ( "layer " ).add ( base.name ).add ( " has tiles but names no tileset" ).get ( ) );

		return false;

	}

	const map_tileset& set = out.tilesets [ tileset ];
	stock::list < map_layer > stacked;
	int32_t grid = stock::max ( 1, base.cell_width );

	for ( int32_t one = json.nodes [ list ].first; one != JSON_NO_NODE; one = json.nodes [ one ].next ) {

		int32_t place = stock::json_member ( json, one, "px" );
		int64_t tile = tmj_whole ( json, one, "t", -1, -1, 1ll << 30 );
		int64_t flips = tmj_whole ( json, one, "f", 0, 0, 3 );

		if ( stock::json_kind_of ( json, place ) != stock::json_kind::LIST || json.nodes [ place ].count < 2 || tile < 0 || tile >= stock::max ( 1, set.count ) )
			continue;

		double px = stock::json_number_of ( json, stock::json_item ( json, place, 0 ), -1.0 );
		double py = stock::json_number_of ( json, stock::json_item ( json, place, 1 ), -1.0 );
		int64_t cx = static_cast < int64_t > ( stock::floor ( px / grid ) );
		int64_t cy = static_cast < int64_t > ( stock::floor ( py / grid ) );

		if ( !( px >= 0.0 ) || !( py >= 0.0 ) || cx >= base.width || cy >= base.height )
			continue;

		uint32_t gid = static_cast < uint32_t > ( set.first + tile ) | ( ( flips & 1 ) != 0 ? MAP_FLIP_X : 0u ) | ( ( flips & 2 ) != 0 ? MAP_FLIP_Y : 0u );
		int32_t cell = static_cast < int32_t > ( cy * base.width + cx );
		int32_t into = 0;

		while ( into < stacked.count ( ) && stacked [ into ].cells [ cell ] != 0 )
			into++;

		if ( into == stacked.count ( ) ) {

			if ( stacked.count ( ) >= LDTK_STACKED_MOST )
				continue;

			map_layer made = base;

			made.kind = map_layer_kind::TILES;
			made.cells.fill ( base.width * base.height, 0 );

			if ( into > 0 )
				made.name = stock::text ( stock::writer ( ).add ( base.name ).letter ( ' ' ).number ( into + 1 ).get ( ) );

			stacked.push ( stock::move ( made ) );

		}

		stacked [ into ].cells [ cell ] = gid;

	}

	for ( map_layer& one : stacked ) {

		if ( out.layers.count ( ) >= MAP_LAYERS_MOST )
			return map_most ( "the map has", MAP_LAYERS_MOST, "layers", why );

		out.layers.push ( stock::move ( one ) );

	}

	return true;

}

bool maps::ldtk_entity ( const stock::json_document& json, int32_t node, const map_document& document, map_object& made, stock::text& why ) {

	const char* name = tmj_text ( json, node, "__identifier" );
	const char* iid = tmj_text ( json, node, "iid" );
	int32_t place = stock::json_member ( json, node, "px" );
	int32_t pivot = stock::json_member ( json, node, "__pivot" );
	int32_t tile = stock::json_member ( json, node, "__tile" );

	made.name = stock::text ( name ? name : "" );
	made.kind = made.name;
	made.width = tmj_real ( json, node, "width", 0.0 );
	made.height = tmj_real ( json, node, "height", 0.0 );

	if ( stock::json_kind_of ( json, place ) != stock::json_kind::LIST || json.nodes [ place ].count < 2 ) {

		why = stock::text ( stock::writer ( ).add ( "entity " ).add ( made.name ).add ( " has no place" ).get ( ) );

		return false;

	}

	double px = stock::json_number_of ( json, stock::json_item ( json, place, 0 ), 0.0 );
	double py = stock::json_number_of ( json, stock::json_item ( json, place, 1 ), 0.0 );
	double ax = stock::json_number_of ( json, stock::json_item ( json, pivot, 0 ), 0.0 );
	double ay = stock::json_number_of ( json, stock::json_item ( json, pivot, 1 ), 0.0 );

	made.x = px - ax * made.width;
	made.y = py - ay * made.height;

	if ( iid )
		map_property_add ( made.properties, "iid", "String", iid );

	ldtk_fields ( json, stock::json_member ( json, node, "fieldInstances" ), made.properties );

	if ( stock::json_kind_of ( json, tile ) == stock::json_kind::OBJECT ) {

		int32_t set = ldtk_tileset_uid ( document, tmj_whole ( json, tile, "tilesetUid", -1, -1, 1ll << 40 ) );
		int32_t rect = stock::json_member ( json, tile, "srcRect" );
		double tx = tmj_real ( json, tile, "x", stock::json_number_of ( json, stock::json_item ( json, rect, 0 ), -1.0 ) );
		double ty = tmj_real ( json, tile, "y", stock::json_number_of ( json, stock::json_item ( json, rect, 1 ), -1.0 ) );

		if ( set >= 0 ) {

			const map_tileset& sheet = document.tilesets [ set ];
			double step_x = sheet.tile_width + sheet.spacing;
			double step_y = sheet.tile_height + sheet.spacing;
			double column = ( tx - sheet.margin ) / step_x;
			double row = ( ty - sheet.margin ) / step_y;

			if ( step_x > 0.0 && step_y > 0.0 && column >= 0.0 && row >= 0.0 && column == stock::floor ( column ) && row == stock::floor ( row ) && column < sheet.columns ) {

				int64_t index = static_cast < int64_t > ( row ) * sheet.columns + static_cast < int64_t > ( column );

				if ( index < sheet.count ) {

					made.gid = static_cast < uint32_t > ( sheet.first + index );
					made.shape = map_shape::TILE;
					made.y += made.height;

				}

			}

		}

	}

	if ( !( made.x == made.x ) || !( made.y == made.y ) || !( made.width >= 0.0 ) || !( made.height >= 0.0 ) ) {

		why = stock::text ( stock::writer ( ).add ( "entity " ).add ( made.name ).add ( " has a place or size that is not a number" ).get ( ) );

		return false;

	}

	return true;

}

bool maps::ldtk_layer ( const stock::json_document& json, int32_t node, int32_t level, map_document& out, stock::text& why ) {

	const char* kind = tmj_text ( json, node, "__type" );
	const char* name = tmj_text ( json, node, "__identifier" );
	map_layer base;

	if ( !kind )
		return map_fail ( "a layer instance has no type", why );

	base.name = stock::text ( name ? name : "" );
	base.level = level;
	base.width = static_cast < int32_t > ( tmj_whole ( json, node, "__cWid", 0, 0, 1ll << 30 ) );
	base.height = static_cast < int32_t > ( tmj_whole ( json, node, "__cHei", 0, 0, 1ll << 30 ) );
	base.cell_width = static_cast < int32_t > ( tmj_whole ( json, node, "__gridSize", out.tile_width, 1, 1 << 20 ) );
	base.cell_height = base.cell_width;
	base.offset_x = tmj_real ( json, node, "__pxTotalOffsetX", 0.0 );
	base.offset_y = tmj_real ( json, node, "__pxTotalOffsetY", 0.0 );
	base.opacity = stock::clamp ( tmj_real ( json, node, "__opacity", 1.0 ), 0.0, 1.0 );
	base.visible = tmj_truth ( json, node, "visible", true );

	if ( !map_cells_fit ( base.width, base.height, why ) )
		return false;

	if ( out.layers.count ( ) >= MAP_LAYERS_MOST )
		return map_most ( "the map has", MAP_LAYERS_MOST, "layers", why );

	int32_t tileset = ldtk_tileset_uid ( out, tmj_whole ( json, node, "__tilesetDefUid", -1, -1, 1ll << 40 ) );

	if ( stock::equal ( kind, "Entities" ) ) {

		int32_t list = stock::json_member ( json, node, "entityInstances" );

		base.kind = map_layer_kind::OBJECTS;

		for ( int32_t one = stock::json_kind_of ( json, list ) == stock::json_kind::LIST ? json.nodes [ list ].first : JSON_NO_NODE; one != JSON_NO_NODE; one = json.nodes [ one ].next ) {

			map_object made;

			if ( base.objects.count ( ) >= MAP_OBJECTS_MOST )
				return map_most ( "an entity layer has", MAP_OBJECTS_MOST, "entities", why );

			if ( !ldtk_entity ( json, one, out, made, why ) )
				return false;

			base.objects.push ( stock::move ( made ) );

		}

		out.layers.push ( stock::move ( base ) );

		return true;

	}

	if ( stock::equal ( kind, "IntGrid" ) ) {

		map_layer ints = base;
		int32_t csv = stock::json_member ( json, node, "intGridCsv" );
		int32_t sparse = stock::json_member ( json, node, "intGrid" );

		ints.kind = map_layer_kind::INTS;
		ints.cells.fill ( base.width * base.height, 0 );

		if ( stock::json_kind_of ( json, csv ) == stock::json_kind::LIST ) {

			if ( json.nodes [ csv ].count != base.width * base.height ) {

				why = stock::text ( stock::writer ( ).add ( "int grid " ).add ( base.name ).add ( " holds " ).number ( json.nodes [ csv ].count ).add ( " values for " ).number ( base.width * base.height ).add ( " cells" ).get ( ) );

				return false;

			}

			int32_t at = 0;

			for ( int32_t one = json.nodes [ csv ].first; one != JSON_NO_NODE; one = json.nodes [ one ].next )
				ints.cells [ at++ ] = static_cast < uint32_t > ( stock::clamp < int64_t > ( stock::json_integer_of ( json, one, 0 ), 0, 65535 ) );

		} else if ( stock::json_kind_of ( json, sparse ) == stock::json_kind::LIST ) {

			for ( int32_t one = json.nodes [ sparse ].first; one != JSON_NO_NODE; one = json.nodes [ one ].next ) {

				int64_t coord = tmj_whole ( json, one, "coordId", -1, -1, 1ll << 40 );

				if ( coord >= 0 && coord < ints.cells.count ( ) )
					ints.cells [ static_cast < int32_t > ( coord ) ] = static_cast < uint32_t > ( tmj_whole ( json, one, "v", 0, 0, 65535 ) );

			}

		}

		out.layers.push ( stock::move ( ints ) );

		return ldtk_tiles ( json, stock::json_member ( json, node, "autoLayerTiles" ), base, tileset, out, why );

	}

	if ( stock::equal ( kind, "AutoLayer" ) )
		return ldtk_tiles ( json, stock::json_member ( json, node, "autoLayerTiles" ), base, tileset, out, why );

	if ( stock::equal ( kind, "Tiles" ) )
		return ldtk_tiles ( json, stock::json_member ( json, node, "gridTiles" ), base, tileset, out, why );

	why = stock::text ( stock::writer ( ).add ( "layer " ).add ( base.name ).add ( " is of an unknown type " ).add ( kind ).get ( ) );

	return false;

}

bool maps::ldtk_level ( const stock::json_document& json, int32_t node, int32_t index, map_document& out, stock::text& why ) {

	int32_t list = stock::json_member ( json, node, "layerInstances" );

	if ( stock::json_kind_of ( json, list ) != stock::json_kind::LIST )
		return true;

	for ( int32_t at = json.nodes [ list ].count - 1; at >= 0; at-- )
		if ( !ldtk_layer ( json, stock::json_item ( json, list, at ), index, out, why ) )
			return false;

	return true;

}

bool maps::ldtk_level_read ( const char* letters, int32_t size, int32_t index, map_document& out, stock::text& why ) {

	stock::json_document json;

	if ( !stock::json_read ( letters, size, json ) || stock::json_kind_of ( json, 0 ) != stock::json_kind::OBJECT ) {

		why = stock::text ( stock::writer ( ).add ( "a level file's JSON is damaged at line " ).number ( json.line ).add ( ": " ).add ( json.problem.empty ( ) ? "it is not an object" : json.problem.get ( ) ).get ( ) );

		return false;

	}

	return ldtk_level ( json, 0, index, out, why );

}

bool maps::ldtk_levels ( const stock::json_document& json, int32_t list, map_document& out, stock::text& why ) {

	if ( stock::json_kind_of ( json, list ) != stock::json_kind::LIST )
		return true;

	for ( int32_t node = json.nodes [ list ].first; node != JSON_NO_NODE; node = json.nodes [ node ].next ) {

		map_level made;
		const char* name = tmj_text ( json, node, "identifier" );
		const char* source = tmj_text ( json, node, "externalRelPath" );

		if ( out.levels.count ( ) >= LDTK_LEVELS_MOST )
			return map_most ( "the project has", LDTK_LEVELS_MOST, "levels", why );

		made.name = stock::text ( name ? name : "" );
		made.x = tmj_real ( json, node, "worldX", 0.0 );
		made.y = tmj_real ( json, node, "worldY", 0.0 );
		made.width = static_cast < int32_t > ( tmj_whole ( json, node, "pxWid", 0, 0, 1 << 30 ) );
		made.height = static_cast < int32_t > ( tmj_whole ( json, node, "pxHei", 0, 0, 1 << 30 ) );
		made.source = stock::text ( source ? source : "" );
		ldtk_fields ( json, stock::json_member ( json, node, "fieldInstances" ), made.properties );
		out.levels.push ( stock::move ( made ) );

		if ( !ldtk_level ( json, node, out.levels.count ( ) - 1, out, why ) )
			return false;

	}

	return true;

}

bool maps::ldtk_read ( const char* letters, int32_t size, map_document& out, stock::text& why ) {

	stock::json_document json;

	out = map_document ( );
	out.format = stock::text ( "ldtk" );
	out.orientation = stock::text ( "orthogonal" );

	if ( !stock::json_read ( letters, size, json ) || stock::json_kind_of ( json, 0 ) != stock::json_kind::OBJECT ) {

		why = stock::text ( stock::writer ( ).add ( "the project's JSON is damaged at line " ).number ( json.line ).add ( ": " ).add ( json.problem.empty ( ) ? "it is not an object" : json.problem.get ( ) ).get ( ) );

		return false;

	}

	int32_t defs = stock::json_member ( json, 0, "defs" );

	if ( !tmj_text ( json, 0, "jsonVersion" ) || stock::json_kind_of ( json, defs ) != stock::json_kind::OBJECT )
		return map_fail ( "the file is not an LDtk project: it has no jsonVersion or defs", why );

	out.tile_width = static_cast < int32_t > ( tmj_whole ( json, 0, "defaultGridSize", 16, 1, 1 << 20 ) );
	out.tile_height = out.tile_width;

	int32_t sets = stock::json_member ( json, defs, "tilesets" );
	int64_t next = 1;

	for ( int32_t node = stock::json_kind_of ( json, sets ) == stock::json_kind::LIST ? json.nodes [ sets ].first : JSON_NO_NODE; node != JSON_NO_NODE; node = json.nodes [ node ].next ) {

		map_tileset made;
		const char* name = tmj_text ( json, node, "identifier" );
		const char* image = tmj_text ( json, node, "relPath" );

		if ( out.tilesets.count ( ) >= MAP_TILESETS_MOST )
			return map_most ( "the project has", MAP_TILESETS_MOST, "tilesets", why );

		made.first = next;
		made.uid = static_cast < int32_t > ( tmj_whole ( json, node, "uid", -1, -1, 0x7FFFFFFF ) );
		made.name = stock::text ( name ? name : "" );
		made.image = stock::text ( image ? image : "" );
		made.image_width = static_cast < int32_t > ( tmj_whole ( json, node, "pxWid", 0, 0, 1 << 20 ) );
		made.image_height = static_cast < int32_t > ( tmj_whole ( json, node, "pxHei", 0, 0, 1 << 20 ) );
		made.tile_width = static_cast < int32_t > ( tmj_whole ( json, node, "tileGridSize", 0, 0, 1 << 20 ) );
		made.tile_height = made.tile_width;
		made.spacing = static_cast < int32_t > ( tmj_whole ( json, node, "spacing", 0, 0, 1 << 20 ) );
		made.margin = static_cast < int32_t > ( tmj_whole ( json, node, "padding", 0, 0, 1 << 20 ) );
		made.columns = static_cast < int32_t > ( tmj_whole ( json, node, "__cWid", 0, 0, 1 << 20 ) );
		made.count = made.columns * static_cast < int32_t > ( tmj_whole ( json, node, "__cHei", 0, 0, 1 << 20 ) );
		made.collection = made.image.empty ( );
		map_tileset_grid ( made );

		if ( made.count < 0 || made.count > ( 1 << 24 ) )
			return map_fail ( "a tileset holds more tiles than Lathe takes", why );

		next += stock::max ( 1, made.count );
		out.tilesets.push ( stock::move ( made ) );

	}

	int32_t levels = stock::json_member ( json, 0, "levels" );

	if ( stock::json_kind_of ( json, levels ) == stock::json_kind::LIST && json.nodes [ levels ].count > 0 )
		return ldtk_levels ( json, levels, out, why );

	int32_t worlds = stock::json_member ( json, 0, "worlds" );

	for ( int32_t world = stock::json_kind_of ( json, worlds ) == stock::json_kind::LIST ? json.nodes [ worlds ].first : JSON_NO_NODE; world != JSON_NO_NODE; world = json.nodes [ world ].next )
		if ( !ldtk_levels ( json, stock::json_member ( json, world, "levels" ), out, why ) )
			return false;

	return true;

}