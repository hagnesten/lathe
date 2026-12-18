#include "stock/numbers/random/random.h"

stock::random_state stock::random_seeded ( uint64_t seed, uint64_t stream ) {

	random_state made;

	made.state = 0;
	made.increment = ( stream << 1 ) | 1u;
	random_next ( made );
	made.state += seed;
	random_next ( made );

	return made;

}

uint32_t stock::random_next ( random_state& from ) {

	uint64_t old = from.state;

	from.state = old * 6364136223846793005ull + from.increment;

	uint32_t shifted = static_cast < uint32_t > ( ( ( old >> 18 ) ^ old ) >> 27 );
	uint32_t turn = static_cast < uint32_t > ( old >> 59 );

	return ( shifted >> turn ) | ( shifted << ( ( 32u - turn ) & 31u ) );

}

uint32_t stock::random_below ( random_state& from, uint32_t bound ) {

	if ( bound <= 1 )
		return 0;

	uint64_t wide = static_cast < uint64_t > ( random_next ( from ) ) * bound;
	uint32_t low = static_cast < uint32_t > ( wide );

	if ( low < bound ) {

		uint32_t floor = ( 0u - bound ) % bound;

		while ( low < floor ) {

			wide = static_cast < uint64_t > ( random_next ( from ) ) * bound;
			low = static_cast < uint32_t > ( wide );

		}

	}

	return static_cast < uint32_t > ( wide >> 32 );

}

int32_t stock::random_range ( random_state& from, int32_t least, int32_t most ) {

	if ( most <= least )
		return least;

	uint32_t span = static_cast < uint32_t > ( static_cast < int64_t > ( most ) - least + 1 );

	if ( span == 0 )
		return static_cast < int32_t > ( random_next ( from ) );

	return static_cast < int32_t > ( static_cast < int64_t > ( least ) + random_below ( from, span ) );

}

float stock::random_unit ( random_state& from ) {

	return static_cast < float > ( random_next ( from ) >> 8 ) * ( 1.0f / 16777216.0f );

}

float stock::random_between ( random_state& from, float least, float most ) {

	return least + ( most - least ) * random_unit ( from );

}

bool stock::random_chance ( random_state& from, float odds ) {

	return random_unit ( from ) < odds;

}