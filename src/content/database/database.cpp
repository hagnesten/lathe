#include "content/database/database.h"
#include "jobs/loops/loops.h"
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
			out.push ( stock::move ( made ) );

		}

	}

	return true;

}

void content::database_gather ( const asset_database& before, const stock::list < asset_found >& files, stock::list < asset_settling >& out, stock::list < stock::text >& orphans ) {

	stock::table < stock::text, int32_t > sides;
	stock::group < stock::text > sources;

	for ( int32_t i = 0; i < files.count ( ); i++ ) {

		if ( files [ i ].sidecar )
			sides.set ( files [ i ].path, i );
		else
			sources.add ( files [ i ].path );

	}

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( const asset_found& one : files ) {

			if ( one.sidecar )
				continue;

			const asset_record* old = database_at ( before, one.path );

			if ( ( old != nullptr ) != ( pass == 0 ) )
				continue;

			const int32_t* side = sides.find ( sidecars_path ( one.path ) );
			asset_settling made;

			made.record.path = one.path;
			made.record.kind = kinds_of ( one.path );
			made.record.size = one.size;
			made.record.modified = one.modified;

			if ( side ) {

				made.there = true;
				made.record.side_size = files [ *side ].size;
				made.record.side_modified = files [ *side ].modified;
				made.known = old && old->side_size == made.record.side_size && old->side_modified == made.record.side_modified;

			}

			if ( made.known ) {

				made.record.id = old->id;
				made.record.notes = old->notes;

			}

			out.push ( stock::move ( made ) );

		}

	}

	for ( const asset_found& one : files ) {

		stock::text source = sidecars_source ( one.path );

		if ( one.sidecar && !sources.has ( source ) && !os::file_exists ( source ) )
			orphans.push ( one.path );

	}

}

void content::database_read ( asset_settling& one ) {

	if ( one.there && !one.known )
		one.fine = sidecars_load ( one.record.path, one.side, one.why );

}

bool content::database_apart ( const stock::text& beside ) {

	sidecar side;
	stock::text why;

	return sidecars_load ( sidecars_source ( beside ), side, why ) && !side.apart.empty ( );

}

void content::database_settle ( asset_settling& one, asset_database& base, stock::table < stock::text, stock::list < stock::text > >& orphans, asset_scan& report ) {

	if ( one.known && !base.ids.has ( one.record.id ) )
		return;

	if ( one.known )
		one.fine = sidecars_load ( one.record.path, one.side, one.why );

	if ( one.there )
		report.read++;

	if ( !one.fine ) {

		stock::text name = stock::path_name ( one.record.path );
		stock::list < stock::text >* left = one.there ? nullptr : orphans.find ( name );
		sidecar old;
		stock::text why;

		one.write = true;

		if ( left && !left->empty ( ) && sidecars_load ( sidecars_source ( ( *left ) [ 0 ] ), old, why ) && !base.ids.has ( old.id ) && ( old.apart.empty ( ) || old.apart_size == one.record.size ) ) {

			one.side = stock::move ( old );
			os::file_remove ( ( *left ) [ 0 ] );
			left->remove ( 0 );
			report.adopted++;

		} else {

			one.side = sidecar ( );
			ids_make ( one.side.id );

			if ( one.there )
				report.renewed++;
			else
				report.made++;

		}

		if ( one.there )
			report.problems.push ( stock::text ( stock::writer ( ).add ( sidecars_path ( one.record.path ) ).add ( ": " ).add ( one.why ).add ( "; it gets a new id" ).get ( ) ) );

	}

	if ( base.ids.has ( one.side.id ) ) {

		ids_make ( one.side.id );
		one.write = true;
		report.renewed++;

	}

	if ( one.side.kind != one.record.kind ) {

		one.side.kind = one.record.kind;
		one.write = true;

	}

	one.record.id = one.side.id;
	one.record.notes = one.side.notes;

}

void content::database_write ( asset_settling& one ) {

	os::file_facts facts;

	if ( !one.write )
		return;

	one.fine = one.there ? sidecars_save ( one.record.path, one.side, one.why, false ) : sidecars_start ( one.record.path, one.side, one.why );

	if ( one.fine )
		os::file_look ( sidecars_path ( one.record.path ), facts );

	one.record.side_size = facts.size;
	one.record.side_modified = facts.modified;

}

bool content::database_scan ( asset_database& base, const stock::text& root, asset_scan& report, stock::text& why ) {

	stock::list < asset_found > files;
	stock::list < asset_settling > settling;
	stock::list < stock::text > left;
	stock::table < stock::text, stock::list < stock::text > > orphans;
	stock::text whole = stock::path_normalize ( root );
	asset_database made;
	jobs::pool on;
	int32_t unread = 0;

	report = asset_scan ( );

	if ( !database_walk ( whole, files ) ) {

		why = stock::writer ( ).add ( "cannot walk " ).add ( whole ).take ( );

		return false;

	}

	database_gather ( base, files, settling, left );

	for ( const stock::text& one : left )
		orphans.at_or_add ( stock::path_name ( sidecars_source ( one ) ) ).push ( one );

	for ( const asset_settling& one : settling )
		if ( !one.known )
			unread++;

	on.start ( unread > DATABASE_GRAIN ? 0 : 1 );
	jobs::parallel_for ( on, settling.count ( ), DATABASE_GRAIN, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ )
			database_read ( settling [ static_cast < int32_t > ( i ) ] );

	} );

	made.root = whole;
	made.version = base.version + 1;

	for ( asset_settling& one : settling ) {

		database_settle ( one, made, orphans, report );
		made.ids.set ( one.record.id, made.ids.count ( ) );

	}

	jobs::parallel_for ( on, settling.count ( ), DATABASE_GRAIN, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ )
			database_write ( settling [ static_cast < int32_t > ( i ) ] );

	} );
	on.stop ( );

	for ( asset_settling& one : settling ) {

		if ( one.write && !one.fine )
			report.problems.push ( one.why );

		if ( !( one.side.id == one.record.id ) && one.write && !made.ids.has ( one.side.id ) ) {

			made.ids.remove ( one.record.id );
			made.ids.set ( one.side.id, made.records.count ( ) );
			one.record.id = one.side.id;

		}

		made.paths.set ( one.record.path, made.records.count ( ) );
		made.records.push ( stock::move ( one.record ) );

	}

	for ( const stock::text& one : left )
		if ( !database_apart ( one ) && os::file_remove ( one ) == os::file_error::NONE )
			report.dropped++;

	report.found = made.records.count ( );
	base = stock::move ( made );

	return true;

}

const content::asset_record* content::database_find ( const asset_database& base, const asset_id& id ) {

	const int32_t* at = base.ids.find ( id );

	return at ? &base.records [ *at ] : nullptr;

}

const content::asset_record* content::database_at ( const asset_database& base, const stock::text& path ) {

	const int32_t* at = base.paths.find ( stock::path_normalize ( path ) );

	return at ? &base.records [ *at ] : nullptr;

}