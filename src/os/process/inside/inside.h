#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"

#define INSIDE_NAME 0x4544495345485441ull
#define INSIDE_ALIGN 4096ll

namespace os {

	struct inside_mark {

		int64_t offset = 0;
		int64_t size = 0;
		uint64_t name = INSIDE_NAME;

	};

	bool inside_read ( const uint8_t* bytes, int64_t size, inside_mark& out );

	bool inside_fits ( const inside_mark& mark, int64_t size );

	file_error inside_load ( const stock::text& path, stock::list < uint8_t >& out );

}