#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/picture/picture.h"
#include "image/texels/texels.h"

#define DDS_HEADER 128
#define DDS_LONG_HEADER 148
#define DDS_ALPHA 0x1u
#define DDS_ALPHA_ONLY 0x2u
#define DDS_CODE 0x4u
#define DDS_SIXTEEN 0x8u
#define DDS_INDEXED 0x20u
#define DDS_COLOR 0x40u
#define DDS_GRAY 0x20000u

namespace image {

	bool dds_is ( const uint8_t* data, int64_t size );

	constexpr uint32_t dds_code ( const char ( &letters ) [ 5 ] ) {

		return static_cast < uint32_t > ( letters [ 0 ] ) | static_cast < uint32_t > ( letters [ 1 ] ) << 8 | static_cast < uint32_t > ( letters [ 2 ] ) << 16 | static_cast < uint32_t > ( letters [ 3 ] ) << 24;

	}

	texel_form dds_numbered ( uint32_t number );

	texel_form dds_coded ( uint32_t code );

	texel_form dds_masked ( const uint8_t* format );

	status dds_indexed ( const uint8_t* data, int64_t size, int32_t width, int32_t height, picture& into );

	status dds_read ( const uint8_t* data, int64_t size, picture& into );

}