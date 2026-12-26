#include "stock/formats/csv/csv.h"
#include "stock/essentials/basics/basics.h"

bool stock::csv_read ( const char* letters, int32_t size, csv_table& out, const csv_options& options ) {

	csv_reader reader;

	out.letters.clear ( );
	out.starts.clear ( );
	out.sizes.clear ( );
	out.rows.clear ( );
	out.columns_most = 0;
	out.ragged = false;
	out.problem = text ( );
	out.line = 0;
	reader.letters = letters;
	reader.size = letters && size > 0 ? size : 0;
	reader.options = options;
	reader.into = &out;

	if ( options.separator == '"' || options.separator == '\r' || options.separator == '\n' || options.separator == 0 )
		return csv_fail ( reader, "the separator cannot be a quote, a line end or zero" );

	if ( reader.size >= 3 && static_cast < uint8_t > ( letters [ 0 ] ) == 0xEF && static_cast < uint8_t > ( letters [ 1 ] ) == 0xBB && static_cast < uint8_t > ( letters [ 2 ] ) == 0xBF )
		reader.at = 3;

	while ( reader.at < reader.size ) {

		int32_t first = out.starts.count ( );

		out.rows.push ( first );

		while ( true ) {

			if ( !csv_field_read ( reader ) )
				return false;

			if ( reader.at < reader.size && reader.letters [ reader.at ] == options.separator ) {

				reader.at++;

				continue;

			}

			break;

		}

		int32_t fields = out.starts.count ( ) - first;

		if ( out.rows.count ( ) > 1 && fields != out.columns_most )
			out.ragged = true;

		out.columns_most = max ( out.columns_most, fields );

		if ( !csv_line_end ( reader ) )
			return false;

	}

	return true;

}

bool stock::csv_told ( const char* letters, int32_t size, char& separator, int32_t& used ) {

	const char* head = "sep=";

	if ( size < 5 )
		return false;

	for ( int32_t i = 0; i < 4; i++ )
		if ( lower ( letters [ i ] ) != head [ i ] )
			return false;

	int32_t end = size > 5 && letters [ 5 ] == '\r' ? 6 : 5;

	if ( ( letters [ 4 ] != ',' && letters [ 4 ] != ';' && letters [ 4 ] != '\t' && letters [ 4 ] != '|' ) || ( end < size && letters [ end ] != '\n' ) )
		return false;

	separator = letters [ 4 ];
	used = min ( size, end + 1 );

	return true;

}

char stock::csv_separator ( const char* letters, int32_t size ) {

	const char* ways = ",;\t|";
	int32_t counts [ 4 ] = { 0, 0, 0, 0 };
	int32_t best = 0;
	bool quoted = false;

	for ( int32_t i = 0; i < size && ( quoted || letters [ i ] != '\n' ); i++ ) {

		quoted = quoted != ( letters [ i ] == '"' );

		for ( int32_t w = 0; w < 4 && !quoted; w++ )
			counts [ w ] += letters [ i ] == ways [ w ] ? 1 : 0;

	}

	for ( int32_t w = 1; w < 4; w++ )
		if ( counts [ w ] > counts [ best ] )
			best = w;

	return ways [ best ];

}

bool stock::csv_fail ( csv_reader& reader, const char* why ) {

	csv_table& into = *reader.into;

	into.problem = text ( why );
	into.line = reader.line;
	into.letters.clear ( );
	into.starts.clear ( );
	into.sizes.clear ( );
	into.rows.clear ( );
	into.columns_most = 0;

	return false;

}

bool stock::csv_field_read ( csv_reader& reader ) {

	list < char >& letters = reader.into->letters;
	int32_t start = letters.count ( );
	char separator = reader.options.separator;

	if ( reader.at < reader.size && reader.letters [ reader.at ] == '"' ) {

		reader.at++;

		while ( true ) {

			if ( reader.at >= reader.size )
				return csv_fail ( reader, "a quoted field is never closed" );

			char letter = reader.letters [ reader.at ];

			if ( letter == '"' ) {

				if ( reader.at + 1 < reader.size && reader.letters [ reader.at + 1 ] == '"' ) {

					letters.push ( '"' );
					reader.at += 2;

					continue;

				}

				reader.at++;

				break;

			}

			if ( letter == '\n' )
				reader.line++;

			letters.push ( letter );
			reader.at++;

		}

		if ( reader.at < reader.size ) {

			char after = reader.letters [ reader.at ];

			if ( after != separator && after != '\r' && after != '\n' )
				return csv_fail ( reader, "a quoted field goes on after its closing quote" );

		}

	} else {

		while ( reader.at < reader.size ) {

			char letter = reader.letters [ reader.at ];

			if ( letter == separator || letter == '\r' || letter == '\n' )
				break;

			if ( letter == '"' && reader.options.strict_quotes )
				return csv_fail ( reader, "a quote inside a field that does not start with one" );

			letters.push ( letter );
			reader.at++;

		}

	}

	reader.into->starts.push ( start );
	reader.into->sizes.push ( letters.count ( ) - start );
	letters.push ( '\0' );

	return true;

}

bool stock::csv_line_end ( csv_reader& reader ) {

	if ( reader.at >= reader.size )
		return true;

	if ( reader.letters [ reader.at ] == '\r' )
		reader.at++;

	if ( reader.at < reader.size && reader.letters [ reader.at ] == '\n' )
		reader.at++;

	reader.line++;

	return true;

}

int32_t stock::csv_rows ( const csv_table& table ) {

	return table.rows.count ( );

}

int32_t stock::csv_fields ( const csv_table& table, int32_t row ) {

	if ( row < 0 || row >= table.rows.count ( ) )
		return 0;

	int32_t end = row + 1 < table.rows.count ( ) ? table.rows [ row + 1 ] : table.starts.count ( );

	return end - table.rows [ row ];

}

const char* stock::csv_field ( const csv_table& table, int32_t row, int32_t column ) {

	if ( column < 0 || column >= csv_fields ( table, row ) )
		return nullptr;

	return table.letters.data ( ) + table.starts [ table.rows [ row ] + column ];

}

int32_t stock::csv_field_size ( const csv_table& table, int32_t row, int32_t column ) {

	if ( column < 0 || column >= csv_fields ( table, row ) )
		return 0;

	return table.sizes [ table.rows [ row ] + column ];

}

int32_t stock::csv_column ( const csv_table& table, const char* name ) {

	int32_t count = csv_fields ( table, 0 );

	for ( int32_t i = 0; i < count && name; i++ )
		if ( equal ( csv_field ( table, 0, i ), name ) )
			return i;

	return -1;

}

void stock::csv_write_field ( writer& out, const char* value, int32_t size, char separator, bool first ) {

	if ( !first )
		out.letter ( separator );

	if ( !value )
		return;

	if ( size < 0 )
		size = length ( value );

	bool quoted = false;

	for ( int32_t i = 0; i < size && !quoted; i++ )
		quoted = value [ i ] == separator || value [ i ] == '"' || value [ i ] == '\r' || value [ i ] == '\n';

	if ( !quoted ) {

		out.add ( value, size );

		return;

	}

	out.letter ( '"' );

	for ( int32_t i = 0; i < size; i++ ) {

		if ( value [ i ] == '"' )
			out.letter ( '"' );

		out.letter ( value [ i ] );

	}

	out.letter ( '"' );

}

void stock::csv_end_row ( writer& out ) {

	out.add ( "\r\n" );

}