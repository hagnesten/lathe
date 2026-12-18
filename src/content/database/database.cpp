#include "content/database/database.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::database_skip ( const stock::text& name, bool folder ) {

	if ( name.empty ( ) || name [ 0 ] == '.' )
		return true;

	return folder && name == "build";

}

bool content::database_walk ( const stock::text& root, stock::list < asset_found >& out ) {

	stock::list < stock::text > pending;
	stock::list < int32_t > depths;
	stock::list < os::folder_entry > found;

	out.clear ( );

	if ( !os::file_is_folder ( root ) )
		return false;

	pending.push ( root );
	depths.push ( 0 );

	while ( !pending.empty ( ) ) {

		stock::text folder = stock::move ( pending.back ( ) );
		int32_t depth = depths.back ( );

		pending.pop ( );
		depths.pop ( );

		if ( os::folder_list ( folder, found ) != os::file_error::NONE )
			continue;

		os::folder_sort ( found );

		for ( int32_t i = found.count ( ) - 1; i >= 0; i-- ) {

			const os::folder_entry& one = found [ i ];

			if ( !one.folder || database_skip ( one.name, true ) || one.link || depth + 1 >= DATABASE_DEEPEST )
				continue;

			pending.push ( stock::path_join ( folder, one.name ) );
			depths.push ( depth + 1 );

		}

		for ( const os::folder_entry& one : found ) {

			if ( one.folder || database_skip ( one.name, false ) || one.link )
				continue;

			stock::text path = stock::path_join ( folder, one.name );
			bool side = sidecars_is ( one.name );

			if ( !side && kinds_of ( one.name ) == asset_kind::NONE )
				continue;

			if ( out.count ( ) >= DATABASE_FILES_MOST )
				return false;

			asset_found made;

			made.path = stock::path_normalize ( path );
			made.size = one.size;
			made.modified = one.modified;
			made.sidecar = side;
			out.push ( made );

		}

	}

	return true;

}

bool content::database_settle ( const stock::text& path, asset_kind kind, asset_database& base, stock::list < asset_found >& orphans, asset_scan& report, asset_record& out ) {

	sidecar side;
	stock::text why;
	bool fine = sidecars_load ( path, side, why );
	bool write = false;

	if ( !fine && os::file_exists ( sidecars_path ( path ) ) ) {

		report.problems.push ( stock::text ( stock::writer ( ).add ( sidecars_path ( path ) ).add ( ": " ).add ( why ).add ( "; it gets a new id" ).get ( ) ) );
		side = sidecar ( );
		ids_make ( side.id );
		write = true;
		report.renewed++;

	} else if ( !fine ) {

		stock::text name = stock::path_name ( path );
		int32_t taken = -1;

		for ( int32_t i = 0; i < orphans.count ( ) && taken < 0; i++ )
			if ( stock::path_name ( sidecars_source ( orphans [ i ].path ) ) == name )
				taken = i;

		sidecar old;

		if ( taken >= 0 && sidecars_load ( sidecars_source ( orphans [ taken ].path ), old, why ) && database_find ( base, old.id ) == nullptr ) {

			side = old;
			os::file_remove ( orphans [ taken ].path );
			orphans.remove ( taken );
			report.adopted++;

		} else {

			side = sidecar ( );
			ids_make ( side.id );
			report.made++;

		}

		write = true;

	}

	if ( database_find ( base, side.id ) ) {

		ids_make ( side.id );
		write = true;
		report.renewed++;

	}

	if ( side.kind != kind ) {

		side.kind = kind;
		write = true;

	}

	if ( write && !sidecars_save ( path, side, why ) )
		report.problems.push ( why );

	out.id = side.id;
	out.kind = kind;
	out.path = path;

	return true;

}

bool content::database_scan ( asset_database& base, const stock::text& root, asset_scan& report, stock::text& why ) {

	stock::list < asset_found > files;
	stock::list < asset_found > orphans;
	stock::text whole = stock::path_normalize ( root );

	report = asset_scan ( );

	if ( !database_walk ( whole, files ) ) {

		why = stock::text ( stock::writer ( ).add ( "cannot walk " ).add ( whole ).get ( ) );

		return false;

	}

	asset_database before = stock::move ( base );

	base = asset_database ( );
	base.root = whole;
	base.version = before.version;

	for ( const asset_found& one : files )
		if ( one.sidecar && !os::file_exists ( sidecars_source ( one.path ) ) )
			orphans.push ( one );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( const asset_found& one : files ) {

			if ( one.sidecar || ( database_index ( before, one.path ) >= 0 ) != ( pass == 0 ) )
				continue;

			asset_record made;

			database_settle ( one.path, kinds_of ( one.path ), base, orphans, report, made );
			made.size = one.size;
			made.modified = one.modified;
			base.records.push ( made );
			report.found++;

		}

	}

	for ( const asset_found& one : orphans ) {

		if ( os::file_remove ( one.path ) == os::file_error::NONE )
			report.dropped++;

	}

	base.version++;

	return true;

}

const content::asset_record* content::database_find ( const asset_database& base, const asset_id& id ) {

	for ( const asset_record& one : base.records )
		if ( ids_same ( one.id, id ) )
			return &one;

	return nullptr;

}

const content::asset_record* content::database_at ( const asset_database& base, const stock::text& path ) {

	int32_t at = database_index ( base, path );

	return at >= 0 ? &base.records [ at ] : nullptr;

}

int32_t content::database_index ( const asset_database& base, const stock::text& path ) {

	stock::text whole = stock::path_normalize ( path );

	for ( int32_t i = 0; i < base.records.count ( ); i++ )
		if ( base.records [ i ].path == whole )
			return i;

	return -1;

}