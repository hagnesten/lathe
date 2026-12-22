#include "films/vp9/chances/chances.h"
#include "stock/essentials/basics/basics.h"

constexpr int8_t films::vp9_tree_partition [ 6 ] = { 0, 2, -1, 4, -2, -3 };

constexpr int8_t films::vp9_tree_mode [ 18 ] = { 0, 2, -9, 4, -1, 6, 8, 12, -2, 10, -4, -5, -3, 14, -8, 16, -6, -7 };

constexpr int8_t films::vp9_tree_segment [ 14 ] = { 2, 4, 6, 8, 10, 12, 0, -1, -2, -3, -4, -5, -6, -7 };

constexpr int8_t films::vp9_tree_tx [ 6 ] = { 0, 2, -1, 4, -2, -3 };

constexpr int8_t films::vp9_tree_tx_16 [ 4 ] = { 0, 2, -1, -2 };

constexpr int8_t films::vp9_tree_inter_mode [ 6 ] = { -2, 2, 0, 4, -1, -3 };

constexpr int8_t films::vp9_tree_filter [ 4 ] = { 0, 2, -1, -2 };

constexpr int8_t films::vp9_tree_quarter [ 6 ] = { 0, 2, -1, 4, -2, -3 };

constexpr int8_t films::vp9_tree_class [ 20 ] = { 0, 2, -1, 4, 6, 8, -2, -3, 10, 12, -4, -5, -6, 14, 16, 18, -7, -8, -9, -10 };

void films::vp9_counts_add ( vp9_counts& to, const vp9_counts& from ) {

	uint32_t* sums = reinterpret_cast < uint32_t* > ( &to );
	const uint32_t* more = reinterpret_cast < const uint32_t* > ( &from );

	for ( uint64_t i = 0; i < sizeof ( vp9_counts ) / sizeof ( uint32_t ); i++ )
		sums [ i ] += more [ i ];

}

uint8_t films::vp9_merge ( uint8_t before, uint32_t zeros, uint32_t ones, uint32_t most, uint32_t share ) {

	uint64_t all = static_cast < uint64_t > ( zeros ) + ones;

	if ( all == 0 )
		return before;

	uint32_t seen = static_cast < uint32_t > ( stock::clamp < uint64_t > ( ( static_cast < uint64_t > ( zeros ) * 256 + ( all >> 1 ) ) / all, 1, 255 ) );
	uint32_t part = share * static_cast < uint32_t > ( stock::min < uint64_t > ( all, most ) ) / most;

	return static_cast < uint8_t > ( ( before * ( 256 - part ) + seen * part + 128 ) >> 8 );

}

uint32_t films::vp9_merge_tree ( const int8_t* tree, int32_t at, uint8_t* chances, const uint32_t* counts ) {

	int32_t left = tree [ at ];
	int32_t right = tree [ at + 1 ];
	uint32_t zeros = left <= 0 ? counts [ -left ] : vp9_merge_tree ( tree, left, chances, counts );
	uint32_t ones = right <= 0 ? counts [ -right ] : vp9_merge_tree ( tree, right, chances, counts );

	chances [ at >> 1 ] = vp9_merge ( chances [ at >> 1 ], zeros, ones, VP9_COUNT_MOST, VP9_COUNT_SHARE );

	return zeros + ones;

}

void films::vp9_adapt_pair ( uint8_t& chance, const uint32_t ( &counts ) [ 2 ] ) {

	chance = vp9_merge ( chance, counts [ 0 ], counts [ 1 ], VP9_COUNT_MOST, VP9_COUNT_SHARE );

}

void films::vp9_adapt_levels ( vp9_chances& chances, const vp9_counts& counts, uint32_t share ) {

	for ( int32_t t = 0; t < 4; t++ )
		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t k = 0; k < 6; k++ )
				for ( int32_t l = 0; l < ( k == 0 ? 3 : 6 ); l++ ) {

					uint8_t* at = chances.coefs [ t ] [ i >> 1 ] [ i & 1 ] [ k ] [ l ];
					const uint32_t* tokens = counts.tokens [ t ] [ i >> 1 ] [ i & 1 ] [ k ] [ l ];
					const uint32_t* more = counts.more [ t ] [ i >> 1 ] [ i & 1 ] [ k ] [ l ];

					at [ 0 ] = vp9_merge ( at [ 0 ], more [ 0 ], more [ 1 ], VP9_LEVEL_COUNT_MOST, share );
					at [ 1 ] = vp9_merge ( at [ 1 ], tokens [ 0 ], tokens [ 1 ] + tokens [ 2 ], VP9_LEVEL_COUNT_MOST, share );
					at [ 2 ] = vp9_merge ( at [ 2 ], tokens [ 1 ], tokens [ 2 ], VP9_LEVEL_COUNT_MOST, share );

				}

}

void films::vp9_adapt_modes ( vp9_chances& chances, const vp9_counts& counts, bool filters, bool sizes, bool fine_moves ) {

	for ( int32_t i = 0; i < 4; i++ ) {

		vp9_adapt_pair ( chances.is_inter [ i ], counts.is_inter [ i ] );
		vp9_merge_tree ( vp9_tree_mode, 0, chances.y_mode [ i ], counts.y_mode [ i ] );

		if ( filters )
			vp9_merge_tree ( vp9_tree_filter, 0, chances.filter [ i ], counts.filter [ i ] );

	}

	for ( int32_t i = 0; i < 5; i++ ) {

		vp9_adapt_pair ( chances.comp_mode [ i ], counts.comp_mode [ i ] );
		vp9_adapt_pair ( chances.comp_ref [ i ], counts.comp_ref [ i ] );
		vp9_adapt_pair ( chances.single_ref [ i ] [ 0 ], counts.single_ref [ i ] [ 0 ] );
		vp9_adapt_pair ( chances.single_ref [ i ] [ 1 ], counts.single_ref [ i ] [ 1 ] );

	}

	for ( int32_t i = 0; i < 7; i++ )
		vp9_merge_tree ( vp9_tree_inter_mode, 0, chances.inter_mode [ i ], counts.inter_mode [ i ] );

	for ( int32_t i = 0; i < 10; i++ )
		vp9_merge_tree ( vp9_tree_mode, 0, chances.uv_mode [ i ], counts.uv_mode [ i ] );

	for ( int32_t i = 0; i < 16; i++ )
		vp9_merge_tree ( vp9_tree_partition, 0, chances.partition [ i ], counts.partition [ i ] );

	for ( int32_t i = 0; i < 3; i++ )
		vp9_adapt_pair ( chances.skip [ i ], counts.skip [ i ] );

	for ( int32_t i = 0; sizes && i < 2; i++ ) {

		vp9_adapt_pair ( chances.tx_8 [ i ] [ 0 ], counts.tx_8 [ i ] );
		vp9_merge_tree ( vp9_tree_tx_16, 0, chances.tx_16 [ i ], counts.tx_16 [ i ] );
		vp9_merge_tree ( vp9_tree_tx, 0, chances.tx_32 [ i ], counts.tx_32 [ i ] );

	}

	vp9_merge_tree ( vp9_tree_quarter, 0, chances.mv_joint, counts.mv_joint );

	for ( int32_t i = 0; i < 2; i++ ) {

		vp9_adapt_pair ( chances.mv_sign [ i ], counts.mv_sign [ i ] );
		vp9_merge_tree ( vp9_tree_class, 0, chances.mv_class [ i ], counts.mv_class [ i ] );
		vp9_adapt_pair ( chances.mv_class0 [ i ], counts.mv_class0 [ i ] );

		for ( int32_t j = 0; j < 10; j++ )
			vp9_adapt_pair ( chances.mv_bits [ i ] [ j ], counts.mv_bits [ i ] [ j ] );

		for ( int32_t j = 0; j < 2; j++ )
			vp9_merge_tree ( vp9_tree_quarter, 0, chances.mv_class0_fr [ i ] [ j ], counts.mv_class0_fr [ i ] [ j ] );

		vp9_merge_tree ( vp9_tree_quarter, 0, chances.mv_fr [ i ], counts.mv_fr [ i ] );

		if ( fine_moves ) {

			vp9_adapt_pair ( chances.mv_class0_hp [ i ], counts.mv_class0_hp [ i ] );
			vp9_adapt_pair ( chances.mv_hp [ i ], counts.mv_hp [ i ] );

		}

	}

}