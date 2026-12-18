#include "chance/chance.h"

void ember::chance_seed ( arena_state& state, uint64_t seed ) {

	state.random = 0;
	state.stream = ( EMBER_STREAM << 1u ) | 1u;
	chance_next ( state );
	state.random += seed;
	chance_next ( state );

}

uint32_t ember::chance_next ( arena_state& state ) {

	uint64_t old = state.random;

	state.random = old * 6364136223846793005ull + state.stream;

	uint32_t mixed = static_cast < uint32_t > ( ( ( old >> 18u ) ^ old ) >> 27u );
	uint32_t turn = static_cast < uint32_t > ( old >> 59u );

	return ( mixed >> turn ) | ( mixed << ( ( 32u - turn ) & 31u ) );

}

float ember::chance_unit ( arena_state& state ) {

	return static_cast < float > ( chance_next ( state ) >> 8u ) * ( 1.0f / 16777216.0f );

}

float ember::chance_between ( arena_state& state, float low, float high ) {

	return low + ( high - low ) * chance_unit ( state );

}

uint32_t ember::chance_below ( arena_state& state, uint32_t bound ) {

	if ( bound <= 1u )
		return 0u;

	uint32_t floor = ( 0u - bound ) % bound;
	uint32_t drawn = chance_next ( state );

	while ( drawn < floor )
		drawn = chance_next ( state );

	return drawn % bound;

}

int32_t ember::chance_range ( arena_state& state, int32_t low, int32_t high ) {

	if ( high <= low )
		return low;

	return low + static_cast < int32_t > ( chance_below ( state, static_cast < uint32_t > ( high - low + 1 ) ) );

}

void ember::chance_direction ( arena_state& state, float& x, float& y ) {

	for ( int32_t i = 0; i < 64; i++ ) {

		float a = chance_between ( state, -1.0f, 1.0f );
		float b = chance_between ( state, -1.0f, 1.0f );
		float square = a * a + b * b;

		if ( square > 0.0625f && square <= 1.0f ) {

			float length = lathe::sqrt ( square );

			x = a / length;
			y = b / length;

			return;

		}

	}

	x = 1.0f;
	y = 0.0f;

}