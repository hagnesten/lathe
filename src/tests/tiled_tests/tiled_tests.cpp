#include "tests/tiled_tests/tiled_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/tiling_tests/tiling_tests.h"
#include "tests/zstd_tests/zstd_tests.h"
#include "maps/tiled/tmx/tmx.h"
#include "maps/tiled/tmj/tmj.h"
#include "maps/loading/loading.h"
#include "play/tiling/tiling.h"
#include "image/png/png.h"
#include "content/importing/importing.h"
#include "content/kinds/kinds.h"
#include "ship/bundle/bundle.h"
#include "workshop/actions/actions.h"
#include "workshop/listing/listing.h"
#include "workshop/project/project.h"
#include "workshop/views/content/content.h"
#include "world/store/store.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/entities/entities.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/base64/base64.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/essentials/endian/endian.h"
#include "stock/numbers/random/random.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::tiled_sample ( maps::map_document& out, bool infinite ) {

	const uint32_t ground [ 12 ] = { 1, 2, 3, 4, 5 | MAP_FLIP_X, 0, 6 | MAP_FLIP_Y, 7 | MAP_FLIP_DIAGONAL, 9, 10 | MAP_FLIP_X | MAP_FLIP_Y | MAP_FLIP_DIAGONAL, 0, 8 };
	maps::map_tileset first;
	maps::map_tileset second;

	out = maps::map_document ( );
	out.format = stock::text ( "tmx" );
	out.orientation = stock::text ( "orthogonal" );
	out.width = 4;
	out.height = 3;
	out.tile_width = 16;
	out.tile_height = 16;
	out.infinite = infinite;
	maps::map_property_add ( out.properties, "level", "string", "one" );

	first.first = 1;
	first.name = stock::text ( "ground" );
	first.image = stock::text ( "ground.png" );
	first.image_width = 64;
	first.image_height = 32;
	first.tile_width = 16;
	first.tile_height = 16;
	first.columns = 4;
	first.count = 8;
	second.first = 9;
	second.name = stock::text ( "props" );
	second.image = stock::text ( "props.png" );
	second.image_width = 36;
	second.image_height = 18;
	second.tile_width = 16;
	second.tile_height = 16;
	second.margin = 1;
	second.spacing = 2;
	second.columns = 2;
	second.count = 2;
	out.tilesets.push ( first );
	out.tilesets.push ( second );

	maps::map_layer tiles;

	tiles.kind = maps::map_layer_kind::TILES;
	tiles.name = stock::text ( "Ground" );
	tiles.width = 4;
	tiles.height = 3;
	tiles.x = infinite ? -2 : 0;
	tiles.cell_width = 16;
	tiles.cell_height = 16;
	tiles.cells.add ( ground, 12 );
	maps::map_property_add ( tiles.properties, "tile_map_2d.solid", "bool", "true" );
	out.layers.push ( tiles );

	maps::map_layer group;

	group.kind = maps::map_layer_kind::GROUP;
	group.name = stock::text ( "Deco" );
	group.offset_x = 8.0;
	group.offset_y = 4.0;
	group.cell_width = 16;
	group.cell_height = 16;
	out.layers.push ( group );

	maps::map_layer back = tiles;

	back.name = stock::text ( "Back" );
	back.parent = 1;
	back.opacity = 0.5;
	back.visible = false;
	back.properties.clear ( );
	back.cells.fill ( 12, 0 );
	back.cells [ 0 ] = 2;
	out.layers.push ( back );

	maps::map_layer things;

	things.kind = maps::map_layer_kind::OBJECTS;
	things.name = stock::text ( "Things" );
	things.cell_width = 16;
	things.cell_height = 16;

	maps::map_object spawn;

	spawn.id = 1;
	spawn.name = stock::text ( "spawn" );
	spawn.kind = stock::text ( "Spawn" );
	spawn.x = 24.0;
	spawn.y = 8.0;
	spawn.shape = maps::map_shape::POINT;
	maps::map_property_add ( spawn.properties, "hp", "int", "3" );
	maps::map_property_add ( spawn.properties, "rotation_2d.angle", "float", "0.5" );
	things.objects.push ( spawn );

	maps::map_object door;

	door.id = 2;
	door.name = stock::text ( "door" );
	door.x = 32.0;
	door.y = 16.0;
	door.width = 16.0;
	door.height = 32.0;
	door.rotation = 90.0;
	things.objects.push ( door );

	maps::map_object round;

	round.id = 3;
	round.width = 8.0;
	round.height = 8.0;
	round.shape = maps::map_shape::ELLIPSE;
	things.objects.push ( round );

	maps::map_object hill;
	maps::map_point corner;

	hill.id = 4;
	hill.name = stock::text ( "hill" );
	hill.x = 10.0;
	hill.y = 40.0;
	hill.shape = maps::map_shape::POLYGON;
	hill.points.push ( corner );
	corner.x = 16.0;
	hill.points.push ( corner );
	corner.x = 8.0;
	corner.y = -8.0;
	hill.points.push ( corner );
	things.objects.push ( hill );

	maps::map_object crate;

	crate.id = 5;
	crate.name = stock::text ( "crate" );
	crate.x = 48.0;
	crate.y = 48.0;
	crate.width = 16.0;
	crate.height = 16.0;
	crate.gid = 9 | MAP_FLIP_X;
	crate.shape = maps::map_shape::TILE;
	things.objects.push ( crate );

	maps::map_object sign;

	sign.id = 6;
	sign.name = stock::text ( "sign" );
	sign.width = 32.0;
	sign.height = 16.0;
	sign.shape = maps::map_shape::TEXT;
	sign.words = stock::text ( "Hello" );
	things.objects.push ( sign );
	out.layers.push ( things );

	maps::map_layer sky;

	sky.kind = maps::map_layer_kind::IMAGE;
	sky.name = stock::text ( "Sky" );
	sky.image = stock::text ( "sky.png" );
	sky.cell_width = 16;
	sky.cell_height = 16;
	out.layers.push ( sky );

}

stock::text tests::tiled_cells_text ( const stock::list < uint32_t >& cells, int64_t from, int32_t wide, int32_t high, int32_t stride, const char* encoding, const char* compression ) {

	stock::writer text;
	stock::list < uint8_t > bytes;

	for ( int32_t y = 0; y < high; y++ ) {

		for ( int32_t x = 0; x < wide; x++ ) {

			uint32_t value = cells [ static_cast < int32_t > ( from + y * stride + x ) ];
			uint8_t four [ 4 ] = { };

			stock::write_le32 ( four, value );
			bytes.add ( four, 4 );
			text.natural ( value );

			if ( x + 1 < wide || y + 1 < high )
				text.letter ( ',' );

		}

		text.letter ( '\n' );

	}

	if ( stock::equal ( encoding, "csv" ) )
		return stock::text ( text.get ( ), text.size ( ) );

	stock::list < uint8_t > packed;
	stock::text squeeze ( compression ? compression : "" );

	if ( squeeze == "zlib" )
		stock::deflate_zlib ( bytes.data ( ), bytes.count ( ), packed );
	else if ( squeeze == "gzip" )
		stock::deflate_gzip ( bytes.data ( ), bytes.count ( ), packed );
	else if ( squeeze == "zstd" )
		zstd_put_frame ( packed, 0, bytes, bytes.count ( ) );
	else
		packed = bytes;

	return stock::text ( stock::writer ( ).add ( "\n   " ).add ( stock::base64_write ( packed.data ( ), packed.count ( ) ) ).add ( "\n" ).get ( ) );

}

void tests::tiled_xml_properties ( stock::xml_writer& to, const stock::list < maps::map_property >& given ) {

	if ( given.empty ( ) )
		return;

	stock::xml_begin ( to, "properties" );

	for ( const maps::map_property& one : given ) {

		stock::xml_begin ( to, "property" );
		stock::xml_write_attribute ( to, "name", one.name.get ( ) );

		if ( !( one.kind == "string" ) )
			stock::xml_write_attribute ( to, "type", one.kind.get ( ) );

		stock::xml_write_attribute ( to, "value", one.value.get ( ) );
		stock::xml_end ( to );

	}

	stock::xml_end ( to );

}

void tests::tiled_xml_tileset ( stock::xml_writer& to, const maps::map_tileset& set, bool head ) {

	auto number = [ & ] ( const char* name, int64_t value ) {

		stock::xml_write_attribute ( to, name, stock::writer ( ).number ( value ).get ( ) );

	};

	stock::xml_begin ( to, "tileset" );

	if ( head )
		number ( "firstgid", set.first );

	if ( head && !set.source.empty ( ) ) {

		stock::xml_write_attribute ( to, "source", set.source.get ( ) );
		stock::xml_end ( to );

		return;

	}

	stock::xml_write_attribute ( to, "name", set.name.get ( ) );
	number ( "tilewidth", set.tile_width );
	number ( "tileheight", set.tile_height );
	number ( "tilecount", set.count );
	number ( "columns", set.columns );

	if ( set.margin )
		number ( "margin", set.margin );

	if ( set.spacing )
		number ( "spacing", set.spacing );

	stock::xml_begin ( to, "image" );
	stock::xml_write_attribute ( to, "source", set.image.get ( ) );
	number ( "width", set.image_width );
	number ( "height", set.image_height );
	stock::xml_end ( to );
	stock::xml_end ( to );

}

void tests::tiled_xml_data ( stock::xml_writer& to, const maps::map_layer& layer, const char* encoding, const char* compression, bool chunks ) {

	bool plain = !encoding || stock::equal ( encoding, "xml" );

	stock::xml_begin ( to, "data" );

	if ( !plain )
		stock::xml_write_attribute ( to, "encoding", encoding );

	if ( !plain && compression && compression [ 0 ] )
		stock::xml_write_attribute ( to, "compression", compression );

	int32_t pieces = chunks ? 2 : 1;
	int32_t wide = layer.width / pieces;

	for ( int32_t piece = 0; piece < pieces; piece++ ) {

		if ( chunks ) {

			stock::xml_begin ( to, "chunk" );
			stock::xml_write_attribute ( to, "x", stock::writer ( ).number ( layer.x + piece * wide ).get ( ) );
			stock::xml_write_attribute ( to, "y", stock::writer ( ).number ( layer.y ).get ( ) );
			stock::xml_write_attribute ( to, "width", stock::writer ( ).number ( wide ).get ( ) );
			stock::xml_write_attribute ( to, "height", stock::writer ( ).number ( layer.height ).get ( ) );

		}

		if ( plain ) {

			for ( int32_t y = 0; y < layer.height; y++ ) {

				for ( int32_t x = 0; x < wide; x++ ) {

					uint32_t gid = layer.cells [ y * layer.width + piece * wide + x ];

					stock::xml_begin ( to, "tile" );

					if ( gid )
						stock::xml_write_attribute ( to, "gid", stock::writer ( ).natural ( gid ).get ( ) );

					stock::xml_end ( to );

				}

			}

		} else {

			stock::text text = tiled_cells_text ( layer.cells, piece * wide, wide, layer.height, layer.width, encoding, compression );

			stock::xml_write_text ( to, text.get ( ), text.size ( ) );

		}

		if ( chunks )
			stock::xml_end ( to );

	}

	stock::xml_end ( to );

}

void tests::tiled_xml_layers ( stock::xml_writer& to, const maps::map_document& map, int32_t parent, const char* encoding, const char* compression, bool chunks ) {

	for ( int32_t i = 0; i < map.layers.count ( ); i++ ) {

		const maps::map_layer& layer = map.layers [ i ];
		const char* names [ 5 ] = { "layer", "objectgroup", "imagelayer", "group", "layer" };

		if ( layer.parent != parent )
			continue;

		stock::xml_begin ( to, names [ static_cast < int32_t > ( layer.kind ) ] );
		stock::xml_write_attribute ( to, "id", stock::writer ( ).number ( i + 1 ).get ( ) );
		stock::xml_write_attribute ( to, "name", layer.name.get ( ) );

		if ( layer.kind == maps::map_layer_kind::TILES ) {

			stock::xml_write_attribute ( to, "width", stock::writer ( ).number ( layer.width ).get ( ) );
			stock::xml_write_attribute ( to, "height", stock::writer ( ).number ( layer.height ).get ( ) );

		}

		if ( layer.offset_x != 0.0 || layer.offset_y != 0.0 ) {

			stock::xml_write_attribute ( to, "offsetx", stock::writer ( ).real ( layer.offset_x ).get ( ) );
			stock::xml_write_attribute ( to, "offsety", stock::writer ( ).real ( layer.offset_y ).get ( ) );

		}

		if ( layer.opacity != 1.0 )
			stock::xml_write_attribute ( to, "opacity", stock::writer ( ).real ( layer.opacity ).get ( ) );

		if ( !layer.visible )
			stock::xml_write_attribute ( to, "visible", "0" );

		tiled_xml_properties ( to, layer.properties );

		if ( layer.kind == maps::map_layer_kind::TILES )
			tiled_xml_data ( to, layer, encoding, compression, chunks );

		if ( layer.kind == maps::map_layer_kind::IMAGE ) {

			stock::xml_begin ( to, "image" );
			stock::xml_write_attribute ( to, "source", layer.image.get ( ) );
			stock::xml_end ( to );

		}

		for ( const maps::map_object& object : layer.objects ) {

			stock::xml_begin ( to, "object" );
			stock::xml_write_attribute ( to, "id", stock::writer ( ).number ( object.id ).get ( ) );

			if ( !object.name.empty ( ) )
				stock::xml_write_attribute ( to, "name", object.name.get ( ) );

			if ( !object.kind.empty ( ) )
				stock::xml_write_attribute ( to, "class", object.kind.get ( ) );

			if ( object.gid )
				stock::xml_write_attribute ( to, "gid", stock::writer ( ).natural ( object.gid ).get ( ) );

			stock::xml_write_attribute ( to, "x", stock::writer ( ).real ( object.x ).get ( ) );
			stock::xml_write_attribute ( to, "y", stock::writer ( ).real ( object.y ).get ( ) );

			if ( object.width != 0.0 || object.height != 0.0 ) {

				stock::xml_write_attribute ( to, "width", stock::writer ( ).real ( object.width ).get ( ) );
				stock::xml_write_attribute ( to, "height", stock::writer ( ).real ( object.height ).get ( ) );

			}

			if ( object.rotation != 0.0 )
				stock::xml_write_attribute ( to, "rotation", stock::writer ( ).real ( object.rotation ).get ( ) );

			tiled_xml_properties ( to, object.properties );

			if ( object.shape == maps::map_shape::ELLIPSE || object.shape == maps::map_shape::POINT ) {

				stock::xml_begin ( to, object.shape == maps::map_shape::ELLIPSE ? "ellipse" : "point" );
				stock::xml_end ( to );

			} else if ( object.shape == maps::map_shape::POLYGON || object.shape == maps::map_shape::POLYLINE ) {

				stock::writer points;

				for ( int32_t p = 0; p < object.points.count ( ); p++ )
					points.add ( p ? " " : "" ).real ( object.points [ p ].x ).letter ( ',' ).real ( object.points [ p ].y );

				stock::xml_begin ( to, object.shape == maps::map_shape::POLYGON ? "polygon" : "polyline" );
				stock::xml_write_attribute ( to, "points", points.get ( ) );
				stock::xml_end ( to );

			} else if ( object.shape == maps::map_shape::TEXT ) {

				stock::xml_begin ( to, "text" );
				stock::xml_write_text ( to, object.words.get ( ), object.words.size ( ) );
				stock::xml_end ( to );

			}

			stock::xml_end ( to );

		}

		if ( layer.kind == maps::map_layer_kind::GROUP )
			tiled_xml_layers ( to, map, i, encoding, compression, chunks );

		stock::xml_end ( to );

	}

}

stock::text tests::tiled_tmx ( const maps::map_document& map, const char* encoding, const char* compression, bool chunks ) {

	stock::xml_writer to;

	to.pretty = true;
	stock::xml_declaration ( to );
	stock::xml_begin ( to, "map" );
	stock::xml_write_attribute ( to, "version", "1.10" );
	stock::xml_write_attribute ( to, "orientation", map.orientation.get ( ) );
	stock::xml_write_attribute ( to, "renderorder", "right-down" );
	stock::xml_write_attribute ( to, "width", stock::writer ( ).number ( map.width ).get ( ) );
	stock::xml_write_attribute ( to, "height", stock::writer ( ).number ( map.height ).get ( ) );
	stock::xml_write_attribute ( to, "tilewidth", stock::writer ( ).number ( map.tile_width ).get ( ) );
	stock::xml_write_attribute ( to, "tileheight", stock::writer ( ).number ( map.tile_height ).get ( ) );
	stock::xml_write_attribute ( to, "infinite", map.infinite ? "1" : "0" );

	if ( map.orientation == "hexagonal" ) {

		stock::xml_write_attribute ( to, "hexsidelength", stock::writer ( ).number ( map.hex_side ).get ( ) );
		stock::xml_write_attribute ( to, "staggeraxis", map.stagger_columns ? "x" : "y" );
		stock::xml_write_attribute ( to, "staggerindex", map.stagger_even ? "even" : "odd" );

	}

	tiled_xml_properties ( to, map.properties );

	for ( const maps::map_tileset& set : map.tilesets )
		tiled_xml_tileset ( to, set, true );

	tiled_xml_layers ( to, map, -1, encoding, compression, chunks );
	stock::xml_end ( to );

	return stock::text ( to.out.get ( ), to.out.size ( ) );

}

stock::text tests::tiled_tsx ( const maps::map_tileset& set ) {

	stock::xml_writer to;

	stock::xml_declaration ( to );
	tiled_xml_tileset ( to, set, false );

	return stock::text ( to.out.get ( ), to.out.size ( ) );

}

void tests::tiled_json_properties ( stock::json_writer& to, const stock::list < maps::map_property >& given ) {

	if ( given.empty ( ) )
		return;

	stock::json_key ( to, "properties" );
	stock::json_begin_list ( to );

	for ( const maps::map_property& one : given ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, one.name.get ( ) );
		stock::json_key ( to, "type" );
		stock::json_write_text ( to, one.kind.get ( ) );
		stock::json_key ( to, "value" );

		if ( one.kind == "bool" )
			stock::json_write_truth ( to, one.value == "true" );
		else if ( one.kind == "int" )
			stock::json_write_integer ( to, one.value.size ( ) == 1 ? one.value [ 0 ] - '0' : 0 );
		else if ( one.kind == "float" )
			stock::json_write_number ( to, 0.5 );
		else
			stock::json_write_text ( to, one.value.get ( ) );

		stock::json_end ( to );

	}

	stock::json_end ( to );

}

void tests::tiled_json_tileset ( stock::json_writer& to, const maps::map_tileset& set ) {

	auto number = [ & ] ( const char* name, int64_t value ) {

		stock::json_key ( to, name );
		stock::json_write_integer ( to, value );

	};

	stock::json_key ( to, "name" );
	stock::json_write_text ( to, set.name.get ( ) );
	stock::json_key ( to, "image" );
	stock::json_write_text ( to, set.image.get ( ) );
	number ( "imagewidth", set.image_width );
	number ( "imageheight", set.image_height );
	number ( "tilewidth", set.tile_width );
	number ( "tileheight", set.tile_height );
	number ( "tilecount", set.count );
	number ( "columns", set.columns );
	number ( "margin", set.margin );
	number ( "spacing", set.spacing );

}

void tests::tiled_json_layers ( stock::json_writer& to, const maps::map_document& map, int32_t parent, const char* encoding, const char* compression, bool chunks ) {

	const char* kinds [ 5 ] = { "tilelayer", "objectgroup", "imagelayer", "group", "tilelayer" };

	stock::json_key ( to, "layers" );
	stock::json_begin_list ( to );

	for ( int32_t i = 0; i < map.layers.count ( ); i++ ) {

		const maps::map_layer& layer = map.layers [ i ];

		if ( layer.parent != parent )
			continue;

		stock::json_begin_object ( to );
		stock::json_key ( to, "type" );
		stock::json_write_text ( to, kinds [ static_cast < int32_t > ( layer.kind ) ] );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, layer.name.get ( ) );
		stock::json_key ( to, "offsetx" );
		stock::json_write_number ( to, layer.offset_x );
		stock::json_key ( to, "offsety" );
		stock::json_write_number ( to, layer.offset_y );
		stock::json_key ( to, "opacity" );
		stock::json_write_number ( to, layer.opacity );
		stock::json_key ( to, "visible" );
		stock::json_write_truth ( to, layer.visible );
		tiled_json_properties ( to, layer.properties );

		if ( layer.kind == maps::map_layer_kind::TILES ) {

			bool listed = stock::equal ( encoding, "list" );
			int32_t pieces = chunks ? 2 : 1;
			int32_t wide = layer.width / pieces;

			stock::json_key ( to, "width" );
			stock::json_write_integer ( to, layer.width );
			stock::json_key ( to, "height" );
			stock::json_write_integer ( to, layer.height );

			if ( !listed ) {

				stock::json_key ( to, "encoding" );
				stock::json_write_text ( to, "base64" );

				if ( compression && compression [ 0 ] ) {

					stock::json_key ( to, "compression" );
					stock::json_write_text ( to, compression );

				}

			}

			if ( chunks ) {

				stock::json_key ( to, "chunks" );
				stock::json_begin_list ( to );

			}

			for ( int32_t piece = 0; piece < pieces; piece++ ) {

				if ( chunks ) {

					stock::json_begin_object ( to );
					stock::json_key ( to, "x" );
					stock::json_write_integer ( to, layer.x + piece * wide );
					stock::json_key ( to, "y" );
					stock::json_write_integer ( to, layer.y );
					stock::json_key ( to, "width" );
					stock::json_write_integer ( to, wide );
					stock::json_key ( to, "height" );
					stock::json_write_integer ( to, layer.height );

				}

				stock::json_key ( to, "data" );

				if ( listed ) {

					stock::json_begin_list ( to );

					for ( int32_t y = 0; y < layer.height; y++ )
						for ( int32_t x = 0; x < wide; x++ )
							stock::json_write_integer ( to, layer.cells [ y * layer.width + piece * wide + x ] );

					stock::json_end ( to );

				} else {

					stock::text text = tiled_cells_text ( layer.cells, piece * wide, wide, layer.height, layer.width, "base64", compression );

					stock::json_write_text ( to, text.get ( ) + 4, text.size ( ) - 5 );

				}

				if ( chunks )
					stock::json_end ( to );

			}

			if ( chunks )
				stock::json_end ( to );

		}

		if ( layer.kind == maps::map_layer_kind::IMAGE ) {

			stock::json_key ( to, "image" );
			stock::json_write_text ( to, layer.image.get ( ) );

		}

		if ( layer.kind == maps::map_layer_kind::OBJECTS ) {

			stock::json_key ( to, "objects" );
			stock::json_begin_list ( to );

			for ( const maps::map_object& object : layer.objects ) {

				stock::json_begin_object ( to );
				stock::json_key ( to, "id" );
				stock::json_write_integer ( to, object.id );
				stock::json_key ( to, "name" );
				stock::json_write_text ( to, object.name.get ( ) );
				stock::json_key ( to, "type" );
				stock::json_write_text ( to, object.kind.get ( ) );
				stock::json_key ( to, "x" );
				stock::json_write_number ( to, object.x );
				stock::json_key ( to, "y" );
				stock::json_write_number ( to, object.y );
				stock::json_key ( to, "width" );
				stock::json_write_number ( to, object.width );
				stock::json_key ( to, "height" );
				stock::json_write_number ( to, object.height );
				stock::json_key ( to, "rotation" );
				stock::json_write_number ( to, object.rotation );
				stock::json_key ( to, "visible" );
				stock::json_write_truth ( to, object.visible );

				if ( object.gid ) {

					stock::json_key ( to, "gid" );
					stock::json_write_integer ( to, object.gid );

				}

				if ( object.shape == maps::map_shape::ELLIPSE || object.shape == maps::map_shape::POINT ) {

					stock::json_key ( to, object.shape == maps::map_shape::ELLIPSE ? "ellipse" : "point" );
					stock::json_write_truth ( to, true );

				}

				if ( object.shape == maps::map_shape::POLYGON || object.shape == maps::map_shape::POLYLINE ) {

					stock::json_key ( to, object.shape == maps::map_shape::POLYGON ? "polygon" : "polyline" );
					stock::json_begin_list ( to );

					for ( const maps::map_point& point : object.points ) {

						stock::json_begin_object ( to );
						stock::json_key ( to, "x" );
						stock::json_write_number ( to, point.x );
						stock::json_key ( to, "y" );
						stock::json_write_number ( to, point.y );
						stock::json_end ( to );

					}

					stock::json_end ( to );

				}

				if ( object.shape == maps::map_shape::TEXT ) {

					stock::json_key ( to, "text" );
					stock::json_begin_object ( to );
					stock::json_key ( to, "text" );
					stock::json_write_text ( to, object.words.get ( ) );
					stock::json_end ( to );

				}

				tiled_json_properties ( to, object.properties );
				stock::json_end ( to );

			}

			stock::json_end ( to );

		}

		if ( layer.kind == maps::map_layer_kind::GROUP )
			tiled_json_layers ( to, map, i, encoding, compression, chunks );

		stock::json_end ( to );

	}

	stock::json_end ( to );

}

stock::text tests::tiled_tmj ( const maps::map_document& map, const char* encoding, const char* compression, bool chunks ) {

	stock::json_writer to;

	stock::json_begin_object ( to );
	stock::json_key ( to, "type" );
	stock::json_write_text ( to, "map" );
	stock::json_key ( to, "orientation" );
	stock::json_write_text ( to, map.orientation.get ( ) );
	stock::json_key ( to, "width" );
	stock::json_write_integer ( to, map.width );
	stock::json_key ( to, "height" );
	stock::json_write_integer ( to, map.height );
	stock::json_key ( to, "tilewidth" );
	stock::json_write_integer ( to, map.tile_width );
	stock::json_key ( to, "tileheight" );
	stock::json_write_integer ( to, map.tile_height );
	stock::json_key ( to, "infinite" );
	stock::json_write_truth ( to, map.infinite );

	if ( map.orientation == "hexagonal" ) {

		stock::json_key ( to, "hexsidelength" );
		stock::json_write_integer ( to, map.hex_side );
		stock::json_key ( to, "staggeraxis" );
		stock::json_write_text ( to, map.stagger_columns ? "x" : "y" );
		stock::json_key ( to, "staggerindex" );
		stock::json_write_text ( to, map.stagger_even ? "even" : "odd" );

	}

	tiled_json_properties ( to, map.properties );
	stock::json_key ( to, "tilesets" );
	stock::json_begin_list ( to );

	for ( const maps::map_tileset& set : map.tilesets ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "firstgid" );
		stock::json_write_integer ( to, set.first );

		if ( !set.source.empty ( ) ) {

			stock::json_key ( to, "source" );
			stock::json_write_text ( to, set.source.get ( ) );

		} else {

			tiled_json_tileset ( to, set );

		}

		stock::json_end ( to );

	}

	stock::json_end ( to );
	tiled_json_layers ( to, map, -1, encoding, compression, chunks );
	stock::json_end ( to );

	return stock::text ( to.out.get ( ), to.out.size ( ) );

}

bool tests::tiled_same ( const maps::map_document& a, const maps::map_document& b, stock::text& why ) {

	stock::writer said;

	auto differ = [ & ] ( const char* what, int64_t index ) {

		said.add ( what ).letter ( ' ' ).number ( index ).add ( " differs" );
		why = stock::text ( said.get ( ) );

		return false;

	};

	if ( a.width != b.width || a.height != b.height || a.tile_width != b.tile_width || a.tile_height != b.tile_height || a.infinite != b.infinite )
		return differ ( "the map's size", 0 );

	if ( a.properties.count ( ) != b.properties.count ( ) || ( a.properties.count ( ) > 0 && !( a.properties [ 0 ].value == b.properties [ 0 ].value ) ) )
		return differ ( "the map's properties", 0 );

	if ( a.tilesets.count ( ) != b.tilesets.count ( ) )
		return differ ( "the tileset count", b.tilesets.count ( ) );

	for ( int32_t i = 0; i < a.tilesets.count ( ); i++ ) {

		const maps::map_tileset& x = a.tilesets [ i ];
		const maps::map_tileset& y = b.tilesets [ i ];

		if ( x.first != y.first || !( x.name == y.name ) || !( x.image == y.image ) || x.tile_width != y.tile_width || x.tile_height != y.tile_height || x.columns != y.columns || x.count != y.count || x.margin != y.margin || x.spacing != y.spacing || x.image_width != y.image_width )
			return differ ( "tileset", i );

	}

	if ( a.layers.count ( ) != b.layers.count ( ) )
		return differ ( "the layer count", b.layers.count ( ) );

	for ( int32_t i = 0; i < a.layers.count ( ); i++ ) {

		const maps::map_layer& x = a.layers [ i ];
		const maps::map_layer& y = b.layers [ i ];

		if ( x.kind != y.kind || !( x.name == y.name ) || x.parent != y.parent || x.width != y.width || x.height != y.height || x.x != y.x || x.y != y.y || x.offset_x != y.offset_x || x.offset_y != y.offset_y || x.opacity != y.opacity || x.visible != y.visible || !( x.image == y.image ) )
			return differ ( "layer", i );

		if ( x.cells.count ( ) != y.cells.count ( ) || ( !x.cells.empty ( ) && !stock::bytes_equal ( x.cells.data ( ), y.cells.data ( ), x.cells.count ( ) * 4 ) ) )
			return differ ( "the cells of layer", i );

		if ( x.properties.count ( ) != y.properties.count ( ) || x.objects.count ( ) != y.objects.count ( ) )
			return differ ( "the properties or objects of layer", i );

		for ( int32_t o = 0; o < x.objects.count ( ); o++ ) {

			const maps::map_object& p = x.objects [ o ];
			const maps::map_object& q = y.objects [ o ];
			bool points = p.points.count ( ) == q.points.count ( );

			for ( int32_t k = 0; points && k < p.points.count ( ); k++ )
				points = p.points [ k ].x == q.points [ k ].x && p.points [ k ].y == q.points [ k ].y;

			if ( p.id != q.id || !( p.name == q.name ) || !( p.kind == q.kind ) || p.x != q.x || p.y != q.y || p.width != q.width || p.height != q.height || p.rotation != q.rotation || p.shape != q.shape || p.gid != q.gid || !points || !( p.words == q.words ) || p.properties.count ( ) != q.properties.count ( ) )
				return differ ( "object", p.id );

			for ( int32_t k = 0; k < p.properties.count ( ); k++ )
				if ( !( p.properties [ k ].name == q.properties [ k ].name ) || !( p.properties [ k ].value == q.properties [ k ].value ) )
					return differ ( "a property of object", p.id );

		}

	}

	return true;

}

void tests::tiled_reads_tmx_in_every_encoding ( check& report ) {

	maps::map_document sample;
	const char* encodings [ ] = { "csv", "base64", "base64", "base64", "base64", "xml" };
	const char* compressions [ ] = { "", "", "zlib", "gzip", "zstd", "" };

	tiled_sample ( sample, false );

	for ( int32_t i = 0; i < 6; i++ ) {

		stock::text text = tiled_tmx ( sample, encodings [ i ], compressions [ i ], false );
		maps::map_document read;
		stock::text why;
		bool fine = maps::tmx_read ( text.get ( ), text.size ( ), read, why ) && tiled_same ( sample, read, why );
		stock::writer said;

		said.add ( "a TMX map with " ).add ( encodings [ i ] ).letter ( ' ' ).add ( compressions [ i ] ).add ( " tile data reads back as written: tilesets, layers, groups, cells with their flip flags, objects of every shape and properties" );

		if ( !why.empty ( ) )
			said.add ( ": " ).add ( why );

		report.expect ( fine, said.get ( ) );

	}

}

void tests::tiled_reads_tmj_in_every_encoding ( check& report ) {

	maps::map_document sample;
	const char* encodings [ ] = { "list", "base64", "base64", "base64", "base64" };
	const char* compressions [ ] = { "", "", "zlib", "gzip", "zstd" };

	tiled_sample ( sample, false );

	for ( int32_t i = 0; i < 5; i++ ) {

		stock::text text = tiled_tmj ( sample, encodings [ i ], compressions [ i ], false );
		maps::map_document read;
		stock::text why;
		bool fine = maps::tmj_read ( text.get ( ), text.size ( ), read, why ) && tiled_same ( sample, read, why );
		stock::writer said;

		said.add ( "a TMJ map with " ).add ( encodings [ i ] ).letter ( ' ' ).add ( compressions [ i ] ).add ( " tile data reads back as written" );

		if ( !why.empty ( ) )
			said.add ( ": " ).add ( why );

		report.expect ( fine, said.get ( ) );

	}

}

void tests::tiled_reads_infinite_maps_by_chunks ( check& report ) {

	maps::map_document sample;
	maps::map_document read;
	stock::text why;

	tiled_sample ( sample, true );

	stock::text tmx = tiled_tmx ( sample, "csv", "", true );
	stock::text tmj = tiled_tmj ( sample, "list", "", true );
	stock::text packed = tiled_tmj ( sample, "base64", "zlib", true );

	report.expect ( maps::tmx_read ( tmx.get ( ), tmx.size ( ), read, why ) && tiled_same ( sample, read, why ) && read.layers [ 0 ].x == -2, why.empty ( ) ? "an infinite TMX map's chunks are laid together, the layer starting at the leftmost chunk" : why.get ( ) );
	report.expect ( maps::tmj_read ( tmj.get ( ), tmj.size ( ), read, why ) && tiled_same ( sample, read, why ), why.empty ( ) ? "and so are an infinite TMJ map's" : why.get ( ) );
	report.expect ( maps::tmj_read ( packed.get ( ), packed.size ( ), read, why ) && tiled_same ( sample, read, why ), why.empty ( ) ? "compressed chunks too" : why.get ( ) );

}

void tests::tiled_loads_external_tilesets_and_side_files ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-tiled", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	maps::map_document sample;
	maps::map_tileset outside;

	tiled_sample ( sample, false );
	outside = sample.tilesets [ 1 ];
	sample.tilesets [ 1 ].source = stock::text ( "tiles/props.tsx" );

	stock::text tmx = tiled_tmx ( sample, "csv", "", false );
	stock::text tsx = tiled_tsx ( outside );
	stock::text source = stock::path_join ( root, stock::text ( "source" ) );

	os::folder_create ( source );
	os::folder_create ( stock::path_join ( source, stock::text ( "tiles" ) ) );
	os::file_replace ( stock::path_join ( source, stock::text ( "level.tmx" ) ), tmx.get ( ), tmx.size ( ) );
	os::file_replace ( stock::path_join ( source, stock::text ( "tiles/props.tsx" ) ), tsx.get ( ), tsx.size ( ) );
	os::file_replace ( stock::path_join ( source, stock::text ( "tiles/props.png" ) ), "png", 3 );
	os::file_replace ( stock::path_join ( source, stock::text ( "ground.png" ) ), "png", 3 );
	os::file_replace ( stock::path_join ( source, stock::text ( "sky.png" ) ), "png", 3 );

	maps::map_document loaded;
	stock::text why;
	stock::text level = stock::path_join ( source, stock::text ( "level.tmx" ) );

	if ( report.expect ( maps::map_load ( level, loaded, why ), why.get ( ) ) ) {

		report.expect ( loaded.tilesets [ 1 ].first == 9 && loaded.tilesets [ 1 ].name == "props" && loaded.tilesets [ 1 ].margin == 1 && loaded.tilesets [ 1 ].image == stock::path_normalize ( stock::path_join ( source, stock::text ( "tiles/props.png" ) ) ), "an external .tsx tileset is read with its first gid kept and its picture found beside it" );
		report.expect ( loaded.tilesets [ 0 ].image == stock::path_normalize ( stock::path_join ( source, stock::text ( "ground.png" ) ) ) && loaded.layers [ 4 ].image == stock::path_normalize ( stock::path_join ( source, stock::text ( "sky.png" ) ) ), "pictures are found from the map's folder" );

	}

	stock::list < stock::text > beside;

	maps::loading_side_files ( level, beside );
	report.expect ( beside.count ( ) == 4 && beside.find ( stock::text ( "tiles/props.tsx" ) ) >= 0 && beside.find ( stock::text ( "tiles/props.png" ) ) >= 0 && beside.find ( stock::text ( "ground.png" ) ) >= 0 && beside.find ( stock::text ( "sky.png" ) ) >= 0, "the side files of a map are its tilesets, their pictures and its image layers' pictures" );

	stock::text into = stock::path_join ( root, stock::text ( "game" ) );
	stock::list < stock::text > files;
	stock::list < content::import_result > done;

	os::folder_create ( into );
	files.push ( level );
	content::importing_files ( files, into, done );
	report.expect ( done.count ( ) == 5 && os::file_exists ( stock::path_join ( into, stock::text ( "tiles/props.tsx" ) ) ) && os::file_exists ( stock::path_join ( into, stock::text ( "tiles/props.png.asset" ) ) ) && os::file_exists ( stock::path_join ( into, stock::text ( "level.tmx.asset" ) ) ), "importing a map brings its side files with it, each with an asset file" );

	sample.tilesets [ 1 ].source = stock::text ( "../elsewhere/props.tsx" );
	tmx = tiled_tmx ( sample, "csv", "", false );
	os::file_replace ( level, tmx.get ( ), tmx.size ( ) );
	os::file_replace ( stock::path_join ( source, stock::text ( "props.tsx" ) ), tsx.get ( ), tsx.size ( ) );
	report.expect ( maps::map_load ( level, loaded, why ) && loaded.tilesets [ 1 ].count == 2, "a tileset that is not where the map says is looked for beside the map" );

	sample.tilesets [ 1 ].source = stock::text ( "gone.tsx" );
	tmx = tiled_tmx ( sample, "csv", "", false );
	os::file_replace ( level, tmx.get ( ), tmx.size ( ) );
	report.expect ( !maps::map_load ( level, loaded, why ) && why.find ( "cannot read" ) >= 0 && why.find ( "gone.tsx" ) >= 0, why.get ( ) );

	stock::list < stock::text > named;

	ship::ship_scene_files ( stock::text ( "lathe scene 1\n@1 entity\n@1 tile_map_2d.picture \"art/props.png#grid=16,16,1,2\"\n@2 entity\n@2 my_level.file \"levels/one.tmx\"\n" ), named );
	report.expect ( named.count ( ) == 2 && named [ 0 ] == "art/props.png" && named [ 1 ] == "levels/one.tmx" && content::kinds_of ( stock::text ( "a.tmx" ) ) == content::asset_kind::MAP && content::kinds_of ( stock::text ( "a.ldtk" ) ) == content::asset_kind::MAP, "shipping takes the picture a part names, and maps a scene names, which ship with their side files" );
	report.expect ( workshop::listing_kind_of ( stock::text ( "a.tmj" ), false ) == workshop::listing_kind::MAP && workshop::views_content_open_line ( stock::text ( "art/level.tmx" ) ) == "entity_create_map path=\"art/level.tmx\"" && workshop::views_content_open_line ( stock::text ( "art/props.tsx" ) ) == "code_edit file=\"art/props.tsx\"", "the Content view shows maps; a double click on one makes its entities, and on a tileset opens its text" );
	os::folder_remove_tree ( root );

}

void tests::tiled_refuses_damaged_maps_with_reasons ( check& report ) {

	maps::map_document sample;
	maps::map_document read;
	stock::text why;

	tiled_sample ( sample, false );

	stock::text good = tiled_tmx ( sample, "csv", "", false );

	auto refused = [ & ] ( const stock::text& text, bool json, const char* phrase ) {

		why = stock::text ( );

		bool fine = json ? maps::tmj_read ( text.get ( ), text.size ( ), read, why ) : maps::tmx_read ( text.get ( ), text.size ( ), read, why );

		return !fine && why.find ( phrase ) >= 0;

	};

	auto swapped = [ & ] ( const stock::text& text, const char* from, const char* to ) {

		int32_t at = text.find ( from );

		if ( at < 0 )
			return text;

		return stock::text ( stock::writer ( ).add ( text.part ( 0, at ) ).add ( to ).add ( text.part ( at + stock::length ( from ), text.size ( ) - at - stock::length ( from ) ) ).get ( ) );

	};

	report.expect ( refused ( stock::text ( "<map" ), false, "XML is damaged" ), why.get ( ) );
	report.expect ( refused ( stock::text ( "<tileset/>" ), false, "not a Tiled map: its root is tileset" ), why.get ( ) );
	report.expect ( refused ( swapped ( good, "orthogonal", "staggered" ), false, "the map is staggered; Lathe reads orthogonal, isometric and hexagonal maps" ), why.get ( ) );
	report.expect ( refused ( swapped ( good, "tilewidth=\"16\" tileheight=\"16\" infinite", "tilewidth=\"0\" tileheight=\"16\" infinite" ), false, "the map has no tile size" ), why.get ( ) );
	report.expect ( refused ( swapped ( good, "1,2,3,4,", "1,2," ), false, "holds 10 tiles for 12 cells" ), why.get ( ) );
	report.expect ( refused ( swapped ( good, "1,2,3,4,", "1,x,3,4," ), false, "not a tile number" ), why.get ( ) );
	report.expect ( refused ( swapped ( good, "width=\"4\" height=\"3\">", "width=\"5000\" height=\"3\">" ), false, "4096 cells a side" ), why.get ( ) );
	report.expect ( refused ( swapped ( good, "width=\"4\" height=\"3\" tilewidth", "width=\"1000000000\" height=\"3\" tilewidth" ), false, "larger than a billion pixels" ), why.get ( ) );
	report.expect ( refused ( swapped ( good, "firstgid=\"1\"", "firstgid=\"0\"" ), false, "first gid" ), why.get ( ) );

	stock::text packed = tiled_tmx ( sample, "base64", "zlib", false );

	report.expect ( refused ( swapped ( packed, "zlib", "zstd" ), false, "zstd data is damaged" ), why.get ( ) );
	report.expect ( refused ( swapped ( packed, "zlib", "gzip" ), false, "does not inflate" ), why.get ( ) );
	report.expect ( refused ( swapped ( packed, "encoding=\"base64\" compression=\"zlib\">\n", "encoding=\"base64\" compression=\"zlib\">\n!!" ), false, "does not decode" ), why.get ( ) );

	stock::text json = tiled_tmj ( sample, "list", "", false );

	report.expect ( refused ( stock::text ( "{ \"type\": " ), true, "JSON is damaged" ), why.get ( ) );
	report.expect ( refused ( swapped ( json, "\"type\":\"map\"", "\"type\":\"tileset\"" ), true, "is a Tiled tileset, not a map" ), why.get ( ) );
	report.expect ( refused ( swapped ( json, "\"data\":[1,2", "\"data\":[\"one\",2" ), true, "not a tile number" ), why.get ( ) );
	report.expect ( refused ( swapped ( json, "\"data\":[1,2", "\"data\":[2" ), true, "holds 11 tiles for 12 cells" ), why.get ( ) );

}

void tests::tiled_survives_mutated_maps ( check& report ) {

	maps::map_document sample;
	stock::random_state dice = stock::random_seeded ( 0x7117, 5 );
	int32_t read = 0;
	int32_t refused = 0;
	bool quiet = true;

	tiled_sample ( sample, false );

	stock::text sources [ 3 ] = { tiled_tmx ( sample, "csv", "", false ), tiled_tmx ( sample, "base64", "zlib", false ), tiled_tmj ( sample, "base64", "gzip", false ) };

	for ( int32_t round = 0; round < TILED_TESTS_MUTATIONS; round++ ) {

		const stock::text& good = sources [ round % 3 ];
		stock::list < char > letters;

		letters.add ( good.get ( ), good.size ( ) );

		int32_t changes = 1 + static_cast < int32_t > ( stock::random_below ( dice, 6 ) );

		for ( int32_t c = 0; c < changes; c++ )
			letters [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( letters.count ( ) ) ) ) ] = static_cast < char > ( 32 + stock::random_below ( dice, 95 ) );

		if ( round % 9 == 0 )
			letters.cut ( static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( letters.count ( ) ) ) ) );

		maps::map_document document;
		stock::text why;
		bool fine = round % 3 == 2 ? maps::tmj_read ( letters.data ( ), letters.count ( ), document, why ) : maps::tmx_read ( letters.data ( ), letters.count ( ), document, why );

		if ( fine ) {

			read++;

		} else {

			refused++;
			quiet = quiet && !why.empty ( );

		}

	}

	stock::writer said;

	said.add ( "1500 damaged maps are read or refused with a reason, never crashing: " ).number ( read ).add ( " read, " ).number ( refused ).add ( " refused" );
	report.expect ( quiet && read + refused == TILED_TESTS_MUTATIONS && refused > 0, said.get ( ) );

}

void tests::tiled_cells_flip_and_keep_their_flips ( check& report ) {

	bool flip_x = false;
	bool flip_y = false;
	int32_t quarter = 0;
	const uint32_t flags [ 8 ] = { 0, 1, 2, 3, 4, 5, 6, 7 };
	const bool wanted_x [ 8 ] = { false, true, false, true, false, false, false, true };
	const bool wanted_y [ 8 ] = { false, false, true, true, true, false, false, false };
	const int32_t wanted_turn [ 8 ] = { 0, 0, 0, 0, 1, 1, -1, 1 };
	bool table = true;

	for ( int32_t i = 0; i < 8; i++ ) {

		play::tiling_turn ( flags [ i ], flip_x, flip_y, quarter );
		table = table && flip_x == wanted_x [ i ] && flip_y == wanted_y [ i ] && quarter == wanted_turn [ i ];

	}

	report.expect ( table, "each of the eight flip combinations becomes a mirror and a quarter turn: the diagonal flip turns the tile a quarter after mirroring it top to bottom" );

	world::world game;
	play::tiling_map map;

	world::world_start ( game );

	world::entity one = tiling_map_make ( game, 2, 2, "tiles.png" );
	stock::list < uint8_t > bytes;
	world::store_handle handle;
	const uint8_t cells [ 16 ] = { 2, 0, 2, 0, 1, 0, 2, 0, 3, 0, 4, 0, 0, 5, 0, 0 };

	bytes.add ( cells, 16 );
	handle = world::store_make ( game.data, bytes.count ( ) );
	stock::bytes_copy ( world::store_bytes ( game.data, handle ), bytes.data ( ), bytes.count ( ) );
	stock::bytes_copy ( world::world_write ( game, one, game.types.tile_map_2d ) + 8, &handle, 8 );

	report.expect ( play::tiling_read ( game, one, map ) && map.flips && play::tiling_flip_at ( map, 1, 0 ) == 5 && play::tiling_flip_at ( map, 0, 0 ) == 0 && play::tiling_at ( map, 1, 0 ) == 2, "a cells buffer with a byte more for each cell keeps flips beside the tiles" );

	world::placed_transform placed;
	play::drawing_frame frame;
	stock::list < code::module_picture > drawn;

	frame.width = 200.0f;
	frame.height = 100.0f;
	frame.scale = 10.0f;
	play::tiling_pictures ( game, one, placed, frame, drawn );
	report.expect ( drawn.count ( ) == 4 && drawn [ 3 ].flip_x == false && drawn [ 3 ].flip_y == false && stock::abs ( drawn [ 3 ].angle - stock::half_pi_float ) < 1e-6f && drawn [ 0 ].angle == 0.0f && drawn [ 1 ].angle == 0.0f && drawn [ 2 ].angle == 0.0f, "the flipped cell, last in the bottom row, draws turned a quarter, the others as they are" );

	uint32_t wider = 3;

	stock::bytes_copy ( world::world_write ( game, one, game.types.tile_map_2d ) + 48, &wider, 4 );
	play::tiling_set ( game, one, 2, 1, 6 );
	play::tiling_read ( game, one, map );
	report.expect ( map.stored_width == 3 && play::tiling_flip_at ( map, 1, 0 ) == 5 && play::tiling_at ( map, 2, 1 ) == 6 && play::tiling_at ( map, 1, 1 ) == 4, "widening the map keeps every flip where it was" );

	play::tiling_set ( game, one, 1, 0, 2 );
	play::tiling_read ( game, one, map );
	report.expect ( play::tiling_flip_at ( map, 1, 0 ) == 0 && play::tiling_at ( map, 1, 0 ) == 2, "and painting a cell, even with the tile it holds, lays it unflipped" );

}

void tests::tiled_editor_makes_tile_maps_and_objects ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-levels", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	maps::map_document sample;
	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;
	image::picture sky;
	stock::list < uint8_t > png;

	tiled_sample ( sample, false );

	stock::text tmx = tiled_tmx ( sample, "base64", "zlib", false );

	sky.create ( 32, 16, image::layout::RGBA8 );
	image::png_write ( sky, png );
	os::folder_create ( stock::path_join ( root, stock::text ( "art" ) ) );
	os::folder_create ( stock::path_join ( root, stock::text ( "project" ) ) );
	os::file_replace ( stock::path_join ( root, stock::text ( "art/level.tmx" ) ), tmx.get ( ), tmx.size ( ) );
	os::file_replace ( stock::path_join ( root, stock::text ( "art/sky.png" ) ), png.data ( ), png.count ( ) );
	game.file = stock::path_join ( root, stock::text ( "project/test.lathe" ) );
	game.folder = stock::path_parent ( game.file );
	game.name = stock::text ( "test" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;

	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, "entity_create_map path=\"art/level.tmx\"" );
	world::entity top = made.fine ? world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ) : world::entity ( );
	const world::entity* children = nullptr;
	int32_t count = top.valid ( ) ? world::hierarchy_children ( bench.game, top, children ) : 0;

	if ( !report.expect ( top.valid ( ) && count == 5 && bench.doc.at == steps + 1, made.message.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	report.expect ( made.message.starts ( "made level with 3 tile maps, 6 objects and 1 picture at 16" ), made.message.get ( ) );

	world::world& world_of = bench.game;
	world::entity ground = children [ 0 ];
	world::entity props = children [ 1 ];
	world::entity deco = children [ 2 ];
	world::entity things = children [ 3 ];
	world::entity image = children [ 4 ];
	play::tiling_map map;
	world::store_handle handle;
	double place [ 3 ] = { };

	auto text_of = [ & ] ( world::entity one, int32_t type, int32_t offset ) {

		if ( !one.valid ( ) || !world::world_has ( world_of, one, type ) )
			return stock::text ( );

		stock::bytes_copy ( &handle, world::world_read ( world_of, one, type ) + offset, 8 );

		return stock::text ( world::store_text ( world_of.data, handle ) );

	};

	report.expect ( text_of ( ground, world_of.types.name, 0 ) == "Ground (ground)" && text_of ( props, world_of.types.name, 0 ) == "Ground (props)" && text_of ( deco, world_of.types.name, 0 ) == "Deco" && text_of ( image, world_of.types.name, 0 ) == "Sky", "a layer drawing from two tilesets becomes a tile map for each, then the group and the image layer follow in the map's order" );

	if ( play::tiling_read ( world_of, ground, map ) ) {

		stock::bytes_copy ( place, world::world_read ( world_of, ground, world_of.types.position ), 24 );
		report.expect ( stock::text ( map.picture ) == "art/ground.png" && map.columns == 4 && map.rows == 2 && map.width == 4 && map.height == 3 && map.solid && place [ 0 ] == 0.0 && place [ 1 ] == -3.0, "the first tileset's map shows its picture, four by two tiles, laid from the map's top left with its property making it solid" );
		report.expect ( play::tiling_at ( map, 0, 2 ) == 1 && play::tiling_at ( map, 3, 2 ) == 4 && play::tiling_at ( map, 0, 1 ) == 5 && play::tiling_flip_at ( map, 0, 1 ) == TILING_FLIP_X && play::tiling_flip_at ( map, 2, 1 ) == TILING_FLIP_Y && play::tiling_flip_at ( map, 3, 1 ) == TILING_FLIP_DIAGONAL && play::tiling_at ( map, 3, 0 ) == 8 && play::tiling_at ( map, 0, 0 ) == 0, "Tiled's top row is Lathe's top row, each tile keeps its flips, and the other tileset's tiles are left to its own map" );

	}

	if ( play::tiling_read ( world_of, props, map ) )
		report.expect ( stock::text ( map.picture ) == "art/props.png#grid=16,16,1,2" && map.columns == 2 && map.rows == 1 && play::tiling_at ( map, 0, 0 ) == 1 && play::tiling_at ( map, 1, 0 ) == 2 && play::tiling_flip_at ( map, 1, 0 ) == 7, "a tileset with a margin and spacing is packed by a grid part, and its tiles count from its own first gid" );

	const world::entity* inside = nullptr;
	const world::entity* objects = nullptr;

	if ( world::hierarchy_children ( world_of, deco, inside ) == 1 && play::tiling_read ( world_of, inside [ 0 ], map ) ) {

		stock::bytes_copy ( place, world::world_read ( world_of, deco, world_of.types.position ), 24 );
		report.expect ( map.color [ 3 ] == 0.0f && place [ 0 ] == 0.5 && place [ 1 ] == -0.25, "a group holds its layers at its offset, and a hidden layer is kept with no alpha" );

	}

	int32_t held = world::hierarchy_children ( world_of, things, objects );

	if ( report.expect ( held == 6, "the object layer holds an entity for each object" ) ) {

		float angle = 0.0f;
		world::entity door = objects [ 1 ];
		world::entity crate = objects [ 4 ];
		world::entity hill = objects [ 3 ];

		stock::bytes_copy ( place, world::world_read ( world_of, objects [ 0 ], world_of.types.position ), 24 );
		stock::bytes_copy ( &angle, world::world_read ( world_of, objects [ 0 ], world_of.types.rotation_2d ), 4 );
		report.expect ( place [ 0 ] == 1.5 && place [ 1 ] == -0.5 && angle == 0.5f && text_of ( objects [ 0 ], world_of.types.object_2d, 0 ) == "Spawn" && text_of ( objects [ 0 ], world_of.types.object_2d, 8 ) == "hp=3\nrotation_2d.angle=0.5\n", "a point is placed where it is, keeps its class and properties, and a property naming a field sets it" );

		stock::bytes_copy ( place, world::world_read ( world_of, door, world_of.types.position ), 24 );
		stock::bytes_copy ( &angle, world::world_read ( world_of, door, world_of.types.rotation_2d ), 4 );
		report.expect ( stock::abs ( place [ 0 ] - 1.0 ) < 1e-9 && stock::abs ( place [ 1 ] + 1.5 ) < 1e-9 && stock::abs ( angle + stock::half_pi_float ) < 1e-6f, "a turned rectangle sits at its middle and turns the other way, as Lathe's y runs up" );

		const uint8_t* sprite = world::world_has ( world_of, crate, world_of.types.sprite_2d ) ? world::world_read ( world_of, crate, world_of.types.sprite_2d ) : nullptr;

		stock::bytes_copy ( place, world::world_read ( world_of, crate, world_of.types.position ), 24 );
		report.expect ( sprite && text_of ( crate, world_of.types.sprite_2d, 0 ) == "art/props.png#grid=16,16,1,2" && sprite [ 52 ] == 1 && place [ 0 ] == 3.5 && place [ 1 ] == -2.5, "a tile object is a sprite of its tile, mirrored as flagged, its bottom left where Tiled puts it" );

		const uint8_t* shape = world::world_read ( world_of, hill, world_of.types.object_2d );
		world::store_handle points;
		float xy [ 6 ] = { };

		stock::bytes_copy ( &points, shape + 16, 8 );

		if ( world::store_size ( world_of.data, points ) == 24 )
			stock::bytes_copy ( xy, world::store_bytes ( world_of.data, points ), 24 );

		report.expect ( shape [ 32 ] == 3 && xy [ 2 ] == 1.0f && xy [ 3 ] == 0.0f && xy [ 4 ] == 0.5f && xy [ 5 ] == 0.5f, "a polygon keeps its points in units, y up" );
		report.expect ( text_of ( objects [ 5 ], world_of.types.object_2d, 8 ) == "text=Hello\n", "a text object keeps its words" );

	}

	stock::bytes_copy ( place, world::world_read ( world_of, image, world_of.types.position ), 24 );
	report.expect ( text_of ( image, world_of.types.sprite_2d, 0 ) == "art/sky.png" && place [ 0 ] == 1.0 && place [ 1 ] == -0.5, "an image layer is a sprite of its picture with its top left at the layer's place" );

	workshop::actions_command ( registry, at, "edit_undo" );
	report.expect ( !world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ).valid ( ) && !world::entities_alive ( bench.game.entities, ground ) && bench.doc.at == steps, "undo takes the whole map away in one step" );
	workshop::actions_command ( registry, at, "edit_redo" );
	report.expect ( world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ).valid ( ), "and redo brings it back" );
	report.expect ( !workshop::actions_command ( registry, at, "entity_create_map path=\"art/missing.tmx\"" ).fine && !workshop::actions_command ( registry, at, "entity_create_map path=\"../level.tmx\"" ).fine, "a missing map and a map outside the game are refused" );
	os::folder_remove_tree ( root );

}

void tests::tiled_lays_out_tiles_with_their_own_pictures ( check& report ) {

	const char* files [ 2 ] = { "art/yard.tmx", "art/yard.tmj" };
	stock::text root;
	stock::list < stock::text > beside;
	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;

	if ( !report.expect ( os::folder_temp_make ( "lathe-yard", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	os::folder_create ( stock::path_join ( root, "art" ) );
	os::folder_create ( stock::path_join ( root, "project" ) );
	build_write ( root, files [ 0 ], "<map version=\"1.10\" orientation=\"orthogonal\" width=\"2\" height=\"2\" tilewidth=\"16\" tileheight=\"16\"><tileset firstgid=\"1\" name=\"yard\" tilewidth=\"32\" tileheight=\"48\" tilecount=\"3\" columns=\"0\">"
		"<tile id=\"7\"><image source=\"tree.png\" width=\"32\" height=\"48\"/></tile><tile id=\"2\"><image source=\"rock.png\" width=\"16\" height=\"8\"/></tile><tile id=\"3\" width=\"8\" height=\"8\"><image source=\"rock.png\" width=\"16\" height=\"8\"/></tile></tileset>"
		"<layer id=\"1\" name=\"Yard\" width=\"2\" height=\"2\"><data encoding=\"csv\">0,4,8,536870915</data></layer><objectgroup id=\"2\" name=\"Things\"><object id=\"1\" gid=\"8\" x=\"0\" y=\"48\" width=\"64\" height=\"96\"/></objectgroup></map>" );
	build_write ( root, files [ 1 ], "{ \"orientation\": \"orthogonal\", \"width\": 2, \"height\": 2, \"tilewidth\": 16, \"tileheight\": 16, \"tilesets\": [ { \"firstgid\": 1, \"name\": \"yard\", \"tilewidth\": 32, \"tileheight\": 48, \"tilecount\": 3, \"columns\": 0, \"tiles\": [ "
		"{ \"id\": 7, \"image\": \"tree.png\", \"imagewidth\": 32, \"imageheight\": 48 }, { \"id\": 2, \"image\": \"rock.png\", \"imagewidth\": 16, \"imageheight\": 8 }, { \"id\": 3, \"image\": \"rock.png\", \"imagewidth\": 16, \"imageheight\": 8, \"width\": 8, \"height\": 8 } ] } ], "
		"\"layers\": [ { \"type\": \"tilelayer\", \"name\": \"Yard\", \"width\": 2, \"height\": 2, \"data\": [ 0, 4, 8, 536870915 ] }, { \"type\": \"objectgroup\", \"name\": \"Things\", \"objects\": [ { \"id\": 1, \"gid\": 8, \"x\": 0, \"y\": 48, \"width\": 64, \"height\": 96 } ] } ] }" );
	game.file = stock::path_join ( root, "project/test.lathe" );
	game.folder = stock::path_parent ( game.file );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;

	for ( const char* file : files ) {

		world::world& in = bench.game;
		workshop::action_result made = workshop::actions_command ( registry, at, stock::writer ( ).add ( "entity_create_map path=" ).add ( file ).get ( ) );
		world::entity top = made.fine ? world::scenes_find ( in, workshop::actions_id ( made.value.get ( ) ) ) : world::entity ( );
		const world::entity* layers = nullptr;
		const world::entity* tiles = nullptr;

		if ( !report.expect ( top.valid ( ) && world::hierarchy_children ( in, top, layers ) == 2 && world::hierarchy_children ( in, layers [ 0 ], tiles ) == 2, made.message.get ( ) ) )
			continue;

		double tree [ 3 ] = { };
		double rock [ 3 ] = { };
		float size [ 2 ] = { };
		float angle = 0.0f;
		world::store_handle handle;
		const uint8_t* shown = world::world_read ( in, tiles [ 0 ], in.types.sprite_2d );

		stock::bytes_copy ( tree, world::world_read ( in, tiles [ 0 ], in.types.position ), 24 );
		stock::bytes_copy ( rock, world::world_read ( in, tiles [ 1 ], in.types.position ), 24 );
		stock::bytes_copy ( &handle, shown, 8 );
		stock::bytes_copy ( size, shown + 24, 8 );
		stock::bytes_copy ( &angle, world::world_read ( in, tiles [ 1 ], in.types.rotation_2d ), 4 );
		report.expect ( stock::text ( world::store_text ( in.data, handle ) ) == "art/tree.png" && size [ 0 ] == 2.0f && size [ 1 ] == 3.0f && tree [ 0 ] == 1.0 && tree [ 1 ] == -0.5, "a tile with its own picture is a sprite as large as it, standing on its cell's bottom left" );
		report.expect ( rock [ 0 ] == 1.25 && rock [ 1 ] == -1.5 && stock::abs ( angle + stock::half_pi_float ) < 1e-6f, "a turned one lies on its side in its cell" );
		report.expect ( made.message.find ( "2 tiles as sprites" ) >= 0 && made.message.find ( "1 tile left out" ) >= 0, "and one cut from a larger picture is counted as left out" );
		world::hierarchy_children ( in, layers [ 1 ], tiles );
		stock::bytes_copy ( &handle, world::world_read ( in, tiles [ 0 ], in.types.sprite_2d ), 8 );
		report.expect ( stock::text ( world::store_text ( in.data, handle ) ) == "art/tree.png", "objects show their tile's picture too" );
		maps::loading_side_files ( stock::path_join ( root, file ), beside );
		report.expect ( beside.count ( ) == 2 && beside.find ( stock::text ( "tree.png" ) ) >= 0 && beside.find ( stock::text ( "rock.png" ) ) >= 0, "the pictures come along when the map is imported" );

	}

	os::folder_remove_tree ( root );

}

void tests::tiled_tests ( suite& into ) {

	into.add ( "tiled_reads_tmx_in_every_encoding", tiled_reads_tmx_in_every_encoding );
	into.add ( "tiled_reads_tmj_in_every_encoding", tiled_reads_tmj_in_every_encoding );
	into.add ( "tiled_reads_infinite_maps_by_chunks", tiled_reads_infinite_maps_by_chunks );
	into.add ( "tiled_loads_external_tilesets_and_side_files", tiled_loads_external_tilesets_and_side_files );
	into.add ( "tiled_refuses_damaged_maps_with_reasons", tiled_refuses_damaged_maps_with_reasons );
	into.add ( "tiled_survives_mutated_maps", tiled_survives_mutated_maps );
	into.add ( "tiled_cells_flip_and_keep_their_flips", tiled_cells_flip_and_keep_their_flips );
	into.add ( "tiled_editor_makes_tile_maps_and_objects", tiled_editor_makes_tile_maps_and_objects );
	into.add ( "tiled_lays_out_tiles_with_their_own_pictures", tiled_lays_out_tiles_with_their_own_pictures );

}