#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/webp/tables/tables.h"
#include "video/coins/coins.h"

#define TOKENS_BLOCKS 25
#define TOKENS_SMALL_GROUPS 6

namespace video {

	struct token_odds {

		uint8_t of [ WEBP_PLANES ] [ WEBP_BANDS ] [ WEBP_NEIGHBORS ] [ WEBP_TOKEN_ODDS ];

		void begin ( );

	};

	struct token_counts {

		uint32_t of [ WEBP_PLANES ] [ WEBP_BANDS ] [ WEBP_NEIGHBORS ] [ WEBP_TOKEN_ODDS ] [ 2 ] = { };

		void add ( const token_counts& more );

	};

	extern const uint8_t tokens_bands [ 16 ];

	extern const uint8_t tokens_places [ 16 ];

	extern const uint8_t tokens_extra [ TOKENS_SMALL_GROUPS ] [ 12 ];

	extern const int32_t tokens_bases [ TOKENS_SMALL_GROUPS ];

	bool tokens_differ ( const token_counts& counts, const coin_costs& costs, const token_odds& from, int32_t plane, int32_t band, int32_t near, int32_t i, uint8_t& out );

	template < typename known, typename plain >
	void tokens_walk ( const int16_t* levels, int32_t first, int32_t near, const known& coin, const plain& raw ) {

		int32_t last = 16;
		bool after_zero = false;

		while ( last > first && levels [ tokens_places [ last - 1 ] ] == 0 )
			last--;

		for ( int32_t i = first; i < 16; i++ ) {

			int32_t band = tokens_bands [ i ];

			if ( !after_zero )
				coin ( band, near, 0, i < last );

			if ( i == last )
				return;

			int32_t level = levels [ tokens_places [ i ] ];
			int32_t size = level < 0 ? -level : level;

			coin ( band, near, 1, size > 0 );
			after_zero = size == 0;

			if ( size == 0 ) {

				near = 0;

				continue;

			}

			coin ( band, near, 2, size > 1 );

			if ( size > 1 )
				coin ( band, near, 3, size > 4 );

			if ( size > 4 ) {

				int32_t group = TOKENS_SMALL_GROUPS - 1;

				while ( size < tokens_bases [ group ] )
					group--;

				coin ( band, near, 6, group > 1 );

				if ( group > 1 )
					coin ( band, near, 8, group > 3 );

				coin ( band, near, group < 2 ? 7 : group < 4 ? 9 : 10, group % 2 == 1 );

				int32_t bits = 0;

				while ( tokens_extra [ group ] [ bits ] != 0 )
					bits++;

				for ( int32_t bit = 0; bit < bits; bit++ )
					raw ( ( ( size - tokens_bases [ group ] ) >> ( bits - 1 - bit ) & 1 ) != 0, tokens_extra [ group ] [ bit ] );

			} else if ( size > 1 ) {

				coin ( band, near, 4, size > 2 );

				if ( size > 2 )
					coin ( band, near, 5, size > 3 );

			}

			raw ( level < 0, 128 );
			near = size > 1 ? 2 : 1;

		}

	}

}