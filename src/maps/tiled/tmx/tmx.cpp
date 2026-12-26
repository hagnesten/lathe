#include "maps/tiled/tmx/tmx.h"
#include "maps/tiled/data/data.h"
#include "maps/tiled/shared/shared.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

const char* maps::tmx_text ( const stock::xml_document& xml, int32_t node, const char* name ) {

	return stock::xml_attribute_of ( xml, node, name );

}

bool maps::tmx_number ( const char* letters, double& out ) {

	if ( !letters || !letters [ 0 ] )
		return false;

	int32_t size = stock::length ( letters );
	stock::scanned got = stock::scan_real ( letters, size, out );

	return got.fine && got.used == size;

}

double maps::tmx_real ( const stock::xml_document& xml, int32_t node, const char* name, double fallback ) {

	double value = 0.0;

	return tmx_number ( tmx_text ( xml, node, name ), value ) ? value : fallback;

}

int64_t maps::tmx_whole ( const stock::xml_document& xml, int32_t node, const char* name, int64_t fallback ) {

	const char* letters = tmx_text ( xml, node, name );
	int64_t value = 0;

	if ( !letters || !letters [ 0 ] )
		return fallback;

	int32_t size = stock::length ( letters );
	stock::scanned got = stock::scan_number ( letters, size, value );

	return got.fine && got.used == size ? value : fallback;

}

bool maps::tmx_color ( const char* letters, float* rgba ) {

	if ( !letters )
		return false;

	stock::text given ( letters [ 0 ] == '#' ? letters + 1 : letters );
	uint32_t value = 0;

	if ( ( given.size ( ) != 6 && given.size ( ) != 8 ) || !stock::scan_hex ( given.get ( ), given.size ( ), value ).fine )
		return false;

	if ( given.size ( ) == 6 )
		value |= 0xFF000000u;

	rgba [ 0 ] = static_cast < float > ( ( value >> 16 ) & 255 ) / 255.0f;
	rgba [ 1 ] = static_cast < float > ( ( value >> 8 ) & 255 ) / 255.0f;
	rgba [ 2 ] = static_cast < float > ( value & 255 ) / 255.0f;
	rgba [ 3 ] = static_cast < float > ( value >> 24 ) / 255.0f;

	return true;

}

void maps::tmx_properties ( const stock::xml_document& xml, int32_t node, const char* prefix, int32_t depth, stock::list < map_property >& out ) {

	int32_t holder = stock::xml_child ( xml, node, "properties" );

	if ( holder < 0 || depth > MAP_DEPTH_MOST )
		return;

	for ( int32_t one = stock::xml_child ( xml, holder, "property" ); one >= 0; one = stock::xml_next_named ( xml, one ) ) {

		const char* name = tmx_text ( xml, one, "name" );
		const char* kind = tmx_text ( xml, one, "type" );
		const char* value = tmx_text ( xml, one, "value" );
		stock::text full ( stock::writer ( ).add ( prefix ? prefix : "" ).add ( name ? name : "" ).get ( ) );

		if ( kind && stock::equal ( kind, "class" ) ) {

			tmx_properties ( xml, one, stock::text ( stock::writer ( ).add ( full ).letter ( '.' ).get ( ) ).get ( ), depth + 1, out );

			continue;

		}

		stock::writer inner;

		if ( !value )
			stock::xml_inner_text ( xml, one, inner );

		map_property_add ( out, full.get ( ), kind, value ? value : inner.get ( ) );

	}

}

bool maps::tmx_points ( const char* letters, stock::list < map_point >& out ) {

	stock::text all ( letters ? letters : "" );
	int32_t at = 0;

	out.clear ( );

	while ( at < all.size ( ) ) {

		while ( at < all.size ( ) && data_blank ( all [ at ] ) )
			at++;

		int32_t start = at;

		while ( at < all.size ( ) && !data_blank ( all [ at ] ) )
			at++;

		if ( at == start )
			break;

		stock::text pair = all.part ( start, at - start );
		int32_t comma = pair.find ( "," );
		map_point made;

		if ( comma <= 0 || out.count ( ) >= MAP_POINTS_MOST )
			return false;

		stock::text first = pair.part ( 0, comma );
		stock::text second = pair.part ( comma + 1, pair.size ( ) - comma - 1 );

		if ( !tmx_number ( first.get ( ), made.x ) || !tmx_number ( second.get ( ), made.y ) )
			return false;

		out.push ( made );

	}

	return true;

}

bool maps::tmx_tiles ( const stock::xml_document& xml, int32_t node, map_tileset& out, stock::text& why ) {

	for ( int32_t tile = stock::xml_child ( xml, node, "tile" ); tile >= 0; tile = stock::xml_next_named ( xml, tile ) ) {

		const char* kind = tmx_text ( xml, tile, "class" );
		int32_t shapes = stock::xml_child ( xml, tile, "objectgroup" );
		int32_t moving = stock::xml_child ( xml, tile, "animation" );
		map_tile made;

		if ( !kind || !kind [ 0 ] )
			kind = tmx_text ( xml, tile, "type" );

		made.id = tmx_whole ( xml, tile, "id", 0 );
		made.kind = stock::text ( kind ? kind : "" );
		tmx_properties ( xml, tile, nullptr, 0, made.properties );

		for ( int32_t one = shapes >= 0 ? stock::xml_child ( xml, shapes, "object" ) : -1; one >= 0; one = stock::xml_next_named ( xml, one ) ) {

			map_object shape;

			if ( made.shapes.count ( ) >= MAP_SHAPES_MOST )
				return map_most ( "a tile has", MAP_SHAPES_MOST, "shapes", why );

			if ( !tmx_object ( xml, one, shape, why ) )
				return false;

			made.shapes.push ( stock::move ( shape ) );

		}

		for ( int32_t one = moving >= 0 ? stock::xml_child ( xml, moving, "frame" ) : -1; one >= 0; one = stock::xml_next_named ( xml, one ) ) {

			if ( made.steps.count ( ) >= MAP_STEPS_MOST )
				return map_most ( "a tile's animation has", MAP_STEPS_MOST, "frames", why );

			made.steps.push ( { tmx_whole ( xml, one, "tileid", 0 ), static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, one, "duration", 100 ), 1, 1 << 20 ) ) } );

		}

		if ( !tiled_tile_add ( out, made, why ) )
			return false;

	}

	return true;

}

bool maps::tmx_tileset ( const stock::xml_document& xml, int32_t node, map_tileset& out, stock::text& why ) {

	const char* name = tmx_text ( xml, node, "name" );
	int32_t image = stock::xml_child ( xml, node, "image" );

	out.name = stock::text ( name ? name : "" );
	out.tile_width = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, node, "tilewidth", 0 ), 0, 1 << 20 ) );
	out.tile_height = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, node, "tileheight", 0 ), 0, 1 << 20 ) );
	out.spacing = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, node, "spacing", 0 ), 0, 1 << 20 ) );
	out.margin = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, node, "margin", 0 ), 0, 1 << 20 ) );
	out.count = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, node, "tilecount", 0 ), 0, 1 << 28 ) );
	out.columns = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, node, "columns", 0 ), 0, 1 << 20 ) );
	tmx_properties ( xml, node, nullptr, 0, out.properties );

	if ( image >= 0 ) {

		const char* source = tmx_text ( xml, image, "source" );

		out.image = stock::text ( source ? source : "" );
		out.image_width = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, image, "width", 0 ), 0, 1 << 20 ) );
		out.image_height = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, image, "height", 0 ), 0, 1 << 20 ) );

	} else {

		out.collection = true;

		for ( int32_t tile = stock::xml_child ( xml, node, "tile" ); tile >= 0; tile = stock::xml_next_named ( xml, tile ) ) {

			int32_t shown = stock::xml_child ( xml, tile, "image" );
			const char* source = shown >= 0 ? tmx_text ( xml, shown, "source" ) : nullptr;
			map_tile_picture one;

			if ( !source )
				continue;

			one.id = tmx_whole ( xml, tile, "id", 0 );
			one.image = stock::text ( source );
			one.width = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, shown, "width", 0 ), 0, 1 << 20 ) );
			one.height = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, shown, "height", 0 ), 0, 1 << 20 ) );

			if ( !tiled_picture_add ( out, one, tmx_whole ( xml, tile, "x", 0 ), tmx_whole ( xml, tile, "y", 0 ), tmx_whole ( xml, tile, "width", 0 ), tmx_whole ( xml, tile, "height", 0 ), why ) )
				return false;

		}

	}

	return tmx_tiles ( xml, node, out, why ) && tiled_tileset_fine ( out, why );

}

bool maps::tmx_cells ( const stock::xml_document& xml, int32_t node, int64_t count, stock::list < uint32_t >& out, stock::text& why ) {

	int32_t data = node;

	while ( data >= 0 && !stock::equal ( stock::xml_name_of ( xml, data ), "data" ) )
		data = xml.nodes [ data ].parent;

	const char* encoding = tmx_text ( xml, data, "encoding" );
	const char* compression = tmx_text ( xml, data, "compression" );

	if ( !encoding || !encoding [ 0 ] ) {

		out.clear ( );

		for ( int32_t tile = stock::xml_child ( xml, node, "tile" ); tile >= 0; tile = stock::xml_next_named ( xml, tile ) ) {

			if ( out.count ( ) >= count )
				return map_fail ( "a tile layer holds more tiles than the layer has cells", why );

			out.push ( static_cast < uint32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, tile, "gid", 0 ), 0, 0xFFFFFFFFll ) ) );

		}

		while ( out.count ( ) < count )
			out.push ( 0 );

		return true;

	}

	stock::writer text;

	for ( int32_t child = xml.nodes [ node ].first; child != XML_NO_NODE; child = xml.nodes [ child ].next )
		if ( xml.nodes [ child ].kind == stock::xml_kind::TEXT )
			stock::xml_inner_text ( xml, child, text );

	if ( stock::equal ( encoding, "csv" ) )
		return data_csv ( text.get ( ), text.size ( ), count, out, why );

	if ( stock::equal ( encoding, "base64" ) )
		return data_base64 ( text.get ( ), text.size ( ), compression, count, out, why );

	why = stock::text ( stock::writer ( ).add ( "a tile layer is encoded as " ).add ( encoding ).add ( "; Tiled writes csv or base64" ).get ( ) );

	return false;

}

bool maps::tmx_tile_layer ( const stock::xml_document& xml, int32_t node, map_layer& made, stock::text& why ) {

	int32_t data = stock::xml_child ( xml, node, "data" );
	int64_t width = tmx_whole ( xml, node, "width", 0 );
	int64_t height = tmx_whole ( xml, node, "height", 0 );

	if ( data < 0 ) {

		why = stock::text ( stock::writer ( ).add ( "tile layer " ).add ( made.name ).add ( " has no data" ).get ( ) );

		return false;

	}

	int32_t first = stock::xml_child ( xml, data, "chunk" );

	if ( first < 0 ) {

		if ( !map_cells_fit ( width, height, why ) )
			return false;

		made.width = static_cast < int32_t > ( width );
		made.height = static_cast < int32_t > ( height );

		return tmx_cells ( xml, data, width * height, made.cells, why );

	}

	stock::list < tiled_chunk > chunks;
	stock::list < uint32_t > cells;
	int32_t next = 0;

	for ( int32_t chunk = first; chunk >= 0; chunk = stock::xml_next_named ( xml, chunk ) )
		chunks.push ( tiled_chunk { tmx_whole ( xml, chunk, "x", 0 ), tmx_whole ( xml, chunk, "y", 0 ), tmx_whole ( xml, chunk, "width", 0 ), tmx_whole ( xml, chunk, "height", 0 ) } );

	if ( !tiled_chunks_fit ( chunks, made, why ) )
		return false;

	for ( int32_t chunk = first; chunk >= 0; chunk = stock::xml_next_named ( xml, chunk ) ) {

		const tiled_chunk& one = chunks [ next++ ];

		if ( !tmx_cells ( xml, chunk, one.width * one.height, cells, why ) )
			return false;

		tiled_chunk_put ( one, cells, made );

	}

	return true;

}
bool maps::tmx_object ( const stock::xml_document& xml, int32_t node, map_object& out, stock::text& why ) {

	const char* name = tmx_text ( xml, node, "name" );
	const char* kind = tmx_text ( xml, node, "class" );
	const char* visible = tmx_text ( xml, node, "visible" );
	const char* model = tmx_text ( xml, node, "template" );

	if ( !kind || !kind [ 0 ] )
		kind = tmx_text ( xml, node, "type" );

	out.id = tmx_whole ( xml, node, "id", 0 );
	out.name = stock::text ( name ? name : "" );
	out.kind = stock::text ( kind ? kind : "" );
	out.x = tmx_real ( xml, node, "x", 0.0 );
	out.y = tmx_real ( xml, node, "y", 0.0 );
	out.width = tmx_real ( xml, node, "width", 0.0 );
	out.height = tmx_real ( xml, node, "height", 0.0 );
	out.rotation = tmx_real ( xml, node, "rotation", 0.0 );
	out.gid = static_cast < uint32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, node, "gid", 0 ), 0, 0xFFFFFFFFll ) );
	out.visible = !visible || !stock::equal ( visible, "0" );
	out.model = stock::text ( model ? model : "" );
	out.given = ( name ? MAP_GIVEN_NAME : 0u ) | ( kind ? MAP_GIVEN_KIND : 0u ) | ( tmx_text ( xml, node, "width" ) ? MAP_GIVEN_WIDTH : 0u ) | ( tmx_text ( xml, node, "height" ) ? MAP_GIVEN_HEIGHT : 0u ) | ( tmx_text ( xml, node, "rotation" ) ? MAP_GIVEN_ROTATION : 0u ) | ( tmx_text ( xml, node, "gid" ) ? MAP_GIVEN_GID : 0u ) | ( visible ? MAP_GIVEN_VISIBLE : 0u );
	tmx_properties ( xml, node, nullptr, 0, out.properties );

	if ( out.gid != 0 )
		out.shape = map_shape::TILE;
	else if ( stock::xml_child ( xml, node, "ellipse" ) >= 0 )
		out.shape = map_shape::ELLIPSE;
	else if ( stock::xml_child ( xml, node, "point" ) >= 0 )
		out.shape = map_shape::POINT;

	int32_t polygon = stock::xml_child ( xml, node, "polygon" );
	int32_t polyline = stock::xml_child ( xml, node, "polyline" );
	int32_t text = stock::xml_child ( xml, node, "text" );

	if ( polygon >= 0 || polyline >= 0 ) {

		out.shape = polygon >= 0 ? map_shape::POLYGON : map_shape::POLYLINE;

		if ( !tmx_points ( tmx_text ( xml, polygon >= 0 ? polygon : polyline, "points" ), out.points ) ) {

			why = stock::text ( stock::writer ( ).add ( "object " ).number ( out.id ).add ( " has points that are not x,y pairs" ).get ( ) );

			return false;

		}

	}

	if ( text >= 0 ) {

		stock::writer words;

		stock::xml_inner_text ( xml, text, words );
		out.shape = map_shape::TEXT;
		out.words = stock::text ( words.get ( ), words.size ( ) );

	}

	if ( out.shape != map_shape::RECTANGLE && out.shape != map_shape::TILE )
		out.given |= MAP_GIVEN_SHAPE;

	return tiled_object_fine ( out, why );

}

void maps::tmx_layer_common ( const stock::xml_document& xml, int32_t node, map_layer& made ) {

	const char* name = tmx_text ( xml, node, "name" );
	const char* visible = tmx_text ( xml, node, "visible" );

	made.name = stock::text ( name ? name : "" );
	made.offset_x = tmx_real ( xml, node, "offsetx", 0.0 );
	made.offset_y = tmx_real ( xml, node, "offsety", 0.0 );
	made.parallax_x = tmx_real ( xml, node, "parallaxx", 1.0 );
	made.parallax_y = tmx_real ( xml, node, "parallaxy", 1.0 );
	made.opacity = stock::clamp ( tmx_real ( xml, node, "opacity", 1.0 ), 0.0, 1.0 );
	made.visible = !visible || !stock::equal ( visible, "0" );
	tmx_color ( tmx_text ( xml, node, "tintcolor" ), made.tint );
	tmx_properties ( xml, node, nullptr, 0, made.properties );

}

bool maps::tmx_layers ( const stock::xml_document& xml, int32_t node, int32_t parent, int32_t depth, map_document& out, stock::text& why ) {

	if ( depth > MAP_DEPTH_MOST )
		return map_most ( "the map nests", MAP_DEPTH_MOST, "groups", why );

	for ( int32_t child = xml.nodes [ node ].first; child != XML_NO_NODE; child = xml.nodes [ child ].next ) {

		const char* name = stock::xml_name_of ( xml, child );
		map_layer made;

		if ( !name )
			continue;

		if ( !stock::equal ( name, "layer" ) && !stock::equal ( name, "objectgroup" ) && !stock::equal ( name, "imagelayer" ) && !stock::equal ( name, "group" ) )
			continue;

		if ( out.layers.count ( ) >= MAP_LAYERS_MOST )
			return map_most ( "the map has", MAP_LAYERS_MOST, "layers", why );

		tmx_layer_common ( xml, child, made );
		made.parent = parent;
		made.cell_width = out.tile_width;
		made.cell_height = out.tile_height;

		if ( stock::equal ( name, "layer" ) ) {

			made.kind = map_layer_kind::TILES;

			if ( !tmx_tile_layer ( xml, child, made, why ) )
				return false;

		} else if ( stock::equal ( name, "objectgroup" ) ) {

			made.kind = map_layer_kind::OBJECTS;

			for ( int32_t one = stock::xml_child ( xml, child, "object" ); one >= 0; one = stock::xml_next_named ( xml, one ) ) {

				map_object object;

				if ( made.objects.count ( ) >= MAP_OBJECTS_MOST )
					return map_most ( "an object layer has", MAP_OBJECTS_MOST, "objects", why );

				if ( !tmx_object ( xml, one, object, why ) )
					return false;

				made.objects.push ( stock::move ( object ) );

			}

		} else if ( stock::equal ( name, "imagelayer" ) ) {

			int32_t image = stock::xml_child ( xml, child, "image" );
			const char* source = image >= 0 ? tmx_text ( xml, image, "source" ) : nullptr;

			made.kind = map_layer_kind::IMAGE;
			made.image = stock::text ( source ? source : "" );

		} else {

			made.kind = map_layer_kind::GROUP;

		}

		out.layers.push ( stock::move ( made ) );

		if ( stock::equal ( name, "group" ) && !tmx_layers ( xml, child, out.layers.count ( ) - 1, depth + 1, out, why ) )
			return false;

	}

	return true;

}

bool maps::tmx_read ( const char* letters, int32_t size, map_document& out, stock::text& why ) {

	stock::xml_document xml;

	out = map_document ( );
	out.format = stock::text ( "tmx" );

	if ( !stock::xml_read ( letters, size, xml ) || xml.nodes.empty ( ) ) {

		why = stock::text ( stock::writer ( ).add ( "the map's XML is damaged at line " ).number ( xml.line ).add ( ": " ).add ( xml.problem ).get ( ) );

		return false;

	}

	if ( !stock::equal ( stock::xml_name_of ( xml, 0 ), "map" ) ) {

		why = stock::text ( stock::writer ( ).add ( "the file is not a Tiled map: its root is " ).add ( stock::xml_name_of ( xml, 0 ) ).get ( ) );

		return false;

	}

	const char* orientation = tmx_text ( xml, 0, "orientation" );
	const char* infinite = tmx_text ( xml, 0, "infinite" );
	const char* axis = tmx_text ( xml, 0, "staggeraxis" );
	const char* index = tmx_text ( xml, 0, "staggerindex" );

	out.orientation = stock::text ( orientation ? orientation : "orthogonal" );
	out.width = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, 0, "width", 0 ), 0, 1 << 30 ) );
	out.height = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, 0, "height", 0 ), 0, 1 << 30 ) );
	out.tile_width = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, 0, "tilewidth", 0 ), 0, 1 << 20 ) );
	out.tile_height = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, 0, "tileheight", 0 ), 0, 1 << 20 ) );
	out.hex_side = static_cast < int32_t > ( stock::clamp < int64_t > ( tmx_whole ( xml, 0, "hexsidelength", 0 ), 0, 1 << 20 ) );
	out.stagger_columns = axis && stock::equal ( axis, "x" );
	out.stagger_even = index && stock::equal ( index, "even" );
	out.origin_x = tmx_real ( xml, 0, "parallaxoriginx", 0.0 );
	out.origin_y = tmx_real ( xml, 0, "parallaxoriginy", 0.0 );
	out.infinite = infinite && stock::equal ( infinite, "1" );

	if ( !tiled_document_fine ( out, why ) )
		return false;

	tmx_properties ( xml, 0, nullptr, 0, out.properties );

	for ( int32_t node = stock::xml_child ( xml, 0, "tileset" ); node >= 0; node = stock::xml_next_named ( xml, node ) ) {

		map_tileset made;
		const char* source = tmx_text ( xml, node, "source" );

		made.first = tmx_whole ( xml, node, "firstgid", 0 );

		if ( !tiled_tileset_room ( out, made.first, why ) )
			return false;

		if ( source && source [ 0 ] )
			made.source = stock::text ( source );
		else if ( !tmx_tileset ( xml, node, made, why ) )
			return false;

		out.tilesets.push ( stock::move ( made ) );

	}

	return tmx_layers ( xml, 0, -1, 0, out, why );

}

bool maps::tx_read ( const char* letters, int32_t size, map_object& out, map_tileset& set, stock::text& why ) {

	stock::xml_document xml;

	if ( !stock::xml_read ( letters, size, xml ) || xml.nodes.empty ( ) ) {

		why = stock::text ( stock::writer ( ).add ( "the template's XML is damaged at line " ).number ( xml.line ).add ( ": " ).add ( xml.problem ).get ( ) );

		return false;

	}

	int32_t object = stock::xml_child ( xml, 0, "object" );
	int32_t from = stock::xml_child ( xml, 0, "tileset" );

	if ( !stock::equal ( stock::xml_name_of ( xml, 0 ), "template" ) || object < 0 )
		return map_fail ( "the file is not a Tiled template with an object in it", why );

	const char* source = from >= 0 ? tmx_text ( xml, from, "source" ) : nullptr;

	set.source = stock::text ( source ? source : "" );
	set.first = from >= 0 ? tmx_whole ( xml, from, "firstgid", 1 ) : 1;

	return tmx_object ( xml, object, out, why );

}

bool maps::tsx_read ( const char* letters, int32_t size, map_tileset& out, stock::text& why ) {

	stock::xml_document xml;
	int64_t first = out.first;
	stock::text source = out.source;

	if ( !stock::xml_read ( letters, size, xml ) || xml.nodes.empty ( ) ) {

		why = stock::text ( stock::writer ( ).add ( "the tileset's XML is damaged at line " ).number ( xml.line ).add ( ": " ).add ( xml.problem ).get ( ) );

		return false;

	}

	if ( !stock::equal ( stock::xml_name_of ( xml, 0 ), "tileset" ) ) {

		why = stock::text ( stock::writer ( ).add ( "the file is not a Tiled tileset: its root is " ).add ( stock::xml_name_of ( xml, 0 ) ).get ( ) );

		return false;

	}

	out = map_tileset ( );
	out.first = first;
	out.source = source;

	return tmx_tileset ( xml, 0, out, why );

}