#include "content/importing/importing.h"
#include "content/guests/bringing/bringing.h"
#include "content/guests/crates/crates.h"
#include "content/origins/origins.h"
#include "content/parcels/parcels.h"
#include "content/sheens/sheens.h"
#include "content/sidecars/sidecars.h"
#include "jobs/loops/loops.h"
#include "maps/loading/loading.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

int32_t content::importing_files ( const stock::list < stock::text >& files, const stock::text& folder, stock::list < import_result >& out, import_progress* seen, const import_site* site ) {

	stock::text into = stock::path_normalize ( folder );
	import_plan plan = { out };
	stock::list < stock::text > parcels;
	stock::list < stock::text > guests;
	stock::list < stock::text > crates;
	stock::list < stock::text > sheens;
	jobs::pool on;
	int32_t fine = 0;

	out.clear ( );

	for ( const stock::text& one : files ) {

		if ( out.count ( ) >= IMPORTING_FILES_MOST )
			break;

		if ( site && parcels_is ( one ) && !os::file_is_folder ( one ) && os::file_exists ( one ) )
			parcels.push ( stock::path_normalize ( one ) );
		else if ( site && census_is ( one ) )
			guests.push ( stock::path_normalize ( one ) );
		else if ( site && crates_is ( one ) && !os::file_is_folder ( one ) && os::file_exists ( one ) )
			crates.push ( stock::path_normalize ( one ) );
		else if ( site && sheens_is ( one ) )
			sheens.push ( stock::path_normalize ( one ) );
		else
			importing_one ( plan, stock::path_normalize ( one ), into, 0 );

	}

	if ( site )
		importing_rules ( plan, stock::path_normalize ( site->root ) );

	if ( seen )
		seen->total.store ( out.count ( ) );

	on.start ( out.count ( ) > IMPORTING_GRAIN ? 0 : 1 );
	jobs::parallel_for ( on, out.count ( ), IMPORTING_GRAIN, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ ) {

			if ( out [ static_cast < int32_t > ( i ) ].waiting )
				importing_copy ( out [ static_cast < int32_t > ( i ) ] );

			if ( seen )
				seen->done.add ( 1 );

		}

	} );
	on.stop ( );

	for ( int32_t i = 0, copied = out.count ( ); site && i < copied; i++ )
		if ( out [ i ].fine && !out [ i ].folder && sheens_is ( out [ i ].from ) )
			sheens_bring ( stock::text ( out [ i ].from ), stock::path_parent ( out [ i ].to ), *site, out, seen );

	for ( const stock::text& one : sheens )
		sheens_bring ( one, into, *site, out, seen );

	for ( const stock::text& one : parcels )
		parcels_bring ( one, *site, out, seen );

	for ( const stock::text& one : guests )
		bringing_project ( one, into, *site, out, seen );

	for ( const stock::text& one : crates )
		crates_bring ( one, into, *site, out, seen );

	if ( site )
		origins_keep ( site->root, into, out );

	for ( const import_result& one : out )
		if ( one.fine && !one.folder )
			fine++;

	return fine;

}

void content::importing_one ( import_plan& plan, const stock::text& from, const stock::text& folder, int32_t depth ) {

	import_result made;

	made.from = from;

	if ( from.empty ( ) || !os::file_exists ( from ) ) {

		made.why = stock::writer ( ).add ( from ).add ( " does not exist" ).take ( );
		plan.out.push ( made );

		return;

	}

	if ( ( sidecars_is ( from ) && os::file_exists ( sidecars_source ( from ) ) ) || ( depth == 0 && plan.brought.has ( importing_folded ( from ) ) ) )
		return;

	if ( !os::file_is_folder ( folder ) ) {

		made.why = stock::writer ( ).add ( folder ).add ( " is not a folder" ).take ( );
		plan.out.push ( made );

		return;

	}

	if ( !os::file_is_folder ( from ) ) {

		made.waiting = true;
		made.to = stock::path_normalize ( stock::path_parent ( from ) ) == folder ? from : importing_free_name ( plan, folder, stock::path_name ( from ) );
		plan.out.push ( made );

		if ( ( kinds_of ( from ) == asset_kind::MAP || kinds_of ( from ) == asset_kind::MODEL ) && depth == 0 && !( made.to == from ) && !made.to.empty ( ) )
			importing_beside ( plan, from, made.to );

		return;

	}

	if ( folder.starts ( from.get ( ) ) && ( folder.size ( ) == from.size ( ) || folder [ from.size ( ) ] == '/' ) ) {

		made.why = stock::writer ( ).add ( from ).add ( " holds the folder it would go into" ).take ( );
		plan.out.push ( made );

		return;

	}

	if ( depth >= IMPORTING_DEEPEST ) {

		made.why = stock::writer ( ).add ( from ).add ( " is nested too deep" ).take ( );
		plan.out.push ( made );

		return;

	}

	stock::list < os::folder_entry > found;

	made.to = importing_free_name ( plan, folder, stock::path_name ( from ) );
	made.folder = true;

	if ( os::folder_create ( made.to ) != os::file_error::NONE || os::folder_list ( from, found ) != os::file_error::NONE ) {

		made.why = stock::writer ( ).add ( "cannot make " ).add ( made.to ).take ( );
		plan.out.push ( made );

		return;

	}

	made.fine = true;
	plan.out.push ( made );
	os::folder_sort ( found );

	for ( const os::folder_entry& one : found ) {

		if ( one.name.empty ( ) || one.name [ 0 ] == '.' || one.link || plan.out.count ( ) >= IMPORTING_FILES_MOST )
			continue;

		importing_one ( plan, stock::path_join ( from, one.name ), made.to, depth + 1 );

	}

}

void content::importing_sides ( const stock::text& from, stock::list < stock::text >& out ) {

	if ( kinds_of ( from ) == asset_kind::MODEL )
		models::loading_side_files ( from, out );
	else
		maps::loading_side_files ( from, out );

}

void content::importing_beside ( import_plan& plan, const stock::text& from, const stock::text& to ) {

	stock::list < stock::text > beside;

	importing_sides ( from, beside );

	for ( const stock::text& one : beside ) {

		if ( one.find ( ".." ) >= 0 || one.find ( ":" ) >= 0 || one.starts ( "/" ) || plan.out.count ( ) >= IMPORTING_FILES_MOST )
			continue;

		import_result made;

		made.from = stock::path_join ( stock::path_parent ( from ), one );
		made.to = stock::path_join ( stock::path_parent ( to ), one );
		made.waiting = true;

		if ( !os::file_exists ( made.from ) || !plan.brought.add ( importing_folded ( stock::path_normalize ( made.from ) ) ) || !importing_folders ( stock::path_parent ( made.to ) ) )
			continue;

		if ( importing_claim ( plan, made.to ) ) {

			plan.out.push ( made );

			continue;

		}

		if ( plan.taken.has ( importing_folded ( made.to ) ) || importing_same ( made.from, made.to ) )
			continue;

		made.waiting = false;
		made.why = stock::writer ( ).add ( made.to ).add ( " is there already and is not the same file; " ).add ( stock::path_name ( to ) ).add ( " uses the one that is there" ).take ( );
		plan.out.push ( made );

	}

}

bool content::importing_same ( const stock::text& one, const stock::text& two ) {

	stock::list < uint8_t > first;
	stock::list < uint8_t > second;

	return os::file_load ( one, first ) == os::file_error::NONE && os::file_load ( two, second ) == os::file_error::NONE && first.count ( ) == second.count ( ) && stock::bytes_equal ( first.data ( ), second.data ( ), first.count ( ) );

}

void content::importing_copy ( import_result& one ) {

	sidecar side;
	stock::text why;

	one.kind = kinds_of ( one.from );

	if ( one.to.empty ( ) ) {

		one.why = stock::writer ( ).add ( "no free name for " ).add ( stock::path_name ( one.from ) ).take ( );

		return;

	}

	bool here = one.to == one.from;

	if ( !here && os::file_copy ( one.from, one.to, false ) != os::file_error::NONE ) {

		one.why = stock::writer ( ).add ( "cannot copy " ).add ( one.from ).add ( " to " ).add ( one.to ).take ( );

		return;

	}

	if ( one.kind != asset_kind::NONE ) {

		bool named = sidecars_load ( one.from, side, why );

		if ( !named )
			ids_make ( side.id );

		side.kind = one.kind;
		one.id = side.id;

		if ( !( named && here ) && !sidecars_save ( one.to, side, one.why, false ) )
			return;

	}

	one.fine = true;

}

bool content::importing_claim ( import_plan& plan, const stock::text& path ) {

	return !os::file_exists ( path ) && !os::file_exists ( sidecars_path ( path ) ) && plan.taken.add ( importing_folded ( path ) );

}

stock::text content::importing_folded ( const stock::text& path ) {

	stock::writer folded;

	for ( int32_t i = 0; i < path.size ( ); i++ )
		folded.letter ( stock::lower ( path [ i ] ) );

	return folded.take ( );

}

void content::importing_rules ( import_plan& plan, const stock::text& root ) {

	stock::list < import_rule > rules;
	stock::text gathered;
	stock::text why;
	asset_links links;
	bool fine = true;
	bool linked = false;

	for ( import_result& one : plan.out ) {

		stock::text folder = stock::path_parent ( one.to );

		if ( !one.waiting || one.to.empty ( ) || one.to == one.from || !stock::path_holds ( root, folder ) )
			continue;

		if ( !( folder == gathered ) ) {

			gathered = folder;
			fine = ruling_gather ( root, folder, rules, why );

		}

		if ( !fine ) {

			one.waiting = false;
			one.why = why;

			continue;

		}

		if ( !linked && ruling_moves ( rules ) ) {

			importing_mentions ( plan, links );
			linked = true;

		}

		int32_t found = links_find ( links, one.from );

		importing_ruled ( plan, one, rules, found >= 0 && !links.files [ found ].users.empty ( ), found >= 0 && !links.files [ found ].uses.empty ( ) );

	}

}

void content::importing_ruled ( import_plan& plan, import_result& one, const stock::list < import_rule >& rules, bool named, bool names ) {

	stock::text folder = stock::path_parent ( one.to );
	stock::text name = stock::path_name ( one.from );
	ruled_file ruled;

	ruling_judge ( rules, name, ruled );
	one.labels = ruled.labels;

	if ( named )
		return;

	if ( ruled.skipped ) {

		one.waiting = false;
		one.left = import_left::RULED;

		return;

	}

	if ( names )
		ruled.folder = stock::text ( );

	if ( ruled.name == name && ruled.folder.empty ( ) )
		return;

	plan.taken.remove ( importing_folded ( one.to ) );

	if ( !ruled.folder.empty ( ) )
		folder = stock::path_join ( folder, ruled.folder );

	if ( importing_folders ( folder ) ) {

		one.to = importing_free_name ( plan, folder, ruled.name );

		return;

	}

	one.waiting = false;
	one.why = stock::writer ( ).add ( "cannot make " ).add ( folder ).take ( );

}

void content::importing_mentions ( const import_plan& plan, asset_links& out ) {

	for ( const import_result& one : plan.out ) {

		link_file made;

		made.role = one.waiting ? links_role ( one.from ) : link_role::NONE;

		if ( made.role == link_role::NONE || links_find ( out, one.from ) >= 0 )
			continue;

		made.path = one.from;
		made.kind = kinds_of ( one.from );
		os::file_size ( one.from, made.size );

		if ( links_names ( made ) )
			links_read ( made );

		out.places.set ( links_key ( made.path ), out.files.count ( ) );
		out.files.push ( stock::move ( made ) );

	}

	links_join ( out );

}

bool content::importing_folders ( const stock::text& folder ) {

	if ( folder.empty ( ) || os::file_is_folder ( folder ) )
		return true;

	stock::text parent = stock::path_parent ( folder );

	if ( parent == folder || !importing_folders ( parent ) )
		return false;

	return os::folder_create ( folder ) == os::file_error::NONE || os::file_is_folder ( folder );

}

stock::text content::importing_free_name ( import_plan& plan, const stock::text& folder, const stock::text& name ) {

	stock::text first = stock::path_join ( folder, name );

	if ( importing_claim ( plan, first ) )
		return first;

	stock::text stem = stock::path_stem ( name );
	stock::text ending = stock::path_extension ( name );

	for ( int32_t n = 2; n < IMPORTING_NAMES_MOST; n++ ) {

		stock::writer named;

		named.add ( stem ).letter ( ' ' ).number ( n );

		if ( !ending.empty ( ) )
			named.letter ( '.' ).add ( ending );

		stock::text path = stock::path_join ( folder, stock::text ( named.get ( ) ) );

		if ( importing_claim ( plan, path ) )
			return path;

	}

	return stock::text ( );

}