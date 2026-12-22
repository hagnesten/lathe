#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define PCX_HEAD 128
#define PCX_COLORS_TAIL 769
#define PCX_COLORS_MARK 12
#define PCX_RUN 0xC0

namespace image {

	bool pcx_is ( const uint8_t* bytes, int64_t size );

	status pcx_read ( const uint8_t* bytes, int64_t size, picture& into );

	bool pcx_unpack ( const uint8_t* from, int64_t size, int64_t wanted, stock::list < uint8_t >& out );

}