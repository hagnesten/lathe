#include "workshop/referencing/referencing.h"
#include "workshop/coloring/coloring.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool workshop::referencing_code_file ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( path );
	const char* kinds [ 7 ] = { "cpp", "h", "hpp", "cc", "cxx", "inl", "c" };

	for ( const char* kind : kinds )
		if ( stock::equal_folded ( ending.get ( ), kind ) )
			return true;

	return false;

}

void workshop::referencing_files ( const stock::text& folder, stock::list < stock::text >& out ) {

	stock::list < os::folder_entry > entries;

	out.clear ( );

	if ( folder.empty ( ) || os::folder_walk ( folder, entries ) != os::file_error::NONE )
		return;

	os::folder_sort ( entries );

	for ( const os::folder_entry& one : entries ) {

		if ( out.count ( ) >= REFERENCING_FILES_MOST )
			break;

		if ( !one.folder && referencing_code_file ( one.name ) )
			out.push ( stock::path_join ( folder, one.name ) );

	}

}

bool workshop::referencing_name ( const stock::text& name ) {

	if ( name.empty ( ) || ( name [ 0 ] >= '0' && name [ 0 ] <= '9' ) )
		return false;

	for ( int32_t i = 0; i < name.size ( ); i++ )
		if ( !writing_word_letter ( name [ i ] ) )
			return false;

	return true;

}

int32_t workshop::referencing_find_in ( const stock::text& file, const stock::list < stock::text >& lines, const stock::text& name, stock::list < reference_hit >& out ) {

	code_reading reading;
	int32_t found = 0;

	coloring_read ( lines, nullptr, reading );

	for ( const code_token& token : reading.tokens ) {

		if ( out.count ( ) >= REFERENCING_MOST )
			break;

		if ( token.kind != code_token_kind::WORD || token.excluded || token.to - token.from != name.size ( ) )
			continue;

		const stock::text& line = lines [ token.line ];

		if ( !( line.part ( token.from, name.size ( ) ) == name ) )
			continue;

		reference_hit hit;
		int32_t first = 0;

		while ( first < line.size ( ) && ( line [ first ] == ' ' || line [ first ] == '\t' ) )
			first++;

		hit.file = file;
		hit.line = token.line + 1;
		hit.column = token.from + 1;
		hit.text = line.part ( first, stock::min ( line.size ( ) - first, REFERENCING_TEXT_MOST ) );
		out.push ( hit );
		found++;

	}

	return found;

}

int32_t workshop::referencing_find ( const stock::list < stock::text >& files, const stock::list < text_document >* open, const stock::text& name, stock::list < reference_hit >& out ) {

	int32_t found = 0;

	out.clear ( );

	if ( !referencing_name ( name ) )
		return 0;

	for ( const stock::text& file : files ) {

		const text_document* edited = nullptr;

		for ( int32_t i = 0; open && i < open->count ( ) && !edited; i++ )
			if ( stock::path_normalize ( ( *open ) [ i ].path ) == stock::path_normalize ( file ) )
				edited = &( *open ) [ i ];

		if ( edited ) {

			found += referencing_find_in ( file, edited->lines, name, out );

			continue;

		}

		int64_t size = 0;
		stock::list < uint8_t > bytes;
		stock::list < stock::text > lines;

		if ( os::file_size ( file, size ) != os::file_error::NONE || size > WRITING_SIZE_MOST || os::file_load ( file, bytes ) != os::file_error::NONE )
			continue;

		coloring_split ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), lines );
		found += referencing_find_in ( file, lines, name, out );

	}

	return found;

}

bool workshop::referencing_word_at ( const stock::list < stock::text >& lines, text_spot at, stock::text& out ) {

	if ( at.line < 0 || at.line >= lines.count ( ) )
		return false;

	const stock::text& line = lines [ at.line ];
	int32_t from = stock::min ( at.column, line.size ( ) );
	int32_t to = from;

	while ( from > 0 && writing_word_letter ( line [ from - 1 ] ) )
		from--;

	while ( to < line.size ( ) && writing_word_letter ( line [ to ] ) )
		to++;

	out = line.part ( from, to - from );

	return referencing_name ( out );

}