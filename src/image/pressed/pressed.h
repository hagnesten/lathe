#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define PRESSED_PICTURE_MARK 0x316369702e6c746cull
#define PRESSED_PICTURE_HEAD 20

namespace image {

	bool pressed_is ( const uint8_t* bytes, int64_t size );

	bool pressed_facts ( const uint8_t* bytes, int64_t size, picture& into );

	void pressed_write ( const picture& from, stock::list < uint8_t >& out );

	status pressed_read ( const uint8_t* bytes, int64_t size, picture& into );

}