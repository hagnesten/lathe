#include "models/fbx/ascii/ascii.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool models::fbx_ascii_read ( const char* letters, int64_t size, fbx_document& out, stock::text& why ) {

	fbx_ascii_run run;

	fbx_document_start ( out );
	run.letters = letters;
	run.size = size;
	run.out = &out;

	if ( size >= 3 && static_cast < uint8_t > ( letters [ 0 ] ) == 0xEF && static_cast < uint8_t > ( letters [ 1 ] ) == 0xBB && static_cast < uint8_t > ( letters [ 2 ] ) == 0xBF )
		run.at = 3;

	if ( !fbx_ascii_list ( run, 0, 0, false, why ) )
		return false;

	out.version = fbx_version_of ( out );

	if ( out.version == 0 ) {

		why = stock::text ( "the file is not FBX: it names no FBX version" );

		return false;

	}

	if ( out.version < FBX_VERSION_LEAST || out.version > FBX_VERSION_MOST ) {

		why = stock::writer ( ).add ( "the file is FBX version " ).number ( out.version ).add ( "; Lathe reads versions " ).number ( FBX_VERSION_LEAST ).add ( " to " ).number ( FBX_VERSION_MOST ).take ( );

		return false;

	}

	return true;

}

bool models::fbx_ascii_fail ( const fbx_ascii_run& run, const char* what, stock::text& why ) {

	why = stock::writer ( ).add ( "line " ).number ( run.line ).add ( ": " ).add ( what ).take ( );

	return false;

}

void models::fbx_ascii_space ( fbx_ascii_run& run, bool lines ) {

	while ( run.at < run.size ) {

		char letter = run.letters [ run.at ];

		if ( letter == ' ' || letter == '\t' || letter == '\r' ) {

			run.at++;

		} else if ( letter == ';' ) {

			while ( run.at < run.size && run.letters [ run.at ] != '\n' )
				run.at++;

		} else if ( letter == '\n' && lines ) {

			run.at++;
			run.line++;

		} else {

			return;

		}

	}

}

bool models::fbx_ascii_ends ( char letter ) {

	return letter == ' ' || letter == '\t' || letter == '\r' || letter == '\n' || letter == ',' || letter == '{' || letter == '}' || letter == ';' || letter == ':' || letter == '"';

}

bool models::fbx_ascii_number_next ( const fbx_ascii_run& run ) {

	int64_t at = run.at;

	while ( at < run.size && ( run.letters [ at ] == ' ' || run.letters [ at ] == '\t' || run.letters [ at ] == '\r' || run.letters [ at ] == '\n' ) )
		at++;

	return at < run.size && ( stock::scan_digit ( run.letters [ at ] ) || run.letters [ at ] == '-' );

}

bool models::fbx_ascii_list ( fbx_ascii_run& run, int32_t parent, int32_t depth, bool braced, stock::text& why ) {

	while ( true ) {

		fbx_ascii_space ( run, true );

		if ( run.at >= run.size )
			return braced ? fbx_ascii_fail ( run, "a { is never closed", why ) : true;

		if ( run.letters [ run.at ] == '}' ) {

			if ( !braced )
				return fbx_ascii_fail ( run, "a } closes nothing", why );

			run.at++;

			return true;

		}

		if ( !fbx_ascii_element ( run, parent, depth, why ) )
			return false;

	}

}

bool models::fbx_ascii_element ( fbx_ascii_run& run, int32_t parent, int32_t depth, stock::text& why ) {

	int64_t start = run.at;

	while ( run.at < run.size && !fbx_ascii_ends ( run.letters [ run.at ] ) )
		run.at++;

	int64_t size = run.at - start;

	if ( size == 0 || size > 255 )
		return fbx_ascii_fail ( run, size == 0 ? "a name is missing" : "a name is longer than 255 letters", why );

	fbx_ascii_space ( run, false );

	if ( run.at >= run.size || run.letters [ run.at ] != ':' )
		return fbx_ascii_fail ( run, "a name is not followed by a colon", why );

	run.at++;

	int32_t element = -1;
	int64_t marked = -1;

	if ( !fbx_element_add ( *run.out, parent, run.letters + start, static_cast < int32_t > ( size ), element ) )
		return fbx_ascii_fail ( run, "the file has more elements than Lathe takes", why );

	while ( true ) {

		fbx_ascii_space ( run, false );

		if ( run.at >= run.size )
			break;

		char letter = run.letters [ run.at ];

		if ( letter == '\n' && run.out->elements [ element ].value_count == 0 && marked < 0 && fbx_ascii_number_next ( run ) ) {

			fbx_ascii_space ( run, true );
			continue;

		}

		if ( letter == '{' || letter == '\n' || letter == '}' )
			break;

		if ( letter == ',' ) {

			run.at++;
			fbx_ascii_space ( run, true );

			continue;

		}

		if ( !fbx_ascii_value ( run, element, marked, why ) )
			return false;

		fbx_ascii_space ( run, false );

		if ( run.at < run.size && run.letters [ run.at ] == ',' ) {

			run.at++;
			fbx_ascii_space ( run, true );

			continue;

		}

		if ( run.at < run.size && run.letters [ run.at ] != '{' && run.letters [ run.at ] != '\n' && run.letters [ run.at ] != '}' )
			return fbx_ascii_fail ( run, "values must be split by commas", why );

		break;

	}

	if ( run.at < run.size && run.letters [ run.at ] == '{' ) {

		run.at++;

		if ( depth + 1 > FBX_DEPTH_MOST )
			return fbx_ascii_fail ( run, "elements nest too deep", why );

		if ( marked >= 0 )
			return fbx_ascii_array ( run, element, marked, why );

		return fbx_ascii_list ( run, element, depth + 1, true, why );

	}

	if ( marked >= 0 )
		return fbx_ascii_fail ( run, "an array has no values", why );

	return true;

}

bool models::fbx_ascii_value ( fbx_ascii_run& run, int32_t element, int64_t& marked, stock::text& why ) {

	char letter = run.letters [ run.at ];
	fbx_value one;

	if ( letter == '"' ) {

		run.at++;
		run.text.clear ( );

		while ( run.at < run.size && run.letters [ run.at ] != '"' ) {

			if ( run.letters [ run.at ] == '\n' )
				return fbx_ascii_fail ( run, "a text value is not closed on its line", why );

			if ( run.size - run.at >= 6 && stock::starts ( run.letters + run.at, "&quot;" ) ) {

				run.text.push ( '"' );
				run.at += 6;

				continue;

			}

			run.text.push ( static_cast < uint8_t > ( run.letters [ run.at ] ) );
			run.at++;

		}

		if ( run.at >= run.size )
			return fbx_ascii_fail ( run, "a text value is not closed", why );

		run.at++;
		one.kind = fbx_kind::TEXT;
		one.count = run.text.count ( );

		if ( !fbx_letters_add ( *run.out, run.text.data ( ), run.text.count ( ), one.from ) )
			return fbx_ascii_fail ( run, "the file holds more text than Lathe takes", why );

		fbx_value_add ( *run.out, element, one );

		return true;

	}

	bool counted = letter == '*';

	if ( counted )
		run.at++;

	int64_t start = run.at;

	while ( run.at < run.size && !fbx_ascii_ends ( run.letters [ run.at ] ) )
		run.at++;

	int64_t size = run.at - start;

	if ( size == 0 || size > FBX_TOKEN_MOST )
		return fbx_ascii_fail ( run, size == 0 ? "a value is missing" : "a value is too long", why );

	const char* token = run.letters + start;
	char first = token [ 0 ];
	bool whole = false;
	int64_t integer = 0;
	double real = 0.0;

	if ( counted ) {

		if ( !fbx_ascii_number ( token, static_cast < int32_t > ( size ), whole, integer, real ) || !whole || integer < 0 || integer > FBX_POOL_MOST )
			return fbx_ascii_fail ( run, "an array's length is not a count", why );

		marked = integer;

		return true;

	}

	if ( stock::scan_digit ( first ) || first == '-' || first == '+' || first == '.' ) {

		if ( !fbx_ascii_number ( token, static_cast < int32_t > ( size ), whole, integer, real ) )
			return fbx_ascii_fail ( run, "a value is not a number", why );

		one.kind = whole ? fbx_kind::WHOLE : fbx_kind::REAL;
		one.whole = integer;
		one.real = real;

	} else {

		one.kind = fbx_kind::TEXT;
		one.count = static_cast < int32_t > ( size );

		if ( !fbx_letters_add ( *run.out, token, size, one.from ) )
			return fbx_ascii_fail ( run, "the file holds more text than Lathe takes", why );

	}

	fbx_value_add ( *run.out, element, one );

	return true;

}

bool models::fbx_ascii_number ( const char* letters, int32_t size, bool& whole, int64_t& integer, double& real ) {

	bool fraction = false;

	for ( int32_t i = 0; i < size; i++ )
		fraction = fraction || letters [ i ] == '.' || letters [ i ] == 'e' || letters [ i ] == 'E';

	const char* digits = size > 1 && letters [ 0 ] == '+' ? letters + 1 : letters;
	int32_t length = digits == letters ? size : size - 1;

	if ( !fraction ) {

		stock::scanned read = stock::scan_number ( digits, length, integer );

		if ( read.fine && read.used == length ) {

			whole = true;
			real = static_cast < double > ( integer );

			return true;

		}

	}

	stock::scanned read = stock::scan_real ( digits, length, real );

	if ( !read.fine || read.used != length || stock::is_nan ( real ) || stock::is_infinite ( real ) )
		return false;

	whole = false;
	integer = stock::to_int64 ( real );

	return true;

}

bool models::fbx_ascii_array ( fbx_ascii_run& run, int32_t element, int64_t marked, stock::text& why ) {

	fbx_document& out = *run.out;

	run.reals.clear ( );
	run.wholes.clear ( );
	fbx_ascii_space ( run, true );

	bool whole_only = true;

	if ( run.at < run.size && run.letters [ run.at ] == 'a' ) {

		run.at++;
		fbx_ascii_space ( run, false );

		if ( run.at >= run.size || run.letters [ run.at ] != ':' )
			return fbx_ascii_fail ( run, "an array's values must follow a:", why );

		run.at++;

		while ( true ) {

			fbx_ascii_space ( run, true );

			if ( run.at >= run.size )
				return fbx_ascii_fail ( run, "an array is never closed", why );

			if ( run.letters [ run.at ] == '}' )
				break;

			int64_t start = run.at;

			while ( run.at < run.size && !fbx_ascii_ends ( run.letters [ run.at ] ) )
				run.at++;

			int64_t size = run.at - start;
			bool whole = false;
			int64_t integer = 0;
			double real = 0.0;

			if ( size == 0 || size > FBX_TOKEN_MOST || !fbx_ascii_number ( run.letters + start, static_cast < int32_t > ( size ), whole, integer, real ) )
				return fbx_ascii_fail ( run, "an array holds something that is not a number", why );

			if ( run.wholes.count ( ) >= marked )
				return fbx_ascii_fail ( run, "an array holds more values than its length says", why );

			whole_only = whole_only && whole;
			run.wholes.push ( integer );
			run.reals.push ( real );
			fbx_ascii_space ( run, true );

			if ( run.at < run.size && run.letters [ run.at ] == ',' )
				run.at++;
			else if ( run.at < run.size && run.letters [ run.at ] != '}' )
				return fbx_ascii_fail ( run, "array values must be split by commas", why );

		}

	}

	fbx_ascii_space ( run, true );

	if ( run.at >= run.size || run.letters [ run.at ] != '}' )
		return fbx_ascii_fail ( run, "an array is never closed", why );

	run.at++;

	if ( run.wholes.count ( ) != marked )
		return fbx_ascii_fail ( run, "an array holds fewer values than its length says", why );

	fbx_value one;

	one.kind = whole_only ? fbx_kind::WHOLES : fbx_kind::REALS;
	one.count = run.wholes.count ( );
	one.from = whole_only ? out.wholes.count ( ) : out.reals.count ( );

	if ( static_cast < int64_t > ( one.from ) + one.count > FBX_POOL_MOST )
		return fbx_ascii_fail ( run, "the file holds more numbers than Lathe takes", why );

	if ( whole_only )
		out.wholes.add ( run.wholes.data ( ), run.wholes.count ( ) );
	else
		out.reals.add ( run.reals.data ( ), run.reals.count ( ) );

	fbx_value_add ( out, element, one );

	return true;

}