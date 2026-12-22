#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/picture/picture.h"
#include "image/texels/texels.h"

#define KTX_HEADER 80
#define KTX_LEVEL 24
#define KTX_ASTC_FIRST 157
#define KTX_ASTC_SHAPES 14
#define KTX_ASTC_HALVES_FIRST 1000066000
#define KTX_MODEL_ETC1S 163
#define KTX_MODEL_UASTC 166
#define KTX_UASTC_GRAY_ALPHA 5
#define KTX_UASTC_TWO 6
#define KTX_FACTS_SAMPLES 28
#define KTX_FACTS_SAMPLE 16
#define KTX_LEVELS_MOST 32

namespace image {

	enum class ktx_packing : uint32_t {

		NONE,
		BASIS,
		ZSTANDARD,
		ZLIB

	};

	bool ktx_is ( const uint8_t* data, int64_t size );

	texel_form ktx_numbered ( uint32_t number );

	int64_t ktx_images ( const uint8_t* data );

	void ktx_two_channels ( picture& of, int32_t first, int32_t second );

	bool ktx_bottom_first ( const uint8_t* pairs, int64_t size );

	void ktx_turn_over ( picture& of );

	status ktx_read ( const uint8_t* data, int64_t size, picture& into );

}