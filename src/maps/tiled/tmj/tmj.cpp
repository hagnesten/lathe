#include "maps/tiled/tmj/tmj.h"
#include "maps/tiled/data/data.h"
#include "maps/tiled/shared/shared.h"
#include "maps/tiled/tmx/tmx.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

const char* maps::tmj_text ( const stock::json_document& json, int32_t node, const char* name ) {

	int32_t found = stock::json_member ( json, node, name );

	return stock::json_kind_of ( json, found ) == stock::json_kind::TEXT ? stock::json_text_of ( json, found ) : nullptr;

}

double maps::tmj_real ( const stock::json_document& json, int32_t node, const char* name, double fallback ) {

	int32_t found = stock::json_member ( json, node, name );

	return stock::json_kind_of ( json, found ) == stock::json_kind::NUMBER ? stock::json_number_of ( json, found, fallback ) : fallback;

}

int64_t maps::tmj_whole ( const stock::json_document& json, int32_t node, const char* name, int64_t fallback, int64_t least, int64_t most ) {

	int32_t found = stock::json_member ( json, node, name );

	if ( stock::json_kind_of ( json, found ) != stock::json_kind::NUMBER )
		return fallback;

	return stock::clamp < int64_t > ( stock::json_integer_of ( json, found, fallback ), least, most );

}

bool maps::tmj_truth ( const stock::json_document& json, int32_t node, const char* name, bool fallback ) {

	int32_t found = stock::json_member ( json, node, name );

	return stock::json_kind_of ( json, found ) == stock::json_kind::TRUTH ? stock::json_truth_of ( json, found, fallback ) : fallback;

}

stock::text maps::tmj_value ( const stock::json_document& json, int32_t node ) {

	const stock::json_node* one = stock::json_at ( json, node );

	if ( !one )
		return stock::text ( );

	switch ( one->kind ) {

		case stock::json_kind::TEXT:
			return stock::text ( stock::json_text_of ( json, node ), one->text_size );

		case stock::json_kind::TRUTH:
			return stock::text ( one->truth ? "true" : "false" );

		case stock::json_kind::NUMBER:
			return one->whole ? stock::text ( stock::writer ( ).number ( one->integer ).get ( ) ) : stock::text ( stock::writer ( ).real ( one->number ).get ( ) );

		case stock::json_kind::NOTHING:
			return stock::text ( );

		default: {

			stock::json_writer out;

			stock::json_write_node ( out, json, node );

			return stock::text ( out.out.get ( ), out.out.size ( ) );

		}

	}

}

void maps::tmj_properties ( const stock::json_document& json, int32_t node, stock::list < map_property >& out ) {

	int32_t list = stock::json_member ( json, node, "properties" );

	for ( int32_t i = 0; stock::json_item ( json, list, i ) >= 0; i++ ) {

		int32_t one = stock::json_item ( json, list, i );
		const char* name = tmj_text ( json, one, "name" );
		const char* kind = tmj_text ( json, one, "type" );
		int32_t value = stock::json_member ( json, one, "value" );

		if ( kind && stock::equal ( kind, "class" ) && stock::json_kind_of ( json, value ) == stock::json_kind::OBJECT ) {

			for ( int32_t member = json.nodes [ value ].first; member != JSON_NO_NODE; member = json.nodes [ member ].next ) {

				stock::text full ( stock::writer ( ).add ( name ? name : "" ).letter ( '.' ).add ( stock::json_key_of ( json, member ) ).get ( ) );

				map_property_add ( out, full.get ( ), "string", tmj_value ( json, member ).get ( ) );

			}

			continue;

		}

		map_property_add ( out, name, kind, tmj_value ( json, value ).get ( ) );

	}

}

bool maps::tmj_tiles ( const stock::json_document& json, int32_t node, map_tileset& out, stock::text& why ) {

	for ( int32_t tile = stock::json_kind_of ( json, node ) == stock::json_kind::LIST ? json.nodes [ node ].first : JSON_NO_NODE; tile != JSON_NO_NODE; tile = json.nodes [ tile ].next ) {

		const char* kind = tmj_text ( json, tile, "class" );
		int32_t shapes = stock::json_member ( json, stock::json_member ( json, tile, "objectgroup" ), "objects" );
		int32_t moving = stock::json_member ( json, tile, "animation" );
		map_tile made;

		if ( !kind || !kind [ 0 ] )
			kind = tmj_text ( json, tile, "type" );

		made.id = tmj_whole ( json, tile, "id", 0, 0, 1 << 28 );
		made.kind = stock::text ( kind ? kind : "" );
		tmj_properties ( json, tile, made.properties );

		for ( int32_t one = stock::json_kind_of ( json, shapes ) == stock::json_kind::LIST ? json.nodes [ shapes ].first : JSON_NO_NODE; one != JSON_NO_NODE; one = json.nodes [ one ].next ) {

			map_object shape;

			if ( made.shapes.count ( ) >= MAP_SHAPES_MOST )
				return map_most ( "a tile has", MAP_SHAPES_MOST, "shapes", why );

			if ( !tmj_object ( json, one, shape, why ) )
				return false;

			made.shapes.push ( stock::move ( shape ) );

		}

		for ( int32_t one = stock::json_kind_of ( json, moving ) == stock::json_kind::LIST ? json.nodes [ moving ].first : JSON_NO_NODE; one != JSON_NO_NODE; one = json.nodes [ one ].next ) {

			if ( made.steps.count ( ) >= MAP_STEPS_MOST )
				return map_most ( "a tile's animation has", MAP_STEPS_MOST, "frames", why );

			made.steps.push ( { tmj_whole ( json, one, "tileid", 0, 0, 1 << 28 ), static_cast < int32_t > ( tmj_whole ( json, one, "duration", 100, 1, 1 << 20 ) ) } );

		}

		if ( !tiled_tile_add ( out, made, why ) )
			return false;

	}

	return true;

}

bool maps::tmj_tileset ( const stock::json_document& json, int32_t node, map_tileset& out, stock::text& why ) {

	const char* name = tmj_text ( json, node, "name" );
	const char* image = tmj_text ( json, node, "image" );

	out.name = stock::text ( name ? name : "" );
	out.tile_width = static_cast < int32_t > ( tmj_whole ( json, node, "tilewidth", 0, 0, 1 << 20 ) );
	out.tile_height = static_cast < int32_t > ( tmj_whole ( json, node, "tileheight", 0, 0, 1 << 20 ) );
	out.spacing = static_cast < int32_t > ( tmj_whole ( json, node, "spacing", 0, 0, 1 << 20 ) );
	out.margin = static_cast < int32_t > ( tmj_whole ( json, node, "margin", 0, 0, 1 << 20 ) );
	out.count = static_cast < int32_t > ( tmj_whole ( json, node, "tilecount", 0, 0, 1 << 28 ) );
	out.columns = static_cast < int32_t > ( tmj_whole ( json, node, "columns", 0, 0, 1 << 20 ) );
	out.image = stock::text ( image ? image : "" );
	out.image_width = static_cast < int32_t > ( tmj_whole ( json, node, "imagewidth", 0, 0, 1 << 20 ) );
	out.image_height = static_cast < int32_t > ( tmj_whole ( json, node, "imageheight", 0, 0, 1 << 20 ) );
	out.collection = out.image.empty ( );
	tmj_properties ( json, node, out.properties );

	int32_t tiles = stock::json_member ( json, node, "tiles" );

	for ( int32_t tile = out.collection && stock::json_kind_of ( json, tiles ) == stock::json_kind::LIST ? json.nodes [ tiles ].first : JSON_NO_NODE; tile != JSON_NO_NODE; tile = json.nodes [ tile ].next ) {

		const char* source = tmj_text ( json, tile, "image" );
		map_tile_picture one;

		if ( !source )
			continue;

		one.id = tmj_whole ( json, tile, "id", 0, 0, 1 << 28 );
		one.image = stock::text ( source );
		one.width = static_cast < int32_t > ( tmj_whole ( json, tile, "imagewidth", 0, 0, 1 << 20 ) );
		one.height = static_cast < int32_t > ( tmj_whole ( json, tile, "imageheight", 0, 0, 1 << 20 ) );

		if ( !tiled_picture_add ( out, one, tmj_whole ( json, tile, "x", 0, 0, 1 << 20 ), tmj_whole ( json, tile, "y", 0, 0, 1 << 20 ), tmj_whole ( json, tile, "width", 0, 0, 1 << 20 ), tmj_whole ( json, tile, "height", 0, 0, 1 << 20 ), why ) )
			return false;

	}

	return tmj_tiles ( json, tiles, out, why ) && tiled_tileset_fine ( out, why );

}

bool maps::tmj_cells ( const stock::json_document& json, int32_t layer, int32_t node, int64_t count, stock::list < uint32_t >& out, stock::text& why ) {

	stock::json_kind kind = stock::json_kind_of ( json, node );

	out.clear ( );

	if ( kind == stock::json_kind::LIST ) {

		for ( int32_t item = json.nodes [ node ].first; item != JSON_NO_NODE; item = json.nodes [ item ].next ) {

			const stock::json_node* one = stock::json_at ( json, item );

			if ( !one || one->kind != stock::json_kind::NUMBER || !one->whole || one->integer < 0 || one->integer > 0xFFFFFFFFll )
				return map_fail ( "a tile layer's data holds something that is not a tile number", why );

			if ( out.count ( ) >= count )
				return map_fail ( "a tile layer's data holds more tiles than the layer has cells", why );

			out.push ( static_cast < uint32_t > ( one->integer ) );

		}

		if ( out.count ( ) != count ) {

			why = stock::text ( stock::writer ( ).add ( "a tile layer's data holds " ).number ( out.count ( ) ).add ( " tiles for " ).number ( count ).add ( " cells" ).get ( ) );

			return false;

		}

		return true;

	}

	const char* encoding = tmj_text ( json, layer, "encoding" );

	if ( kind != stock::json_kind::TEXT || !encoding || !stock::equal ( encoding, "base64" ) )
		return map_fail ( "a tile layer's data is neither a list of tiles nor base64 text", why );

	const stock::json_node* text = stock::json_at ( json, node );

	return data_base64 ( stock::json_text_of ( json, node ), text->text_size, tmj_text ( json, layer, "compression" ), count, out, why );

}

bool maps::tmj_tile_layer ( const stock::json_document& json, int32_t node, map_layer& made, stock::text& why ) {

	int64_t width = tmj_whole ( json, node, "width", 0, -1, 1ll << 40 );
	int64_t height = tmj_whole ( json, node, "height", 0, -1, 1ll << 40 );
	int32_t chunks = stock::json_member ( json, node, "chunks" );

	if ( stock::json_kind_of ( json, chunks ) != stock::json_kind::LIST ) {

		if ( !map_cells_fit ( width, height, why ) )
			return false;

		made.width = static_cast < int32_t > ( width );
		made.height = static_cast < int32_t > ( height );

		return tmj_cells ( json, node, stock::json_member ( json, node, "data" ), width * height, made.cells, why );

	}

	stock::list < tiled_chunk > placed;
	stock::list < uint32_t > cells;
	int32_t next = 0;

	for ( int32_t chunk = json.nodes [ chunks ].first; chunk != JSON_NO_NODE; chunk = json.nodes [ chunk ].next )
		placed.push ( tiled_chunk { tmj_whole ( json, chunk, "x", 0, -TILED_REACH, TILED_REACH ), tmj_whole ( json, chunk, "y", 0, -TILED_REACH, TILED_REACH ), tmj_whole ( json, chunk, "width", 0, -1, TILED_REACH ), tmj_whole ( json, chunk, "height", 0, -1, TILED_REACH ) } );

	if ( !tiled_chunks_fit ( placed, made, why ) )
		return false;

	for ( int32_t chunk = json.nodes [ chunks ].first; chunk != JSON_NO_NODE; chunk = json.nodes [ chunk ].next ) {

		const tiled_chunk& one = placed [ next++ ];

		if ( !tmj_cells ( json, node, stock::json_member ( json, chunk, "data" ), one.width * one.height, cells, why ) )
			return false;

		tiled_chunk_put ( one, cells, made );

	}

	return true;

}
bool maps::tmj_points ( const stock::json_document& json, int32_t node, stock::list < map_point >& out ) {

	out.clear ( );

	for ( int32_t item = json.nodes [ node ].first; item != JSON_NO_NODE; item = json.nodes [ item ].next ) {

		map_point made;

		if ( out.count ( ) >= MAP_POINTS_MOST || stock::json_kind_of ( json, stock::json_member ( json, item, "x" ) ) != stock::json_kind::NUMBER || stock::json_kind_of ( json, stock::json_member ( json, item, "y" ) ) != stock::json_kind::NUMBER )
			return false;

		made.x = tmj_real ( json, item, "x", 0.0 );
		made.y = tmj_real ( json, item, "y", 0.0 );
		out.push ( made );

	}

	return true;

}

bool maps::tmj_object ( const stock::json_document& json, int32_t node, map_object& out, stock::text& why ) {

	const char* name = tmj_text ( json, node, "name" );
	const char* kind = tmj_text ( json, node, "class" );
	int32_t polygon = stock::json_member ( json, node, "polygon" );
	int32_t polyline = stock::json_member ( json, node, "polyline" );
	int32_t text = stock::json_member ( json, node, "text" );
	const char* model = tmj_text ( json, node, "template" );
	const char* told [ 5 ] = { "width", "height", "rotation", "gid", "visible" };
	const uint32_t bits [ 5 ] = { MAP_GIVEN_WIDTH, MAP_GIVEN_HEIGHT, MAP_GIVEN_ROTATION, MAP_GIVEN_GID, MAP_GIVEN_VISIBLE };

	if ( !kind || !kind [ 0 ] )
		kind = tmj_text ( json, node, "type" );

	out.id = tmj_whole ( json, node, "id", 0, 0, 1ll << 52 );
	out.name = stock::text ( name ? name : "" );
	out.kind = stock::text ( kind ? kind : "" );
	out.x = tmj_real ( json, node, "x", 0.0 );
	out.y = tmj_real ( json, node, "y", 0.0 );
	out.width = tmj_real ( json, node, "width", 0.0 );
	out.height = tmj_real ( json, node, "height", 0.0 );
	out.rotation = tmj_real ( json, node, "rotation", 0.0 );
	out.gid = static_cast < uint32_t > ( tmj_whole ( json, node, "gid", 0, 0, 0xFFFFFFFFll ) );
	out.visible = tmj_truth ( json, node, "visible", true );
	out.model = stock::text ( model ? model : "" );
	out.given = ( name ? MAP_GIVEN_NAME : 0u ) | ( kind ? MAP_GIVEN_KIND : 0u );

	for ( int32_t i = 0; i < 5; i++ )
		out.given |= stock::json_member ( json, node, told [ i ] ) != JSON_NO_NODE ? bits [ i ] : 0u;

	tmj_properties ( json, node, out.properties );

	if ( out.gid != 0 )
		out.shape = map_shape::TILE;
	else if ( tmj_truth ( json, node, "ellipse", false ) )
		out.shape = map_shape::ELLIPSE;
	else if ( tmj_truth ( json, node, "point", false ) )
		out.shape = map_shape::POINT;

	if ( stock::json_kind_of ( json, polygon ) == stock::json_kind::LIST || stock::json_kind_of ( json, polyline ) == stock::json_kind::LIST ) {

		bool closed = stock::json_kind_of ( json, polygon ) == stock::json_kind::LIST;

		out.shape = closed ? map_shape::POLYGON : map_shape::POLYLINE;

		if ( !tmj_points ( json, closed ? polygon : polyline, out.points ) ) {

			why = stock::text ( stock::writer ( ).add ( "object " ).number ( out.id ).add ( " has points that are not x and y numbers" ).get ( ) );

			return false;

		}

	}

	if ( stock::json_kind_of ( json, text ) == stock::json_kind::OBJECT ) {

		const char* words = tmj_text ( json, text, "text" );

		out.shape = map_shape::TEXT;
		out.words = stock::text ( words ? words : "" );

	}

	if ( out.shape != map_shape::RECTANGLE && out.shape != map_shape::TILE )
		out.given |= MAP_GIVEN_SHAPE;

	return tiled_object_fine ( out, why );

}

bool maps::tmj_layers ( const stock::json_document& json, int32_t list, int32_t parent, int32_t depth, map_document& out, stock::text& why ) {

	if ( depth > MAP_DEPTH_MOST )
		return map_most ( "the map nests", MAP_DEPTH_MOST, "groups", why );

	if ( stock::json_kind_of ( json, list ) != stock::json_kind::LIST )
		return true;

	for ( int32_t node = json.nodes [ list ].first; node != JSON_NO_NODE; node = json.nodes [ node ].next ) {

		const char* kind = tmj_text ( json, node, "type" );
		const char* name = tmj_text ( json, node, "name" );
		map_layer made;

		if ( !kind )
			continue;

		if ( out.layers.count ( ) >= MAP_LAYERS_MOST )
			return map_most ( "the map has", MAP_LAYERS_MOST, "layers", why );

		made.name = stock::text ( name ? name : "" );
		made.parent = parent;
		made.cell_width = out.tile_width;
		made.cell_height = out.tile_height;
		made.offset_x = tmj_real ( json, node, "offsetx", 0.0 );
		made.offset_y = tmj_real ( json, node, "offsety", 0.0 );
		made.parallax_x = tmj_real ( json, node, "parallaxx", 1.0 );
		made.parallax_y = tmj_real ( json, node, "parallaxy", 1.0 );
		made.opacity = stock::clamp ( tmj_real ( json, node, "opacity", 1.0 ), 0.0, 1.0 );
		made.visible = tmj_truth ( json, node, "visible", true );
		tmx_color ( tmj_text ( json, node, "tintcolor" ), made.tint );
		tmj_properties ( json, node, made.properties );

		if ( stock::equal ( kind, "tilelayer" ) ) {

			made.kind = map_layer_kind::TILES;

			if ( !tmj_tile_layer ( json, node, made, why ) )
				return false;

		} else if ( stock::equal ( kind, "objectgroup" ) ) {

			int32_t objects = stock::json_member ( json, node, "objects" );

			made.kind = map_layer_kind::OBJECTS;

			for ( int32_t one = stock::json_kind_of ( json, objects ) == stock::json_kind::LIST ? json.nodes [ objects ].first : JSON_NO_NODE; one != JSON_NO_NODE; one = json.nodes [ one ].next ) {

				map_object object;

				if ( made.objects.count ( ) >= MAP_OBJECTS_MOST )
					return map_most ( "an object layer has", MAP_OBJECTS_MOST, "objects", why );

				if ( !tmj_object ( json, one, object, why ) )
					return false;

				made.objects.push ( stock::move ( object ) );

			}

		} else if ( stock::equal ( kind, "imagelayer" ) ) {

			const char* image = tmj_text ( json, node, "image" );

			made.kind = map_layer_kind::IMAGE;
			made.image = stock::text ( image ? image : "" );

		} else if ( stock::equal ( kind, "group" ) ) {

			made.kind = map_layer_kind::GROUP;

		} else {

			continue;

		}

		out.layers.push ( stock::move ( made ) );

		if ( stock::equal ( kind, "group" ) && !tmj_layers ( json, stock::json_member ( json, node, "layers" ), out.layers.count ( ) - 1, depth + 1, out, why ) )
			return false;

	}

	return true;

}

bool maps::tmj_read ( const char* letters, int32_t size, map_document& out, stock::text& why ) {

	stock::json_document json;

	out = map_document ( );
	out.format = stock::text ( "tmj" );

	if ( !stock::json_read ( letters, size, json ) || stock::json_kind_of ( json, 0 ) != stock::json_kind::OBJECT ) {

		why = stock::text ( stock::writer ( ).add ( "the map's JSON is damaged at line " ).number ( json.line ).add ( ": " ).add ( json.problem.empty ( ) ? "it is not an object" : json.problem.get ( ) ).get ( ) );

		return false;

	}

	const char* type = tmj_text ( json, 0, "type" );
	const char* orientation = tmj_text ( json, 0, "orientation" );
	const char* axis = tmj_text ( json, 0, "staggeraxis" );
	const char* index = tmj_text ( json, 0, "staggerindex" );

	if ( type && !stock::equal ( type, "map" ) ) {

		why = stock::text ( stock::writer ( ).add ( "the file is a Tiled " ).add ( type ).add ( ", not a map" ).get ( ) );

		return false;

	}

	out.orientation = stock::text ( orientation ? orientation : "orthogonal" );
	out.width = static_cast < int32_t > ( tmj_whole ( json, 0, "width", 0, 0, 1 << 30 ) );
	out.height = static_cast < int32_t > ( tmj_whole ( json, 0, "height", 0, 0, 1 << 30 ) );
	out.tile_width = static_cast < int32_t > ( tmj_whole ( json, 0, "tilewidth", 0, 0, 1 << 20 ) );
	out.tile_height = static_cast < int32_t > ( tmj_whole ( json, 0, "tileheight", 0, 0, 1 << 20 ) );
	out.hex_side = static_cast < int32_t > ( tmj_whole ( json, 0, "hexsidelength", 0, 0, 1 << 20 ) );
	out.stagger_columns = axis && stock::equal ( axis, "x" );
	out.stagger_even = index && stock::equal ( index, "even" );
	out.origin_x = tmj_real ( json, 0, "parallaxoriginx", 0.0 );
	out.origin_y = tmj_real ( json, 0, "parallaxoriginy", 0.0 );
	out.infinite = tmj_truth ( json, 0, "infinite", false );

	if ( !tiled_document_fine ( out, why ) )
		return false;

	tmj_properties ( json, 0, out.properties );

	int32_t sets = stock::json_member ( json, 0, "tilesets" );

	for ( int32_t node = stock::json_kind_of ( json, sets ) == stock::json_kind::LIST ? json.nodes [ sets ].first : JSON_NO_NODE; node != JSON_NO_NODE; node = json.nodes [ node ].next ) {

		map_tileset made;
		const char* source = tmj_text ( json, node, "source" );

		made.first = tmj_whole ( json, node, "firstgid", 0, 0, 1ll << 40 );

		if ( !tiled_tileset_room ( out, made.first, why ) )
			return false;

		if ( source && source [ 0 ] )
			made.source = stock::text ( source );
		else if ( !tmj_tileset ( json, node, made, why ) )
			return false;

		out.tilesets.push ( stock::move ( made ) );

	}

	return tmj_layers ( json, stock::json_member ( json, 0, "layers" ), -1, 0, out, why );

}

bool maps::tj_read ( const char* letters, int32_t size, map_object& out, map_tileset& set, stock::text& why ) {

	stock::json_document json;

	if ( !stock::json_read ( letters, size, json ) ) {

		why = stock::text ( stock::writer ( ).add ( "the template's JSON is damaged at line " ).number ( json.line ).add ( ": " ).add ( json.problem ).get ( ) );

		return false;

	}

	int32_t object = stock::json_member ( json, 0, "object" );
	int32_t from = stock::json_member ( json, 0, "tileset" );
	const char* source = tmj_text ( json, from, "source" );

	if ( stock::json_kind_of ( json, object ) != stock::json_kind::OBJECT )
		return map_fail ( "the file is not a Tiled template with an object in it", why );

	set.source = stock::text ( source ? source : "" );
	set.first = tmj_whole ( json, from, "firstgid", 1, 1, 1ll << 40 );

	return tmj_object ( json, object, out, why );

}

bool maps::tsj_read ( const char* letters, int32_t size, map_tileset& out, stock::text& why ) {

	stock::json_document json;
	int64_t first = out.first;
	stock::text source = out.source;

	if ( !stock::json_read ( letters, size, json ) || stock::json_kind_of ( json, 0 ) != stock::json_kind::OBJECT ) {

		why = stock::text ( stock::writer ( ).add ( "the tileset's JSON is damaged at line " ).number ( json.line ).add ( ": " ).add ( json.problem.empty ( ) ? "it is not an object" : json.problem.get ( ) ).get ( ) );

		return false;

	}

	out = map_tileset ( );
	out.first = first;
	out.source = source;

	return tmj_tileset ( json, 0, out, why );

}