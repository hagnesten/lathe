#include "content/guests/census/census.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

uint64_t content::hash_of ( const guest_id& id ) {

	return stock::hash_of ( id.high ^ stock::hash_of ( id.low ) );

}

bool content::census_is ( const stock::text& folder ) {

	return os::file_is_folder ( stock::path_join ( folder, CENSUS_ASSETS ) ) && os::file_exists ( stock::path_join ( folder, CENSUS_VERSION ) );

}

bool content::census_take ( const stock::text& folder, guest_census& out, stock::text& why ) {

	const char* head = "m_EditorVersion: ";
	stock::list < uint8_t > held;

	out.root = stock::path_normalize ( folder );
	out.name = stock::path_name ( out.root );

	if ( os::file_load ( stock::path_join ( out.root, CENSUS_VERSION ), held ) == os::file_error::NONE ) {

		stock::text whole ( reinterpret_cast < const char* > ( held.data ( ) ), held.count ( ) );
		int32_t from = whole.find ( head );
		int32_t end = from < 0 ? -1 : from + stock::length ( head );

		while ( end >= 0 && end < whole.size ( ) && whole [ end ] > ' ' )
			end++;

		if ( from >= 0 )
			out.version = whole.part ( from + stock::length ( head ), end - from - stock::length ( head ) );

	}

	census_walk ( out, stock::path_join ( out.root, CENSUS_ASSETS ), stock::text ( ), 0 );

	if ( out.files.count ( ) < CENSUS_FILES_MOST )
		return true;

	why = stock::writer ( ).add ( out.name ).add ( " has more than " ).number ( CENSUS_FILES_MOST ).add ( " files" ).take ( );

	return false;

}

void content::census_walk ( guest_census& out, const stock::text& folder, const stock::text& relative, int32_t depth ) {

	stock::list < os::folder_entry > entries;

	if ( depth > CENSUS_DEEPEST || os::folder_list ( folder, entries ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& one : entries ) {

		stock::text path = stock::path_join ( folder, one.name );
		stock::text inner = relative.empty ( ) ? one.name : stock::path_join ( relative, one.name );

		if ( one.name.starts ( "." ) || one.name.ends ( "~" ) || one.name.ends ( CENSUS_MARK ) || out.files.count ( ) >= CENSUS_FILES_MOST )
			continue;

		if ( one.folder ) {

			census_walk ( out, path, inner, depth + 1 );
			continue;

		}

		guest_file& made = out.files.emplace ( );

		made.path = path;
		made.relative = inner;
		made.kind = census_kind ( one.name, made.asset );

		if ( census_mark ( path, made.id ) && !out.known.has ( made.id ) )
			out.known.set ( made.id, out.files.count ( ) - 1 );

	}

}

content::guest_kind content::census_kind ( const stock::text& name, asset_kind& asset ) {

	stock::text ending = stock::path_extension ( name );
	const char* endings [ 10 ] = { "unity", "prefab", "mat", "physicMaterial", "physicsMaterial2D", "cs", "controller", "overrideController", "anim", "mask" };
	const guest_kind kinds [ 10 ] = { guest_kind::SCENE, guest_kind::PREFAB, guest_kind::MATERIAL, guest_kind::SURFACE, guest_kind::SURFACE, guest_kind::SCRIPT, guest_kind::MACHINE, guest_kind::MACHINE, guest_kind::CLIP, guest_kind::MASK };

	for ( int32_t i = 0; i < 10; i++ )
		if ( stock::equal_folded ( ending.get ( ), endings [ i ] ) )
			return kinds [ i ];

	asset = kinds_of ( name );

	return asset == asset_kind::NONE || asset == asset_kind::DATA ? guest_kind::OTHER : guest_kind::ASSET;

}

bool content::census_id ( const char* letters, int32_t size, guest_id& out ) {

	guest_id made;

	if ( size < 32 || stock::scan_hex ( letters, 16, made.high ).used != 16 || stock::scan_hex ( letters + 16, 16, made.low ).used != 16 )
		return false;

	out = made;

	return true;

}

bool content::census_mark ( const stock::text& path, guest_id& out ) {

	os::file from;
	char head [ 512 ];
	int64_t got = 0;

	if ( from.open ( stock::writer ( ).add ( path ).add ( CENSUS_MARK ).take ( ), os::file_mode::READ, os::file_share::ALL ) != os::file_error::NONE || from.read_at ( 0, head, sizeof ( head ), got ) != os::file_error::NONE )
		return false;

	stock::text whole ( head, static_cast < int32_t > ( got ) );
	int32_t at = whole.find ( "guid: " );

	return at >= 0 && census_id ( whole.get ( ) + at + 6, whole.size ( ) - at - 6, out );

}

const content::guest_file* content::census_find ( const guest_census& in, const guest_id& id ) {

	const int32_t* found = in.known.find ( id );

	return found ? &in.files [ *found ] : nullptr;

}