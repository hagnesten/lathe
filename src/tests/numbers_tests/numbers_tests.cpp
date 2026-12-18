#include "tests/numbers_tests/numbers_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/numbers/tens/tens.h"
#include "stock/numbers/random/random.h"

uint64_t tests::numbers_next ( uint64_t& state ) {

	state += 0x9E3779B97F4A7C15ull;

	uint64_t mixed = state;

	mixed = ( mixed ^ ( mixed >> 30 ) ) * 0xBF58476D1CE4E5B9ull;
	mixed = ( mixed ^ ( mixed >> 27 ) ) * 0x94D049BB133111EBull;

	return mixed ^ ( mixed >> 31 );

}

int32_t tests::numbers_scaled_order ( const stock::big& a, int32_t a_twos, const stock::big& b, int32_t b_twos ) {

	stock::big left = a;
	stock::big right = b;
	int32_t shared = stock::min ( a_twos, b_twos );

	left.shift ( a_twos - shared );
	right.shift ( b_twos - shared );

	return left.compare ( right );

}

bool tests::numbers_nearest ( const stock::big& digits, int32_t power, uint64_t bits, int32_t mantissa, int32_t least ) {

	uint64_t hidden = 1ull << ( mantissa - 1 );
	uint64_t field = bits >> ( mantissa - 1 );
	uint64_t fraction = bits & ( hidden - 1 );

	if ( field == static_cast < uint64_t > ( 3 - 2 * least ) )
		return fraction == 0 && stock::big_order ( digits, power, hidden * 4 - 1, 1 - least - mantissa ) >= 0;

	uint64_t whole = field != 0 ? fraction | hidden : fraction;
	int32_t exponent = static_cast < int32_t > ( field != 0 ? field : 1 ) + least - mantissa;
	bool even = ( whole & 1 ) == 0;
	int32_t above = stock::big_order ( digits, power, whole * 2 + 1, exponent - 1 );

	if ( above > 0 || ( above == 0 && !even ) )
		return false;

	if ( whole == 0 )
		return true;

	int32_t below = fraction == 0 && field > 1 ? stock::big_order ( digits, power, whole * 4 - 1, exponent - 2 ) : stock::big_order ( digits, power, whole * 2 - 1, exponent - 1 );

	return below > 0 || ( below == 0 && even );

}

void tests::numbers_write_big ( stock::writer& out, const stock::big& value ) {

	uint32_t chunks [ 112 ];
	int32_t count = 0;
	stock::big left = value;

	while ( !left.zero ( ) && count < 112 )
		chunks [ count++ ] = left.divide ( 1000000000u );

	if ( count == 0 ) {

		out.letter ( '0' );

		return;

	}

	out.natural ( chunks [ count - 1 ] );

	for ( int32_t i = count - 2; i >= 0; i-- )
		out.padded ( chunks [ i ], 9, '0' );

}

void tests::numbers_halfway ( uint64_t bits, int32_t mantissa, int32_t least, stock::big& digits, int32_t& power ) {

	uint64_t hidden = 1ull << ( mantissa - 1 );
	uint64_t field = bits >> ( mantissa - 1 );
	uint64_t fraction = bits & ( hidden - 1 );
	uint64_t whole = field != 0 ? fraction | hidden : fraction;
	int32_t twos = static_cast < int32_t > ( field != 0 ? field : 1 ) + least - mantissa - 1;

	digits.set ( whole * 2 + 1 );
	power = 0;

	if ( twos >= 0 ) {

		digits.shift ( twos );

		return;

	}

	digits.multiply_fives ( -twos );
	power = twos;

}

void tests::big_numbers_multiply_shift_and_divide ( check& report ) {

	stock::big fives;
	stock::big wanted;
	stock::big twos;
	stock::big tens;
	stock::writer text;

	fives.set ( 1 );
	fives.multiply_fives ( 27 );
	wanted.set ( 7450580596923828125ull );
	report.same ( fives.compare ( wanted ), 0, "five to the 27th" );
	report.same ( fives.width ( ), 63, "its width in bits" );
	twos.set ( 1 );
	twos.shift ( 128 );
	numbers_write_big ( text, twos );
	report.same ( text.take ( ), "340282366920938463463374607431768211456", "two to the 128th in decimal" );
	report.same ( twos.width ( ), 129, "a shifted one is one bit wider than the shift" );
	twos.shift ( 3 );
	report.same ( twos.divide ( 1u << 31 ), 0, "dividing a power of two leaves nothing" );
	report.same ( twos.width ( ), 101, "dividing takes the bits away" );
	tens.set ( 1000 );
	tens.multiply ( 1000000000u );
	tens.multiply ( 1000000000u );
	tens.multiply ( 1000000000u );
	text.clear ( );
	numbers_write_big ( text, tens );
	report.same ( text.take ( ), "1000000000000000000000000000000", "ten to the 30th" );
	tens.subtract ( 1 );
	text.clear ( );
	numbers_write_big ( text, tens );
	report.same ( text.take ( ), "999999999999999999999999999999", "borrowing runs through every limb" );
	tens.multiply ( 7, 9 );
	report.same ( tens.divide ( 7 ), 2, "multiply with an extra, then divide, gives the remainder" );
	report.same ( fives.compare ( twos ), -1, "fewer limbs sorts first" );
	report.same ( twos.compare ( fives ), 1, "more limbs sorts last" );
	wanted.set ( 1 );
	report.same ( stock::big_order ( wanted, 3, 1000, 0 ), 0, "ten cubed is a thousand" );
	report.same ( stock::big_order ( wanted, -3, 1, -10 ), 1, "a thousandth is more than two to the minus ten" );
	report.same ( stock::big_order ( wanted, -3, 1, -9 ), -1, "a thousandth is less than two to the minus nine" );
	wanted.set ( 5 );
	report.same ( stock::big_order ( wanted, -1, 1, -1 ), 0, "five tenths is a half" );
	wanted.set ( 0 );
	report.expect ( wanted.zero ( ) && wanted.width ( ) == 0, "zero has no limbs" );

}

void tests::tens_table_brackets_every_power ( check& report ) {

	int32_t wrong = 0;
	int32_t loose = 0;

	for ( int32_t power = TENS_LEAST; power <= TENS_MOST; power++ ) {

		const stock::tens_pair& pair = stock::tens_of ( power );
		int32_t twos = stock::tens_exponent ( power );
		stock::big low;
		stock::big high;
		stock::big other;
		int32_t other_twos = power;

		low.limbs [ 0 ] = static_cast < uint32_t > ( pair.low );
		low.limbs [ 1 ] = static_cast < uint32_t > ( pair.low >> 32 );
		low.limbs [ 2 ] = static_cast < uint32_t > ( pair.high );
		low.limbs [ 3 ] = static_cast < uint32_t > ( pair.high >> 32 );
		low.used = 4;
		high = low;
		high.multiply ( 1, 1 );
		other.set ( 1 );

		if ( power >= 0 ) {

			other.multiply_fives ( power );

		} else {

			low.multiply_fives ( -power );
			high.multiply_fives ( -power );

		}

		int32_t under = numbers_scaled_order ( low, twos, other, other_twos );
		int32_t over = numbers_scaled_order ( high, twos, other, other_twos );

		if ( ( pair.high >> 63 ) == 0 || under > 0 || over <= 0 )
			wrong++;

		if ( ( under == 0 ) != stock::tens_exact ( power ) )
			loose++;

	}

	report.same ( wrong, 0, "powers of ten outside their table entry" );
	report.same ( loose, 0, "entries whose exactness is misreported" );

}

void tests::scan_reads_whole_numbers ( check& report ) {

	const numbers_whole wide [ 14 ] = {
		{ "0", 1, true, false, 0 },
		{ "42", 2, true, false, 42 },
		{ "-42", 3, true, false, -42 },
		{ "000123", 6, true, false, 123 },
		{ "12abc", 2, true, false, 12 },
		{ "9223372036854775807", 19, true, false, LATHE_INT64_MOST },
		{ "9223372036854775808", 19, false, true, LATHE_INT64_MOST },
		{ "-9223372036854775808", 20, true, false, LATHE_INT64_LEAST },
		{ "-9223372036854775809", 20, false, true, LATHE_INT64_LEAST },
		{ "99999999999999999999999999", 26, false, true, LATHE_INT64_MOST },
		{ "00000000000000000000000000000000000007", 38, true, false, 7 },
		{ "+5", 0, false, false, -1 },
		{ "-", 0, false, false, -1 },
		{ "", 0, false, false, -1 }
	};

	for ( const numbers_whole& each : wide ) {

		int64_t value = -1;
		stock::scanned got = stock::scan_number ( each.text, stock::length ( each.text ), value );

		report.same ( got.used, each.used, each.text );
		report.expect ( got.fine == each.fine && got.range == each.range, each.text );
		report.same ( value, each.value, each.text );

	}

	const numbers_whole narrow [ 6 ] = {
		{ "2147483647", 10, true, false, LATHE_INT32_MOST },
		{ "2147483648", 10, false, true, LATHE_INT32_MOST },
		{ "-2147483648", 11, true, false, LATHE_INT32_LEAST },
		{ "-2147483649", 11, false, true, LATHE_INT32_LEAST },
		{ "-0", 2, true, false, 0 },
		{ "x", 0, false, false, -1 }
	};

	for ( const numbers_whole& each : narrow ) {

		int32_t value = -1;
		stock::scanned got = stock::scan_number ( each.text, stock::length ( each.text ), value );

		report.same ( got.used, each.used, each.text );
		report.expect ( got.fine == each.fine && got.range == each.range, each.text );
		report.same ( value, each.value, each.text );

	}

	uint64_t large = 1;
	uint32_t small = 1;
	stock::scanned got = stock::scan_natural ( "18446744073709551615", 20, large );

	report.expect ( got.fine && got.used == 20 && large == LATHE_UINT64_MOST, "the largest 64-bit natural" );
	got = stock::scan_natural ( "18446744073709551616", 20, large );
	report.expect ( !got.fine && got.range && got.used == 20 && large == LATHE_UINT64_MOST, "one past the largest 64-bit natural is reported, not wrapped" );
	got = stock::scan_natural ( "4294967295", 10, small );
	report.expect ( got.fine && got.used == 10 && small == LATHE_UINT32_MOST, "the largest 32-bit natural" );
	got = stock::scan_natural ( "4294967296", 10, small );
	report.expect ( !got.fine && got.range && got.used == 10 && small == LATHE_UINT32_MOST, "one past the largest 32-bit natural is reported" );
	small = 77;
	got = stock::scan_natural ( "-1", 2, small );
	report.expect ( !got.fine && !got.range && got.used == 0 && small == 77, "a natural takes no sign and leaves the value alone" );
	got = stock::scan_natural ( "123456", 3, small );
	report.expect ( got.fine && got.used == 3 && small == 123, "reading stops at the given size" );

}

void tests::scan_reads_hex_numbers ( check& report ) {

	uint64_t large = 1;
	uint32_t small = 1;
	int64_t wide = 1;
	int32_t narrow = 1;
	stock::scanned got = stock::scan_hex ( "ff", 2, large );

	report.expect ( got.fine && got.used == 2 && large == 255, "two hex digits" );
	got = stock::scan_hex ( "DeadBeef!", 9, small );
	report.expect ( got.fine && got.used == 8 && small == 0xDEADBEEFu, "both cases, stopping at the first other letter" );
	got = stock::scan_hex ( "FFFFFFFFFFFFFFFF", 16, large );
	report.expect ( got.fine && got.used == 16 && large == LATHE_UINT64_MOST, "sixteen digits fill 64 bits" );
	got = stock::scan_hex ( "10000000000000000", 17, large );
	report.expect ( !got.fine && got.range && got.used == 17 && large == LATHE_UINT64_MOST, "seventeen digits do not fit" );
	got = stock::scan_hex ( "0000000000000000000000ab", 24, large );
	report.expect ( got.fine && got.used == 24 && large == 0xAB, "leading zeros do not count against the width" );
	got = stock::scan_hex ( "100000000", 9, small );
	report.expect ( !got.fine && got.range && small == LATHE_UINT32_MOST, "nine digits do not fit 32 bits" );
	got = stock::scan_hex ( "0x10", 4, small );
	report.expect ( got.fine && got.used == 1 && small == 0, "a prefix is the caller's to skip" );
	got = stock::scan_hex ( "7fffffff", 8, narrow );
	report.expect ( got.fine && narrow == LATHE_INT32_MOST, "the largest signed 32-bit value" );
	got = stock::scan_hex ( "80000000", 8, narrow );
	report.expect ( !got.fine && got.range && narrow == LATHE_INT32_MOST, "a signed value past the top is reported" );
	got = stock::scan_hex ( "-80000000", 9, narrow );
	report.expect ( got.fine && got.used == 9 && narrow == LATHE_INT32_LEAST, "the least signed 32-bit value" );
	got = stock::scan_hex ( "-80000001", 9, narrow );
	report.expect ( !got.fine && got.range && narrow == LATHE_INT32_LEAST, "below the least is reported" );
	got = stock::scan_hex ( "-8000000000000000", 17, wide );
	report.expect ( got.fine && wide == LATHE_INT64_LEAST, "the least signed 64-bit value" );
	got = stock::scan_hex ( "7FFFFFFFFFFFFFFF", 16, wide );
	report.expect ( got.fine && wide == LATHE_INT64_MOST, "the largest signed 64-bit value" );
	wide = 5;
	got = stock::scan_hex ( "g1", 2, wide );
	report.expect ( !got.fine && got.used == 0 && wide == 5, "no hex digit, nothing read" );

}

void tests::scan_reports_how_much_of_a_real_it_used ( check& report ) {

	const numbers_whole cases [ 24 ] = {
		{ "1.5abc", 3, true, false, 0x3FF8000000000000ll },
		{ "1e", 1, true, false, 0x3FF0000000000000ll },
		{ "1e+", 1, true, false, 0x3FF0000000000000ll },
		{ "1e-x", 1, true, false, 0x3FF0000000000000ll },
		{ "1.e5", 1, true, false, 0x3FF0000000000000ll },
		{ "1.", 1, true, false, 0x3FF0000000000000ll },
		{ ".5", 2, true, false, 0x3FE0000000000000ll },
		{ "-.5", 3, true, false, static_cast < int64_t > ( 0xBFE0000000000000ull ) },
		{ "1E2", 3, true, false, 0x4059000000000000ll },
		{ "1e+2,", 4, true, false, 0x4059000000000000ll },
		{ "100e-2 ", 6, true, false, 0x3FF0000000000000ll },
		{ "0.1e1", 5, true, false, 0x3FF0000000000000ll },
		{ "00001.5000", 10, true, false, 0x3FF8000000000000ll },
		{ "inf", 3, true, false, 0x7FF0000000000000ll },
		{ "-inf", 4, true, false, static_cast < int64_t > ( 0xFFF0000000000000ull ) },
		{ "infinity", 3, true, false, 0x7FF0000000000000ll },
		{ "nan", 3, true, false, 0x7FF8000000000000ll },
		{ "0e99999999999999999999", 22, true, false, 0 },
		{ "1e99999999999999999999", 22, true, true, 0x7FF0000000000000ll },
		{ "1e-99999999999999999999", 23, true, true, 0 },
		{ ".", 0, false, false, 7 },
		{ "-nan", 0, false, false, 7 },
		{ "e5", 0, false, false, 7 },
		{ "+1", 0, false, false, 7 }
	};

	for ( const numbers_whole& each : cases ) {

		double value = stock::double_from_bits ( 7 );
		stock::scanned got = stock::scan_real ( each.text, stock::length ( each.text ), value );

		report.same ( got.used, each.used, each.text );
		report.expect ( got.fine == each.fine && got.range == each.range, each.text );
		report.same ( static_cast < int64_t > ( stock::double_bits ( value ) ), each.value, each.text );

	}

	double value = 0;
	stock::scanned got = stock::scan_real ( "12.75", 4, value );

	report.expect ( got.used == 4 && value == 12.7, "reading stops at the given size" );

}

void tests::scan_reads_known_hard_doubles ( check& report ) {

	const numbers_case cases [ 38 ] = {
		{ "0", 0 },
		{ "-0", 0x8000000000000000ull },
		{ "1", 0x3FF0000000000000ull },
		{ "-1", 0xBFF0000000000000ull },
		{ "2", 0x4000000000000000ull },
		{ "0.5", 0x3FE0000000000000ull },
		{ "100", 0x4059000000000000ull },
		{ "-2.5", 0xC004000000000000ull },
		{ "123456789", 0x419D6F3454000000ull },
		{ "0.1", 0x3FB999999999999Aull },
		{ "0.2", 0x3FC999999999999Aull },
		{ "0.3", 0x3FD3333333333333ull },
		{ "0.30000000000000004", 0x3FD3333333333334ull },
		{ "3.141592653589793", 0x400921FB54442D18ull },
		{ "2.718281828459045", 0x4005BF0A8B145769ull },
		{ "1e22", 0x4480F0CF064DD592ull },
		{ "1e23", 0x44B52D02C7E14AF6ull },
		{ "9007199254740992", 0x4340000000000000ull },
		{ "9007199254740993", 0x4340000000000000ull },
		{ "9007199254740994", 0x4340000000000001ull },
		{ "9007199254740995", 0x4340000000000002ull },
		{ "9007199254740993.0000000000000000000000000000001", 0x4340000000000001ull },
		{ "9007199254740992.9999999999999999999999999999999", 0x4340000000000000ull },
		{ "5e-324", 0x0000000000000001ull },
		{ "4.9e-324", 0x0000000000000001ull },
		{ "4.9406564584124654e-324", 0x0000000000000001ull },
		{ "2.4703282292062327e-324", 0x0000000000000000ull },
		{ "2.4703282292062328e-324", 0x0000000000000001ull },
		{ "2.2250738585072009e-308", 0x000FFFFFFFFFFFFFull },
		{ "2.2250738585072011e-308", 0x000FFFFFFFFFFFFFull },
		{ "2.2250738585072012e-308", 0x0010000000000000ull },
		{ "2.2250738585072014e-308", 0x0010000000000000ull },
		{ "1e308", 0x7FE1CCF385EBC8A0ull },
		{ "1.7976931348623157e308", 0x7FEFFFFFFFFFFFFFull },
		{ "1.7976931348623158e308", 0x7FEFFFFFFFFFFFFFull },
		{ "1.7976931348623159e308", 0x7FF0000000000000ull },
		{ "1e309", 0x7FF0000000000000ull },
		{ "-1.8e308", 0xFFF0000000000000ull }
	};

	for ( const numbers_case& each : cases ) {

		double value = 7;
		stock::scanned got = stock::scan_real ( each.text, stock::length ( each.text ), value );

		report.expect ( got.fine && got.used == stock::length ( each.text ), each.text );
		report.same ( static_cast < int64_t > ( stock::double_bits ( value ) ), static_cast < int64_t > ( each.bits ), each.text );

	}

}

void tests::scan_reads_known_hard_floats ( check& report ) {

	const numbers_case cases [ 26 ] = {
		{ "0", 0 },
		{ "-0", 0x80000000u },
		{ "1", 0x3F800000u },
		{ "0.5", 0x3F000000u },
		{ "0.1", 0x3DCCCCCDu },
		{ "0.3", 0x3E99999Au },
		{ "3.14159274", 0x40490FDBu },
		{ "16777216", 0x4B800000u },
		{ "16777217", 0x4B800000u },
		{ "16777218", 0x4B800001u },
		{ "16777219", 0x4B800002u },
		{ "1.000000059604644775390625", 0x3F800000u },
		{ "1.0000000596046447753906250000000000000001", 0x3F800001u },
		{ "1.000000059604644775390624999999", 0x3F800000u },
		{ "1e-45", 0x00000001u },
		{ "1.4e-45", 0x00000001u },
		{ "7e-46", 0x00000000u },
		{ "7.1e-46", 0x00000001u },
		{ "1.1754942e-38", 0x007FFFFFu },
		{ "1.17549435e-38", 0x00800000u },
		{ "3.4028235e38", 0x7F7FFFFFu },
		{ "3.4028235677973366e38", 0x7F7FFFFFu },
		{ "3.4028235677973367e38", 0x7F800000u },
		{ "3.4028236e38", 0x7F800000u },
		{ "1e39", 0x7F800000u },
		{ "-1e-46", 0x80000000u }
	};

	for ( const numbers_case& each : cases ) {

		float value = 7;
		stock::scanned got = stock::scan_real ( each.text, stock::length ( each.text ), value );

		report.expect ( got.fine && got.used == stock::length ( each.text ), each.text );
		report.same ( stock::float_bits ( value ), static_cast < int64_t > ( each.bits ), each.text );

	}

	float value = 0;
	stock::scanned got = stock::scan_real ( "nan", 3, value );

	report.expect ( got.fine && stock::float_bits ( value ) == 0x7FC00000u, "nan reads as the quiet nan" );
	got = stock::scan_real ( "-inf", 4, value );
	report.expect ( got.fine && !got.range && stock::float_bits ( value ) == 0xFF800000u, "a written infinity is not a range error" );
	got = stock::scan_real ( "1e39", 4, value );
	report.expect ( got.fine && got.range, "a finite number too large for the type sets range" );

}

void tests::scan_rounds_random_decimals_to_the_nearest ( check& report ) {

	uint64_t state = 77;
	int32_t wrong = 0;

	for ( int32_t round = 0; round < 60000 && wrong == 0; round++ ) {

		int32_t shape = round % 4;
		int32_t count = 1 + static_cast < int32_t > ( numbers_next ( state ) % ( shape == 0 ? 15 : shape == 1 ? 19 : shape == 2 ? 45 : 22 ) );
		int32_t spread = shape == 0 ? 30 : 350;
		int32_t exponent = static_cast < int32_t > ( numbers_next ( state ) % ( 2 * spread + 1 ) ) - spread;
		int32_t point = static_cast < int32_t > ( numbers_next ( state ) % ( count + 1 ) );
		stock::writer text;
		stock::big digits;

		if ( point == 0 )
			text.add ( "0." );

		for ( int32_t i = 0; i < count; i++ ) {

			uint32_t digit = static_cast < uint32_t > ( numbers_next ( state ) % 10 );

			if ( i == 0 && shape != 3 && digit == 0 )
				digit = 7;

			if ( i == point && i > 0 )
				text.letter ( '.' );

			text.letter ( static_cast < char > ( '0' + digit ) );
			digits.multiply ( 10, digit );

		}

		if ( exponent != 0 || ( round & 8 ) != 0 )
			text.letter ( ( round & 16 ) != 0 ? 'E' : 'e' ).number ( exponent );

		int32_t power = exponent - ( count - point );
		double wide = 0;
		float narrow = 0;
		stock::scanned first = stock::scan_real ( text.get ( ), text.size ( ), wide );
		stock::scanned second = stock::scan_real ( text.get ( ), text.size ( ), narrow );

		if ( !first.fine || first.used != text.size ( ) || !numbers_nearest ( digits, power, stock::double_bits ( wide ), 53, -1022 ) ) {

			report.expect ( false, text.get ( ) );
			wrong++;

		}

		if ( !second.fine || second.used != text.size ( ) || !numbers_nearest ( digits, power, stock::float_bits ( narrow ), 24, -126 ) ) {

			report.expect ( false, text.get ( ) );
			wrong++;

		}

	}

	report.same ( wrong, 0, "decimals read to something other than the nearest value" );

}

void tests::scan_breaks_exact_ties_to_even ( check& report ) {

	uint64_t state = 4242;
	int32_t wrong = 0;

	for ( int32_t round = 0; round < 1000 && wrong == 0; round++ ) {

		bool narrow = ( round & 1 ) != 0;
		int32_t mantissa = narrow ? 24 : 53;
		int32_t least = narrow ? -126 : -1022;
		uint64_t bits = numbers_next ( state ) & ( narrow ? 0x7FFFFFFFull : 0x7FFFFFFFFFFFFFFFull );
		uint64_t top = static_cast < uint64_t > ( 3 - 2 * least ) << ( mantissa - 1 );

		if ( bits >= top || round % 8 < 2 )
			bits &= ( 1ull << ( mantissa - 1 ) ) - 1;

		stock::big half;
		int32_t power = 0;

		numbers_halfway ( bits, mantissa, least, half, power );

		for ( int32_t side = -1; side <= 1; side++ ) {

			stock::big digits = half;
			stock::writer text;
			uint64_t wanted = side < 0 ? bits : side > 0 ? bits + 1 : bits + ( bits & 1 );
			uint64_t got = 0;
			stock::scanned read;

			if ( side != 0 )
				digits.multiply ( 10, side > 0 ? 1 : 0 );

			if ( side < 0 )
				digits.subtract ( 1 );

			numbers_write_big ( text, digits );
			text.letter ( 'e' ).number ( side != 0 ? power - 1 : power );

			if ( narrow ) {

				float value = 0;

				read = stock::scan_real ( text.get ( ), text.size ( ), value );
				got = stock::float_bits ( value );

			} else {

				double value = 0;

				read = stock::scan_real ( text.get ( ), text.size ( ), value );
				got = stock::double_bits ( value );

			}

			if ( !read.fine || read.used != text.size ( ) || got != wanted ) {

				stock::writer line;

				line.add ( narrow ? "float " : "double " ).hex ( bits, 0 ).add ( " side " ).number ( side ).add ( " read as " ).hex ( got, 0 );
				report.expect ( false, line.get ( ) );
				wrong++;

			}

		}

	}

	report.same ( wrong, 0, "halfway decimals read to the wrong neighbor" );

}

void tests::scan_handles_very_long_digit_strings ( check& report ) {

	stock::writer text;
	double value = 0;
	float narrow = 0;

	text.letter ( '1' ).repeat ( '0', 1000 ).add ( "e-1000" );

	stock::scanned got = stock::scan_real ( text.get ( ), text.size ( ), value );

	report.expect ( got.fine && got.used == text.size ( ) && value == 1.0, "a one with a thousand zeros, scaled back down" );
	text.clear ( );
	text.add ( "0." ).repeat ( '0', 1000 ).add ( "1e1001" );
	got = stock::scan_real ( text.get ( ), text.size ( ), value );
	report.expect ( got.fine && got.used == text.size ( ) && value == 1.0, "a thousand leading zeros, scaled back up" );
	text.clear ( );
	text.add ( "9007199254740993." ).repeat ( '0', 900 );
	got = stock::scan_real ( text.get ( ), text.size ( ), value );
	report.same ( static_cast < int64_t > ( stock::double_bits ( value ) ), 0x4340000000000000ll, "a tie with nine hundred zeros after it is still a tie" );
	text.letter ( '1' );
	got = stock::scan_real ( text.get ( ), text.size ( ), value );
	report.same ( static_cast < int64_t > ( stock::double_bits ( value ) ), 0x4340000000000001ll, "a one past nine hundred zeros breaks the tie upward" );

	stock::big half;
	int32_t power = 0;

	numbers_halfway ( 0, 53, -1022, half, power );
	text.clear ( );
	numbers_write_big ( text, half );

	int32_t digits = text.size ( );

	text.letter ( 'e' ).number ( power );
	got = stock::scan_real ( text.get ( ), text.size ( ), value );
	report.expect ( got.fine && got.range && stock::double_bits ( value ) == 0, "half of the smallest double reads as zero" );
	text.clear ( );
	numbers_write_big ( text, half );
	text.repeat ( '0', 200 ).letter ( '1' ).letter ( 'e' ).number ( power - 201 );
	got = stock::scan_real ( text.get ( ), text.size ( ), value );
	report.expect ( got.fine && !got.range && stock::double_bits ( value ) == 1, "a hair more than half of it reads as the smallest double" );
	report.expect ( digits > 700, "the halfway point has hundreds of digits" );
	text.clear ( );
	text.repeat ( '9', 5000 );
	got = stock::scan_real ( text.get ( ), text.size ( ), value );
	report.expect ( got.fine && got.range && got.used == 5000 && stock::double_bits ( value ) == 0x7FF0000000000000ull, "five thousand nines overflow to infinity" );
	got = stock::scan_real ( text.get ( ), text.size ( ), narrow );
	report.expect ( got.fine && got.range && stock::float_bits ( narrow ) == 0x7F800000u, "and for a float" );
	text.clear ( );
	text.add ( "-0." ).repeat ( '0', 5000 ).letter ( '1' );
	got = stock::scan_real ( text.get ( ), text.size ( ), value );
	report.expect ( got.fine && got.range && stock::double_bits ( value ) == 0x8000000000000000ull, "five thousand zeros underflow to negative zero" );
	text.clear ( );
	text.letter ( '1' ).repeat ( '0', 308 );
	got = stock::scan_real ( text.get ( ), text.size ( ), value );
	report.same ( static_cast < int64_t > ( stock::double_bits ( value ) ), 0x7FE1CCF385EBC8A0ll, "ten to the 308th written out in full" );
	text.letter ( '0' );
	got = stock::scan_real ( text.get ( ), text.size ( ), value );
	report.expect ( got.range && stock::double_bits ( value ) == 0x7FF0000000000000ull, "one more zero overflows" );
	text.clear ( );
	text.repeat ( '0', 3000 ).add ( "2.5" ).repeat ( '0', 3000 );
	got = stock::scan_real ( text.get ( ), text.size ( ), value );
	report.expect ( got.fine && got.used == text.size ( ) && value == 2.5, "zeros on both sides change nothing" );

}

void tests::random_follows_the_pcg_reference ( check& report ) {

	stock::random_state from = stock::random_seeded ( 42, 54 );
	const uint32_t known [ 6 ] = { 0xA15C02B7u, 0x7B47F409u, 0xBA1D3330u, 0x83D2F293u, 0xBFA4784Bu, 0xCBED606Eu };
	bool same = true;

	for ( int32_t i = 0; i < 6; i++ )
		same = same && stock::random_next ( from ) == known [ i ];

	report.expect ( same, "seed 42 on stream 54 gives the published PCG32 numbers" );

	stock::random_state a = stock::random_seeded ( 7 );
	stock::random_state b = stock::random_seeded ( 7 );
	stock::random_state c = stock::random_seeded ( 7, 1 );
	int32_t matching = 0;
	int32_t crossing = 0;

	for ( int32_t i = 0; i < 1000; i++ ) {

		uint32_t first = stock::random_next ( a );

		matching += first == stock::random_next ( b ) ? 1 : 0;
		crossing += first == stock::random_next ( c ) ? 1 : 0;

	}

	report.same ( matching, 1000, "the same seed repeats" );
	report.expect ( crossing < 3, "another stream gives other numbers" );

}

void tests::random_draws_are_fair_and_in_range ( check& report ) {

	stock::random_state from = stock::random_seeded ( 2026 );
	const uint32_t bounds [ 6 ] = { 0, 1, 2, 7, 1000, 0x80000001u };
	bool inside = true;

	for ( uint32_t bound : bounds )
		for ( int32_t i = 0; i < 2000; i++ )
			inside = inside && stock::random_below ( from, bound ) < ( bound > 1 ? bound : 1 );

	report.expect ( inside, "draws stay below their bound, and bounds of 0 and 1 give 0" );

	int32_t buckets [ 6 ] = { };

	for ( int32_t i = 0; i < 60000; i++ )
		buckets [ stock::random_below ( from, 6 ) ]++;

	bool even = true;

	for ( int32_t count : buckets )
		even = even && count > 9500 && count < 10500;

	report.expect ( even, "six faces come up evenly" );

	bool seen [ 7 ] = { };
	bool within = true;

	for ( int32_t i = 0; i < 1000; i++ ) {

		int32_t got = stock::random_range ( from, -3, 3 );

		within = within && got >= -3 && got <= 3;

		if ( got >= -3 && got <= 3 )
			seen [ got + 3 ] = true;

	}

	bool every = true;

	for ( bool one : seen )
		every = every && one;

	report.expect ( within && every, "a range includes both ends and everything between" );
	report.same ( stock::random_range ( from, 5, 5 ), 5, "a range of one value gives that value" );

	double total = 0.0;
	bool below_one = true;

	for ( int32_t i = 0; i < 100000; i++ ) {

		float unit = stock::random_unit ( from );

		below_one = below_one && unit >= 0.0f && unit < 1.0f;
		total += unit;

	}

	report.expect ( below_one, "unit draws stay in [0, 1)" );
	report.expect ( stock::abs ( total / 100000.0 - 0.5 ) < 0.01, "unit draws average one half" );

	float between = stock::random_between ( from, -2.0f, 6.0f );

	report.expect ( between >= -2.0f && between < 6.0f, "draws between two values stay between them" );

}

void tests::numbers_tests ( suite& into ) {

	into.add ( "big_numbers_multiply_shift_and_divide", big_numbers_multiply_shift_and_divide );
	into.add ( "tens_table_brackets_every_power", tens_table_brackets_every_power );
	into.add ( "scan_reads_whole_numbers", scan_reads_whole_numbers );
	into.add ( "scan_reads_hex_numbers", scan_reads_hex_numbers );
	into.add ( "scan_reports_how_much_of_a_real_it_used", scan_reports_how_much_of_a_real_it_used );
	into.add ( "scan_reads_known_hard_doubles", scan_reads_known_hard_doubles );
	into.add ( "scan_reads_known_hard_floats", scan_reads_known_hard_floats );
	into.add ( "scan_rounds_random_decimals_to_the_nearest", scan_rounds_random_decimals_to_the_nearest );
	into.add ( "scan_breaks_exact_ties_to_even", scan_breaks_exact_ties_to_even );
	into.add ( "scan_handles_very_long_digit_strings", scan_handles_very_long_digit_strings );
	into.add ( "random_follows_the_pcg_reference", random_follows_the_pcg_reference );
	into.add ( "random_draws_are_fair_and_in_range", random_draws_are_fair_and_in_range );

}