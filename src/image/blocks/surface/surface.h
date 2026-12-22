#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/picture/picture.h"

#define SURFACE_TEXELS_MOST 144

namespace image {

	enum class surface_kind : int32_t {

		NONE,
		BC1,
		BC2,
		BC3,
		BC4,
		BC4_SIGNED,
		BC5,
		BC5_SIGNED,
		BC6,
		BC6_SIGNED,
		BC7,
		ETC,
		ETC_HOLES,
		ETC_ALPHA,
		ETC_ONE,
		ETC_ONE_SIGNED,
		ETC_TWO,
		ETC_TWO_SIGNED,
		ASTC,
		ASTC_SCREEN,
		ASTC_HALVES,
		UASTC

	};

	struct surface_form {

		surface_kind kind = surface_kind::NONE;
		int32_t width = 4;
		int32_t height = 4;

	};

	int32_t surface_block_bytes ( surface_kind kind );

	layout surface_layout ( surface_kind kind );

	int64_t surface_bytes ( const surface_form& form, int32_t width, int32_t height );

	void surface_blue ( uint16_t* rgba, int32_t most );

	status surface_read ( const uint8_t* data, int64_t size, const surface_form& form, int32_t width, int32_t height, picture& into );

}