#include "tests/printing_tests/printing_tests.h"
#include "tests/numbers_tests/numbers_tests.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/numbers/big/big.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

tests::printing_value tests::printing_exact ( uint64_t bits, int32_t mantissa, int32_t least, int32_t width ) {

	uint64_t hidden = 1ull << ( mantissa - 1 );
	uint64_t fraction = bits & ( hidden - 1 );
	int32_t field = static_cast < int32_t > ( ( bits >> ( mantissa - 1 ) ) & ( ( 1ull << ( width - mantissa ) ) - 1 ) );
	printing_value made;

	made.mantissa = field == 0 ? fraction : fraction | hidden;
	made.twos = field == 0 ? least : least + field - 1;

	return made;

}

bool tests::printing_reads_back ( const char* letters, int32_t size, uint64_t bits, bool narrow ) {

	if ( narrow ) {

		float value = 0;
		stock::scanned got = stock::scan_real ( letters, size, value );
		uint32_t found = stock::float_bits ( value );

		if ( !got.fine || got.used != size )
			return false;

		if ( stock::is_nan ( stock::float_from_bits ( static_cast < uint32_t > ( bits ) ) ) )
			return stock::is_nan ( value );

		return found == bits;

	}

	double value = 0;
	stock::scanned got = stock::scan_real ( letters, size, value );

	if ( !got.fine || got.used != size )
		return false;

	if ( stock::is_nan ( stock::double_from_bits ( bits ) ) )
		return stock::is_nan ( value );

	return stock::double_bits ( value ) == bits;

}

bool tests::printing_shortest_and_nearest ( uint64_t bits, bool narrow ) {

	stock::print_digits found = narrow ? stock::shortest ( stock::float_from_bits ( static_cast < uint32_t > ( bits ) ) ) : stock::shortest ( stock::double_from_bits ( bits ) );

	if ( found.infinite || found.undefined || found.digits == 0 )
		return true;

	uint64_t magnitude = narrow ? bits & 0x7FFFFFFFull : bits & 0x7FFFFFFFFFFFFFFFull;
	uint64_t shorter = found.digits / 10;

	for ( uint64_t near = shorter == 0 ? 1 : shorter - 1; shorter != 0 && near <= shorter + 1; near++ ) {

		stock::writer text;

		text.natural ( near ).letter ( 'e' ).number ( found.exponent + 1 );

		if ( printing_reads_back ( text.get ( ), text.size ( ), magnitude, narrow ) )
			return false;

	}

	printing_value exact = narrow ? printing_exact ( magnitude, 24, -149, 32 ) : printing_exact ( magnitude, 53, -1074, 64 );
	bool even = ( found.digits & 1 ) == 0;

	for ( int32_t side = -1; side <= 1; side += 2 ) {

		uint64_t other = found.digits + static_cast < uint64_t > ( side );

		if ( other == 0 )
			continue;

		stock::writer text;

		text.natural ( other ).letter ( 'e' ).number ( found.exponent );

		if ( !printing_reads_back ( text.get ( ), text.size ( ), magnitude, narrow ) )
			continue;

		stock::big middle;

		middle.set ( found.digits * 2 + static_cast < uint64_t > ( side ) );

		int32_t order = stock::big_order ( middle, found.exponent, exact.mantissa, exact.twos + 1 );

		if ( order == 0 && !even )
			return false;

		if ( side > 0 && order < 0 )
			return false;

		if ( side < 0 && order > 0 )
			return false;

	}

	return true;

}

void tests::print_scale_finds_the_decimal_exponent ( check& report ) {

	stock::big one;
	int32_t wrong = 0;

	one.set ( 1 );

	for ( int32_t power = -1200; power <= 1200; power++ ) {

		int32_t tens = stock::print_log10_two ( power );

		if ( stock::big_order ( one, tens, 1, power ) > 0 || stock::big_order ( one, tens + 1, 1, power ) <= 0 )
			wrong++;

	}

	report.same ( wrong, 0, "powers of two whose decimal exponent is wrong" );
	report.same ( stock::print_digit_count ( 0 ), 1, "zero has one digit" );
	report.same ( stock::print_digit_count ( 9 ), 1, "nine has one digit" );
	report.same ( stock::print_digit_count ( 10 ), 2, "ten has two" );
	report.same ( stock::print_digit_count ( LATHE_UINT64_MOST ), 20, "the largest natural has twenty" );

}

void tests::print_writes_known_doubles ( check& report ) {

	const printing_case cases [ 34 ] = {
		{ "0", "0.0" },
		{ "-0", "-0.0" },
		{ "1", "1.0" },
		{ "-1", "-1.0" },
		{ "100", "100.0" },
		{ "-2.5", "-2.5" },
		{ "0.1", "0.1" },
		{ "0.3", "0.3" },
		{ "0.30000000000000004", "0.30000000000000004" },
		{ "3.141592653589793", "3.141592653589793" },
		{ "123456.789", "123456.789" },
		{ "5e-324", "5e-324" },
		{ "4.9406564584124654e-324", "5e-324" },
		{ "1e-323", "1e-323" },
		{ "2.225073858507201e-308", "2.225073858507201e-308" },
		{ "2.2250738585072014e-308", "2.2250738585072014e-308" },
		{ "1.7976931348623157e308", "1.7976931348623157e308" },
		{ "9007199254740992", "9007199254740992.0" },
		{ "9007199254740993", "9007199254740992.0" },
		{ "9007199254740994", "9007199254740994.0" },
		{ "1234567890123456789", "1234567890123456800.0" },
		{ "1e20", "100000000000000000000.0" },
		{ "1e21", "1e21" },
		{ "1e22", "1e22" },
		{ "1e23", "1e23" },
		{ "1.5e300", "1.5e300" },
		{ "0.000001", "0.000001" },
		{ "0.0000025", "0.0000025" },
		{ "0.0000001", "1e-7" },
		{ "-1.25e-7", "-1.25e-7" },
		{ "inf", "inf" },
		{ "-inf", "-inf" },
		{ "nan", "nan" },
		{ "2.5e-5", "0.000025" }
	};

	for ( const printing_case& each : cases ) {

		double value = 0;
		char made [ PRINT_REAL_ROOM ];

		stock::scan_real ( each.given, stock::length ( each.given ), value );

		int32_t size = stock::print_real ( value, made );

		report.same ( stock::text ( made, size ), each.wanted, each.given );

	}

	char made [ PRINT_REAL_ROOM ];

	report.same ( stock::text ( made, stock::print_real ( stock::double_from_bits ( 0xFFF8000000000001ull ), made ) ), "nan", "a negative nan with a payload is plain nan" );

}

void tests::print_writes_known_floats ( check& report ) {

	const printing_case cases [ 14 ] = {
		{ "0", "0.0" },
		{ "-0", "-0.0" },
		{ "1", "1.0" },
		{ "0.1", "0.1" },
		{ "0.3", "0.3" },
		{ "3.14159274", "3.1415927" },
		{ "16777216", "16777216.0" },
		{ "16777217", "16777216.0" },
		{ "1e10", "10000000000.0" },
		{ "3.4028235e38", "3.4028235e38" },
		{ "1e-45", "1e-45" },
		{ "1.17549435e-38", "1.1754944e-38" },
		{ "-inf", "-inf" },
		{ "0.2", "0.2" }
	};

	for ( const printing_case& each : cases ) {

		float value = 0;
		char made [ PRINT_REAL_ROOM ];

		stock::scan_real ( each.given, stock::length ( each.given ), value );

		int32_t size = stock::print_real ( value, made );

		report.same ( stock::text ( made, size ), each.wanted, each.given );

	}

}

void tests::print_round_trips_random_doubles ( check& report ) {

	uint64_t state = 1234567;
	int32_t wrong = 0;
	int32_t loose = 0;
	int32_t longest = 0;

	for ( int32_t round = 0; round < 1000000; round++ ) {

		uint64_t bits = numbers_next ( state );
		char made [ PRINT_REAL_ROOM ];
		int32_t size = stock::print_real ( stock::double_from_bits ( bits ), made );

		longest = stock::max ( longest, size );

		if ( !printing_reads_back ( made, size, bits, false ) ) {

			if ( wrong++ < 5 )
				report.expect ( false, made );

		}

		if ( ( round & 15 ) == 0 && !printing_shortest_and_nearest ( bits, false ) ) {

			if ( loose++ < 5 )
				report.expect ( false, made );

		}

	}

	report.same ( wrong, 0, "doubles that did not read back to the same bits" );
	report.same ( loose, 0, "doubles not written with the shortest, nearest digits" );
	report.expect ( longest < PRINT_REAL_ROOM, "every text fits the room" );

}

void tests::print_round_trips_random_floats ( check& report ) {

	uint64_t state = 7654321;
	int32_t wrong = 0;
	int32_t loose = 0;

	for ( int32_t round = 0; round < 1000000; round++ ) {

		uint32_t bits = static_cast < uint32_t > ( numbers_next ( state ) >> 32 );
		char made [ PRINT_REAL_ROOM ];
		int32_t size = stock::print_real ( stock::float_from_bits ( bits ), made );

		if ( !printing_reads_back ( made, size, bits, true ) ) {

			if ( wrong++ < 5 )
				report.expect ( false, made );

		}

		if ( ( round & 15 ) == 0 && !printing_shortest_and_nearest ( bits, true ) ) {

			if ( loose++ < 5 )
				report.expect ( false, made );

		}

	}

	report.same ( wrong, 0, "floats that did not read back to the same bits" );
	report.same ( loose, 0, "floats not written with the shortest, nearest digits" );

}

void tests::print_round_trips_powers_of_two_and_ten ( check& report ) {

	int32_t wrong = 0;

	for ( int32_t power = -1074; power <= 1023; power++ ) {

		uint64_t bits = power < -1022 ? 1ull << ( power + 1074 ) : static_cast < uint64_t > ( power + 1023 ) << 52;
		char made [ PRINT_REAL_ROOM ];
		int32_t size = stock::print_real ( stock::double_from_bits ( bits ), made );

		if ( !printing_reads_back ( made, size, bits, false ) || !printing_shortest_and_nearest ( bits, false ) )
			wrong++;

	}

	for ( int32_t power = -149; power <= 127; power++ ) {

		uint64_t bits = power < -126 ? 1ull << ( power + 149 ) : static_cast < uint64_t > ( power + 127 ) << 23;
		char made [ PRINT_REAL_ROOM ];
		int32_t size = stock::print_real ( stock::float_from_bits ( static_cast < uint32_t > ( bits ) ), made );

		if ( !printing_reads_back ( made, size, bits, true ) || !printing_shortest_and_nearest ( bits, true ) )
			wrong++;

	}

	report.same ( wrong, 0, "powers of two that did not come back" );

	int32_t loose = 0;

	for ( int32_t power = -323; power <= 308; power++ ) {

		stock::writer text;
		double value = 0;

		text.add ( "1e" ).number ( power );
		stock::scan_real ( text.get ( ), text.size ( ), value );

		stock::print_digits found = stock::shortest ( value );

		if ( found.digits != 1 || found.exponent != power )
			loose++;

	}

	for ( int32_t power = -45; power <= 38; power++ ) {

		stock::writer text;
		float value = 0;

		text.add ( "1e" ).number ( power );
		stock::scan_real ( text.get ( ), text.size ( ), value );

		stock::print_digits found = stock::shortest ( value );

		if ( found.digits != 1 || found.exponent != power )
			loose++;

	}

	report.same ( loose, 0, "powers of ten not written as a single one" );

}

void tests::print_picks_the_shortest_and_nearest_digits ( check& report ) {

	uint64_t state = 99;
	int32_t wrong = 0;

	for ( int32_t round = 0; round < 20000; round++ ) {

		uint64_t start = numbers_next ( state ) & 0x7FEFFFFFFFFFFFFFull;
		uint64_t bits = round < 10000 ? start & 0x800FFFFFFFFFFFFFull : start;

		if ( round % 3 == 0 )
			bits &= 0xFFF0000000000000ull | ( numbers_next ( state ) & 0xF );

		if ( !printing_shortest_and_nearest ( bits, false ) || !printing_shortest_and_nearest ( bits + 1, false ) )
			wrong++;

	}

	report.same ( wrong, 0, "doubles near a power of two or in the subnormals written badly" );

	stock::print_digits found = stock::shortest ( 9007199254740993.0 );

	report.expect ( found.digits == 9007199254740992ull && found.exponent == 0, "2 to the 53rd needs all its digits" );
	found = stock::shortest ( 0.1 );
	report.expect ( found.digits == 1 && found.exponent == -1, "a tenth is one digit" );
	found = stock::shortest ( 5e-324 );
	report.expect ( found.digits == 5 && found.exponent == -324, "the smallest double is five" );
	found = stock::shortest ( 1.7976931348623157e308 );
	report.expect ( found.digits == 17976931348623157ull && found.exponent == 292, "the largest double has seventeen digits" );

}

void tests::writer_writes_shortest_reals ( check& report ) {

	stock::writer out;

	out.real ( 0.1 ).letter ( ' ' ).real ( 1.0f / 3.0f ).letter ( ' ' ).real ( -1e100 ).letter ( ' ' ).real ( 2.0 ).letter ( ' ' ).real ( 0.1f );
	report.same ( out.take ( ), "0.1 0.33333334 -1e100 2.0 0.1", "doubles and floats, shortest first" );
	out.clear ( );
	out.fixed ( 2.5, 1 );
	report.same ( out.take ( ), "2.5", "fixed still works" );

}

void tests::printing_tests ( suite& into ) {

	into.add ( "print_scale_finds_the_decimal_exponent", print_scale_finds_the_decimal_exponent );
	into.add ( "print_writes_known_doubles", print_writes_known_doubles );
	into.add ( "print_writes_known_floats", print_writes_known_floats );
	into.add ( "print_round_trips_random_doubles", print_round_trips_random_doubles );
	into.add ( "print_round_trips_random_floats", print_round_trips_random_floats );
	into.add ( "print_round_trips_powers_of_two_and_ten", print_round_trips_powers_of_two_and_ten );
	into.add ( "print_picks_the_shortest_and_nearest_digits", print_picks_the_shortest_and_nearest_digits );
	into.add ( "writer_writes_shortest_reals", writer_writes_shortest_reals );

}