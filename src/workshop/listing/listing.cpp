#include "workshop/listing/listing.h"
#include "content/kinds/kinds.h"
#include "content/settings/defaults/defaults.h"
#include "content/settings/ruling/ruling.h"
#include "content/sidecars/sidecars.h"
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

			if ( one.name.empty ( ) || one.name [ 0 ] == '.' || one.folder != ( pass == 0 ) || ( !one.folder && ( content::sidecars_is ( one.name ) || content::sidecars_unfinished ( one.name ) || content::ruling_is ( one.name ) ) ) )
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

	const listing_ending endings [ ] = {

		{ ".lathe", listing_kind::PROJECT }, { ".scene", listing_kind::SCENE }, { ".cpp", listing_kind::CODE }, { ".h", listing_kind::CODE }, { ".shade", listing_kind::CODE }, { ".steps", listing_kind::CODE },
		{ ".actions", listing_kind::ACTIONS }, { ".replay", listing_kind::REPLAY }, { ".workspace", listing_kind::WORKSPACE }, { ".game", listing_kind::GAME }, { ".pattern", listing_kind::PATTERN }, { ".score", listing_kind::SOUND }, { ".wires", listing_kind::MATERIAL }

	};

	for ( const listing_ending& one : endings )
		if ( name.ends ( one.ending ) )
			return one.kind;

	switch ( content::kinds_of ( name ) ) {

		case content::asset_kind::PICTURE:
			return listing_kind::PICTURE;

		case content::asset_kind::MODEL:
		case content::asset_kind::SPLATS:
			return listing_kind::MODEL;

		case content::asset_kind::SOUND:
			return listing_kind::SOUND;

		case content::asset_kind::MAP:
			return listing_kind::MAP;

		case content::asset_kind::MATERIAL:
			return listing_kind::MATERIAL;

		case content::asset_kind::TABLE:
			return listing_kind::TABLE;

		case content::asset_kind::FILM:

			return listing_kind::FILM;

		default:
			return listing_kind::OTHER;

	}

}

const char* workshop::listing_kind_name ( listing_kind kind ) {

	const char* names [ LISTING_KINDS ] = { "folder", "project", "scene", "code", "picture", "sound", "actions", "replay", "workspace", "game", "pattern", "file", "model", "map", "material", "table", "film" };
	int32_t at = static_cast < int32_t > ( kind );

	return at >= 0 && at < LISTING_KINDS ? names [ at ] : "file";

}