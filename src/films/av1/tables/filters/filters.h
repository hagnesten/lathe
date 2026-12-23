#pragma once

#include "stock/essentials/integers/integers.h"

namespace films {

	extern const int16_t av1_taps [ 6 ] [ 16 ] [ 8 ];

	extern const int16_t av1_bent_taps [ 193 ] [ 8 ];

	extern const int16_t av1_grow_taps [ 64 ] [ 8 ];

	extern const int8_t av1_intra_taps [ 5 ] [ 8 ] [ 7 ];

	extern const int16_t av1_slopes [ 90 ];

	extern const uint8_t av1_fades_4 [ 4 ];

	extern const uint8_t av1_fades_8 [ 8 ];

	extern const uint8_t av1_fades_16 [ 16 ];

	extern const uint8_t av1_fades_32 [ 32 ];

	extern const uint8_t av1_fades_64 [ 64 ];

	extern const uint8_t av1_overlap_2 [ 2 ];

	extern const uint8_t av1_overlap_4 [ 4 ];

	extern const uint8_t av1_overlap_8 [ 8 ];

	extern const uint8_t av1_overlap_16 [ 16 ];

	extern const uint8_t av1_overlap_32 [ 32 ];

	extern const uint8_t av1_wedge_odd [ 64 ];

	extern const uint8_t av1_wedge_even [ 64 ];

	extern const uint8_t av1_wedge_upright [ 64 ];

	extern const uint8_t av1_blend_fades [ 128 ];

	extern const uint8_t av1_distance_weights [ 4 ] [ 2 ];

	extern const uint8_t av1_distance_shares [ 4 ] [ 2 ];

	extern const int16_t av1_quotients [ 257 ];

	extern const int16_t av1_span_shares [ 32 ];

	extern const uint8_t av1_dering_colors [ 2 ] [ 2 ] [ 8 ];

	extern const int8_t av1_dering_places [ 8 ] [ 2 ] [ 2 ];

	extern const uint8_t av1_box_sets [ 16 ] [ 4 ];

}