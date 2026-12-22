#pragma once

#include "stock/essentials/integers/integers.h"

#define WEBP_BLOCK_MODES 10
#define WEBP_BLOCK_MODE_ODDS 9
#define WEBP_PLANES 4
#define WEBP_BANDS 8
#define WEBP_NEIGHBORS 3
#define WEBP_TOKEN_ODDS 11
#define WEBP_STEPS 128

namespace image {

	extern const uint8_t webp_block_mode_odds [ WEBP_BLOCK_MODES ] [ WEBP_BLOCK_MODES ] [ WEBP_BLOCK_MODE_ODDS ];

	extern const uint8_t webp_token_update_odds [ WEBP_PLANES ] [ WEBP_BANDS ] [ WEBP_NEIGHBORS ] [ WEBP_TOKEN_ODDS ];

	extern const uint8_t webp_token_odds [ WEBP_PLANES ] [ WEBP_BANDS ] [ WEBP_NEIGHBORS ] [ WEBP_TOKEN_ODDS ];

	extern const uint8_t webp_first_steps [ WEBP_STEPS ];

	extern const uint16_t webp_other_steps [ WEBP_STEPS ];

}