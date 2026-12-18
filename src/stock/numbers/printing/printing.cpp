#include "stock/numbers/printing/printing.h"
#include "stock/numbers/tens/tens.h"
#include "stock/numbers/big/big.h"
#include "stock/essentials/bits/bits.h"
#include "stock/essentials/check/check.h"
#include "stock/math/scalar/scalar.h"

int32_t stock::print_log10_two ( int32_t power ) {

	return static_cast < int32_t > ( ( static_cast < int64_t > ( power ) * 78913 ) >> 18 );

}

int32_t stock::print_digit_count ( uint64_t value ) {

	int32_t count = 1;

	for ( ; value >= 10; value /= 10 )
		count++;

	return count;

}

uint64_t stock::print_window ( const uint64_t* words, int32_t at ) {

	int32_t word = at >> 6;
	int32_t inside = at & 63;

	if ( inside == 0 )
		return words [ word ];

	return ( words [ word ] >> inside ) | ( words [ word + 1 ] << ( 64 - inside ) );

}

stock::print_scaled stock::print_scale ( uint64_t bound, int32_t twos, int32_t tens ) {

	int32_t power = -tens;
	const tens_pair& ten = tens_of ( power );
	int32_t shift = -( twos + tens_exponent ( power ) );
	uint64_t carried = 0;
	uint64_t top = 0;
	uint64_t words [ 4 ] = { };

	words [ 0 ] = multiply_wide ( bound, ten.low, carried );
	words [ 1 ] = multiply_wide ( bound, ten.high, top ) + carried;
	words [ 2 ] = top + ( words [ 1 ] < carried ? 1 : 0 );

	LATHE_CHECK ( shift >= 64 && shift <= 191 );

	print_scaled made;

	made.whole = print_window ( words, shift );

	if ( tens_exact ( power ) ) {

		made.exact = true;

		for ( int32_t at = 0; at < shift && made.exact; at += 64 ) {

			uint64_t piece = print_window ( words, at );

			if ( shift - at < 64 )
				piece &= ( 1ull << ( shift - at ) ) - 1;

			made.exact = piece == 0;

		}

		return made;

	}

	uint64_t fraction = print_window ( words, shift - 64 );

	if ( fraction >= 4 && fraction <= LATHE_UINT64_MOST - 4 )
		return made;

	big digits;

	digits.set ( made.whole );

	int32_t order = big_order ( digits, tens, bound, twos );

	if ( order == 0 ) {

		made.exact = true;

		return made;

	}

	if ( order > 0 ) {

		made.whole--;

		return made;

	}

	digits.set ( made.whole + 1 );
	order = big_order ( digits, tens, bound, twos );

	if ( order <= 0 ) {

		made.whole++;
		made.exact = order == 0;

	}

	return made;

}

stock::print_digits stock::print_shortest ( uint64_t mantissa, int32_t twos, bool lower_closer ) {

	bool accept = ( mantissa & 1 ) == 0;
	int32_t tens = print_log10_two ( twos ) - 2;
	print_scaled middle = print_scale ( mantissa * 4, twos - 2, tens );
	print_scaled upper = print_scale ( mantissa * 4 + 2, twos - 2, tens );
	print_scaled lower = print_scale ( mantissa * 4 - ( lower_closer ? 1 : 2 ), twos - 2, tens );
	uint64_t near = middle.whole;
	uint64_t high = upper.whole - ( !accept && upper.exact ? 1 : 0 );
	uint64_t low = lower.whole;
	bool low_zeros = accept && lower.exact;
	bool near_zeros = middle.exact;
	uint64_t dropped = 0;

	while ( high / 10 > low / 10 ) {

		low_zeros = low_zeros && low % 10 == 0;
		near_zeros = near_zeros && dropped == 0;
		dropped = near % 10;
		near /= 10;
		high /= 10;
		low /= 10;
		tens++;

	}

	if ( low_zeros ) {

		while ( low % 10 == 0 ) {

			near_zeros = near_zeros && dropped == 0;
			dropped = near % 10;
			near /= 10;
			high /= 10;
			low /= 10;
			tens++;

		}

	}

	if ( near_zeros && dropped == 5 && near % 2 == 0 )
		dropped = 4;

	print_digits found;

	found.digits = near + ( ( near == low && !low_zeros ) || dropped >= 5 ? 1 : 0 );
	found.exponent = tens;

	while ( found.digits != 0 && found.digits % 10 == 0 ) {

		found.digits /= 10;
		found.exponent++;

	}

	return found;

}

stock::print_digits stock::print_split ( uint64_t bits, int32_t mantissa, int32_t least, int32_t width ) {

	uint64_t hidden = 1ull << ( mantissa - 1 );
	uint64_t fraction = bits & ( hidden - 1 );
	int32_t field = static_cast < int32_t > ( ( bits >> ( mantissa - 1 ) ) & ( ( 1ull << ( width - mantissa ) ) - 1 ) );
	int32_t top = static_cast < int32_t > ( ( 1ull << ( width - mantissa ) ) - 1 );
	bool negative = ( ( bits >> ( width - 1 ) ) & 1 ) != 0;
	print_digits found;

	if ( field == top ) {

		found.undefined = fraction != 0;
		found.infinite = fraction == 0;
		found.negative = negative && fraction == 0;

		return found;

	}

	if ( field == 0 && fraction == 0 ) {

		found.negative = negative;

		return found;

	}

	if ( field == 0 )
		found = print_shortest ( fraction, least, false );
	else
		found = print_shortest ( fraction | hidden, least + field - 1, fraction == 0 && field > 1 );

	found.negative = negative;

	return found;

}

stock::print_digits stock::shortest ( double value ) {

	return print_split ( double_bits ( value ), PRINT_DOUBLE_BITS, PRINT_DOUBLE_LEAST, 64 );

}

stock::print_digits stock::shortest ( float value ) {

	return print_split ( float_bits ( value ), PRINT_FLOAT_BITS, PRINT_FLOAT_LEAST, 32 );

}

int32_t stock::print_text ( const print_digits& found, char* into ) {

	int32_t at = 0;

	if ( found.undefined ) {

		into [ at++ ] = 'n';
		into [ at++ ] = 'a';
		into [ at++ ] = 'n';
		into [ at ] = 0;

		return at;

	}

	if ( found.negative )
		into [ at++ ] = '-';

	if ( found.infinite ) {

		into [ at++ ] = 'i';
		into [ at++ ] = 'n';
		into [ at++ ] = 'f';
		into [ at ] = 0;

		return at;

	}

	char digits [ 20 ];
	int32_t count = print_digit_count ( found.digits );
	uint64_t left = found.digits;

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		digits [ i ] = static_cast < char > ( '0' + left % 10 );
		left /= 10;

	}

	int32_t point = found.digits == 0 ? 0 : found.exponent + count - 1;

	if ( point < PRINT_PLAIN_LEAST || point > PRINT_PLAIN_MOST ) {

		into [ at++ ] = digits [ 0 ];

		if ( count > 1 ) {

			into [ at++ ] = '.';

			for ( int32_t i = 1; i < count; i++ )
				into [ at++ ] = digits [ i ];

		}

		into [ at++ ] = 'e';

		if ( point < 0 )
			into [ at++ ] = '-';

		int32_t size = print_digit_count ( static_cast < uint64_t > ( point < 0 ? -point : point ) );
		int32_t rest = point < 0 ? -point : point;

		for ( int32_t i = size - 1; i >= 0; i-- ) {

			into [ at + i ] = static_cast < char > ( '0' + rest % 10 );
			rest /= 10;

		}

		at += size;
		into [ at ] = 0;

		return at;

	}

	if ( found.digits == 0 || found.exponent >= 0 ) {

		for ( int32_t i = 0; i < count; i++ )
			into [ at++ ] = digits [ i ];

		for ( int32_t i = 0; found.digits != 0 && i < found.exponent; i++ )
			into [ at++ ] = '0';

		into [ at++ ] = '.';
		into [ at++ ] = '0';

	} else if ( point >= 0 ) {

		for ( int32_t i = 0; i < count; i++ ) {

			if ( i == point + 1 )
				into [ at++ ] = '.';

			into [ at++ ] = digits [ i ];

		}

	} else {

		into [ at++ ] = '0';
		into [ at++ ] = '.';

		for ( int32_t i = 0; i < -point - 1; i++ )
			into [ at++ ] = '0';

		for ( int32_t i = 0; i < count; i++ )
			into [ at++ ] = digits [ i ];

	}

	into [ at ] = 0;

	return at;

}

int32_t stock::print_real ( double value, char* into ) {

	return print_text ( shortest ( value ), into );

}

int32_t stock::print_real ( float value, char* into ) {

	return print_text ( shortest ( value ), into );

}