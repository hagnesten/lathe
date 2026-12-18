#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace stock {

	int32_t hex_value ( char letter );

	text hex_write ( const void* data, int64_t size, bool capitals = false );

	bool hex_read ( const char* letters, int32_t amount, list < uint8_t >& out );

}