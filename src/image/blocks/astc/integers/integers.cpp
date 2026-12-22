#include "image/blocks/astc/integers/integers.h"
#include "stock/essentials/basics/basics.h"

constinit const image::astc_range image::astc_weight_ranges [ ASTC_WEIGHT_RANGES ] = {

	{ 1, false, false }, { 0, true, false }, { 2, false, false }, { 0, false, true }, { 1, true, false }, { 3, false, false },
	{ 1, false, true }, { 2, true, false }, { 4, false, false }, { 2, false, true }, { 3, true, false }, { 5, false, false }

};

constinit const image::astc_range image::astc_color_ranges [ ASTC_COLOR_RANGES ] = {

	{ 8, false, false }, { 6, true, false }, { 5, false, true }, { 7, false, false }, { 5, true, false }, { 4, false, true },
	{ 6, false, false }, { 4, true, false }, { 3, false, true }, { 5, false, false }, { 3, true, false }, { 2, false, true },
	{ 4, false, false }, { 2, true, false }, { 1, false, true }, { 3, false, false }, { 1, true, false }

};

uint32_t image::astc_source::take ( int32_t count ) {

	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++, at++ )
		if ( at < end )
			value |= static_cast < uint32_t > ( ( bytes [ at >> 3 ] >> ( at & 7 ) ) & 1 ) << i;

	return value;

}

int32_t image::astc_integers_bits ( const astc_range& range, int32_t count ) {

	int32_t extra = range.trits ? ( count * 8 + 4 ) / 5 : range.quints ? ( count * 7 + 2 ) / 3 : 0;

	return count * range.bits + extra;

}

void image::astc_trits ( uint32_t packed, uint8_t out [ 5 ] ) {

	uint32_t low = packed & 31;

	if ( ( ( packed >> 2 ) & 7 ) == 7 ) {

		low = ( ( packed >> 3 ) & 28 ) | ( packed & 3 );
		out [ 3 ] = 2;
		out [ 4 ] = 2;

	} else if ( ( ( packed >> 5 ) & 3 ) == 3 ) {

		out [ 3 ] = static_cast < uint8_t > ( packed >> 7 );
		out [ 4 ] = 2;

	} else {

		out [ 3 ] = static_cast < uint8_t > ( ( packed >> 5 ) & 3 );
		out [ 4 ] = static_cast < uint8_t > ( packed >> 7 );

	}

	if ( ( low & 3 ) == 3 ) {

		uint32_t top = ( low >> 3 ) & 1;

		out [ 0 ] = static_cast < uint8_t > ( ( top << 1 ) | ( ( low >> 2 ) & 1 & ~top ) );
		out [ 1 ] = static_cast < uint8_t > ( low >> 4 );
		out [ 2 ] = 2;

	} else if ( ( ( low >> 2 ) & 3 ) == 3 ) {

		out [ 0 ] = static_cast < uint8_t > ( low & 3 );
		out [ 1 ] = 2;
		out [ 2 ] = 2;

	} else {

		uint32_t top = ( low >> 1 ) & 1;

		out [ 0 ] = static_cast < uint8_t > ( ( top << 1 ) | ( low & 1 & ~top ) );
		out [ 1 ] = static_cast < uint8_t > ( ( low >> 2 ) & 3 );
		out [ 2 ] = static_cast < uint8_t > ( low >> 4 );

	}

}

void image::astc_quints ( uint32_t packed, uint8_t out [ 3 ] ) {

	uint32_t middle = ( packed >> 1 ) & 3;
	uint32_t top = ( packed >> 5 ) & 3;

	if ( middle == 3 && top == 0 ) {

		uint32_t odd = packed & 1;

		out [ 0 ] = 4;
		out [ 1 ] = 4;
		out [ 2 ] = static_cast < uint8_t > ( ( odd << 2 ) | ( ( ( packed >> 4 ) & 1 & ~odd ) << 1 ) | ( ( packed >> 3 ) & 1 & ~odd ) );

		return;

	}

	uint32_t low = packed & 31;

	out [ 2 ] = static_cast < uint8_t > ( top );

	if ( middle == 3 ) {

		low = ( packed & 24 ) | ( ( ~top & 3 ) << 1 ) | ( packed & 1 );
		out [ 2 ] = 4;

	}

	bool four = ( low & 7 ) == 5;

	out [ 0 ] = static_cast < uint8_t > ( four ? low >> 3 : low & 7 );
	out [ 1 ] = static_cast < uint8_t > ( four ? 4 : low >> 3 );

}

void image::astc_integers ( astc_source& from, const astc_range& range, int32_t count, uint8_t* out ) {

	constexpr int32_t trit_bits [ 5 ] = { 2, 2, 1, 2, 1 };
	constexpr int32_t quint_bits [ 3 ] = { 3, 2, 2 };

	int32_t group = range.trits ? 5 : range.quints ? 3 : 1;
	int32_t end = from.end;

	from.end = stock::min ( end, from.at + astc_integers_bits ( range, count ) );

	for ( int32_t first = 0; first < count; first += group ) {

		uint8_t digits [ 5 ] = { };
		uint32_t low [ 5 ] = { };
		uint32_t packed = 0;
		int32_t at = 0;

		for ( int32_t i = 0; i < group; i++ ) {

			int32_t wide = range.trits ? trit_bits [ i ] : range.quints ? quint_bits [ i ] : 0;

			low [ i ] = from.take ( range.bits );
			packed |= from.take ( wide ) << at;
			at += wide;

		}

		if ( range.trits )
			astc_trits ( packed, digits );
		else if ( range.quints )
			astc_quints ( packed, digits );

		for ( int32_t i = 0; i < group && first + i < count; i++ )
			out [ first + i ] = static_cast < uint8_t > ( ( digits [ i ] << range.bits ) | low [ i ] );

	}

	from.end = end;

}

uint8_t image::astc_color_widen ( const astc_range& range, uint8_t value ) {

	constexpr uint8_t trit_steps [ 7 ] = { 0, 204, 93, 44, 22, 11, 5 };
	constexpr uint8_t quint_steps [ 6 ] = { 0, 113, 54, 26, 13, 6 };

	if ( !range.trits && !range.quints ) {

		uint32_t wide = static_cast < uint32_t > ( value ) << ( 8 - range.bits );

		for ( int32_t have = range.bits; have < 8; have *= 2 )
			wide |= wide >> have;

		return static_cast < uint8_t > ( wide );

	}

	uint32_t digit = value >> range.bits;
	uint32_t upper = ( value & ( ( 1u << range.bits ) - 1 ) ) >> 1;
	uint32_t flips = value & 1 ? 0x1ff : 0;
	uint32_t spread = 0;

	if ( range.bits == 2 )
		spread = upper * ( range.trits ? 0x116 : 0x10c );
	else if ( range.bits == 3 )
		spread = range.trits ? ( upper << 7 ) | ( upper << 2 ) | upper : ( upper << 7 ) | ( upper << 1 ) | ( upper >> 1 );
	else if ( range.bits == 4 )
		spread = range.trits ? ( upper << 6 ) | upper : ( upper << 6 ) | ( upper >> 1 );
	else if ( range.bits == 5 )
		spread = range.trits ? ( upper << 5 ) | ( upper >> 2 ) : ( upper << 5 ) | ( upper >> 3 );
	else if ( range.bits == 6 )
		spread = ( upper << 4 ) | ( upper >> 4 );

	uint32_t mixed = ( digit * ( range.trits ? trit_steps [ range.bits ] : quint_steps [ range.bits ] ) + spread ) ^ flips;

	return static_cast < uint8_t > ( ( flips & 0x80 ) | ( mixed >> 2 ) );

}

uint8_t image::astc_weight_widen ( const astc_range& range, uint8_t value ) {

	constexpr uint8_t three [ 3 ] = { 0, 32, 63 };
	constexpr uint8_t five [ 5 ] = { 0, 16, 32, 47, 63 };
	constexpr uint8_t trit_steps [ 4 ] = { 0, 50, 23, 11 };
	constexpr uint8_t quint_steps [ 3 ] = { 0, 28, 13 };

	uint32_t wide = 0;

	if ( range.bits == 0 ) {

		wide = range.trits ? three [ value ] : five [ value ];

	} else if ( !range.trits && !range.quints ) {

		wide = static_cast < uint32_t > ( value ) << ( 6 - range.bits );

		for ( int32_t have = range.bits; have < 6; have *= 2 )
			wide |= wide >> have;

	} else {

		uint32_t digit = value >> range.bits;
		uint32_t upper = ( value & ( ( 1u << range.bits ) - 1 ) ) >> 1;
		uint32_t flips = value & 1 ? 0x7f : 0;
		uint32_t spread = 0;

		if ( range.bits == 2 )
			spread = upper * ( range.trits ? 0x45 : 0x42 );
		else if ( range.bits == 3 )
			spread = ( upper << 5 ) | upper;

		uint32_t mixed = ( digit * ( range.trits ? trit_steps [ range.bits ] : quint_steps [ range.bits ] ) + spread ) ^ flips;

		wide = ( flips & 0x20 ) | ( mixed >> 2 );

	}

	return static_cast < uint8_t > ( wide > 32 ? wide + 1 : wide );

}