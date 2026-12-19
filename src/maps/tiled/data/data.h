#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace maps {

	bool data_blank ( char letter );

	bool data_csv ( const char* letters, int32_t size, int64_t count, stock::list < uint32_t >& out, stock::text& why );

	bool data_base64 ( const char* letters, int32_t size, const char* compression, int64_t count, stock::list < uint32_t >& out, stock::text& why );

	bool data_bytes ( const stock::list < uint8_t >& bytes, int64_t count, stock::list < uint32_t >& out, stock::text& why );

}