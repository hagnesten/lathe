#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"
#include "image/texels/texels.h"

#define KTX_OLDER_HEADER 64
#define KTX_OLDER_SAME 0x04030201u
#define KTX_OLDER_ASTC 0x93B0u
#define KTX_OLDER_ASTC_SCREEN 0x93D0u
#define KTX_OLDER_ASTC_SHAPES 14

namespace image {

	struct ktx_older_reader {

		const uint8_t* data = nullptr;
		int64_t size = 0;
		bool turned = false;

		uint32_t number ( int64_t at ) const;

	};

	bool ktx_older_is ( const uint8_t* data, int64_t size );

	surface_kind ktx_older_blocks ( uint32_t number );

	texel_form ktx_older_packed ( uint32_t type, bool blue_first );

	texel_form ktx_older_form ( uint32_t type, uint32_t channels, uint32_t inside );

	bool ktx_older_from_bottom ( const ktx_older_reader& from );

	status ktx_older_read ( const uint8_t* data, int64_t size, picture& into );

}