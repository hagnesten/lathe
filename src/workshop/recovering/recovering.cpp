#include "workshop/recovering/recovering.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text workshop::recovering_folder ( const stock::text& root ) {

	return root.empty ( ) ? stock::text ( ) : stock::path_join ( root, RECOVERING_FOLDER );

}

stock::text workshop::recovering_name ( const stock::text& folder, const stock::text& path ) {

	stock::text normal = stock::path_normalize ( path );
	uint64_t hash = stock::hash_bytes ( normal.get ( ), normal.size ( ) );

	return stock::path_join ( folder, stock::writer ( ).add ( stock::path_name ( normal ) ).letter ( '.' ).hex ( hash, 16 ).add ( RECOVERING_ENDING ).take ( ) );

}

bool workshop::recovering_home ( const stock::text& home ) {

	if ( !os::file_is_folder ( home ) && os::folder_create ( home ) != os::file_error::NONE )
		return false;

	stock::text ignore = stock::path_join ( home, ".gitignore" );

	return os::file_exists ( ignore ) || os::file_replace ( ignore, RECOVERING_IGNORE, stock::length ( RECOVERING_IGNORE ) ) == os::file_error::NONE;

}

bool workshop::recovering_keep ( const stock::text& folder, const text_document& doc ) {

	if ( folder.empty ( ) || doc.path.empty ( ) )
		return false;

	if ( !recovering_home ( stock::path_parent ( folder ) ) )
		return false;

	if ( !os::file_is_folder ( folder ) && os::folder_create ( folder ) != os::file_error::NONE )
		return false;

	stock::writer kept;

	kept.add ( RECOVERING_HEADER ).add ( stock::path_normalize ( doc.path ) ).letter ( '\n' ).add ( writing_text ( doc ) );

	return os::file_replace ( recovering_name ( folder, doc.path ), kept.get ( ), kept.size ( ) ) == os::file_error::NONE;

}

bool workshop::recovering_drop ( const stock::text& folder, const stock::text& path ) {

	stock::text name = recovering_name ( folder, path );

	if ( folder.empty ( ) || !os::file_exists ( name ) )
		return false;

	return os::file_remove ( name ) == os::file_error::NONE;

}

void workshop::recovering_find ( const stock::text& folder, stock::list < recovered_file >& out ) {

	stock::list < os::folder_entry > entries;
	stock::text header ( RECOVERING_HEADER );

	out.clear ( );

	if ( folder.empty ( ) || os::folder_list ( folder, entries ) != os::file_error::NONE )
		return;

	os::folder_sort ( entries );

	for ( const os::folder_entry& one : entries ) {

		if ( one.folder || !one.name.ends ( RECOVERING_ENDING ) )
			continue;

		stock::text kept = stock::path_join ( folder, one.name );
		stock::list < uint8_t > bytes;

		if ( os::file_load ( kept, bytes ) != os::file_error::NONE )
			continue;

		stock::text all ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );
		int32_t line = all.find ( "\n", header.size ( ) );

		if ( !all.starts ( header.get ( ) ) || line < 0 ) {

			os::file_remove ( kept );

			continue;

		}

		recovered_file made;
		stock::list < uint8_t > now;

		made.path = all.part ( header.size ( ), line - header.size ( ) );
		made.letters = all.part ( line + 1, all.size ( ) - line - 1 );
		made.kept = kept;

		text_document current;
		stock::text why;
		bool same = writing_load ( current, made.path, why ) && writing_text ( current ) == made.letters;

		if ( same ) {

			os::file_remove ( kept );

			continue;

		}

		out.push ( made );

	}

}

void workshop::recovering_clear ( const stock::text& folder ) {

	stock::list < os::folder_entry > entries;

	if ( folder.empty ( ) || os::folder_list ( folder, entries ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& one : entries )
		if ( !one.folder && one.name.ends ( RECOVERING_ENDING ) )
			os::file_remove ( stock::path_join ( folder, one.name ) );

}