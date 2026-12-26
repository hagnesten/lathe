#include "models/splats/opening/opening.h"
#include "content/packs/mounting/mounting.h"
#include "models/gathering/gathering.h"
#include "models/splats/listed/listed.h"
#include "models/splats/plied/plied.h"
#include "models/splats/sogged/sogged.h"
#include "models/splats/spz/spz.h"
#include "models/splats/surveyed/surveyed.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::splats_named ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( path );
	const char* const endings [ 6 ] = { "spz", "sog", "las", "laz", "xyz", "pts" };

	for ( const char* one : endings )
		if ( stock::equal_folded ( ending.get ( ), one ) )
			return true;

	return false;

}

bool models::splats_is ( const stock::text& path ) {

	if ( splats_named ( path ) )
		return true;

	if ( !stock::equal_folded ( stock::path_extension ( path ).get ( ), "ply" ) )
		return false;

	os::file opened;
	stock::list < uint8_t > head;
	int64_t got = 0;

	head.resize ( OPENING_LOOK );

	if ( opened.open ( path, os::file_mode::READ ) != os::file_error::NONE || opened.read ( head.data ( ), OPENING_LOOK, got ) != os::file_error::NONE )
		return false;

	plied_kind kind = plied_look ( head.data ( ), got );

	return kind == plied_kind::SPLATS || kind == plied_kind::PACKED || kind == plied_kind::POINTS;

}

bool models::splats_load ( const stock::text& path, splat_cloud& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	out = splat_cloud ( );

	return content::mounting_fetch ( path, "a point cloud", GATHER_FILE_MOST, bytes, why ) && splats_read ( bytes.data ( ), bytes.count ( ), stock::path_extension ( path ), out, why );

}

bool models::splats_read ( const uint8_t* bytes, int64_t size, const stock::text& ending, splat_cloud& out, stock::text& why ) {

	if ( ply_is ( bytes, size ) )
		return plied_read ( bytes, size, out, why );

	if ( surveyed_is ( bytes, size ) )
		return surveyed_read ( bytes, size, out, why );

	if ( spz_is ( bytes, size ) )
		return spz_read ( bytes, size, out, why );

	if ( stock::zip_is ( bytes, size ) )
		return sogged_read ( bytes, size, out, why );

	if ( stock::equal_folded ( ending.get ( ), "xyz" ) || stock::equal_folded ( ending.get ( ), "pts" ) )
		return listed_read ( bytes, size, out, why );

	out = splat_cloud ( );
	why = stock::writer ( ).add ( "it is not a ." ).add ( ending ).add ( " file" ).take ( );

	return false;

}