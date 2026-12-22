#include "match/levels/levels.h"
#include "content/kinds/kinds.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text match::level_folder ( const stock::text& root, const stock::text& name ) {

	return stock::path_join ( root, stock::writer ( ).add ( LEVELS_FOLDER ).add ( name ).take ( ) );

}

bool match::level_carries ( const stock::text& path ) {

	const char* parts [ ] = { "bin", "mtl", "body", "motions" };
	stock::text ending = stock::path_extension ( path );
	bool part = false;

	for ( const char* one : parts )
		part = part || stock::equal_folded ( ending.get ( ), one );

	return part || path.ends ( LEVELS_SCENE ) || content::kinds_of ( path ) != content::asset_kind::NONE;

}

bool match::level_hash ( const stock::text& root, net::level_file& of ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( stock::path_join ( root, of.path ), bytes ) != os::file_error::NONE )
		return false;

	of.size = bytes.count ( );
	stock::sha256_of ( bytes.data ( ), bytes.count ( ), of.hash );

	return true;

}

bool match::level_make ( const stock::text& root, const stock::text& name, net::level_pack& out, stock::text& why ) {

	stock::list < os::folder_entry > entries;

	out = net::level_pack ( );
	out.name = name;

	if ( !net::levels_name_fine ( name ) || os::folder_walk ( level_folder ( root, name ), entries ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "there is no level " ).add ( name ).add ( " in " ).add ( stock::path_join ( root, stock::text ( LEVELS_FOLDER ) ) ).take ( );

		return false;

	}

	os::folder_sort ( entries );

	for ( const os::folder_entry& one : entries ) {

		net::level_file made;

		if ( one.folder || one.link || !level_carries ( one.name ) )
			continue;

		made.path = stock::writer ( ).add ( LEVELS_FOLDER ).add ( name ).letter ( '/' ).add ( one.name ).take ( );

		if ( !level_hash ( root, made ) ) {

			why = stock::writer ( ).add ( "cannot read " ).add ( made.path ).take ( );

			return false;

		}

		out.files.push ( stock::move ( made ) );

	}

	return net::levels_seal ( out, why );

}

bool match::level_check ( const stock::text& root, const net::level_pack& of, stock::list < int32_t >& missing, stock::text& why ) {

	stock::text folder = level_folder ( root, of.name );

	missing.clear ( );

	for ( int32_t i = 0; i < of.files.count ( ); i++ ) {

		net::level_file here;

		if ( !level_carries ( of.files [ i ].path ) ) {

			why = stock::writer ( ).add ( "the server's level has a file that is no scene, picture, model, animation, sound, font or map: " ).add ( of.files [ i ].path ).take ( );

			return false;

		}

		here.path = of.files [ i ].path;

		if ( !level_hash ( root, here ) || !stock::bytes_equal ( here.hash, of.files [ i ].hash, SHA256_SIZE ) )
			missing.push ( i );

	}

	if ( missing.empty ( ) || !os::file_exists ( folder ) || os::file_exists ( stock::path_join ( folder, stock::text ( LEVEL_FETCHED ) ) ) )
		return true;

	why = stock::writer ( ).add ( "the server's level " ).add ( of.name ).add ( " is not the same as this game's own" ).take ( );

	return false;

}

bool match::level_mark ( const stock::text& root, const stock::text& name ) {

	stock::text folder = level_folder ( root, name );

	return os::folder_ready ( folder ) && os::file_replace ( stock::path_join ( folder, stock::text ( LEVEL_FETCHED ) ), nullptr, 0 ) == os::file_error::NONE;

}