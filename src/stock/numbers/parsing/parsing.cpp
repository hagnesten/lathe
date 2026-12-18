#include "stock/numbers/parsing/parsing.h"
#include "stock/numbers/big/big.h"
#include "stock/essentials/bits/bits.h"
#include "stock/numbers/tens/tens.h"
#include "stock/math/scalar/scalar.h"

bool stock::scan_digit ( char letter ) {

	return letter >= '0' && letter <= '9';

}

int32_t stock::scan_hex_digit ( char letter ) {

	if ( letter >= '0' && letter <= '9' )
		return letter - '0';

	if ( letter >= 'a' && letter <= 'f' )
		return letter - 'a' + 10;

	if ( letter >= 'A' && letter <= 'F' )
		return letter - 'A' + 10;

	return -1;

}

stock::scanned stock::scan_digits ( const char* letters, int32_t size, uint64_t most, uint64_t& value ) {

	scanned result;
	uint64_t total = 0;
	int32_t at = 0;

	while ( at < size && at < SCAN_HEAD_DIGITS && scan_digit ( letters [ at ] ) )
		total = total * 10 + static_cast < uint64_t > ( letters [ at++ ] - '0' );

	if ( at == 0 )
		return result;

	bool over = total > most;

	while ( at < size && scan_digit ( letters [ at ] ) ) {

		uint64_t digit = static_cast < uint64_t > ( letters [ at++ ] - '0' );

		if ( over || total > ( most - digit ) / 10 )
			over = true;
		else
			total = total * 10 + digit;

	}

	result.used = at;
	result.range = over;
	result.fine = !over;
	value = over ? most : total;

	return result;

}

stock::scanned stock::scan_hex_digits ( const char* letters, int32_t size, uint64_t most, uint64_t& value ) {

	scanned result;
	uint64_t total = 0;
	int32_t at = 0;
	bool over = false;

	for ( ; at < size; at++ ) {

		int32_t digit = scan_hex_digit ( letters [ at ] );

		if ( digit < 0 )
			break;

		if ( ( total >> 60 ) != 0 )
			over = true;

		total = ( total << 4 ) | static_cast < uint64_t > ( digit );

	}

	if ( at == 0 )
		return result;

	over = over || total > most;
	result.used = at;
	result.range = over;
	result.fine = !over;
	value = over ? most : total;

	return result;

}

stock::scanned stock::scan_signed ( const char* letters, int32_t size, uint64_t most, bool hex, int64_t& value ) {

	bool negative = size > 0 && letters [ 0 ] == '-';
	int32_t skip = negative ? 1 : 0;
	uint64_t limit = negative ? most + 1 : most;
	uint64_t found = 0;
	scanned result = hex ? scan_hex_digits ( letters + skip, size - skip, limit, found ) : scan_digits ( letters + skip, size - skip, limit, found );

	if ( result.used == 0 )
		return result;

	result.used += skip;
	value = static_cast < int64_t > ( negative ? 0 - found : found );

	return result;

}

stock::scanned stock::scan_natural ( const char* letters, int32_t size, uint64_t& value ) {

	return scan_digits ( letters, size, LATHE_UINT64_MOST, value );

}

stock::scanned stock::scan_natural ( const char* letters, int32_t size, uint32_t& value ) {

	uint64_t found = 0;
	scanned result = scan_digits ( letters, size, LATHE_UINT32_MOST, found );

	if ( result.used != 0 )
		value = static_cast < uint32_t > ( found );

	return result;

}

stock::scanned stock::scan_number ( const char* letters, int32_t size, int64_t& value ) {

	return scan_signed ( letters, size, LATHE_INT64_MOST, false, value );

}

stock::scanned stock::scan_number ( const char* letters, int32_t size, int32_t& value ) {

	int64_t found = 0;
	scanned result = scan_signed ( letters, size, LATHE_INT32_MOST, false, found );

	if ( result.used != 0 )
		value = static_cast < int32_t > ( found );

	return result;

}

stock::scanned stock::scan_hex ( const char* letters, int32_t size, uint64_t& value ) {

	return scan_hex_digits ( letters, size, LATHE_UINT64_MOST, value );

}

stock::scanned stock::scan_hex ( const char* letters, int32_t size, uint32_t& value ) {

	uint64_t found = 0;
	scanned result = scan_hex_digits ( letters, size, LATHE_UINT32_MOST, found );

	if ( result.used != 0 )
		value = static_cast < uint32_t > ( found );

	return result;

}

stock::scanned stock::scan_hex ( const char* letters, int32_t size, int64_t& value ) {

	return scan_signed ( letters, size, LATHE_INT64_MOST, true, value );

}

stock::scanned stock::scan_hex ( const char* letters, int32_t size, int32_t& value ) {

	int64_t found = 0;
	scanned result = scan_signed ( letters, size, LATHE_INT32_MOST, true, found );

	if ( result.used != 0 )
		value = static_cast < int32_t > ( found );

	return result;

}

stock::scan_decimal stock::scan_split ( const char* letters, int32_t size ) {

	scan_decimal parts;
	int32_t at = 0;

	if ( at < size && letters [ at ] == '-' ) {

		parts.negative = true;
		at++;

	}

	if ( size - at >= 3 && letters [ at ] == 'i' && letters [ at + 1 ] == 'n' && letters [ at + 2 ] == 'f' ) {

		parts.infinite = true;
		parts.used = at + 3;

		return parts;

	}

	if ( size - at >= 3 && !parts.negative && letters [ at ] == 'n' && letters [ at + 1 ] == 'a' && letters [ at + 2 ] == 'n' ) {

		parts.undefined = true;
		parts.used = at + 3;

		return parts;

	}

	int32_t first = at;
	uint64_t head = 0;

	while ( at < size && scan_digit ( letters [ at ] ) )
		head = head * 10 + static_cast < uint64_t > ( letters [ at++ ] - '0' );

	int32_t whole = at - first;
	int32_t fraction = 0;

	if ( at + 1 < size && letters [ at ] == '.' && scan_digit ( letters [ at + 1 ] ) ) {

		int32_t began = ++at;

		while ( at < size && scan_digit ( letters [ at ] ) )
			head = head * 10 + static_cast < uint64_t > ( letters [ at++ ] - '0' );

		fraction = at - began;

	}

	if ( whole + fraction == 0 ) {

		parts.nothing = true;

		return parts;

	}

	parts.from = letters + first;
	parts.until = letters + at;
	parts.whole = whole;

	if ( at + 1 < size && ( letters [ at ] == 'e' || letters [ at ] == 'E' ) ) {

		int32_t next = at + 1;
		bool down = letters [ next ] == '-';

		if ( letters [ next ] == '-' || letters [ next ] == '+' )
			next++;

		if ( next < size && scan_digit ( letters [ next ] ) ) {

			int64_t given = 0;

			for ( ; next < size && scan_digit ( letters [ next ] ); next++ )
				if ( given < SCAN_EXPONENT_MOST )
					given = given * 10 + ( letters [ next ] - '0' );

			parts.exponent = down ? -given : given;
			at = next;

		}

	}

	parts.used = at;

	if ( whole + fraction <= SCAN_HEAD_DIGITS ) {

		parts.head = head;
		parts.power = parts.exponent - fraction;

		return parts;

	}

	const char* walk = parts.from;
	int64_t place = whole - 1;
	int32_t taken = 0;

	for ( ; walk < parts.until && ( *walk == '0' || *walk == '.' ); walk++ )
		if ( *walk == '0' )
			place--;

	head = 0;

	for ( ; walk < parts.until && taken < SCAN_HEAD_DIGITS; walk++ ) {

		if ( *walk == '.' )
			continue;

		head = head * 10 + static_cast < uint64_t > ( *walk - '0' );
		taken++;
		place--;

	}

	for ( ; walk < parts.until && !parts.more; walk++ )
		parts.more = *walk != '.' && *walk != '0';

	parts.head = head;
	parts.power = parts.exponent + place + 1;

	return parts;

}

int32_t stock::scan_exact ( const scan_decimal& parts, uint64_t binary, int32_t twos ) {

	big digits;
	const char* walk = parts.from;
	int64_t place = parts.whole - 1;
	uint32_t chunk = 0;
	uint32_t scale = 1;
	int32_t taken = 0;
	bool sticky = false;

	for ( ; walk < parts.until && ( *walk == '0' || *walk == '.' ); walk++ )
		if ( *walk == '0' )
			place--;

	for ( ; walk < parts.until && !sticky; walk++ ) {

		if ( *walk == '.' )
			continue;

		if ( taken == SCAN_BIG_DIGITS ) {

			sticky = *walk != '0';

			continue;

		}

		chunk = chunk * 10 + static_cast < uint32_t > ( *walk - '0' );
		scale *= 10;
		taken++;
		place--;

		if ( scale == 1000000000u ) {

			digits.multiply ( scale, chunk );
			chunk = 0;
			scale = 1;

		}

	}

	if ( scale != 1 )
		digits.multiply ( scale, chunk );

	if ( sticky ) {

		digits.multiply ( 10, 1 );
		place--;

	}

	return big_order ( digits, static_cast < int32_t > ( parts.exponent + place + 1 ), binary, twos );

}

uint64_t stock::scan_binary ( const scan_decimal& parts, int32_t mantissa, int32_t least ) {

	uint64_t infinite = static_cast < uint64_t > ( 3 - 2 * least ) << ( mantissa - 1 );

	if ( parts.head == 0 || parts.power < TENS_LEAST )
		return 0;

	if ( parts.power > SCAN_POWER_MOST )
		return infinite;

	int32_t power = static_cast < int32_t > ( parts.power );
	int32_t zeros = leading_zeros ( parts.head );
	int32_t scale = tens_exponent ( power ) - zeros;
	uint64_t wide = parts.head << zeros;
	const tens_pair& ten = tens_of ( power );
	bool exact = !parts.more && tens_exact ( power );
	uint64_t carried = 0;
	uint64_t bottom = multiply_wide ( wide, ten.low, carried );
	uint64_t top = 0;
	uint64_t middle = multiply_wide ( wide, ten.high, top ) + carried;

	if ( middle < carried )
		top++;

	uint64_t reach = top;

	if ( parts.more )
		reach += 32;
	else if ( !exact && middle == LATHE_UINT64_MOST )
		reach += 1;

	int32_t width = 191 + static_cast < int32_t > ( top >> 63 );
	int32_t exponent = scale + width - 1;

	if ( exponent > 1 - least )
		return infinite;

	int32_t keep = exponent >= least ? mantissa : mantissa - ( least - exponent );

	if ( keep < -1 )
		return 0;

	int32_t cut = width - keep - 129;
	uint64_t found = cut < 64 ? top >> cut : 0;
	uint64_t most = cut < 64 ? reach >> cut : 0;
	uint64_t kept = found >> 1;

	if ( ( found & 1 ) == 0 ) {

		if ( reach < top || most != found ) {

			int32_t order = scan_exact ( parts, found + 1, cut + 128 + scale );

			if ( order > 0 || ( order == 0 && ( kept & 1 ) != 0 ) )
				kept++;

		}

	} else {

		uint64_t rest = ( top & ( ( 1ull << cut ) - 1 ) ) | middle | bottom;

		if ( rest != 0 || !exact || ( kept & 1 ) != 0 )
			kept++;

	}

	uint64_t bits = keep == mantissa ? kept + ( static_cast < uint64_t > ( exponent - least ) << ( mantissa - 1 ) ) : kept;

	return bits < infinite ? bits : infinite;

}

stock::scanned stock::scan_real ( const char* letters, int32_t size, double& value ) {

	scanned result;
	scan_decimal parts = scan_split ( letters, size );

	if ( parts.nothing )
		return result;

	uint64_t sign = parts.negative ? 0x8000000000000000ull : 0;

	result.used = parts.used;
	result.fine = true;

	if ( parts.undefined || parts.infinite ) {

		value = double_from_bits ( parts.undefined ? 0x7FF8000000000000ull : sign | 0x7FF0000000000000ull );

		return result;

	}

	if ( !parts.more && parts.head <= 9007199254740992ull && parts.power >= -22 && parts.power <= 22 ) {

		const double tens [ 23 ] = { 1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22 };
		double made = static_cast < double > ( parts.head );

		made = parts.power < 0 ? made / tens [ -parts.power ] : made * tens [ parts.power ];
		value = parts.negative ? -made : made;

		return result;

	}

	uint64_t bits = scan_binary ( parts, SCAN_DOUBLE_BITS, SCAN_DOUBLE_LEAST );

	result.range = bits == 0x7FF0000000000000ull || ( bits == 0 && parts.head != 0 );
	value = double_from_bits ( sign | bits );

	return result;

}

stock::scanned stock::scan_real ( const char* letters, int32_t size, float& value ) {

	scanned result;
	scan_decimal parts = scan_split ( letters, size );

	if ( parts.nothing )
		return result;

	uint32_t sign = parts.negative ? 0x80000000u : 0;

	result.used = parts.used;
	result.fine = true;

	if ( parts.undefined || parts.infinite ) {

		value = float_from_bits ( parts.undefined ? 0x7FC00000u : sign | 0x7F800000u );

		return result;

	}

	if ( !parts.more && parts.head <= 16777216ull && parts.power >= -10 && parts.power <= 10 ) {

		const float tens [ 11 ] = { 1e0f, 1e1f, 1e2f, 1e3f, 1e4f, 1e5f, 1e6f, 1e7f, 1e8f, 1e9f, 1e10f };
		float made = static_cast < float > ( parts.head );

		made = parts.power < 0 ? made / tens [ -parts.power ] : made * tens [ parts.power ];
		value = parts.negative ? -made : made;

		return result;

	}

	uint32_t bits = static_cast < uint32_t > ( scan_binary ( parts, SCAN_FLOAT_BITS, SCAN_FLOAT_LEAST ) );

	result.range = bits == 0x7F800000u || ( bits == 0 && parts.head != 0 );
	value = float_from_bits ( sign | bits );

	return result;

}