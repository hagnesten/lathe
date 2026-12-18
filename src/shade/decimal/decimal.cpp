#include "shade/decimal/decimal.h"
#include "stock/essentials/basics/basics.h"

void shade::decimal_times_small ( decimal_big& value, uint32_t by, uint32_t plus ) {

	uint64_t carry = plus;

	for ( int32_t i = 0; i < value.used; i++ ) {

		uint64_t now = static_cast < uint64_t > ( value.limbs [ i ] ) * by + carry;

		value.limbs [ i ] = static_cast < uint32_t > ( now );
		carry = now >> 32;

	}

	if ( carry != 0 && value.used < DECIMAL_LIMBS )
		value.limbs [ value.used++ ] = static_cast < uint32_t > ( carry );

}

void shade::decimal_shift_up ( decimal_big& value, int32_t bits ) {

	if ( value.used == 0 || bits <= 0 )
		return;

	int32_t whole = bits / 32;
	int32_t part = bits % 32;
	int32_t top = stock::min ( value.used + whole + 1, DECIMAL_LIMBS );

	for ( int32_t i = top - 1; i >= 0; i-- ) {

		int32_t from = i - whole;
		uint64_t high = from >= 0 && from < value.used ? value.limbs [ from ] : 0;
		uint64_t low = from >= 1 && from - 1 < value.used ? value.limbs [ from - 1 ] : 0;

		value.limbs [ i ] = part != 0 ? static_cast < uint32_t > ( ( high << part ) | ( low >> ( 32 - part ) ) ) : static_cast < uint32_t > ( high );

	}

	value.used = top;

	while ( value.used > 0 && value.limbs [ value.used - 1 ] == 0 )
		value.used--;

}

int32_t shade::decimal_bits ( const decimal_big& value ) {

	if ( value.used == 0 )
		return 0;

	return value.used * 32 - __builtin_clz ( value.limbs [ value.used - 1 ] );

}

int32_t shade::decimal_compare ( const decimal_big& a, const decimal_big& b ) {

	if ( a.used != b.used )
		return a.used < b.used ? -1 : 1;

	for ( int32_t i = a.used - 1; i >= 0; i-- )
		if ( a.limbs [ i ] != b.limbs [ i ] )
			return a.limbs [ i ] < b.limbs [ i ] ? -1 : 1;

	return 0;

}

void shade::decimal_subtract ( decimal_big& from, const decimal_big& amount ) {

	uint64_t borrow = 0;

	for ( int32_t i = 0; i < from.used; i++ ) {

		uint64_t take = ( i < amount.used ? amount.limbs [ i ] : 0 ) + borrow;
		uint64_t have = from.limbs [ i ];

		borrow = have < take ? 1 : 0;
		from.limbs [ i ] = static_cast < uint32_t > ( have + ( borrow << 32 ) - take );

	}

	while ( from.used > 0 && from.limbs [ from.used - 1 ] == 0 )
		from.used--;

}

bool shade::decimal_bit ( const decimal_big& value, int32_t at ) {

	if ( at < 0 || at / 32 >= value.used )
		return false;

	return ( ( value.limbs [ at / 32 ] >> ( at % 32 ) ) & 1 ) != 0;

}

void shade::decimal_divide ( const decimal_big& top, const decimal_big& bottom, decimal_big& quotient, bool& left_over ) {

	decimal_big rest;

	quotient = decimal_big ( );

	for ( int32_t i = decimal_bits ( top ) - 1; i >= 0; i-- ) {

		decimal_shift_up ( rest, 1 );
		decimal_shift_up ( quotient, 1 );

		if ( decimal_bit ( top, i ) ) {

			rest.limbs [ 0 ] |= 1;
			rest.used = stock::max ( rest.used, 1 );

		}

		if ( decimal_compare ( rest, bottom ) >= 0 ) {

			decimal_subtract ( rest, bottom );
			quotient.limbs [ 0 ] |= 1;
			quotient.used = stock::max ( quotient.used, 1 );

		}

	}

	left_over = rest.used != 0;

}

float shade::decimal_round ( const decimal_big& value, int32_t shift, bool sticky, bool& too_large ) {

	int32_t bits = decimal_bits ( value );

	too_large = false;

	if ( bits == 0 )
		return 0.0f;

	int32_t top = bits - 1 - shift;

	if ( top > 127 ) {

		too_large = true;

		return __builtin_bit_cast ( float, 0x7F800000u );

	}

	int32_t keep = top >= -126 ? 24 : 24 - ( -126 - top );
	uint32_t mantissa = 0;

	for ( int32_t i = 0; i < keep; i++ )
		mantissa = ( mantissa << 1 ) | ( decimal_bit ( value, bits - 1 - i ) ? 1u : 0u );

	bool half = keep >= 0 && decimal_bit ( value, bits - 1 - keep );
	bool rest = sticky || keep < 0;

	for ( int32_t i = bits - 2 - keep; i >= 0 && !rest; i-- )
		rest = decimal_bit ( value, i );

	if ( half && ( rest || ( mantissa & 1 ) != 0 ) )
		mantissa++;

	if ( top < -126 )
		return __builtin_bit_cast ( float, mantissa );

	if ( mantissa == ( 1u << 24 ) ) {

		mantissa >>= 1;
		top++;

	}

	if ( top > 127 ) {

		too_large = true;

		return __builtin_bit_cast ( float, 0x7F800000u );

	}

	return __builtin_bit_cast ( float, ( static_cast < uint32_t > ( top + 127 ) << 23 ) | ( mantissa & 0x7FFFFFu ) );

}

bool shade::decimal_read ( const char* letters, int32_t size, float& out ) {

	const double tens [ 23 ] = { 1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22 };
	decimal_big digits;
	uint64_t small = 0;
	int32_t kept = 0;
	int32_t exponent = 0;
	int32_t at = 0;
	bool sticky = false;
	bool point = false;

	for ( ; at < size; at++ ) {

		char letter = letters [ at ];

		if ( letter == '.' && !point ) {

			point = true;

			continue;

		}

		if ( letter < '0' || letter > '9' )
			break;

		if ( kept == 0 && letter == '0' ) {

			exponent -= point ? 1 : 0;

			continue;

		}

		if ( kept < DECIMAL_DIGITS_MOST ) {

			decimal_times_small ( digits, 10, static_cast < uint32_t > ( letter - '0' ) );

			if ( digits.used == 0 && letter != '0' ) {

				digits.limbs [ 0 ] = static_cast < uint32_t > ( letter - '0' );
				digits.used = 1;

			}

			if ( kept < 19 )
				small = small * 10 + static_cast < uint64_t > ( letter - '0' );

			kept++;
			exponent -= point ? 1 : 0;

		} else {

			sticky = sticky || letter != '0';
			exponent += point ? 0 : 1;

		}

	}

	if ( at < size && ( letters [ at ] == 'e' || letters [ at ] == 'E' ) ) {

		int32_t written = 0;
		bool negative = false;

		at++;

		if ( at < size && ( letters [ at ] == '+' || letters [ at ] == '-' ) )
			negative = letters [ at++ ] == '-';

		for ( ; at < size && letters [ at ] >= '0' && letters [ at ] <= '9'; at++ )
			written = stock::min ( written * 10 + ( letters [ at ] - '0' ), 100000 );

		exponent += negative ? -written : written;

	}

	out = 0.0f;

	if ( kept == 0 )
		return true;

	if ( kept <= 19 && !sticky && small < ( 1ull << 53 ) && exponent >= -22 && exponent <= 22 ) {

		double near = static_cast < double > ( small );

		near = exponent >= 0 ? near * tens [ exponent ] : near / tens [ -exponent ];

		if ( near >= 1.2e-38 && near <= 3.4e38 && ( __builtin_bit_cast ( uint64_t, near ) & 0x1FFFFFFFull ) != 0x10000000ull ) {

			out = static_cast < float > ( near );

			return true;

		}

	}

	int32_t magnitude = kept + exponent;
	bool too_large = false;

	if ( magnitude > 40 ) {

		out = __builtin_bit_cast ( float, 0x7F800000u );

		return false;

	}

	if ( magnitude < -46 )
		return true;

	if ( exponent >= 0 ) {

		for ( int32_t i = 0; i < exponent; i++ )
			decimal_times_small ( digits, 10, 0 );

		out = decimal_round ( digits, 0, sticky, too_large );

		return !too_large;

	}

	decimal_big bottom;
	decimal_big quotient;
	bool left_over = false;

	bottom.limbs [ 0 ] = 1;
	bottom.used = 1;

	for ( int32_t i = 0; i < -exponent; i++ )
		decimal_times_small ( bottom, 10, 0 );

	int32_t shift = stock::max ( 0, decimal_bits ( bottom ) - decimal_bits ( digits ) + 64 );

	decimal_shift_up ( digits, shift );
	decimal_divide ( digits, bottom, quotient, left_over );
	out = decimal_round ( quotient, shift, sticky || left_over, too_large );

	return !too_large;

}