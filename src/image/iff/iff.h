#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define IFF_HEAD 12
#define IFF_HALVES 0x80
#define IFF_HOLDS 0x800
#define IFF_MASK_PLANE 1
#define IFF_MASK_COLOR 2
#define IFF_MASK_LASSO 3

namespace image {

	struct iff_file {

		int32_t width = 0;
		int32_t height = 0;
		int32_t planes = 0;
		int32_t mask = 0;
		int32_t packing = 0;
		int32_t clear = 0;
		uint32_t mode = 0;
		bool chunky = false;
		const uint8_t* colors = nullptr;
		int32_t colors_count = 0;
		const uint8_t* body = nullptr;
		int64_t body_size = 0;

	};

	bool iff_is ( const uint8_t* bytes, int64_t size );

	bool iff_named ( const uint8_t* at, const char* letters );

	status iff_read ( const uint8_t* bytes, int64_t size, picture& into );

	status iff_chunks ( const uint8_t* bytes, int64_t size, iff_file& out );

	void iff_color ( const iff_file& file, uint32_t value, uint8_t held [ 3 ] );

}