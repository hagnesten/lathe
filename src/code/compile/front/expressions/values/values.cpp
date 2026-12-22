#include "code/compile/front/expressions/values/values.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/literals/literals.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/types/types.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/memory/bytes/bytes.h"

code::operand code::expressions_number ( translation& t ) {

	int32_t place = t.at;
	const piece& one = read_peek ( t );
	number_form form;

	t.at++;

	if ( !number_read ( one.letters, one.size, form ) ) {

		stock::writer message;

		message.add ( "malformed number: " ).add ( form.why );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	const char* suffix = one.letters + form.suffix_at;
	int32_t suffix_size = one.size - form.suffix_at;

	if ( suffix_size > 0 && suffix [ 0 ] == '_' ) {

		read_problem ( t, place, "user-defined literals are not supported" );

		return expressions_bad ( );

	}

	if ( form.floating ) {

		bool single = suffix_size == 1 && ( suffix [ 0 ] == 'f' || suffix [ 0 ] == 'F' );

		if ( form.base == 16 ) {

			float narrow = 0.0f;
			double wide = 0.0;
			literal_result read = single ? literals_hex_float ( one.letters, form.suffix_at, narrow ) : literals_hex_double ( one.letters, form.suffix_at, wide );

			if ( read != literal_result::FINE ) {

				read_problem ( t, place, read == literal_result::TOO_LARGE ? "this hexadecimal floating number is too large for its type" : "this hexadecimal floating number cannot be read" );

				return expressions_bad ( );

			}

			if ( single )
				return convert_real ( types_builtin ( type_kind::FLOAT ), static_cast < double > ( narrow ) );

			return convert_real ( types_builtin ( suffix_size > 0 ? type_kind::LDOUBLE : type_kind::DOUBLE ), wide );

		}
		stock::list < char > digits;

		for ( int32_t i = 0; i < form.suffix_at; i++ )
			if ( one.letters [ i ] != '\'' )
				digits.push ( one.letters [ i ] );

		if ( single ) {

			float value = 0.0f;
			stock::scanned read = stock::scan_real ( digits.data ( ), digits.count ( ), value );

			if ( !read.fine || read.used != digits.count ( ) ) {

				read_problem ( t, place, "this floating number cannot be read" );

				return expressions_bad ( );

			}

			return convert_real ( types_builtin ( type_kind::FLOAT ), static_cast < double > ( value ) );

		}

		if ( suffix_size > 0 && !( suffix_size == 1 && ( suffix [ 0 ] == 'l' || suffix [ 0 ] == 'L' ) ) ) {

			read_problem ( t, place, "this floating suffix is not supported" );

			return expressions_bad ( );

		}

		double value = 0.0;
		stock::scanned read = stock::scan_real ( digits.data ( ), digits.count ( ), value );

		if ( !read.fine || read.used != digits.count ( ) ) {

			read_problem ( t, place, "this floating number cannot be read" );

			return expressions_bad ( );

		}

		return convert_real ( types_builtin ( suffix_size > 0 ? type_kind::LDOUBLE : type_kind::DOUBLE ), value );

	}

	bool is_unsigned = false;
	int32_t longs = 0;
	int32_t width = 0;

	for ( int32_t i = 0; i < suffix_size && width == 0; i++ ) {

		char letter = suffix [ i ];

		if ( letter == 'u' || letter == 'U' )
			is_unsigned = true;
		else if ( letter == 'l' || letter == 'L' )
			longs++;
		else if ( letter == 'z' || letter == 'Z' )
			longs = 2;
		else if ( letter == 'i' || letter == 'I' )
			width = number_suffix_width ( suffix + i + 1, suffix_size - i - 1 );

	}

	uint64_t value = form.value;
	bool decimal = form.base == 10;
	type_kind kind = type_kind::INT;

	if ( width > 0 ) {

		kind = expressions_kind_of_width ( width, is_unsigned );

	} else if ( longs >= 2 ) {

		kind = is_unsigned || ( !decimal && value > 0x7FFFFFFFFFFFFFFFull ) || value > 0x7FFFFFFFFFFFFFFFull ? type_kind::ULLONG : type_kind::LLONG;

	} else if ( is_unsigned ) {

		kind = value <= 0xFFFFFFFFull ? ( longs == 1 ? type_kind::ULONG : type_kind::UINT ) : type_kind::ULLONG;

	} else if ( value <= 0x7FFFFFFFull ) {

		kind = longs == 1 ? type_kind::LONG : type_kind::INT;

	} else if ( !decimal && value <= 0xFFFFFFFFull ) {

		kind = longs == 1 ? type_kind::ULONG : type_kind::UINT;

	} else if ( value <= 0x7FFFFFFFFFFFFFFFull ) {

		kind = type_kind::LLONG;

	} else {

		kind = type_kind::ULLONG;

	}

	return convert_constant ( types_builtin ( kind ), convert_wrap ( t, static_cast < int64_t > ( value ), types_builtin ( kind ) ) );

}

code::type_kind code::expressions_kind_of_width ( int32_t width, bool is_unsigned ) {

	switch ( width ) {

		case 8: return is_unsigned ? type_kind::UCHAR : type_kind::CHAR;
		case 16: return is_unsigned ? type_kind::USHORT : type_kind::SHORT;
		case 32: return is_unsigned ? type_kind::UINT : type_kind::INT;
		case 64: return is_unsigned ? type_kind::ULLONG : type_kind::LLONG;
		default: return is_unsigned ? type_kind::UINT128 : type_kind::INT128;

	}

}

code::operand code::expressions_character ( translation& t ) {

	int32_t place = t.at;
	const piece& one = read_peek ( t );
	int64_t value = 0;

	t.at++;

	if ( !character_value ( one.letters, one.size, value ) ) {

		read_problem ( t, place, "this character cannot be read" );

		return expressions_bad ( );

	}

	type_kind kind = type_kind::CHAR;

	if ( one.letters [ 0 ] == 'L' )
		kind = type_kind::WCHAR;
	else if ( one.letters [ 0 ] == 'U' )
		kind = type_kind::CHAR32;
	else if ( one.letters [ 0 ] == 'u' )
		kind = one.letters [ 1 ] == '8' ? type_kind::CHAR8 : type_kind::CHAR16;

	int32_t length = 0;

	for ( int32_t i = 0; i < one.size; i++ )
		if ( one.letters [ i ] == '\'' )
			length++;

	if ( kind == type_kind::CHAR && length == 2 && one.size > 4 && one.letters [ 1 ] != '\\' )
		kind = type_kind::INT;

	return convert_constant ( types_builtin ( kind ), convert_wrap ( t, value, types_builtin ( kind ) ) );

}

int32_t code::expressions_string_symbol ( translation& t, const char* bytes, int32_t size, int32_t align ) {

	uint64_t key = ir_name_key ( bytes, size ) ^ static_cast < uint64_t > ( align );
	int32_t found = stock::lookup_find ( t.strings_seen, key );

	if ( found >= 0 && t.module.symbols [ found ].align == align && t.module.symbols [ found ].bytes.count ( ) == size && stock::bytes_equal ( t.module.symbols [ found ].bytes.data ( ), bytes, size ) )
		return found;

	stock::writer name;

	name.add ( "@string_" ).number ( t.strings++ );

	int32_t made = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
	ir_symbol& data = t.module.symbols [ made ];

	data.local = true;
	data.defined = true;
	data.align = align;
	data.bytes.add ( reinterpret_cast < const uint8_t* > ( bytes ), size );
	data.size = size;

	if ( found < 0 )
		stock::lookup_set ( t.strings_seen, key, made );

	return made;

}

code::operand code::expressions_string ( translation& t ) {

	int32_t place = t.at;
	stock::list < char > bytes;
	literal_encoding encoding = literal_encoding::PLAIN;

	for ( int32_t k = t.at; k < t.token_count && t.tokens [ k ].kind == token_kind::STRING; k++ ) {

		literal_encoding one = literals_encoding_of ( t.tokens [ k ].letters, t.tokens [ k ].size );

		if ( one == literal_encoding::PLAIN || one == encoding )
			continue;

		if ( encoding != literal_encoding::PLAIN ) {

			read_problem ( t, k, "strings with different encoding prefixes cannot be joined" );

			while ( read_peek ( t ).kind == token_kind::STRING )
				t.at++;

			return expressions_bad ( );

		}

		encoding = one;

	}

	if ( encoding != literal_encoding::PLAIN && encoding != literal_encoding::UTF8 )
		return expressions_wide_string ( t, encoding, place );

	while ( read_peek ( t ).kind == token_kind::STRING ) {

		const piece& one = read_peek ( t );
		stock::text value;

		if ( !string_value ( one.letters, one.size, value ) ) {

			read_problem ( t, t.at, "this string cannot be read" );

			return expressions_bad ( );

		}

		bytes.add ( value.get ( ), value.size ( ) );
		t.at++;

	}

	bytes.push ( 0 );

	int32_t symbol = expressions_string_symbol ( t, bytes.data ( ), bytes.count ( ), 1 );
	operand made;

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = types_array ( t.types, types_qualified ( t.types, types_builtin ( encoding == literal_encoding::UTF8 ? type_kind::CHAR8 : type_kind::CHAR ), TYPES_CONST ), bytes.count ( ) );
	made.global = symbol;
	made.value = lower_symbol ( t, symbol );
	made.place = place;

	return made;

}

code::operand code::expressions_wide_string ( translation& t, literal_encoding encoding, int32_t place ) {

	stock::list < uint32_t > points;
	stock::list < uint32_t > part;
	stock::list < uint8_t > bytes;

	while ( read_peek ( t ).kind == token_kind::STRING ) {

		const piece& one = read_peek ( t );

		if ( !literals_code_points ( one.letters, one.size, part ) ) {

			read_problem ( t, t.at, "this string cannot be read" );

			return expressions_bad ( );

		}

		points.add ( part.data ( ), part.count ( ) );
		t.at++;

	}

	points.push ( 0 );

	if ( !literals_encode ( points, encoding, bytes ) ) {

		read_problem ( t, place, "this string holds a character beyond U+10FFFF" );

		return expressions_bad ( );

	}

	int32_t unit = literals_unit_size ( encoding );
	type_kind kind = encoding == literal_encoding::WIDE ? type_kind::WCHAR : encoding == literal_encoding::UTF16 ? type_kind::CHAR16 : type_kind::CHAR32;
	int32_t symbol = expressions_string_symbol ( t, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), unit );
	operand made;

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = types_array ( t.types, types_qualified ( t.types, types_builtin ( kind ), TYPES_CONST ), bytes.count ( ) / unit );
	made.global = symbol;
	made.value = lower_symbol ( t, symbol );
	made.place = place;

	return made;

}