#include "stock/math/scalar/scalar.h"

float stock::fmod_counted ( float value, float divisor, uint64_t& quotient ) {

	uint32_t value_bits = float_bits ( value ) & SCALAR_FLOAT_REST;
	uint32_t divisor_bits = float_bits ( divisor ) & SCALAR_FLOAT_REST;
	uint32_t sign = float_bits ( value ) & SCALAR_FLOAT_SIGN;

	quotient = 0;

	if ( value_bits >= SCALAR_FLOAT_TOP || divisor_bits > SCALAR_FLOAT_TOP || divisor_bits == 0 )
		return float_nan;

	if ( value_bits < divisor_bits )
		return value;

	int32_t value_exponent = static_cast < int32_t > ( value_bits >> 23 );
	int32_t divisor_exponent = static_cast < int32_t > ( divisor_bits >> 23 );
	uint64_t value_part = value_bits & SCALAR_FLOAT_PART;
	uint64_t divisor_part = divisor_bits & SCALAR_FLOAT_PART;

	if ( value_exponent == 0 )
		value_exponent = 1;
	else
		value_part |= 1ull << 23;

	if ( divisor_exponent == 0 )
		divisor_exponent = 1;
	else
		divisor_part |= 1ull << 23;

	int32_t left = value_exponent - divisor_exponent;
	int32_t room = __builtin_clzll ( divisor_part );
	uint64_t count = value_part / divisor_part;
	uint64_t rest = value_part % divisor_part;

	while ( left > 0 ) {

		int32_t step = left < room ? left : room;
		uint64_t grown = rest << step;

		count = ( count << step ) + grown / divisor_part;
		rest = grown % divisor_part;
		left -= step;

	}

	quotient = count;

	if ( rest == 0 )
		return float_from_bits ( sign );

	int32_t exponent = divisor_exponent;
	int32_t lead = __builtin_clzll ( rest ) - 40;

	if ( lead > exponent - 1 )
		lead = exponent - 1;

	rest <<= lead;
	exponent -= lead;

	if ( ( rest >> 23 ) != 0 )
		return float_from_bits ( sign | ( static_cast < uint32_t > ( exponent ) << 23 ) | ( static_cast < uint32_t > ( rest ) & SCALAR_FLOAT_PART ) );

	return float_from_bits ( sign | static_cast < uint32_t > ( rest ) );

}

double stock::fmod_counted ( double value, double divisor, uint64_t& quotient ) {

	uint64_t value_bits = double_bits ( value ) & SCALAR_DOUBLE_REST;
	uint64_t divisor_bits = double_bits ( divisor ) & SCALAR_DOUBLE_REST;
	uint64_t sign = double_bits ( value ) & SCALAR_DOUBLE_SIGN;

	quotient = 0;

	if ( value_bits >= SCALAR_DOUBLE_TOP || divisor_bits > SCALAR_DOUBLE_TOP || divisor_bits == 0 )
		return double_nan;

	if ( value_bits < divisor_bits )
		return value;

	int32_t value_exponent = static_cast < int32_t > ( value_bits >> 52 );
	int32_t divisor_exponent = static_cast < int32_t > ( divisor_bits >> 52 );
	uint64_t value_part = value_bits & SCALAR_DOUBLE_PART;
	uint64_t divisor_part = divisor_bits & SCALAR_DOUBLE_PART;

	if ( value_exponent == 0 )
		value_exponent = 1;
	else
		value_part |= 1ull << 52;

	if ( divisor_exponent == 0 )
		divisor_exponent = 1;
	else
		divisor_part |= 1ull << 52;

	int32_t left = value_exponent - divisor_exponent;
	int32_t room = __builtin_clzll ( divisor_part );
	uint64_t count = value_part / divisor_part;
	uint64_t rest = value_part % divisor_part;

	while ( left > 0 ) {

		int32_t step = left < room ? left : room;
		uint64_t grown = rest << step;

		count = ( count << step ) + grown / divisor_part;
		rest = grown % divisor_part;
		left -= step;

	}

	quotient = count;

	if ( rest == 0 )
		return double_from_bits ( sign );

	int32_t exponent = divisor_exponent;
	int32_t lead = __builtin_clzll ( rest ) - 11;

	if ( lead > exponent - 1 )
		lead = exponent - 1;

	rest <<= lead;
	exponent -= lead;

	if ( ( rest >> 52 ) != 0 )
		return double_from_bits ( sign | ( static_cast < uint64_t > ( exponent ) << 52 ) | ( rest & SCALAR_DOUBLE_PART ) );

	return double_from_bits ( sign | rest );

}

float stock::fmod ( float value, float divisor ) {

	uint64_t quotient = 0;

	return fmod_counted ( value, divisor, quotient );

}

double stock::fmod ( double value, double divisor ) {

	uint64_t quotient = 0;

	return fmod_counted ( value, divisor, quotient );

}

float stock::remainder ( float value, float divisor ) {

	uint64_t quotient = 0;
	float size = abs ( divisor );
	float rest = fmod_counted ( abs ( value ), size, quotient );

	if ( rest != rest )
		return rest;

	float twice = rest + rest;

	if ( twice > size || ( twice == size && ( quotient & 1 ) != 0 ) )
		rest -= size;

	return is_negative ( value ) ? -rest : rest;

}

double stock::remainder ( double value, double divisor ) {

	uint64_t quotient = 0;
	double size = abs ( divisor );
	double rest = fmod_counted ( abs ( value ), size, quotient );

	if ( rest != rest )
		return rest;

	double twice = rest + rest;

	if ( twice > size || ( twice == size && ( quotient & 1 ) != 0 ) )
		rest -= size;

	return is_negative ( value ) ? -rest : rest;

}

float stock::wrap ( float value, float least, float most ) {

	float range = most - least;

	if ( !( range > 0.0f ) )
		return least;

	float rest = fmod ( value - least, range );

	if ( rest < 0.0f )
		rest += range;

	float placed = least + rest;

	return placed >= most ? least : placed;

}

double stock::wrap ( double value, double least, double most ) {

	double range = most - least;

	if ( !( range > 0.0 ) )
		return least;

	double rest = fmod ( value - least, range );

	if ( rest < 0.0 )
		rest += range;

	double placed = least + rest;

	return placed >= most ? least : placed;

}

float stock::next_after ( float from, float toward ) {

	if ( from != from || toward != toward )
		return float_nan;

	if ( from == toward )
		return toward;

	if ( from == 0.0f )
		return float_from_bits ( ( float_bits ( toward ) & SCALAR_FLOAT_SIGN ) | 1u );

	uint32_t bits = float_bits ( from );

	if ( ( from < toward ) == ( from > 0.0f ) )
		bits++;
	else
		bits--;

	return float_from_bits ( bits );

}

double stock::next_after ( double from, double toward ) {

	if ( from != from || toward != toward )
		return double_nan;

	if ( from == toward )
		return toward;

	if ( from == 0.0 )
		return double_from_bits ( ( double_bits ( toward ) & SCALAR_DOUBLE_SIGN ) | 1ull );

	uint64_t bits = double_bits ( from );

	if ( ( from < toward ) == ( from > 0.0 ) )
		bits++;
	else
		bits--;

	return double_from_bits ( bits );

}

float stock::split_exponent ( float value, int32_t& exponent ) {

	uint32_t bits = float_bits ( value );
	int32_t field = static_cast < int32_t > ( ( bits >> 23 ) & 0xFF );

	exponent = 0;

	if ( field == 0xFF || ( bits & SCALAR_FLOAT_REST ) == 0 )
		return value;

	if ( field == 0 ) {

		int32_t lead = __builtin_clz ( bits & SCALAR_FLOAT_PART ) - 8;

		bits = ( bits & SCALAR_FLOAT_SIGN ) | ( ( bits << lead ) & SCALAR_FLOAT_PART );
		field = 1 - lead;

	}

	exponent = field - 126;

	return float_from_bits ( ( bits & ( SCALAR_FLOAT_SIGN | SCALAR_FLOAT_PART ) ) | ( 126u << 23 ) );

}

double stock::split_exponent ( double value, int32_t& exponent ) {

	uint64_t bits = double_bits ( value );
	int32_t field = static_cast < int32_t > ( ( bits >> 52 ) & 0x7FF );

	exponent = 0;

	if ( field == 0x7FF || ( bits & SCALAR_DOUBLE_REST ) == 0 )
		return value;

	if ( field == 0 ) {

		int32_t lead = __builtin_clzll ( bits & SCALAR_DOUBLE_PART ) - 11;

		bits = ( bits & SCALAR_DOUBLE_SIGN ) | ( ( bits << lead ) & SCALAR_DOUBLE_PART );
		field = 1 - lead;

	}

	exponent = field - 1022;

	return double_from_bits ( ( bits & ( SCALAR_DOUBLE_SIGN | SCALAR_DOUBLE_PART ) ) | ( 1022ull << 52 ) );

}

float stock::scale_exponent ( float value, int32_t exponent ) {

	uint32_t bits = float_bits ( value );
	uint32_t sign = bits & SCALAR_FLOAT_SIGN;
	int32_t field = static_cast < int32_t > ( ( bits >> 23 ) & 0xFF );
	uint32_t part = bits & SCALAR_FLOAT_PART;

	if ( field == 0xFF || ( bits & SCALAR_FLOAT_REST ) == 0 )
		return value;

	if ( field == 0 ) {

		int32_t lead = __builtin_clz ( part ) - 8;

		part <<= lead;
		field = 1 - lead;

	} else {

		part |= 1u << 23;

	}

	int64_t moved = static_cast < int64_t > ( field ) + exponent;

	if ( moved >= 0xFF )
		return float_from_bits ( sign | SCALAR_FLOAT_TOP );

	if ( moved >= 1 )
		return float_from_bits ( sign | ( static_cast < uint32_t > ( moved ) << 23 ) | ( part & SCALAR_FLOAT_PART ) );

	int64_t drop = 1 - moved;

	if ( drop > 25 )
		return float_from_bits ( sign );

	uint32_t kept = part >> drop;
	uint32_t rest = part & ( ( 1u << drop ) - 1u );
	uint32_t half = 1u << ( drop - 1 );

	if ( rest > half || ( rest == half && ( kept & 1u ) != 0 ) )
		kept++;

	return float_from_bits ( sign | kept );

}

double stock::scale_exponent ( double value, int32_t exponent ) {

	uint64_t bits = double_bits ( value );
	uint64_t sign = bits & SCALAR_DOUBLE_SIGN;
	int32_t field = static_cast < int32_t > ( ( bits >> 52 ) & 0x7FF );
	uint64_t part = bits & SCALAR_DOUBLE_PART;

	if ( field == 0x7FF || ( bits & SCALAR_DOUBLE_REST ) == 0 )
		return value;

	if ( field == 0 ) {

		int32_t lead = __builtin_clzll ( part ) - 11;

		part <<= lead;
		field = 1 - lead;

	} else {

		part |= 1ull << 52;

	}

	int64_t moved = static_cast < int64_t > ( field ) + exponent;

	if ( moved >= 0x7FF )
		return double_from_bits ( sign | SCALAR_DOUBLE_TOP );

	if ( moved >= 1 )
		return double_from_bits ( sign | ( static_cast < uint64_t > ( moved ) << 52 ) | ( part & SCALAR_DOUBLE_PART ) );

	int64_t drop = 1 - moved;

	if ( drop > 54 )
		return double_from_bits ( sign );

	uint64_t kept = part >> drop;
	uint64_t rest = part & ( ( 1ull << drop ) - 1ull );
	uint64_t half = 1ull << ( drop - 1 );

	if ( rest > half || ( rest == half && ( kept & 1ull ) != 0 ) )
		kept++;

	return double_from_bits ( sign | kept );

}