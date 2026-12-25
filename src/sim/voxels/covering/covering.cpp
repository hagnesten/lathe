#include "sim/voxels/covering/covering.h"
#include "stock/essentials/bits/bits.h"

bool sim::covering_clear ( const uint16_t* rows, int32_t y, int32_t z, int32_t deep, uint32_t mask ) {

	for ( int32_t i = 0; i < deep; i++ )
		if ( ( rows [ y * CHUNKS_SIDE + z + i ] & mask ) != mask )
			return false;

	return true;

}

void sim::covering_chunk ( const chunk_grid& of, int32_t slot, stock::list < cover_box >& out ) {

	uint16_t left [ CHUNKS_ROWS ] = { };
	int32_t x = slot % of.head->across * CHUNKS_SIDE;
	int32_t z = slot / of.head->across % of.head->deep * CHUNKS_SIDE;
	int32_t y = slot / of.head->across / of.head->deep * CHUNKS_SIDE;

	if ( !chunks_solid ( of, slot ) )
		return;

	for ( int32_t row = 0; row < CHUNKS_ROWS; row++ )
		left [ row ] = static_cast < uint16_t > ( chunks_row ( of, slot, row ) );

	for ( int32_t row = 0; row < CHUNKS_ROWS; row++ ) {

		int32_t up = row / CHUNKS_SIDE;
		int32_t back = row % CHUNKS_SIDE;

		while ( left [ row ] ) {

			uint32_t all = left [ row ];
			uint32_t mask = all & ~( all + ( all & ( ~all + 1 ) ) );
			int32_t deep = 1;
			int32_t tall = 1;

			while ( back + deep < CHUNKS_SIDE && covering_clear ( left, up, back + deep, 1, mask ) )
				deep++;

			while ( up + tall < CHUNKS_SIDE && covering_clear ( left, up + tall, back, deep, mask ) )
				tall++;

			for ( int32_t j = 0; j < tall; j++ )
				for ( int32_t i = 0; i < deep; i++ )
					left [ ( up + j ) * CHUNKS_SIDE + back + i ] &= static_cast < uint16_t > ( ~mask );

			cover_box made;

			made.low = { x + stock::trailing_zeros ( mask ), y + up, z + back };
			made.high = { made.low.x + stock::bit_count ( mask ) - 1, made.low.y + tall - 1, made.low.z + deep - 1 };
			out.push ( made );

		}

	}

}