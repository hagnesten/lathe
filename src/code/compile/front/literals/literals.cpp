#include "code/compile/front/literals/literals.h"
#include "code/reflect/tokens/tokens.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/utf/utf.h"

code::literal_encoding code::literals_encoding_of ( const char* letters, int32_t size ) {

	if ( size < 1 )
		return literal_encoding::PLAIN;

	if ( letters [ 0 ] == 'L' )
		return literal_encoding::WIDE;

	if ( letters [ 0 ] == 'U' )
		return literal_encoding::UTF32;

	if ( letters [ 0 ] == 'u' )
		return size > 1 && letters [ 1 ] == '8' ? literal_encoding::UTF8 : literal_encoding::UTF16;

	return literal_encoding::PLAIN;

}

int32_t code::literals_unit_size ( literal_encoding encoding, int32_t wide ) {

	switch ( encoding ) {

		case literal_encoding::WIDE:

			return wide;

		case literal_encoding::UTF16:

			return 2;

		case literal_encoding::UTF32:

			return 4;

		default:

			return 1;

	}

}

bool code::literals_code_points ( const char* letters, int32_t size, stock::list < uint32_t >& out ) {

	int32_t open = 0;

	out.clear ( );

	while ( open < size && letters [ open ] != '"' && letters [ open ] != '\'' )
		open++;

	if ( open >= size )
		return false;

	char quote = letters [ open ];
	bool raw = quote == '"' && open > 0 && letters [ open - 1 ] == 'R';
	int32_t close = size - 1;

	while ( close > open && letters [ close ] != quote )
		close--;

	if ( close <= open )
		return false;

	int32_t at = open + 1;
	int32_t end = close;

	if ( raw ) {

		int32_t paren = open + 1;

		while ( paren < close && letters [ paren ] != '(' )
			paren++;

		int32_t delimiter = paren - open - 1;

		end = close - delimiter - 1;

		if ( paren >= close || end < paren + 1 || letters [ end ] != ')' )
			return false;

		at = paren + 1;

	}

	while ( at < end ) {

		uint32_t code = 0;

		if ( raw || letters [ at ] != '\\' ) {

			at += stock::utf8_read ( letters + at, end - at, code );
			out.push ( code );

			continue;

		}

		at++;

		if ( !escape_read ( letters, end, at, code ) )
			return false;

		out.push ( code );

	}

	return true;

}

int64_t code::literals_units ( const char* letters, int32_t size, literal_encoding encoding, int32_t wide ) {

	if ( encoding == literal_encoding::PLAIN || encoding == literal_encoding::UTF8 ) {

		stock::text value;

		return string_value ( letters, size, value ) ? value.size ( ) : 0;

	}

	stock::list < uint32_t > points;
	stock::list < uint8_t > bytes;

	if ( !literals_code_points ( letters, size, points ) || !literals_encode ( points, encoding, wide, bytes ) )
		return 0;

	return bytes.count ( ) / literals_unit_size ( encoding, wide );

}

bool code::literals_encode ( const stock::list < uint32_t >& points, literal_encoding encoding, int32_t wide, stock::list < uint8_t >& out ) {

	int32_t unit = literals_unit_size ( encoding, wide );

	for ( uint32_t code : points ) {

		if ( code > 0x10FFFFu )
			return false;

		if ( unit == 4 ) {

			for ( int32_t i = 0; i < 4; i++ )
				out.push ( static_cast < uint8_t > ( code >> ( i * 8 ) ) );

			continue;

		}

		if ( unit == 2 ) {

			if ( code >= 0x10000u ) {

				uint32_t rest = code - 0x10000u;
				uint32_t high = 0xD800u + ( rest >> 10 );
				uint32_t low = 0xDC00u + ( rest & 0x3FFu );

				out.push ( static_cast < uint8_t > ( high ) );
				out.push ( static_cast < uint8_t > ( high >> 8 ) );
				out.push ( static_cast < uint8_t > ( low ) );
				out.push ( static_cast < uint8_t > ( low >> 8 ) );

				continue;

			}

			out.push ( static_cast < uint8_t > ( code ) );
			out.push ( static_cast < uint8_t > ( code >> 8 ) );

			continue;

		}

		char encoded [ 4 ];
		int32_t used = stock::utf8_write ( code, encoded );

		for ( int32_t i = 0; i < used; i++ )
			out.push ( static_cast < uint8_t > ( encoded [ i ] ) );

	}

	return true;

}

code::literal_result code::literals_hex_real ( const char* letters, int32_t size, int32_t precision, int32_t least, int32_t most, uint64_t& bits ) {

	uint64_t mantissa = 0;
	int64_t exponent = 0;
	bool sticky = false;
	bool point = false;
	int32_t digits = 0;
	int32_t at = 2;

	bits = 0;

	if ( size < 3 || letters [ 0 ] != '0' || ( letters [ 1 ] != 'x' && letters [ 1 ] != 'X' ) )
		return literal_result::MALFORMED;

	for ( ; at < size; at++ ) {

		char letter = letters [ at ];

		if ( letter == '\'' )
			continue;

		if ( letter == '.' ) {

			if ( point )
				return literal_result::MALFORMED;

			point = true;

			continue;

		}

		int32_t digit = stock::scan_hex_digit ( letter );

		if ( digit < 0 )
			break;

		digits++;

		if ( ( mantissa >> 60 ) == 0 ) {

			mantissa = mantissa << 4 | static_cast < uint64_t > ( digit );

			if ( point )
				exponent -= 4;

		} else {

			sticky = sticky || digit != 0;

			if ( !point )
				exponent += 4;

		}

	}

	if ( digits == 0 || at >= size || ( letters [ at ] != 'p' && letters [ at ] != 'P' ) )
		return literal_result::MALFORMED;

	at++;

	bool negative = false;
	int64_t power = 0;
	int32_t power_digits = 0;

	if ( at < size && ( letters [ at ] == '+' || letters [ at ] == '-' ) ) {

		negative = letters [ at ] == '-';
		at++;

	}

	for ( ; at < size && letters [ at ] >= '0' && letters [ at ] <= '9'; at++ ) {

		if ( power < LITERALS_MOST_EXPONENT )
			power = power * 10 + ( letters [ at ] - '0' );

		power_digits++;

	}

	if ( power_digits == 0 || at != size )
		return literal_result::MALFORMED;

	if ( mantissa == 0 )
		return literal_result::FINE;

	exponent += negative ? -power : power;

	int32_t lead = 0;

	while ( ( mantissa >> 63 ) == 0 ) {

		mantissa <<= 1;
		lead++;

	}

	int64_t top = exponent - lead + 63;

	if ( top > most )
		return literal_result::TOO_LARGE;

	int64_t keep = top >= least ? precision : precision - ( least - top );

	if ( keep < 0 )
		return literal_result::FINE;

	int32_t shift = static_cast < int32_t > ( 64 - keep );
	uint64_t kept = shift >= 64 ? 0 : mantissa >> shift;
	uint64_t rest = shift >= 64 ? mantissa : mantissa & ( ( 1ull << shift ) - 1 );
	uint64_t half = 1ull << ( shift - 1 );

	if ( rest > half || ( rest == half && ( sticky || ( kept & 1 ) ) ) )
		kept++;

	int32_t fraction = precision - 1;

	if ( top < least ) {

		bits = kept;

		return literal_result::FINE;

	}

	if ( kept >> precision ) {

		kept >>= 1;
		top++;

		if ( top > most )
			return literal_result::TOO_LARGE;

	}

	bits = static_cast < uint64_t > ( top - least + 1 ) << fraction | ( kept & ( ( 1ull << fraction ) - 1 ) );

	return literal_result::FINE;

}

code::literal_result code::literals_hex_double ( const char* letters, int32_t size, double& out ) {

	uint64_t bits = 0;
	literal_result result = literals_hex_real ( letters, size, 53, -1022, 1023, bits );

	stock::bytes_copy ( &out, &bits, 8 );

	return result;

}

code::literal_result code::literals_hex_float ( const char* letters, int32_t size, float& out ) {

	uint64_t bits = 0;
	literal_result result = literals_hex_real ( letters, size, 24, -126, 127, bits );
	uint32_t narrow = static_cast < uint32_t > ( bits );

	stock::bytes_copy ( &out, &narrow, 4 );

	return result;

}