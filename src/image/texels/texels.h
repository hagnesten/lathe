#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/blocks/surface/surface.h"
#include "image/bmp/bmp.h"
#include "image/picture/picture.h"

namespace image {

	enum class texel_kind : int32_t {

		NONE,
		BLOCKS,
		PLAIN,
		HALVES,
		MASKS,
		SMALL_FLOATS,
		SHARED_EXPONENT

	};

	struct texel_form {

		texel_kind kind = texel_kind::NONE;
		int32_t channels = 0;
		int32_t sample_bytes = 1;
		bool blue_first = false;
		bool filler = false;
		uint32_t masks [ 4 ] = { };
		surface_form blocks;

	};

	texel_form texels_plain ( int32_t channels, int32_t sample_bytes, bool blue_first = false, bool filler = false );

	texel_form texels_halves ( int32_t channels );

	texel_form texels_masks ( int32_t bytes, uint32_t red, uint32_t green, uint32_t blue, uint32_t alpha );

	texel_form texels_blocks ( surface_kind kind, int32_t width = 4, int32_t height = 4 );

	int64_t texels_bytes ( const texel_form& form, int32_t width, int32_t height );

	layout texels_layout ( const texel_form& form );

	void texels_float ( const texel_form& form, const uint8_t* from, float out [ 4 ] );

	void texels_whole ( const texel_form& form, const bmp_channel channels [ 4 ], const uint8_t* from, uint16_t out [ 4 ] );

	status texels_read ( const uint8_t* data, int64_t size, const texel_form& form, int32_t width, int32_t height, picture& into );

}