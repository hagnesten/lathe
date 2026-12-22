#include "workshop/listing/listing.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool workshop::listing_read ( const stock::text& folder, stock::list < listing_entry >& out, stock::text& why ) {

	stock::list < os::folder_entry > found;

	out.clear ( );

	if ( os::folder_list ( folder, found ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot list " ).add ( folder ).get ( ) );

		return false;

	}

	os::folder_sort ( found );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( const os::folder_entry& one : found ) {

			if ( one.name.empty ( ) || one.name [ 0 ] == '.' || one.folder != ( pass == 0 ) || ( !one.folder && one.name.ends ( ".asset" ) ) )
				continue;

			listing_entry made;

			made.name = one.name;
			made.path = stock::path_join ( folder, one.name );
			made.kind = listing_kind_of ( one.name, one.folder );
			made.size = one.folder ? 0 : one.size;
			out.push ( made );

		}

	}

	return true;

}

workshop::listing_kind workshop::listing_kind_of ( const stock::text& name, bool folder ) {

	if ( folder )
		return listing_kind::FOLDER;

	const char* endings [ LISTING_ENDINGS ] = { ".project", ".scene", ".cpp", ".h", ".png", ".tga", ".wav", ".ogg", ".actions", ".replay", ".workspace", ".game", ".pattern", ".shade", ".bmp", ".jpg", ".gltf", ".glb", ".obj", ".fbx", ".ase", ".aseprite", ".psd", ".psb", ".tmx", ".tmj", ".tsx", ".tsj", ".ldtk", ".steps" };
	listing_kind kinds [ LISTING_ENDINGS ] = { listing_kind::PROJECT, listing_kind::SCENE, listing_kind::CODE, listing_kind::CODE, listing_kind::PICTURE, listing_kind::PICTURE, listing_kind::SOUND, listing_kind::SOUND, listing_kind::ACTIONS, listing_kind::REPLAY, listing_kind::WORKSPACE, listing_kind::GAME, listing_kind::PATTERN, listing_kind::CODE, listing_kind::PICTURE, listing_kind::PICTURE, listing_kind::MODEL, listing_kind::MODEL, listing_kind::MODEL, listing_kind::MODEL, listing_kind::PICTURE, listing_kind::PICTURE, listing_kind::PICTURE, listing_kind::PICTURE, listing_kind::MAP, listing_kind::MAP, listing_kind::MAP, listing_kind::MAP, listing_kind::MAP, listing_kind::CODE };

	for ( int32_t i = 0; i < LISTING_ENDINGS; i++ )
		if ( name.ends ( endings [ i ] ) )
			return kinds [ i ];

	return listing_kind::OTHER;

}

const char* workshop::listing_kind_name ( listing_kind kind ) {

	const char* names [ LISTING_KINDS ] = { "folder", "project", "scene", "code", "picture", "sound", "actions", "replay", "workspace", "game", "pattern", "file", "model", "map" };
	int32_t at = static_cast < int32_t > ( kind );

	return at >= 0 && at < LISTING_KINDS ? names [ at ] : "file";

}

bool workshop::listing_inside ( const stock::text& root, const stock::text& path ) {

	stock::text base = stock::path_normalize ( root );
	stock::text checked = stock::path_normalize ( path );

	if ( checked == base )
		return true;

	if ( checked.size ( ) <= base.size ( ) || !checked.starts ( base.get ( ) ) )
		return false;

	char after = checked [ base.size ( ) ];

	return after == '/' || after == '\\';

}