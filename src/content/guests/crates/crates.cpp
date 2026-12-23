#include "content/guests/crates/crates.h"
#include "content/guests/bringing/bringing.h"
#include "content/parcels/parcels.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/containers/table/table.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::crates_is ( const stock::text& path ) {

	return stock::equal_folded ( stock::path_extension ( path ).get ( ), CRATES_ENDING );

}

bool content::crates_number ( const uint8_t* from, int32_t digits, int64_t& out ) {

	int32_t at = 0;
	bool any = false;

	out = 0;

	while ( at < digits && from [ at ] == ' ' )
		at++;

	for ( ; at < digits && from [ at ] >= '0' && from [ at ] <= '7'; at++ ) {

		out = out * 8 + from [ at ] - '0';
		any = true;

	}

	return any && ( at == digits || from [ at ] == 0 || from [ at ] == ' ' );

}

bool content::crates_sound ( const uint8_t* block ) {

	int64_t said = 0;
	int64_t sum = 0;

	for ( int32_t i = 0; i < CRATES_BLOCK; i++ )
		sum += i >= 148 && i < 156 ? ' ' : block [ i ];

	return crates_number ( block + 148, 8, said ) && said == sum;

}

stock::text content::crates_name ( const uint8_t* block ) {

	const char* letters = reinterpret_cast < const char* > ( block );
	int32_t size = 0;

	while ( size < 100 && letters [ size ] )
		size++;

	stock::text whole ( letters, size );

	return whole.starts ( "./" ) ? whole.part ( 2, whole.size ( ) - 2 ) : whole;

}

stock::text content::crates_place ( const uint8_t* bytes, int32_t size ) {

	int32_t end = 0;

	while ( end < size && end < CRATES_PLACE_MOST && bytes [ end ] >= ' ' )
		end++;

	stock::text place ( reinterpret_cast < const char* > ( bytes ), end );

	return place.starts ( "Packages/" ) ? stock::path_join ( CENSUS_ASSETS, place ) : place;

}

bool content::crates_read ( const uint8_t* bytes, int32_t size, stock::list < crate_item >& out, stock::text& why ) {

	stock::table < stock::text, int32_t > known;
	int32_t at = 0;

	out.clear ( );

	while ( at <= size - CRATES_BLOCK && bytes [ at ] ) {

		const uint8_t* block = bytes + at;
		int64_t length = 0;

		if ( !crates_sound ( block ) || !crates_number ( block + 124, 12, length ) ) {

			why = stock::text ( "it is damaged" );

			return false;

		}

		at += CRATES_BLOCK;

		if ( length > size - at ) {

			why = stock::text ( "it ends too early" );

			return false;

		}

		stock::text name = crates_name ( block );
		stock::text key = name.part ( 0, stock::min ( name.size ( ), CRATES_KEY ) );
		const uint8_t* held = bytes + at;
		int32_t whole = static_cast < int32_t > ( length );
		bool file = ( block [ 156 ] == '0' || block [ 156 ] == 0 ) && name.size ( ) > CRATES_KEY && name [ CRATES_KEY ] == '/';

		at = static_cast < int32_t > ( stock::min < int64_t > ( size, at + ( length + CRATES_BLOCK - 1 ) / CRATES_BLOCK * CRATES_BLOCK ) );

		if ( !file )
			continue;

		const int32_t* found = known.find ( key );
		int32_t which = found ? *found : out.count ( );

		if ( !found ) {

			out.emplace ( ).key = key;
			known.set ( key, which );

		}

		if ( name.ends ( "/asset" ) ) {

			out [ which ].bytes = held;
			out [ which ].size = whole;

		} else if ( name.ends ( "/asset.meta" ) ) {

			out [ which ].mark = held;
			out [ which ].mark_size = whole;

		} else if ( name.ends ( "/pathname" ) ) {

			out [ which ].place = crates_place ( held, whole );

		}

	}

	if ( !out.empty ( ) )
		return true;

	why = stock::text ( "it holds no files of a Unity package" );

	return false;

}

bool content::crates_open ( const stock::text& path, stock::list < uint8_t >& out, stock::text& why ) {

	stock::list < uint8_t > packed;
	os::file_facts facts;

	if ( os::file_look ( path, facts ) != os::file_error::NONE ) {

		why = stock::text ( "it cannot be read" );

		return false;

	}

	stock::inflate_error opened = stock::inflate_error::TOO_LARGE;

	if ( facts.size <= CRATES_BYTES_MOST ) {

		if ( os::file_load ( path, packed ) != os::file_error::NONE ) {

			why = stock::text ( "it cannot be read" );

			return false;

		}

		opened = stock::inflate_gzip ( packed.data ( ), packed.count ( ), out, CRATES_BYTES_MOST );

	}

	if ( opened == stock::inflate_error::NONE )
		return true;

	why = stock::text ( opened == stock::inflate_error::TOO_LARGE ? "it holds more than 1 GB; open it in Unity and import the project's folder" : opened == stock::inflate_error::TRUNCATED ? "it ends too early" : "it is damaged" );

	return false;

}

bool content::crates_unpack ( const stock::list < crate_item >& items, const stock::text& folder, stock::text& why ) {

	bool any = false;

	for ( const crate_item& one : items ) {

		if ( !one.bytes || one.place.empty ( ) || !one.place.starts ( CENSUS_ASSETS "/" ) )
			continue;

		if ( !parcels_fits ( one.place ) ) {

			why = stock::writer ( ).add ( "it holds a file with a name that cannot be used: " ).add ( one.place ).take ( );

			return false;

		}

		stock::text to = stock::path_join ( folder, one.place );

		if ( !os::folder_ready ( stock::path_parent ( to ) ) || os::file_save ( to, one.bytes, one.size ) != os::file_error::NONE || ( one.mark && os::file_save ( stock::writer ( ).add ( to ).add ( CENSUS_MARK ).take ( ), one.mark, one.mark_size ) != os::file_error::NONE ) ) {

			why = stock::text ( "there is no room to unpack it in the system's folder for temporary files" );

			return false;

		}

		any = true;

	}

	if ( !any )
		why = stock::text ( "it holds no files of a Unity package" );

	return any;

}

void content::crates_bring ( const stock::text& path, const stock::text& into, const import_site& site, stock::list < import_result >& out, import_progress* seen ) {

	stock::list < uint8_t > bytes;
	stock::list < crate_item > items;
	stock::text held;
	stock::text why;
	int32_t first = out.count ( );

	if ( os::folder_temp_make ( "lathe-unity", held ) != os::file_error::NONE ) {

		held = stock::text ( );
		why = stock::text ( "there is no folder for temporary files" );

	}

	stock::text project = stock::path_join ( held, stock::path_stem ( path ) );

	if ( why.empty ( ) && crates_open ( path, bytes, why ) && crates_read ( bytes.data ( ), bytes.count ( ), items, why ) && crates_unpack ( items, project, why ) )
		bringing_project ( project, into, site, out, seen );
	else
		out.emplace ( ).why = stock::writer ( ).add ( stock::path_name ( path ) ).add ( " cannot be imported: " ).add ( why ).take ( );

	for ( int32_t i = first; i < out.count ( ); i++ )
		out [ i ].from = path;

	if ( !held.empty ( ) )
		os::folder_remove_tree ( held );

}