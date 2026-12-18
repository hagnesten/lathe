#pragma once

#include "stock/essentials/integers/integers.h"

#define ADLER_MODULUS 65521u
#define ADLER_RUN_MOST 5552

namespace stock {

	uint32_t adler32 ( const void* data, int64_t size, uint32_t before = 1 );

}