#include "code/build/diagnostics/diagnostics.h"
#include "stock/strings/writer/writer.h"

int32_t code::diagnostics_read ( const char* letters, int32_t size, problems& into ) {

	int32_t found = 0;
	int32_t start = 0;

	for ( int32_t at = 0; at <= size; at++ ) {

		if ( at < size && letters [ at ] != '\n' )
			continue;

		int32_t end = at;

		if ( end > start && letters [ end - 1 ] == '\r' )
			end--;

		if ( end > start && diagnostics_line ( letters + start, end - start, into ) )
			found++;

		start = at + 1;

	}

	return found;

}

bool code::diagnostics_line ( const char* line, int32_t size, problems& into ) {

	stock::text whole ( line, size );

	if ( whole.starts ( ">>> " ) ) {

		into.add ( problem_level::NOTE, "", 0, 0, whole.get ( ) + 4 );

		return true;

	}

	const char* marks [ 4 ] = { ": fatal error: ", ": error: ", ": warning: ", ": note: " };
	const problem_level levels [ 4 ] = { problem_level::ERROR, problem_level::ERROR, problem_level::WARNING, problem_level::NOTE };
	int32_t best = -1;
	int32_t which = -1;

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t place = whole.find ( marks [ i ] );

		if ( place >= 0 && ( best < 0 || place < best ) ) {

			best = place;
			which = i;

		}

	}

	if ( best < 0 )
		return false;

	int32_t file_end = best;
	int32_t line_number = 0;
	int32_t column = 0;
	int32_t numbers [ 2 ] = { };
	int32_t count = 0;

	while ( count < 2 ) {

		int32_t colon = file_end - 1;

		while ( colon >= 0 && line [ colon ] != ':' )
			colon--;

		int32_t value = 0;

		if ( colon < 0 || !diagnostics_number ( line + colon + 1, file_end - colon - 1, value ) )
			break;

		numbers [ count++ ] = value;
		file_end = colon;

	}

	if ( count == 2 ) {

		line_number = numbers [ 1 ];
		column = numbers [ 0 ];

	} else if ( count == 1 ) {

		line_number = numbers [ 0 ];

	}

	stock::text file ( line, file_end );
	const char* message = line + best + stock::length ( marks [ which ] );

	into.add ( levels [ which ], file.get ( ), line_number, column, stock::text ( message, static_cast < int32_t > ( line + size - message ) ).get ( ) );

	return true;

}

bool code::diagnostics_number ( const char* letters, int32_t size, int32_t& out ) {

	if ( size <= 0 || size > 9 )
		return false;

	out = 0;

	for ( int32_t i = 0; i < size; i++ ) {

		if ( letters [ i ] < '0' || letters [ i ] > '9' )
			return false;

		out = out * 10 + ( letters [ i ] - '0' );

	}

	return true;

}