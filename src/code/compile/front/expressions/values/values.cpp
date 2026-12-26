#include "code/compile/front/expressions/values/values.h"
#include "code/compile/front/long_doubles/long_doubles.h"
#include "code/compile/front/sized_integers/sized_integers.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/expressions/parse/parse.h"
#include "code/compile/front/convert/convert.h"
#include "code/compile/front/literals/literals.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/suffixes/suffixes.h"
#include "code/compile/front/types/types.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/memory/bytes/bytes.h"

code::operand code::expressions_real ( translation& t, const piece& literal, const number_form& form, type_kind kind, int32_t place ) {

	bool single = kind == type_kind::FLOAT;
	float narrow = 0.0f;
	double wide = 0.0;
	long_real whole;
	int32_t type = types_builtin ( kind );

	if ( longs_is ( t, type ) ) {

		if ( form.base == 16 ? long_reals_scan_hex ( literal.letters, form.suffix_at, whole ) : long_reals_scan ( literal.letters, form.suffix_at, whole ) )
			return longs_constant ( t, type, whole );

		read_problem ( t, place, "this floating number cannot be read" );

		return expressions_bad ( );

	}

	if ( form.base == 16 ) {

		literal_result read = single ? literals_hex_float ( literal.letters, form.suffix_at, narrow ) : literals_hex_double ( literal.letters, form.suffix_at, wide );

		if ( read != literal_result::FINE ) {

			read_problem ( t, place, read == literal_result::TOO_LARGE ? "this hexadecimal floating number is too large for its type" : "this hexadecimal floating number cannot be read" );

			return expressions_bad ( );

		}

		return convert_real ( type, single ? static_cast < double > ( narrow ) : wide );

	}

	stock::list < char > digits;

	for ( int32_t i = 0; i < form.suffix_at; i++ ) {

		char letter = literal.letters [ i ];
		char after = i + 1 < form.suffix_at ? literal.letters [ i + 1 ] : 'e';

		if ( letter != '\'' && !( letter == '.' && ( after < '0' || after > '9' ) ) )
			digits.push ( letter );

	}

	stock::scanned read = single ? stock::scan_real ( digits.data ( ), digits.count ( ), narrow ) : stock::scan_real ( digits.data ( ), digits.count ( ), wide );

	if ( !read.fine || read.used != digits.count ( ) ) {

		read_problem ( t, place, "this floating number cannot be read" );

		return expressions_bad ( );

	}

	return convert_real ( type, single ? static_cast < double > ( narrow ) : wide );

}

code::operand code::expressions_number ( translation& t ) {

	int32_t place = t.at;
	const piece one = read_peek ( t );
	stock::text plain;
	number_form form;

	t.at++;

	bool named = t.c_year == 0 && number_read ( one.letters, one.size, form ) && form.named && suffixes_overloads ( t, stock::text ( one.letters + form.suffix_at, one.size - form.suffix_at ), place ).symbol >= 0;

	if ( named || !complex_literal ( one, plain ) )
		return expressions_plain_number ( t, one, place );

	piece shorter = one;

	shorter.letters = plain.get ( );
	shorter.size = plain.size ( );

	operand imaginary = expressions_plain_number ( t, shorter, place );

	if ( expressions_is_bad ( imaginary ) )
		return imaginary;

	operand real = convert_arithmetic ( t, convert_constant ( types_builtin ( type_kind::INT ), 0 ), imaginary.type );

	return complex_made ( t, imaginary.type, real, imaginary, place );

}

code::operand code::expressions_plain_number ( translation& t, const piece& one, int32_t place ) {

	number_form form;

	if ( !number_read ( one.letters, one.size, form ) ) {

		stock::writer message;

		message.add ( "malformed number: " ).add ( form.why );
		read_problem ( t, place, message );

		return expressions_bad ( );

	}

	const char* suffix = one.letters + form.suffix_at;
	int32_t suffix_size = one.size - form.suffix_at;

	if ( form.named )
		return suffixes_number ( t, one, form, place );

	if ( form.floating ) {

		char letter = suffix_size == 1 ? stock::lower ( suffix [ 0 ] ) : 0;

		type_kind named = letter == 'f' ? type_kind::FLOAT : letter == 'l' ? type_kind::LDOUBLE : suffix_size == 0 ? type_kind::DOUBLE : suffixes_real ( t, stock::text ( suffix, suffix_size ) );

		if ( named == type_kind::NONE ) {

			read_problem ( t, place, "this floating suffix is not supported" );

			return expressions_bad ( );

		}

		return expressions_real ( t, one, form, named, place );

	}

	bool is_unsigned = false;
	int32_t longs = 0;
	int32_t width = 0;
	bool sized = false;

	for ( int32_t i = 0; i < suffix_size && width == 0; i++ ) {

		char letter = suffix [ i ];

		if ( letter == 'u' || letter == 'U' )
			is_unsigned = true;
		else if ( letter == 'l' || letter == 'L' )
			longs++;
		else if ( letter == 'z' || letter == 'Z' )
			longs = 2;
		else if ( letter == 'w' || letter == 'W' )
			sized = true;
		else if ( letter == 'i' || letter == 'I' )
			width = number_suffix_width ( suffix + i + 1, suffix_size - i - 1 );

	}

	uint64_t value = form.value;

	if ( sized )
		return convert_constant ( sized_literal ( t, value, is_unsigned ), static_cast < int64_t > ( value ) );

	uint64_t most_long = t.types.long_size == 8 ? 0x7FFFFFFFFFFFFFFFull : 0x7FFFFFFFull;
	bool decimal = form.base == 10;
	type_kind kind = type_kind::INT;

	if ( width > 0 ) {

		kind = expressions_kind_of_width ( width, is_unsigned );

	} else if ( longs >= 2 ) {

		kind = is_unsigned || ( !decimal && value > 0x7FFFFFFFFFFFFFFFull ) || value > 0x7FFFFFFFFFFFFFFFull ? type_kind::ULLONG : type_kind::LLONG;

	} else if ( is_unsigned ) {

		kind = longs == 0 && value <= 0xFFFFFFFFull ? type_kind::UINT : value <= most_long * 2 + 1 ? type_kind::ULONG : type_kind::ULLONG;

	} else if ( longs == 0 && value <= 0x7FFFFFFFull ) {

		kind = type_kind::INT;

	} else if ( longs == 0 && !decimal && value <= 0xFFFFFFFFull ) {

		kind = type_kind::UINT;

	} else if ( value <= most_long ) {

		kind = type_kind::LONG;

	} else if ( !decimal && value <= most_long * 2 + 1 ) {

		kind = type_kind::ULONG;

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

code::type_kind code::expressions_letter_kind ( const translation& t, literal_encoding encoding ) {

	bool in_c = t.c_year > 0;

	switch ( encoding ) {

		case literal_encoding::WIDE: return !in_c ? type_kind::WCHAR : t.types.wide_size != 4 ? type_kind::USHORT : t.types.unsigned_letters ? type_kind::UINT : type_kind::INT;
		case literal_encoding::UTF16: return in_c ? type_kind::USHORT : type_kind::CHAR16;
		case literal_encoding::UTF32: return in_c ? type_kind::UINT : type_kind::CHAR32;
		case literal_encoding::UTF8: return !in_c ? type_kind::CHAR8 : t.c_year >= 2023 ? type_kind::UCHAR : type_kind::CHAR;
		default: return type_kind::CHAR;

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

	literal_encoding encoding = literals_encoding_of ( one.letters, one.size );
	type_kind kind = expressions_letter_kind ( t, encoding );

	if ( encoding == literal_encoding::PLAIN ) {

		uint32_t first = 0;
		int32_t after = 2;

		if ( one.letters [ 1 ] == '\\' )
			escape_read ( one.letters, one.size, after, first );

		if ( one.letters [ after ] != '\'' )
			kind = type_kind::INT;

	}

	int64_t wrapped = convert_wrap ( t, value, types_builtin ( kind ) );

	return convert_constant ( types_builtin ( t.c_year > 0 && encoding == literal_encoding::PLAIN ? type_kind::INT : kind ), wrapped );

}

code::operand code::expressions_text ( translation& t, const char* bytes, int32_t size, type_kind kind, int32_t place ) {

	int32_t unit = types_builtin_size ( t.types, types_builtin ( kind ) );
	int32_t symbol = expressions_string_symbol ( t, bytes, size, unit );
	operand made;

	made.kind = operand_kind::ADDRESS;
	made.lvalue = true;
	made.type = types_array ( t.types, types_qualified ( t.types, types_builtin ( kind ), t.c_year > 0 ? 0 : TYPES_CONST ), size / unit );
	made.global = symbol;
	made.value = lower_symbol ( t, symbol );
	made.place = place;

	return made;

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

	return expressions_text ( t, bytes.data ( ), bytes.count ( ), expressions_letter_kind ( t, encoding ), place );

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

	if ( !literals_encode ( points, encoding, t.types.wide_size, bytes ) ) {

		read_problem ( t, place, "this string holds a character beyond U+10FFFF" );

		return expressions_bad ( );

	}

	return expressions_text ( t, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), expressions_letter_kind ( t, encoding ), place );

}