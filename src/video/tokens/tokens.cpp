#include "video/tokens/tokens.h"
#include "stock/memory/bytes/bytes.h"

constinit const uint8_t video::tokens_bands [ 16 ] = { 0, 1, 2, 3, 6, 4, 5, 6, 6, 6, 6, 6, 6, 6, 6, 7 };

constinit const uint8_t video::tokens_places [ 16 ] = { 0, 1, 4, 8, 5, 2, 3, 6, 9, 12, 13, 10, 7, 11, 14, 15 };

constinit const uint8_t video::tokens_extra [ TOKENS_SMALL_GROUPS ] [ 12 ] = { { 159 }, { 165, 145 }, { 173, 148, 140 }, { 176, 155, 140, 135 }, { 180, 157, 141, 134, 130 }, { 254, 254, 243, 230, 196, 177, 153, 140, 133, 130, 129 } };

constinit const int32_t video::tokens_bases [ TOKENS_SMALL_GROUPS ] = { 5, 7, 11, 19, 35, 67 };

void video::token_odds::begin ( ) {

	stock::bytes_copy ( of, image::webp_token_odds, sizeof ( of ) );

}

void video::token_counts::add ( const token_counts& more ) {

	uint32_t* into = &of [ 0 ] [ 0 ] [ 0 ] [ 0 ] [ 0 ];
	const uint32_t* from = &more.of [ 0 ] [ 0 ] [ 0 ] [ 0 ] [ 0 ];

	for ( int32_t i = 0; i < static_cast < int32_t > ( sizeof ( of ) / sizeof ( uint32_t ) ); i++ )
		into [ i ] += from [ i ];

}

bool video::tokens_differ ( const token_counts& counts, const coin_costs& costs, const token_odds& from, int32_t plane, int32_t band, int32_t near, int32_t i, uint8_t& out ) {

	const uint32_t* seen = counts.of [ plane ] [ band ] [ near ] [ i ];
	int32_t odds = from.of [ plane ] [ band ] [ near ] [ i ];
	int32_t rare = image::webp_token_update_odds [ plane ] [ band ] [ near ] [ i ];

	out = coins_odds ( seen [ 0 ], seen [ 1 ] );

	int64_t saved = static_cast < int64_t > ( seen [ 0 ] ) * ( costs.put ( false, odds ) - costs.put ( false, out ) ) + static_cast < int64_t > ( seen [ 1 ] ) * ( costs.put ( true, odds ) - costs.put ( true, out ) );

	return saved > costs.put ( true, rare ) - costs.put ( false, rare ) + 8 * 256;

}