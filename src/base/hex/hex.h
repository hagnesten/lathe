#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace base {

	int32_t hex_value ( char letter );

	text hex_write ( const void* data, int64_t size, bool capitals = false );

	bool hex_read ( const char* letters, int32_t amount, list < uint8_t >& out );

}