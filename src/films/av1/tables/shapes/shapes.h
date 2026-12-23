#pragma once

#include "stock/essentials/integers/integers.h"

namespace films {

	extern const uint8_t av1_subsize [ 10 ] [ 22 ];

	extern const uint8_t av1_plane_size [ 22 ] [ 2 ] [ 2 ];

	extern const uint8_t av1_tx_whole [ 22 ];

	extern const uint8_t av1_tx_halves [ 19 ];

	extern const uint8_t av1_tx_small [ 19 ];

	extern const uint8_t av1_tx_large [ 19 ];

	extern const uint8_t av1_tx_kept [ 19 ];

	extern const uint8_t av1_type_of_mode [ 14 ];

	extern const uint8_t av1_types_intra [ 2 ] [ 7 ];

	extern const uint8_t av1_types_inter [ 3 ] [ 16 ];

	extern const uint8_t av1_types_allowed_intra [ 3 ] [ 16 ];

	extern const uint8_t av1_types_allowed_inter [ 4 ] [ 16 ];

	extern const uint8_t av1_row_shift [ 19 ];

	extern const int16_t av1_matrix_places [ 19 ];

	extern const uint8_t av1_near_levels [ 3 ] [ 5 ] [ 2 ];

	extern const uint8_t av1_near_ranges [ 3 ] [ 3 ] [ 2 ];

	extern const uint8_t av1_pair_contexts [ 3 ] [ 5 ];

	extern const uint8_t av1_wedge_book [ 3 ] [ 16 ] [ 3 ];

}