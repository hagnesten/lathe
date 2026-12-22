#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/vp9/chances/chances.h"

#define VP9_NO_BLOCK 14

namespace films {

	extern const uint8_t vp9_remap [ 255 ];

	extern const uint8_t vp9_subsize [ 4 ] [ 13 ];

	extern const uint8_t vp9_plane_size [ 13 ] [ 2 ] [ 2 ];

	extern const int8_t vp9_near_places [ 13 ] [ 8 ] [ 2 ];

	extern const int16_t vp9_taps [ 4 ] [ 16 ] [ 8 ];

	extern const int16_t vp9_quant_dc [ 3 ] [ 256 ];

	extern const int16_t vp9_quant_ac [ 3 ] [ 256 ];

	extern const int16_t vp9_cosines [ 33 ];

	extern const int16_t vp9_scan_4_plain [ 16 ];

	extern const int16_t vp9_scan_4_down [ 16 ];

	extern const int16_t vp9_scan_4_across [ 16 ];

	extern const int16_t vp9_scan_8_plain [ 64 ];

	extern const int16_t vp9_scan_8_down [ 64 ];

	extern const int16_t vp9_scan_8_across [ 64 ];

	extern const int16_t vp9_scan_16_plain [ 256 ];

	extern const int16_t vp9_scan_16_down [ 256 ];

	extern const int16_t vp9_scan_16_across [ 256 ];

	extern const int16_t vp9_scan_32 [ 1024 ];

	extern const uint8_t vp9_pareto [ 128 ] [ 8 ];

	extern const uint8_t vp9_key_partition [ 16 ] [ 3 ];

	extern const uint8_t vp9_key_y_mode [ 10 ] [ 10 ] [ 9 ];

	extern const uint8_t vp9_key_uv_mode [ 10 ] [ 9 ];

	extern const vp9_chances vp9_first_chances;

}