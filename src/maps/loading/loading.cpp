#include "maps/loading/loading.h"
#include "maps/tiled/tmx/tmx.h"
#include "maps/tiled/tmj/tmj.h"
#include "maps/ldtk/ldtk.h"
#include "maps/tiled/shared/shared.h"
#include "stock/essentials/basics/basics.h"
#include "content/packs/mounting/mounting.h"
#include "tools/profiler/marks/marks.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool maps::loading_known ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( path );

	return stock::equal_folded ( ending.get ( ), "tmx" ) || stock::equal_folded ( ending.get ( ), "tmj" ) || stock::equal_folded ( ending.get ( ), "ldtk" );

}

bool maps::loading_is_tileset ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( path );

	return stock::equal_folded ( ending.get ( ), "tsx" ) || stock::equal_folded ( ending.get ( ), "tsj" );

}

bool maps::loading_bytes ( const stock::text& path, stock::list < uint8_t >& out, stock::text& why ) {

	tools::mark_scope loading ( tools::marks_text ( path ), tools::mark_group::LOAD );
	int64_t size = 0;

	if ( content::mounting_size ( path, size ) != os::file_error::NONE || size <= 0 || size > MAP_FILE_MOST || content::mounting_load ( path, out ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( path ).get ( ) );

		return false;

	}

	return true;

}

stock::text maps::loading_near ( const stock::text& from, const stock::text& written ) {

	if ( written.empty ( ) )
		return stock::text ( );

	stock::text joined = stock::path_normalize ( stock::path_is_absolute ( written ) ? written : stock::path_join ( stock::path_parent ( from ), written ) );

	if ( content::mounting_exists ( joined ) )
		return joined;

	stock::text beside = stock::path_normalize ( stock::path_join ( stock::path_parent ( from ), stock::path_name ( written ) ) );

	return content::mounting_exists ( beside ) ? beside : joined;

}

bool maps::loading_parse ( const stock::text& path, const stock::list < uint8_t >& bytes, map_document& out, stock::text& why ) {

	stock::text ending = stock::path_extension ( path );
	const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );

	if ( stock::equal_folded ( ending.get ( ), "tmx" ) )
		return tmx_read ( letters, bytes.count ( ), out, why );

	if ( stock::equal_folded ( ending.get ( ), "tmj" ) || stock::equal_folded ( ending.get ( ), "json" ) )
		return tmj_read ( letters, bytes.count ( ), out, why );

	if ( stock::equal_folded ( ending.get ( ), "ldtk" ) )
		return ldtk_read ( letters, bytes.count ( ), out, why );

	why = stock::text ( stock::writer ( ).add ( "Lathe reads maps from .tmx, .tmj and .ldtk files, not " ).add ( stock::path_name ( path ) ).get ( ) );

	return false;

}

bool maps::loading_is_model ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( path );

	return stock::equal_folded ( ending.get ( ), "tx" ) || stock::equal_folded ( ending.get ( ), "tj" );

}

bool maps::loading_model ( const stock::text& file, map_object& out, map_tileset& set, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::text problem;

	if ( !loading_bytes ( file, bytes, why ) )
		return false;

	const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );
	bool lists = stock::equal_folded ( stock::path_extension ( file ).get ( ), "tj" ) || stock::equal_folded ( stock::path_extension ( file ).get ( ), "json" );

	if ( lists ? tj_read ( letters, bytes.count ( ), out, set, problem ) : tx_read ( letters, bytes.count ( ), out, set, problem ) )
		return true;

	why = stock::writer ( ).add ( stock::path_name ( file ) ).add ( ": " ).add ( problem ).take ( );

	return false;

}

bool maps::loading_model_tiles ( const stock::text& file, const map_tileset& set, uint32_t& gid, map_document& out, stock::text& why ) {

	int64_t local = static_cast < int64_t > ( gid & MAP_GID_MASK ) - set.first;
	stock::text source = loading_near ( file, set.source );
	int64_t first = 1;
	const map_tileset* found = nullptr;

	for ( const map_tileset& one : out.tilesets ) {

		int64_t most = one.count;

		if ( !found && !one.file.empty ( ) && one.file == source )
			found = &one;

		for ( const map_tile_picture& picture : one.pictures )
			most = stock::max ( most, picture.id + 1 );

		first = stock::max ( first, one.first + most );

	}

	if ( set.source.empty ( ) || local < 0 )
		return map_fail ( "its object shows a tile without naming the tileset", why );

	if ( !found ) {

		map_tileset made;

		made.first = first;
		made.source = source;

		if ( !tiled_tileset_room ( out, first, why ) || !loading_tileset ( file, made, why ) )
			return false;

		out.tilesets.push ( stock::move ( made ) );
		found = &out.tilesets.back ( );

	}

	if ( found->first + local > MAP_GID_MASK )
		return map_fail ( "its object shows a tile past the last tile number", why );

	gid = ( gid & ~MAP_GID_MASK ) | static_cast < uint32_t > ( found->first + local );

	return true;

}

bool maps::loading_models ( const stock::text& map, map_document& out, stock::text& why ) {

	stock::list < loading_template > read;

	for ( map_layer& layer : out.layers ) {

		for ( map_object& object : layer.objects ) {

			if ( object.model.empty ( ) )
				continue;

			stock::text file = loading_near ( map, object.model );
			const loading_template* found = nullptr;

			for ( const loading_template& one : read )
				if ( one.file == file )
					found = &one;

			if ( !found ) {

				loading_template made;
				map_tileset set;
				stock::text problem;

				made.file = file;

				if ( !loading_model ( file, made.object, set, why ) )
					return false;

				if ( made.object.gid != 0 && !loading_model_tiles ( file, set, made.object.gid, out, problem ) ) {

					why = stock::writer ( ).add ( stock::path_name ( file ) ).add ( ": " ).add ( problem ).take ( );

					return false;

				}

				read.push ( stock::move ( made ) );
				found = &read.back ( );

			}

			tiled_object_under ( found->object, object );

		}

	}

	for ( map_layer& layer : out.layers ) {

		for ( map_object& object : layer.objects ) {

			const map_tile* tile = object.shape == map_shape::TILE ? map_tile_of ( out, object.gid ) : nullptr;

			if ( !tile )
				continue;

			if ( object.kind.empty ( ) )
				object.kind = tile->kind;

			tiled_properties_under ( tile->properties, object.properties );

		}

	}

	return true;

}

bool maps::loading_tileset ( const stock::text& map, map_tileset& set, stock::text& why ) {

	stock::text file = loading_near ( map, set.source );
	stock::list < uint8_t > bytes;
	stock::text ending = stock::path_extension ( file );
	stock::text problem;
	bool fine = false;

	if ( !loading_bytes ( file, bytes, why ) )
		return false;

	if ( stock::equal_folded ( ending.get ( ), "tsx" ) )
		fine = tsx_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), set, problem );
	else
		fine = tsj_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), set, problem );

	if ( !fine ) {

		why = stock::text ( stock::writer ( ).add ( stock::path_name ( file ) ).add ( ": " ).add ( problem ).get ( ) );

		return false;

	}

	set.file = file;
	loading_pictures ( file, set );

	return true;

}

void maps::loading_pictures ( const stock::text& from, map_tileset& set ) {

	set.image = loading_near ( from, set.image );

	for ( map_tile_picture& one : set.pictures )
		one.image = loading_near ( from, one.image );

}

void maps::loading_set_files ( const map_tileset& set, stock::list < stock::text >& out ) {

	loading_add ( out, set.image );

	for ( const map_tile_picture& one : set.pictures )
		loading_add ( out, one.image );

}

bool maps::map_load ( const stock::text& path, map_document& out, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::text problem;

	if ( !loading_bytes ( path, bytes, why ) )
		return false;

	if ( !loading_parse ( path, bytes, out, problem ) ) {

		why = stock::text ( stock::writer ( ).add ( stock::path_name ( path ) ).add ( ": " ).add ( problem ).get ( ) );

		return false;

	}

	for ( map_tileset& set : out.tilesets ) {

		if ( !set.source.empty ( ) ) {

			if ( !loading_tileset ( path, set, why ) )
				return false;

			continue;

		}

		loading_pictures ( path, set );

	}

	if ( !( out.format == "ldtk" ) && !loading_models ( path, out, why ) )
		return false;

	for ( map_layer& layer : out.layers )
		if ( layer.kind == map_layer_kind::IMAGE )
			layer.image = loading_near ( path, layer.image );

	for ( int32_t level = 0; level < out.levels.count ( ); level++ ) {

		bool held = false;

		for ( const map_layer& layer : out.layers )
			held = held || layer.level == level;

		if ( held || out.levels [ level ].source.empty ( ) )
			continue;

		stock::text file = loading_near ( path, out.levels [ level ].source );
		stock::list < uint8_t > level_bytes;

		if ( !loading_bytes ( file, level_bytes, why ) )
			return false;

		if ( !ldtk_level_read ( reinterpret_cast < const char* > ( level_bytes.data ( ) ), level_bytes.count ( ), level, out, problem ) ) {

			why = stock::text ( stock::writer ( ).add ( stock::path_name ( file ) ).add ( ": " ).add ( problem ).get ( ) );

			return false;

		}

	}

	return true;

}

bool maps::loading_opens ( const stock::text& path, stock::text& why ) {

	map_document document;
	map_tileset set;
	map_object object;
	stock::text ending = stock::path_extension ( path );

	if ( loading_is_model ( path ) )
		return loading_model ( path, object, set, why );

	if ( loading_is_tileset ( path ) ) {

		set.source = stock::path_name ( path );

		return loading_tileset ( path, set, why );

	}

	if ( !stock::equal_folded ( ending.get ( ), "ldtkl" ) )
		return map_load ( path, document, why );

	stock::list < uint8_t > bytes;
	stock::json_document json;

	if ( !loading_bytes ( path, bytes, why ) )
		return false;

	if ( stock::json_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), json ) && stock::json_kind_of ( json, 0 ) == stock::json_kind::OBJECT )
		return true;

	why = stock::writer ( ).add ( "a level file's JSON is damaged at line " ).number ( json.line ).add ( ": " ).add ( json.problem.empty ( ) ? "it is not an object" : json.problem.get ( ) ).take ( );

	return false;

}

void maps::loading_add ( stock::list < stock::text >& out, const stock::text& relative ) {

	if ( !relative.empty ( ) && out.find ( relative ) < 0 )
		out.push ( relative );

}

void maps::loading_set_side ( const stock::text& path, const stock::text& named, stock::list < stock::text >& out ) {

	stock::list < stock::text > inner;
	stock::text folder = stock::path_parent ( named );

	loading_add ( out, named );
	loading_side_files ( loading_near ( path, named ), inner );

	for ( const stock::text& one : inner )
		loading_add ( out, folder.empty ( ) ? one : stock::path_normalize ( stock::path_join ( folder, one ) ) );

}

void maps::loading_side_files ( const stock::text& path, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	map_document document;
	stock::text why;

	out.clear ( );

	if ( !loading_bytes ( path, bytes, why ) )
		return;

	if ( loading_is_tileset ( path ) ) {

		map_tileset set;
		bool fine = stock::equal_folded ( stock::path_extension ( path ).get ( ), "tsx" ) ? tsx_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), set, why ) : tsj_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), set, why );

		if ( fine )
			loading_set_files ( set, out );

		return;

	}

	if ( loading_is_model ( path ) ) {

		map_object object;
		map_tileset set;

		if ( loading_model ( path, object, set, why ) && !set.source.empty ( ) )
			loading_set_side ( path, set.source, out );

		return;

	}

	if ( !loading_parse ( path, bytes, document, why ) )
		return;

	for ( const map_tileset& set : document.tilesets ) {

		if ( set.source.empty ( ) ) {

			loading_set_files ( set, out );

			continue;

		}

		loading_set_side ( path, set.source, out );

	}

	for ( const map_layer& layer : document.layers )
		for ( const map_object& object : layer.objects )
			if ( !object.model.empty ( ) && out.find ( object.model ) < 0 )
				loading_set_side ( path, object.model, out );

	for ( const map_layer& layer : document.layers )
		if ( layer.kind == map_layer_kind::IMAGE )
			loading_add ( out, layer.image );

	for ( const map_level& level : document.levels )
		loading_add ( out, level.source );

}