#pragma once

#include "stock/essentials/integers/integers.h"

#define DERIVING_KEY_BYTES 32
#define DERIVING_MOST ( 255 * DERIVING_KEY_BYTES )

namespace stock {

	bool deriving_expand ( const uint8_t* key, const void* facts, int64_t facts_size, uint8_t* out, int32_t size );

}