#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define ZIP_LOCAL 0x04034b50u
#define ZIP_LISTED 0x02014b50u
#define ZIP_END 0x06054b50u
#define ZIP_LOCAL_BYTES 30
#define ZIP_LISTED_BYTES 46
#define ZIP_END_BYTES 22
#define ZIP_WORDS_MOST 65535
#define ZIP_KEPT 0
#define ZIP_DEFLATED 8

namespace stock {

	struct zip_entry {

		text name;
		int32_t how = 0;
		uint32_t check = 0;
		int64_t packed = 0;
		int64_t size = 0;
		int64_t at = 0;
		bool locked = false;

	};

	bool zip_is ( const uint8_t* bytes, int64_t size );

	bool zip_open ( const uint8_t* bytes, int64_t size, list < zip_entry >& out );

	const zip_entry* zip_find ( const list < zip_entry >& entries, const char* name );

	bool zip_take ( const uint8_t* bytes, int64_t size, const zip_entry& one, int64_t most, list < uint8_t >& out );

}