#include "stock/formats/ini/ini.h"
#include "stock/numbers/parsing/parsing.h"

bool stock::ini_read ( const char* letters, int32_t size, ini_document& out ) {

	out.sections.clear ( );
	out.entries.clear ( );
	out.problem = text ( );
	out.line = 0;
	out.sections.push ( text ( ) );

	int32_t total = letters && size > 0 ? size : 0;
	int32_t at = 0;
	int32_t line = 0;
	int32_t section = 0;

	if ( total >= 3 && static_cast < uint8_t > ( letters [ 0 ] ) == 0xEF && static_cast < uint8_t > ( letters [ 1 ] ) == 0xBB && static_cast < uint8_t > ( letters [ 2 ] ) == 0xBF )
		at = 3;

	auto blank = [ ] ( char letter ) {

		return letter == ' ' || letter == '\t';

	};

	while ( at < total ) {

		int32_t end = at;

		while ( end < total && letters [ end ] != '\n' )
			end++;

		int32_t next = end < total ? end + 1 : end;
		int32_t last = end;

		line++;

		if ( last > at && letters [ last - 1 ] == '\r' )
			last--;

		while ( at < last && blank ( letters [ at ] ) )
			at++;

		while ( last > at && blank ( letters [ last - 1 ] ) )
			last--;

		if ( at == last || letters [ at ] == ';' || letters [ at ] == '#' ) {

			at = next;

			continue;

		}

		for ( int32_t i = at; i < last; i++ )
			if ( letters [ i ] == '\0' )
				return ini_fail ( out, line, "a line holds a zero byte" );

		if ( letters [ at ] == '[' ) {

			int32_t close = at + 1;

			while ( close < last && letters [ close ] != ']' )
				close++;

			if ( close >= last )
				return ini_fail ( out, line, "a section name is never closed" );

			for ( int32_t i = close + 1; i < last; i++ ) {

				if ( letters [ i ] == ';' || letters [ i ] == '#' )
					break;

				if ( !blank ( letters [ i ] ) )
					return ini_fail ( out, line, "something follows a section name" );

			}

			int32_t from = at + 1;
			int32_t to = close;

			while ( from < to && blank ( letters [ from ] ) )
				from++;

			while ( to > from && blank ( letters [ to - 1 ] ) )
				to--;

			text name ( letters + from, to - from );

			section = -1;

			for ( int32_t i = 0; i < out.sections.count ( ); i++ )
				if ( out.sections [ i ] == name )
					section = i;

			if ( section < 0 ) {

				out.sections.push ( name );
				section = out.sections.count ( ) - 1;

			}

			at = next;

			continue;

		}

		int32_t equals = at;

		while ( equals < last && letters [ equals ] != '=' )
			equals++;

		if ( equals >= last )
			return ini_fail ( out, line, "a line is neither a section, a comment nor a key = value" );

		int32_t key_end = equals;

		while ( key_end > at && blank ( letters [ key_end - 1 ] ) )
			key_end--;

		if ( key_end == at )
			return ini_fail ( out, line, "a key is empty" );

		int32_t value_start = equals + 1;

		while ( value_start < last && blank ( letters [ value_start ] ) )
			value_start++;

		ini_entry entry;

		entry.section = section;
		entry.key = text ( letters + at, key_end - at );
		entry.line = line;

		if ( !ini_value ( letters + value_start, last - value_start, entry.value ) )
			return ini_fail ( out, line, "a quoted value is never closed or is followed by more than a comment" );

		out.entries.push ( entry );
		at = next;

	}

	return true;

}

bool stock::ini_fail ( ini_document& out, int32_t line, const char* why ) {

	out.problem = text ( why );
	out.line = line;
	out.sections.clear ( );
	out.entries.clear ( );

	return false;

}

bool stock::ini_value ( const char* letters, int32_t size, text& out ) {

	writer made;

	if ( size > 0 && letters [ 0 ] == '"' ) {

		int32_t at = 1;

		while ( true ) {

			if ( at >= size )
				return false;

			char letter = letters [ at ];

			if ( letter == '"' )
				break;

			if ( letter == '\\' && at + 1 < size ) {

				char kind = letters [ at + 1 ];

				made.letter ( kind == 'n' ? '\n' : kind == 't' ? '\t' : kind == 'r' ? '\r' : kind );
				at += 2;

				continue;

			}

			made.letter ( letter );
			at++;

		}

		for ( int32_t i = at + 1; i < size; i++ ) {

			if ( letters [ i ] == ';' || letters [ i ] == '#' )
				break;

			if ( letters [ i ] != ' ' && letters [ i ] != '\t' )
				return false;

		}

		out = text ( made.get ( ), made.size ( ) );

		return true;

	}

	int32_t end = size;

	for ( int32_t i = 1; i < size; i++ ) {

		if ( ( letters [ i ] == ';' || letters [ i ] == '#' ) && ( letters [ i - 1 ] == ' ' || letters [ i - 1 ] == '\t' ) ) {

			end = i;

			break;

		}

	}

	if ( size > 0 && ( letters [ 0 ] == ';' || letters [ 0 ] == '#' ) )
		end = 0;

	while ( end > 0 && ( letters [ end - 1 ] == ' ' || letters [ end - 1 ] == '\t' ) )
		end--;

	out = text ( letters, end );

	return true;

}

int32_t stock::ini_section ( const ini_document& document, const char* name ) {

	for ( int32_t i = 0; i < document.sections.count ( ); i++ )
		if ( document.sections [ i ] == ( name ? name : "" ) )
			return i;

	return -1;

}

const char* stock::ini_find ( const ini_document& document, const char* section, const char* key ) {

	int32_t wanted = ini_section ( document, section );
	const char* found = nullptr;

	if ( wanted < 0 || !key )
		return nullptr;

	for ( const ini_entry& entry : document.entries )
		if ( entry.section == wanted && entry.key == key )
			found = entry.value.get ( );

	return found;

}

bool stock::ini_number ( const ini_document& document, const char* section, const char* key, double& out ) {

	const char* found = ini_find ( document, section, key );

	if ( !found )
		return false;

	double value = 0.0;
	int32_t size = length ( found );
	scanned read = scan_real ( found, size, value );

	if ( !read.fine || read.used != size || size == 0 )
		return false;

	out = value;

	return true;

}

bool stock::ini_truth ( const ini_document& document, const char* section, const char* key, bool& out ) {

	const char* found = ini_find ( document, section, key );

	if ( !found )
		return false;

	text value ( found );
	const char* yes [ 4 ] = { "true", "yes", "on", "1" };
	const char* no [ 4 ] = { "false", "no", "off", "0" };

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( value == yes [ i ] ) {

			out = true;

			return true;

		}

		if ( value == no [ i ] ) {

			out = false;

			return true;

		}

	}

	return false;

}

void stock::ini_write_section ( writer& out, const char* name ) {

	out.letter ( '[' ).add ( name ? name : "" ).add ( "]\n" );

}

void stock::ini_write_entry ( writer& out, const char* key, const char* value ) {

	const char* given = value ? value : "";
	int32_t size = length ( given );
	bool quoted = size > 0 && ( given [ 0 ] == ' ' || given [ 0 ] == '\t' || given [ size - 1 ] == ' ' || given [ size - 1 ] == '\t' || given [ 0 ] == '"' );

	for ( int32_t i = 0; i < size && !quoted; i++ )
		quoted = given [ i ] == ';' || given [ i ] == '#' || given [ i ] == '\n' || given [ i ] == '\r' || given [ i ] == '\\';

	out.add ( key ? key : "" ).add ( " = " );

	if ( !quoted ) {

		out.add ( given ).letter ( '\n' );

		return;

	}

	out.letter ( '"' );

	for ( int32_t i = 0; i < size; i++ ) {

		char letter = given [ i ];

		if ( letter == '"' || letter == '\\' )
			out.letter ( '\\' ).letter ( letter );
		else if ( letter == '\n' )
			out.add ( "\\n" );
		else if ( letter == '\r' )
			out.add ( "\\r" );
		else if ( letter == '\t' )
			out.add ( "\\t" );
		else
			out.letter ( letter );

	}

	out.add ( "\"\n" );

}