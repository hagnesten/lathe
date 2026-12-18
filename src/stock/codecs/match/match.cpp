#include "stock/codecs/match/match.h"
#include "stock/essentials/endian/endian.h"

void stock::match_finder::begin ( const uint8_t* from, int32_t amount, int32_t reach, int32_t shortest, int32_t longest ) {

	LATHE_CHECK ( amount >= 0 && reach >= 1 && shortest >= 3 && longest >= shortest );

	int32_t bits = MATCH_HASH_BITS_LEAST;
	int32_t ring = 1;

	while ( bits < MATCH_HASH_BITS_MOST && ( 1 << bits ) < amount )
		bits++;

	while ( ring < reach && ring < amount )
		ring *= 2;

	data = from;
	size = amount;
	window = reach;
	least = shortest;
	most = longest;
	hashed = shortest == 3 ? 3 : 4;
	placed = 0;
	hash_shift = 32 - bits;
	ring_mask = ring - 1;
	heads.fill ( 1 << bits, -1 );
	links.resize ( ring );

}

uint32_t stock::match_finder::key ( int32_t at ) const {

	uint32_t word = at + 4 <= size ? read_le32 ( data + at ) : static_cast < uint32_t > ( data [ at ] ) | ( static_cast < uint32_t > ( data [ at + 1 ] ) << 8 ) | ( static_cast < uint32_t > ( data [ at + 2 ] ) << 16 );

	if ( hashed == 3 )
		word <<= 8;

	return ( word * MATCH_HASH_SCALE ) >> hash_shift;

}

int32_t stock::match_finder::common ( int32_t early, int32_t late, int32_t limit ) const {

	const uint8_t* one = data + early;
	const uint8_t* two = data + late;
	int32_t same = 0;

	while ( same + 8 <= limit ) {

		uint64_t apart = read_le64 ( one + same ) ^ read_le64 ( two + same );

		if ( apart != 0 )
			return same + ( __builtin_ctzll ( apart ) >> 3 );

		same += 8;

	}

	while ( same < limit && one [ same ] == two [ same ] )
		same++;

	return same;

}

void stock::match_finder::place ( int32_t upto ) {

	int32_t last = min ( upto, size - hashed + 1 );
	int32_t* head = heads.data ( );
	int32_t* link = links.data ( );

	for ( int32_t at = placed; at < last; at++ ) {

		uint32_t slot = key ( at );

		link [ at & ring_mask ] = head [ slot ];
		head [ slot ] = at;

	}

	placed = max ( placed, upto );

}

void stock::match_finder::skip ( int32_t upto ) {

	placed = max ( placed, upto );

}

int32_t stock::match_finder::find ( int32_t at, int32_t& distance, int32_t beat, int32_t depth, int32_t enough ) {

	LATHE_CHECK ( at >= placed && at < size );

	int32_t limit = min ( most, size - at );

	if ( at + hashed > size ) {

		placed = at + 1;

		return 0;

	}

	int32_t* link = links.data ( );
	uint32_t slot = key ( at );
	int32_t candidate = heads.data ( ) [ slot ];
	int32_t best = max ( beat, least - 1 );

	heads.data ( ) [ slot ] = at;
	link [ at & ring_mask ] = candidate;
	placed = at + 1;

	if ( limit <= best )
		return 0;

	while ( candidate >= 0 && at - candidate <= window && depth-- > 0 ) {

		if ( data [ candidate + best ] == data [ at + best ] ) {

			int32_t length = common ( candidate, at, limit );

			if ( length > best ) {

				best = length;
				distance = at - candidate;

				if ( length >= enough || length >= limit )
					break;

			}

		}

		int32_t older = link [ candidate & ring_mask ];

		if ( older >= candidate )
			break;

		candidate = older;

	}

	return best > beat && best >= least ? best : 0;

}