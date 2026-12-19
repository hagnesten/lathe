#include "content/importing/importing.h"
#include "content/sidecars/sidecars.h"
#include "maps/loading/loading.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

int32_t content::importing_files ( const stock::list < stock::text >& files, const stock::text& folder, stock::list < import_result >& out ) {

	stock::text into = stock::path_normalize ( folder );
	int32_t fine = 0;

	out.clear ( );

	for ( const stock::text& one : files ) {

		if ( out.count ( ) >= IMPORTING_FILES_MOST )
			break;

		importing_one ( stock::path_normalize ( one ), into, 0, out );

	}

	for ( const import_result& one : out )
		if ( one.fine && !one.folder )
			fine++;

	return fine;

}

bool content::importing_one ( const stock::text& from, const stock::text& folder, int32_t depth, stock::list < import_result >& out ) {

	import_result made;

	made.from = from;

	if ( from.empty ( ) || !os::file_exists ( from ) ) {

		made.why = stock::text ( stock::writer ( ).add ( from ).add ( " does not exist" ).get ( ) );
		out.push ( made );

		return false;

	}

	if ( sidecars_is ( from ) && os::file_exists ( sidecars_source ( from ) ) )
		return true;

	if ( !os::file_is_folder ( folder ) ) {

		made.why = stock::text ( stock::writer ( ).add ( folder ).add ( " is not a folder" ).get ( ) );
		out.push ( made );

		return false;

	}

	if ( !os::file_is_folder ( from ) ) {

		if ( stock::path_normalize ( stock::path_parent ( from ) ) == folder ) {

			made.to = from;
			made.kind = kinds_of ( from );
			made.fine = true;

			sidecar side;
			stock::text why;

			if ( made.kind != asset_kind::NONE && !sidecars_load ( from, side, why ) ) {

				ids_make ( side.id );
				side.kind = made.kind;
				made.fine = sidecars_save ( from, side, made.why );

			}

			made.id = side.id;
			out.push ( made );

			return made.fine;

		}

		importing_file ( from, importing_free_name ( folder, stock::path_name ( from ) ), made );
		out.push ( made );

		if ( made.fine && made.kind == asset_kind::MAP && depth == 0 )
			importing_beside ( from, made.to, out );

		return made.fine;

	}

	stock::text inside = stock::path_normalize ( from );

	if ( stock::path_normalize ( folder ).starts ( inside.get ( ) ) && ( folder.size ( ) == inside.size ( ) || folder [ inside.size ( ) ] == '/' ) ) {

		made.why = stock::text ( stock::writer ( ).add ( from ).add ( " holds the folder it would go into" ).get ( ) );
		out.push ( made );

		return false;

	}

	if ( depth >= IMPORTING_DEEPEST ) {

		made.why = stock::text ( stock::writer ( ).add ( from ).add ( " is nested too deep" ).get ( ) );
		out.push ( made );

		return false;

	}

	stock::text to = importing_free_name ( folder, stock::path_name ( from ) );
	stock::list < os::folder_entry > found;

	made.to = to;
	made.folder = true;

	if ( os::folder_create ( to ) != os::file_error::NONE || os::folder_list ( from, found ) != os::file_error::NONE ) {

		made.why = stock::text ( stock::writer ( ).add ( "cannot make " ).add ( to ).get ( ) );
		out.push ( made );

		return false;

	}

	made.fine = true;
	out.push ( made );
	os::folder_sort ( found );

	for ( const os::folder_entry& one : found ) {

		if ( one.name.empty ( ) || one.name [ 0 ] == '.' || one.link || out.count ( ) >= IMPORTING_FILES_MOST )
			continue;

		importing_one ( stock::path_join ( from, one.name ), to, depth + 1, out );

	}

	return true;

}

bool content::importing_file ( const stock::text& from, const stock::text& to, import_result& out ) {

	sidecar side;
	stock::text why;

	out.to = to;
	out.kind = kinds_of ( from );

	if ( to.empty ( ) ) {

		out.why = stock::text ( stock::writer ( ).add ( "no free name for " ).add ( stock::path_name ( from ) ).get ( ) );

		return false;

	}

	if ( os::file_copy ( from, to, false ) != os::file_error::NONE ) {

		out.why = stock::text ( stock::writer ( ).add ( "cannot copy " ).add ( from ).add ( " to " ).add ( to ).get ( ) );

		return false;

	}

	if ( out.kind != asset_kind::NONE ) {

		if ( !sidecars_load ( from, side, why ) )
			ids_make ( side.id );

		side.kind = out.kind;
		out.id = side.id;

		if ( !sidecars_save ( to, side, out.why ) )
			return false;

	}

	out.fine = true;

	return true;

}

void content::importing_beside ( const stock::text& from, const stock::text& to, stock::list < import_result >& out ) {

	stock::list < stock::text > beside;

	maps::loading_side_files ( from, beside );

	for ( const stock::text& one : beside ) {

		if ( one.find ( ".." ) >= 0 || one.find ( ":" ) >= 0 || one.starts ( "/" ) || out.count ( ) >= IMPORTING_FILES_MOST )
			continue;

		stock::text source = stock::path_join ( stock::path_parent ( from ), one );
		stock::text target = stock::path_join ( stock::path_parent ( to ), one );

		if ( !os::file_exists ( source ) || os::file_exists ( target ) || !importing_folders ( stock::path_parent ( target ) ) )
			continue;

		import_result made;

		made.from = source;
		importing_file ( source, target, made );
		out.push ( made );

	}

}

bool content::importing_folders ( const stock::text& folder ) {

	if ( folder.empty ( ) || os::file_is_folder ( folder ) )
		return true;

	stock::text parent = stock::path_parent ( folder );

	if ( parent == folder || !importing_folders ( parent ) )
		return false;

	return os::folder_create ( folder ) == os::file_error::NONE;

}

stock::text content::importing_free_name ( const stock::text& folder, const stock::text& name ) {

	stock::text first = stock::path_join ( folder, name );

	if ( !os::file_exists ( first ) && !os::file_exists ( sidecars_path ( first ) ) )
		return first;

	stock::text stem = stock::path_stem ( name );
	stock::text ending = stock::path_extension ( name );

	for ( int32_t n = 2; n < IMPORTING_NAMES_MOST; n++ ) {

		stock::writer named;

		named.add ( stem ).letter ( ' ' ).number ( n );

		if ( !ending.empty ( ) )
			named.letter ( '.' ).add ( ending );

		stock::text path = stock::path_join ( folder, stock::text ( named.get ( ) ) );

		if ( !os::file_exists ( path ) && !os::file_exists ( sidecars_path ( path ) ) )
			return path;

	}

	return stock::text ( );

}