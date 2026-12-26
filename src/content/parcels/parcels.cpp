#include "content/parcels/parcels.h"
#include "content/joining/joining.h"
#include "content/settings/defaults/defaults.h"
#include "content/settings/ruling/ruling.h"
#include "content/settings/known/known.h"
#include "jobs/loops/loops.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::parcels_is ( const stock::text& path ) {

	return stock::equal_folded ( stock::path_extension ( path ).get ( ), &PARCELS_ENDING [ 1 ] );

}

bool content::parcels_gather ( const asset_links& links, const stock::list < stock::text >& picked, stock::list < parcel_item >& out, stock::text& why ) {

	stock::group < stock::text > there;
	stock::list < stock::text > folders;
	stock::list < os::folder_entry > found;

	out.clear ( );

	for ( const stock::text& one : picked ) {

		stock::text path = stock::path_normalize ( stock::path_is_absolute ( one ) ? one : stock::path_join ( links.root, one ) );

		if ( !stock::path_holds ( links.root, path ) || !os::file_exists ( path ) ) {

			why = stock::writer ( ).add ( "there is no " ).add ( one ).add ( " in the game's folder" ).take ( );

			return false;

		}

		if ( os::file_is_folder ( path ) )
			folders.push ( path );
		else
			parcels_add ( links, path, there, out );

	}

	while ( !folders.empty ( ) ) {

		stock::text folder = stock::move ( folders.back ( ) );

		folders.pop ( );

		if ( os::folder_list ( folder, found ) != os::file_error::NONE )
			continue;

		os::folder_sort ( found );

		for ( const os::folder_entry& one : found ) {

			stock::text path = stock::path_join ( folder, one.name );

			if ( one.link || database_skip ( one.name, one.folder ) )
				continue;

			if ( one.folder )
				folders.push ( path );
			else
				parcels_add ( links, path, there, out );

		}

	}

	for ( int32_t next = 0; next < out.count ( ); next++ ) {

		int32_t at = links_find ( links, out [ next ].file );

		if ( at < 0 || links.files [ at ].role == link_role::CODE )
			continue;

		stock::list < int32_t > uses = links.files [ at ].uses;

		if ( links.files [ at ].kind == asset_kind::MODEL )
			parcels_beside ( links, links.files [ at ], uses );

		for ( int32_t used : uses )
			if ( links.files [ used ].role != link_role::CODE )
				parcels_add ( links, links.files [ used ].path, there, out );

	}

	if ( out.empty ( ) )
		why = stock::text ( "there are no files to export" );

	return !out.empty ( );

}

bool content::parcels_add ( const asset_links& links, const stock::text& file, stock::group < stock::text >& there, stock::list < parcel_item >& out ) {

	parcel_item made;

	if ( sidecars_is ( file ) || parcels_is ( file ) || ruling_is ( file ) || !stock::path_relative_to ( file, links.root, made.path ) || !parcels_fits ( made.path ) || !there.add ( billet_key ( made.path ) ) )
		return false;

	made.file = file;
	made.kind = kinds_of ( file );
	out.push ( stock::move ( made ) );

	return true;

}

void content::parcels_beside ( const asset_links& links, const link_file& model, stock::list < int32_t >& out ) {

	const char* endings [ ] = { ".body", ".motions", ".turned", ".ragdoll", ".machine", ".rig", ".rove", ".stances" };
	stock::text stem = stock::path_join ( stock::path_parent ( model.path ), stock::path_stem ( model.path ) );

	for ( const char* ending : endings ) {

		int32_t found = links_find ( links, stock::writer ( ).add ( stem ).add ( ending ).take ( ) );

		if ( found >= 0 )
			out.push ( found );

	}

}

stock::text content::parcels_side ( const stock::text& root, const parcel_item& item ) {

	sidecar side;
	stock::text why;
	stock::list < settled_setting > settled;

	if ( !sidecars_load ( item.file, side, why ) )
		ids_make ( side.id );

	side.kind = item.kind;
	defaults_settle ( root, item.file, item.kind, settled );

	for ( const settled_setting& one : settled )
		if ( !one.from.empty ( ) && !( one.from == item.file ) )
			sidecars_set ( side, one.rule->name, one.value.get ( ) );

	return sidecars_text ( side );

}

bool content::parcels_write ( const stock::text& root, const stock::list < parcel_item >& items, const stock::text& to, billet_report& report, stock::text& why ) {

	stock::list < billet_source > sources;
	stock::text held;

	if ( os::folder_temp_make ( "lathe-parcel", held ) != os::file_error::NONE ) {

		why = stock::text ( "cannot make a temporary folder" );

		return false;

	}

	bool fine = os::folder_ready ( stock::path_parent ( to ) );

	if ( !fine )
		why = stock::writer ( ).add ( "cannot make the folder " ).add ( stock::path_parent ( to ) ).take ( );

	for ( int32_t i = 0; fine && i < items.count ( ); i++ ) {

		billet_source& made = sources.emplace ( );

		made.path = items [ i ].path;
		made.file = items [ i ].file;
		made.whole = true;

		if ( items [ i ].kind == asset_kind::NONE )
			continue;

		stock::text words = parcels_side ( root, items [ i ] );
		billet_source& side = sources.emplace ( );

		side.path = sidecars_path ( items [ i ].path );
		side.file = stock::path_join ( held, stock::writer ( ).number ( i ).take ( ) );
		fine = os::file_save ( side.file, words.get ( ), words.size ( ) ) == os::file_error::NONE;

		if ( !fine )
			why = stock::writer ( ).add ( "cannot write " ).add ( side.file ).take ( );

	}

	fine = fine && billet_write ( to, sources, nullptr, report, why );
	os::folder_remove_tree ( held );

	return fine;

}

stock::text content::parcels_name ( const stock::text& folder, const stock::text& picked ) {

	stock::text stem = os::file_is_folder ( picked ) ? stock::path_name ( picked ) : stock::path_stem ( picked );

	for ( int32_t n = 1; n < PARCELS_NAMES_MOST; n++ ) {

		stock::writer named;

		named.add ( stem );

		if ( n > 1 )
			named.letter ( ' ' ).number ( n );

		stock::text path = stock::path_join ( folder, named.add ( PARCELS_ENDING ).take ( ) );

		if ( !os::file_exists ( path ) )
			return path;

	}

	return stock::path_join ( folder, stock::writer ( ).add ( stem ).add ( PARCELS_ENDING ).take ( ) );

}

bool content::parcels_fits ( const stock::text& path ) {

	const char* taken [ ] = { "con", "prn", "aux", "nul", "com", "lpt" };

	if ( !billet_path_fits ( path ) || path.size ( ) > PARCELS_PATH_MOST )
		return false;

	for ( int32_t from = 0; from <= path.size ( ); ) {

		int32_t slash = path.find ( "/", from );
		int32_t end = slash < 0 ? path.size ( ) : slash;
		stock::text part = path.part ( from, end - from );
		int32_t dot = part.find ( "." );
		stock::text stem = dot < 0 ? part : part.part ( 0, dot );

		if ( part.empty ( ) || part [ 0 ] == '.' || part.ends ( "." ) || part.ends ( " " ) )
			return false;

		for ( int32_t i = 0; i < part.size ( ); i++ ) {

			char letter = part [ i ];

			if ( static_cast < uint8_t > ( letter ) < 0x20 || letter == 0x7f || letter == '<' || letter == '>' || letter == '"' || letter == '|' || letter == '?' || letter == '*' )
				return false;

		}

		for ( int32_t i = 0; i < 6; i++ ) {

			bool numbered = i >= 4 && stem.size ( ) == 4 && stem [ 3 ] >= '0' && stem [ 3 ] <= '9';

			if ( stock::equal_folded ( numbered ? stem.part ( 0, 3 ).get ( ) : i < 4 ? stem.get ( ) : "", taken [ i ] ) )
				return false;

		}

		from = end + 1;

	}

	return true;

}

bool content::parcels_runs ( const stock::text& path ) {

	const char* endings [ ] = { "c", "cc", "cpp", "cxx", "h", "hh", "hpp", "hxx", "inl", "inc", "ipp", "asm", "s", "lib", "a", "dll", "so", "dylib", "exe", "com", "scr", "bat", "cmd", "ps1", "sh", "vbs", "js", "py" };
	stock::text ending = stock::path_extension ( path );

	for ( const char* one : endings )
		if ( stock::equal_folded ( ending.get ( ), one ) )
			return true;

	return links_role ( path ) == link_role::CODE;

}

bool content::parcels_plan ( const billet& from, const import_site& site, stock::list < parcel_step >& out, stock::text& why ) {

	stock::group < stock::text > there;

	out.clear ( );

	for ( int32_t i = 0; i < from.list.entries.count ( ); i++ ) {

		const billet_entry& entry = from.list.entries [ i ];

		if ( !parcels_fits ( entry.path ) || !there.add ( billet_key ( entry.path ) ) ) {

			why = stock::writer ( ).add ( "it holds a file with a name that cannot be used: " ).add ( entry.path ).take ( );
			out.clear ( );

			return false;

		}

		if ( entry.gone || sidecars_is ( entry.path ) || ruling_is ( entry.path ) )
			continue;

		parcel_step& made = out.emplace ( );

		made.entry = i;
		made.to = stock::path_join ( site.root, entry.path );
		made.kind = kinds_of ( entry.path );

		if ( !site.code && parcels_runs ( entry.path ) )
			made.state = parcel_state::CODE;

	}

	if ( out.empty ( ) )
		why = stock::text ( "it holds no files" );

	return !out.empty ( );

}

void content::parcels_settle ( const billet& from, const import_site& site, parcel_step& one ) {

	const billet_entry& entry = from.list.entries [ one.entry ];
	const billet_entry* side = one.kind == asset_kind::NONE ? nullptr : billet_find ( from, sidecars_path ( entry.path ) );
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > mine;
	stock::text why;

	if ( one.state == parcel_state::CODE )
		return;

	bool sided = side && side->size <= SIDECARS_BYTES_MOST && billet_load ( from, *side, bytes ) && sidecars_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), one.side, why );

	if ( !sided )
		one.side = sidecar ( );

	bool known = sided && site.base && database_find ( *site.base, one.side.id );
	bool there = os::file_exists ( one.to );
	int64_t size = 0;
	bool same = there && !os::file_is_folder ( one.to ) && os::file_size ( one.to, size ) == os::file_error::NONE && size == entry.size && billet_load ( from, entry, bytes ) && os::file_load ( one.to, mine ) == os::file_error::NONE && mine.count ( ) == bytes.count ( ) && stock::bytes_equal ( mine.data ( ), bytes.data ( ), bytes.count ( ) );

	if ( same )
		one.state = parcel_state::SAME;
	else if ( there )
		one.state = !os::file_is_folder ( one.to ) && ( size == entry.size || ( billet_load ( from, entry, bytes ) && os::file_load ( one.to, mine ) == os::file_error::NONE ) ) ? joining_judge ( site, one.to, mine, bytes, one.joined ) : parcel_state::DIFFERENT;

	if ( one.kind == asset_kind::NONE || same )
		return;

	sidecar now;

	if ( there && sidecars_load ( one.to, now, why ) ) {

		one.side.id = now.id;
		parcels_sided ( site, one.to, now, one.side );

	}
	else if ( ids_empty ( one.side.id ) || known ) {

		ids_make ( one.side.id );

	}

	one.side.kind = one.kind;

}

void content::parcels_bring ( const stock::text& path, const import_site& site, stock::list < import_result >& out, import_progress* seen ) {

	billet from;
	stock::list < parcel_step > steps;
	stock::text why;
	jobs::pool on;
	int32_t first = out.count ( );
	bool clash = false;

	if ( !billet_open ( path, nullptr, from, why ) || !parcels_plan ( from, site, steps, why ) ) {

		import_result& made = out.emplace ( );

		made.from = path;
		made.why = stock::writer ( ).add ( stock::path_name ( path ) ).add ( ": " ).add ( why ).take ( );

		return;

	}

	if ( seen )
		seen->total.add ( steps.count ( ) );

	on.start ( steps.count ( ) > IMPORTING_GRAIN ? 0 : 1 );
	jobs::parallel_for ( on, steps.count ( ), 1, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ )
			parcels_settle ( from, site, steps [ static_cast < int32_t > ( i ) ] );

	} );

	for ( const parcel_step& one : steps ) {

		import_result& made = out.emplace ( );

		made.from = path;
		made.to = one.to;
		made.kind = one.kind;
		made.id = one.side.id;
		made.packed = true;

		parcels_judge ( site, made, one.state, one.joined );
		clash = clash || made.left == import_left::CLASH;

	}

	jobs::parallel_for ( on, steps.count ( ), 1, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ ) {

			import_result& one = out [ first + static_cast < int32_t > ( i ) ];

			if ( one.left == import_left::NONE && clash )
				one.left = import_left::WAITING;
			else if ( one.left == import_left::NONE )
				parcels_put ( from, site, steps [ static_cast < int32_t > ( i ) ], one );
			else if ( !clash && ( one.left == import_left::SAME || one.left == import_left::KEPT ) )
				parcels_remember ( from, site, steps [ static_cast < int32_t > ( i ) ] );

			if ( seen )
				seen->done.add ( 1 );

		}

	} );
	on.stop ( );

}

void content::parcels_sided ( const import_site& site, const stock::text& path, const sidecar& now, sidecar& side ) {

	stock::list < uint8_t > held;
	stock::text place = joining_place ( site.root, path );
	sidecar base;
	stock::text joined;
	stock::text why;

	if ( place.empty ( ) || os::file_load ( sidecars_path ( place ), held ) != os::file_error::NONE || !sidecars_parse ( reinterpret_cast < const char* > ( held.data ( ) ), held.count ( ), base, why ) )
		return;

	base.id = now.id;
	joining_texts ( sidecars_text ( base ), sidecars_text ( now ), sidecars_text ( side ), site.clash == import_clash::TAKE, joined );

	if ( sidecars_parse ( joined.get ( ), joined.size ( ), base, why ) )
		side = base;

}

void content::parcels_judge ( const import_site& site, import_result& one, parcel_state state, const joined_outcome& joined ) {

	one.joined = state == parcel_state::JOINED;
	one.kept = joined.joined ? joined.kept : 0;

	if ( state == parcel_state::OWN )
		one.left = import_left::KEPT;
	else if ( state == parcel_state::SAME )
		one.left = import_left::SAME;
	else if ( state == parcel_state::CODE )
		one.left = import_left::CODE;
	else if ( state == parcel_state::DIFFERENT && site.clash == import_clash::KEEP )
		one.left = import_left::KEPT;
	else if ( state == parcel_state::DIFFERENT && site.clash == import_clash::STOP )
		one.left = import_left::CLASH;

}

void content::parcels_put ( const billet& from, const import_site& site, const parcel_step& one, import_result& out ) {

	const billet_entry& entry = from.list.entries [ one.entry ];
	stock::list < uint8_t > bytes;

	if ( !billet_load ( from, entry, bytes ) )
		out.why = stock::writer ( ).add ( entry.path ).add ( " is damaged in the parcel" ).take ( );
	else if ( ( one.state == parcel_state::DIFFERENT || one.state == parcel_state::JOINED ) && !parcels_set_aside ( site.root, one.to ) )
		out.why = stock::writer ( ).add ( "cannot keep a copy of " ).add ( one.to ).take ( );
	else if ( !os::folder_ready ( stock::path_parent ( one.to ) ) || os::file_replace ( one.to, one.joined.joined ? one.joined.bytes.data ( ) : bytes.data ( ), one.joined.joined ? one.joined.bytes.count ( ) : bytes.count ( ), false ) != os::file_error::NONE )
		out.why = stock::writer ( ).add ( "cannot write " ).add ( one.to ).take ( );
	else
		out.fine = one.kind == asset_kind::NONE || sidecars_save ( one.to, one.side, out.why, false );

	if ( out.fine )
		parcels_remember ( from, site, one );

}

void content::parcels_remember ( const billet& from, const import_site& site, const parcel_step& one ) {

	const billet_entry& entry = from.list.entries [ one.entry ];
	const billet_entry* side = one.kind == asset_kind::NONE ? nullptr : billet_find ( from, sidecars_path ( entry.path ) );
	stock::text place = joining_place ( site.root, one.to );
	stock::list < uint8_t > bytes;

	if ( !place.empty ( ) && billet_load ( from, entry, bytes ) )
		joining_keep ( site, one.to, bytes );

	if ( !place.empty ( ) && side && side->size <= SIDECARS_BYTES_MOST && billet_load ( from, *side, bytes ) )
		os::file_replace ( sidecars_path ( place ), bytes.data ( ), bytes.count ( ), false );

}

bool content::parcels_set_aside ( const stock::text& root, const stock::text& path ) {

	stock::text relative;

	if ( !stock::path_within ( path, root, relative ) )
		return false;

	stock::text to = stock::path_join ( stock::path_join ( root, PARCELS_REPLACED ), relative );

	return os::folder_ready ( stock::path_parent ( to ) ) && os::file_copy ( path, to, true ) == os::file_error::NONE;

}