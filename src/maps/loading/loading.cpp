#include "maps/loading/loading.h"
#include "maps/tiled/tmx/tmx.h"
#include "maps/tiled/tmj/tmj.h"
#include "maps/ldtk/ldtk.h"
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

void maps::loading_add ( stock::list < stock::text >& out, const stock::text& relative ) {

	if ( !relative.empty ( ) && out.find ( relative ) < 0 )
		out.push ( relative );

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

	if ( !loading_parse ( path, bytes, document, why ) )
		return;

	for ( const map_tileset& set : document.tilesets ) {

		if ( set.source.empty ( ) ) {

			loading_set_files ( set, out );

			continue;

		}

		stock::list < stock::text > inner;
		stock::text folder = stock::path_parent ( set.source );

		loading_add ( out, set.source );
		loading_side_files ( loading_near ( path, set.source ), inner );

		for ( const stock::text& one : inner )
			loading_add ( out, folder.empty ( ) ? one : stock::path_normalize ( stock::path_join ( folder, one ) ) );

	}

	for ( const map_layer& layer : document.layers )
		if ( layer.kind == map_layer_kind::IMAGE )
			loading_add ( out, layer.image );

	for ( const map_level& level : document.levels )
		loading_add ( out, level.source );

}