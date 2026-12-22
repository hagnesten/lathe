#pragma once
#include "stock/essentials/integers/integers.h"

#define VP9_COUNT_MOST 20
#define VP9_COUNT_SHARE 128
#define VP9_LEVEL_COUNT_MOST 24
#define VP9_LEVEL_SHARE 112
#define VP9_LEVEL_SHARE_KEY 128

namespace films {

	struct vp9_chances {

		uint8_t tx_8 [ 2 ] [ 1 ] = { };
		uint8_t tx_16 [ 2 ] [ 2 ] = { };
		uint8_t tx_32 [ 2 ] [ 3 ] = { };
		uint8_t skip [ 3 ] = { };
		uint8_t coefs [ 4 ] [ 2 ] [ 2 ] [ 6 ] [ 6 ] [ 3 ] = { };
		uint8_t partition [ 16 ] [ 3 ] = { };
		uint8_t y_mode [ 4 ] [ 9 ] = { };
		uint8_t uv_mode [ 10 ] [ 9 ] = { };
		uint8_t filter [ 4 ] [ 2 ] = { };
		uint8_t inter_mode [ 7 ] [ 3 ] = { };
		uint8_t is_inter [ 4 ] = { };
		uint8_t comp_mode [ 5 ] = { };
		uint8_t single_ref [ 5 ] [ 2 ] = { };
		uint8_t comp_ref [ 5 ] = { };
		uint8_t mv_joint [ 3 ] = { };
		uint8_t mv_sign [ 2 ] = { };
		uint8_t mv_class [ 2 ] [ 10 ] = { };
		uint8_t mv_class0 [ 2 ] = { };
		uint8_t mv_bits [ 2 ] [ 10 ] = { };
		uint8_t mv_class0_fr [ 2 ] [ 2 ] [ 3 ] = { };
		uint8_t mv_fr [ 2 ] [ 3 ] = { };
		uint8_t mv_class0_hp [ 2 ] = { };
		uint8_t mv_hp [ 2 ] = { };

	};

	struct vp9_counts {

		uint32_t tx_8 [ 2 ] [ 2 ] = { };
		uint32_t tx_16 [ 2 ] [ 3 ] = { };
		uint32_t tx_32 [ 2 ] [ 4 ] = { };
		uint32_t skip [ 3 ] [ 2 ] = { };
		uint32_t tokens [ 4 ] [ 2 ] [ 2 ] [ 6 ] [ 6 ] [ 3 ] = { };
		uint32_t more [ 4 ] [ 2 ] [ 2 ] [ 6 ] [ 6 ] [ 2 ] = { };
		uint32_t partition [ 16 ] [ 4 ] = { };
		uint32_t y_mode [ 4 ] [ 10 ] = { };
		uint32_t uv_mode [ 10 ] [ 10 ] = { };
		uint32_t filter [ 4 ] [ 3 ] = { };
		uint32_t inter_mode [ 7 ] [ 4 ] = { };
		uint32_t is_inter [ 4 ] [ 2 ] = { };
		uint32_t comp_mode [ 5 ] [ 2 ] = { };
		uint32_t single_ref [ 5 ] [ 2 ] [ 2 ] = { };
		uint32_t comp_ref [ 5 ] [ 2 ] = { };
		uint32_t mv_joint [ 4 ] = { };
		uint32_t mv_sign [ 2 ] [ 2 ] = { };
		uint32_t mv_class [ 2 ] [ 11 ] = { };
		uint32_t mv_class0 [ 2 ] [ 2 ] = { };
		uint32_t mv_bits [ 2 ] [ 10 ] [ 2 ] = { };
		uint32_t mv_class0_fr [ 2 ] [ 2 ] [ 4 ] = { };
		uint32_t mv_fr [ 2 ] [ 4 ] = { };
		uint32_t mv_class0_hp [ 2 ] [ 2 ] = { };
		uint32_t mv_hp [ 2 ] [ 2 ] = { };

	};

	extern const int8_t vp9_tree_partition [ 6 ];

	extern const int8_t vp9_tree_mode [ 18 ];

	extern const int8_t vp9_tree_segment [ 14 ];

	extern const int8_t vp9_tree_tx [ 6 ];

	extern const int8_t vp9_tree_tx_16 [ 4 ];

	extern const int8_t vp9_tree_inter_mode [ 6 ];

	extern const int8_t vp9_tree_filter [ 4 ];

	extern const int8_t vp9_tree_quarter [ 6 ];

	extern const int8_t vp9_tree_class [ 20 ];

	void vp9_counts_add ( vp9_counts& to, const vp9_counts& from );

	uint8_t vp9_merge ( uint8_t before, uint32_t zeros, uint32_t ones, uint32_t most, uint32_t share );

	uint32_t vp9_merge_tree ( const int8_t* tree, int32_t at, uint8_t* chances, const uint32_t* counts );

	void vp9_adapt_pair ( uint8_t& chance, const uint32_t ( &counts ) [ 2 ] );

	void vp9_adapt_levels ( vp9_chances& chances, const vp9_counts& counts, uint32_t share );

	void vp9_adapt_modes ( vp9_chances& chances, const vp9_counts& counts, bool filters, bool sizes, bool fine_moves );

}