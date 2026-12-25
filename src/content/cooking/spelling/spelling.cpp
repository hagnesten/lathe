#include "content/cooking/spelling/spelling.h"
#include "gui/languages/customs/writing/writing.h"
#include "os/files/files/files.h"
#include "stock/characters/lettering/lettering.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/strings/paths/paths.h"

bool content::spelling_shown ( uint32_t code ) {

	if ( code <= 0x20 || ( code >= 0x7F && code <= 0xA0 ) || code == 0xAD || code == 0xFEFF )
		return false;

	bool space = ( code >= 0x2000 && code <= 0x200F ) || ( code >= 0x2028 && code <= 0x202F ) || ( code >= 0x205F && code <= 0x206F ) || code == 0x3000;
	bool variant = ( code >= 0xFE00 && code <= 0xFE0F ) || ( code >= 0xE0000 && code <= 0xE0FFF );

	return !space && !variant;

}

void content::spelling_add ( const stock::text& words, stock::list < uint32_t >& out ) {

	stock::list < uint32_t > codes;

	stock::lettering_read ( words, codes );
	out.add ( codes.data ( ), codes.count ( ) );

}

void content::spelling_customs ( const stock::text& code, stock::list < uint32_t >& out ) {

	const gui::custom_row& row = gui::customs_of ( code.get ( ) );
	const char* signs [ ] = { row.point, row.group, row.minus, row.share_before, row.share_after, row.day, row.day_long, row.time, row.morning, row.evening };

	for ( const char* one : signs )
		spelling_add ( stock::text ( one ), out );

	for ( const char* month : row.months )
		spelling_add ( stock::text ( month ), out );

	for ( uint32_t i = 0; i < SPELLING_DIGITS; i++ )
		out.push ( row.zero + i );

}

void content::spelling_table ( const gui::language_table& table, stock::list < uint32_t >& out ) {

	spelling_add ( table.name, out );
	spelling_customs ( table.code, out );

	for ( const gui::language_string& one : table.strings ) {

		for ( const stock::text& form : one.forms ) {

			spelling_add ( form, out );
			spelling_add ( stock::text_upper_in ( form, table.code.get ( ) ), out );
			spelling_add ( stock::text_lower_in ( form, table.code.get ( ) ), out );

		}

	}

	spelling_settle ( out );

}

void content::spelling_settle ( stock::list < uint32_t >& codes ) {

	int32_t kept = 0;

	stock::sort_stable ( codes, [ ] ( uint32_t one, uint32_t other ) { return one < other; } );

	for ( int32_t i = 0; i < codes.count ( ); i++ )
		if ( codes [ i ] >= 0x20 && ( kept == 0 || codes [ kept - 1 ] != codes [ i ] ) )
			codes [ kept++ ] = codes [ i ];

	codes.cut ( kept );

}

uint64_t content::spelling_stamp ( const stock::list < os::folder_entry >& files ) {

	uint64_t mixed = 1;

	for ( const os::folder_entry& one : files ) {

		if ( one.folder || !one.name.ends ( SPELLING_ENDING ) )
			continue;

		mixed = stock::hash_bytes ( one.name.get ( ), one.name.size ( ), mixed );
		mixed = stock::hash_fold ( mixed ^ static_cast < uint64_t > ( one.modified ), HASH_FIRST ^ static_cast < uint64_t > ( one.size ) );

	}

	return mixed;

}

void content::spelling_folder ( const stock::text& folder, const stock::list < os::folder_entry >& files, stock::text& out ) {

	stock::list < uint32_t > codes;

	for ( const os::folder_entry& one : files ) {

		stock::list < uint8_t > bytes;
		gui::language_table table;
		stock::text why;

		if ( one.folder || !one.name.ends ( SPELLING_ENDING ) || os::file_load ( stock::path_join ( folder, one.name ), bytes ) != os::file_error::NONE )
			continue;

		if ( gui::strings_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), table, why ) )
			spelling_table ( table, codes );

	}

	out = stock::lettering_write ( codes );

}

void content::spelling_look ( const stock::text& folder, spelled_letters& known ) {

	stock::list < os::folder_entry > files;

	if ( os::folder_list ( folder, files ) != os::file_error::NONE )
		files.clear ( );

	uint64_t stamp = spelling_stamp ( files );

	if ( known.folder == folder && known.stamp == stamp )
		return;

	known.folder = folder;
	known.stamp = stamp;
	spelling_folder ( folder, files, known.letters );

}