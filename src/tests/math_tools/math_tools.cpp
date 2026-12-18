#include "tests/math_tools/math_tools.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

uint64_t tests::math_random::next ( ) {

	state = state * 6364136223846793005ull + 1442695040888963407ull;

	uint64_t mixed = state;

	mixed ^= mixed >> 32;
	mixed *= 0xD6E8FEB86659FD93ull;
	mixed ^= mixed >> 32;
	mixed *= 0xD6E8FEB86659FD93ull;
	mixed ^= mixed >> 32;

	return mixed;

}

uint64_t tests::math_random::below ( uint64_t limit ) {

	return limit == 0 ? 0 : next ( ) % limit;

}

int32_t tests::math_random::between ( int32_t least, int32_t most ) {

	return least + static_cast < int32_t > ( below ( static_cast < uint64_t > ( most - least ) + 1 ) );

}

double tests::math_random::unit ( ) {

	return static_cast < double > ( next ( ) >> 11 ) * 1.1102230246251565404e-16;

}

double tests::math_random::spread ( double least, double most ) {

	return least + ( most - least ) * unit ( );

}

float tests::math_random::any_float ( int32_t least_exponent, int32_t most_exponent ) {

	uint64_t bits = next ( );
	uint32_t field = static_cast < uint32_t > ( between ( least_exponent, most_exponent ) + 127 );

	return stock::float_from_bits ( ( static_cast < uint32_t > ( bits >> 63 ) << 31 ) | ( field << 23 ) | ( static_cast < uint32_t > ( bits ) & SCALAR_FLOAT_PART ) );

}

double tests::math_random::any_double ( int32_t least_exponent, int32_t most_exponent ) {

	uint64_t bits = next ( );
	uint64_t field = static_cast < uint64_t > ( between ( least_exponent, most_exponent ) + 1023 );

	return stock::double_from_bits ( ( bits & SCALAR_DOUBLE_SIGN ) | ( field << 52 ) | ( ( bits >> 3 ) & SCALAR_DOUBLE_PART ) );

}

void tests::math_hash::add_bits ( uint64_t bits ) {

	for ( int32_t i = 0; i < 8; i++ ) {

		value ^= ( bits >> ( i * 8 ) ) & 0xFF;
		value *= 1099511628211ull;

	}

}

void tests::math_hash::add ( float number ) {

	add_bits ( number != number ? 0x7FC00000u : stock::float_bits ( number ) );

}

void tests::math_hash::add ( double number ) {

	add_bits ( number != number ? 0x7FF8000000000000ull : stock::double_bits ( number ) );

}

float tests::math_power_float ( int32_t exponent ) {

	if ( exponent < -126 )
		return stock::float_from_bits ( 1u << ( exponent + 149 ) );

	return stock::float_from_bits ( static_cast < uint32_t > ( exponent + 127 ) << 23 );

}

double tests::math_power_double ( int32_t exponent ) {

	if ( exponent < -1022 )
		return stock::double_from_bits ( 1ull << ( exponent + 1074 ) );

	return stock::double_from_bits ( static_cast < uint64_t > ( exponent + 1023 ) << 52 );

}

bool tests::math_same_float ( check& report, float got, float wanted, const char* what ) {

	if ( stock::float_bits ( got ) == stock::float_bits ( wanted ) || ( got != got && wanted != wanted ) )
		return true;

	stock::writer line;

	line.add ( what ).add ( ": got 0x" ).hex ( stock::float_bits ( got ), 8 ).add ( ", wanted 0x" ).hex ( stock::float_bits ( wanted ), 8 );
	report.failures.push ( line.take ( ) );

	return false;

}

bool tests::math_same_double ( check& report, double got, double wanted, const char* what ) {

	if ( stock::double_bits ( got ) == stock::double_bits ( wanted ) || ( got != got && wanted != wanted ) )
		return true;

	stock::writer line;

	line.add ( what ).add ( ": got 0x" ).hex ( stock::double_bits ( got ), 16 ).add ( ", wanted 0x" ).hex ( stock::double_bits ( wanted ), 16 );
	report.failures.push ( line.take ( ) );

	return false;

}

bool tests::math_same_hash ( check& report, uint64_t got, uint64_t wanted, const char* what ) {

	if ( got == wanted )
		return true;

	stock::writer line;

	line.add ( what ).add ( ": got 0x" ).hex ( got, 16 ).add ( "ull, wanted 0x" ).hex ( wanted, 16 ).add ( "ull" );
	report.failures.push ( line.take ( ) );

	return false;

}