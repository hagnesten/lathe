#include "content/cooking/cache/cache.h"
#include "content/importing/importing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

content::cache_key content::cache_key_of ( const uint8_t* bytes, int64_t size, asset_kind kind, const stock::text& words ) {

	stock::text whole = stock::writer ( ).number ( CACHE_COOKS ).letter ( ' ' ).add ( kinds_name ( kind ) ).letter ( ' ' ).add ( words ).take ( );
	uint64_t first = stock::hash_bytes ( whole.get ( ), whole.size ( ) );
	uint64_t second = stock::hash_bytes ( whole.get ( ), whole.size ( ), 1 );

	return cache_key { stock::hash_bytes ( bytes, size, first ), stock::hash_bytes ( bytes, size, second ) };

}

stock::text content::cache_path ( const stock::text& folder, const cache_key& key ) {

	stock::text name = stock::writer ( ).hex ( key.high, 16 ).hex ( key.low, 16 ).add ( CACHE_ENDING ).take ( );

	return stock::path_join ( stock::path_join ( folder, name.part ( 0, 2 ) ), name );

}

bool content::cache_load ( const stock::text& folder, const cache_key& key, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > held;

	if ( os::file_load ( cache_path ( folder, key ), held ) != os::file_error::NONE || held.count ( ) < CACHE_HEAD )
		return false;

	int32_t size = held.count ( ) - CACHE_HEAD;

	if ( stock::hash_bytes ( held.data ( ) + CACHE_HEAD, size ) != stock::read_le64 ( held.data ( ) ) )
		return false;

	out.clear ( );
	out.add ( held.data ( ) + CACHE_HEAD, size );

	return true;

}

void content::cache_ignore ( const stock::text& folder ) {

	stock::text ignore = stock::path_join ( stock::path_parent ( folder ), ".gitignore" );

	if ( !os::file_exists ( ignore ) )
		os::file_replace ( ignore, CACHE_IGNORE, stock::length ( CACHE_IGNORE ), false );

}

bool content::cache_save ( const stock::text& folder, const cache_key& key, const stock::list < uint8_t >& bytes ) {

	stock::text path = cache_path ( folder, key );
	stock::list < uint8_t > held;

	if ( !importing_folders ( stock::path_parent ( path ) ) )
		return false;

	held.resize ( CACHE_HEAD );
	stock::write_le64 ( held.data ( ), stock::hash_bytes ( bytes.data ( ), bytes.count ( ) ) );
	held.add ( bytes.data ( ), bytes.count ( ) );

	return os::file_replace ( path, held.data ( ), held.count ( ), false ) == os::file_error::NONE;

}

int32_t content::cache_trim ( const stock::text& folder, int64_t most ) {

	stock::list < os::folder_entry > groups;
	stock::list < cache_file > files;
	int64_t total = 0;
	int32_t removed = 0;

	if ( os::folder_list ( folder, groups ) != os::file_error::NONE )
		return 0;

	for ( const os::folder_entry& group : groups ) {

		stock::list < os::folder_entry > entries;
		stock::text place = stock::path_join ( folder, group.name );

		if ( !group.folder || os::folder_list ( place, entries ) != os::file_error::NONE )
			continue;

		for ( const os::folder_entry& one : entries ) {

			if ( one.folder || !one.name.ends ( CACHE_ENDING ) )
				continue;

			files.push ( cache_file { stock::path_join ( place, one.name ), one.size, one.modified } );
			total += one.size;

		}

	}

	stock::sort_stable ( files, [ ] ( const cache_file& a, const cache_file& b ) {

		return a.modified < b.modified;

	} );

	for ( int32_t i = 0; i < files.count ( ) && total > most; i++ ) {

		if ( os::file_remove ( files [ i ].path ) != os::file_error::NONE )
			continue;

		total -= files [ i ].size;
		removed++;

	}

	return removed;

}