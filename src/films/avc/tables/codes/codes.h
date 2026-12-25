#pragma once

#include "stock/essentials/integers/integers.h"

#define AVC_TOKEN_CODES 62
#define AVC_ZERO_CODES 16
#define AVC_RUN_CODES 15

namespace films {

	struct avc_code {

		uint8_t bits = 0;
		uint8_t length = 0;
		uint8_t value = 0;

	};

	extern const uint8_t avc_scan_4 [ 16 ];

	extern const uint8_t avc_scan_4_field [ 16 ];

	extern const uint8_t avc_scan_8 [ 64 ];

	extern const uint8_t avc_scan_8_field [ 64 ];

	extern const uint8_t avc_scale_4_inside [ 16 ];

	extern const uint8_t avc_scale_4_moved [ 16 ];

	extern const uint8_t avc_scale_8_inside [ 64 ];

	extern const uint8_t avc_scale_8_moved [ 64 ];

	extern const uint8_t avc_patterns [ 48 ] [ 2 ];

	extern const uint8_t avc_patterns_gray [ 16 ] [ 2 ];

	extern const uint8_t avc_ranges [ 64 ] [ 4 ];

	extern const uint8_t avc_lower [ 64 ];

	extern const uint8_t avc_places_8 [ 63 ];

	extern const uint8_t avc_places_8_field [ 63 ];

	extern const uint8_t avc_lasts_8 [ 63 ];

	extern const avc_code avc_token_codes [ 6 ] [ AVC_TOKEN_CODES ];

	extern const avc_code avc_zero_codes [ 15 ] [ AVC_ZERO_CODES ];

	extern const avc_code avc_zero_codes_small [ 3 ] [ 4 ];

	extern const avc_code avc_zero_codes_wide [ 7 ] [ 8 ];

	extern const avc_code avc_run_codes [ 7 ] [ AVC_RUN_CODES ];

}