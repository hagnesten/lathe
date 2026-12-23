#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/importing/importing.h"

#define CRATES_ENDING "unitypackage"
#define CRATES_BYTES_MOST 1073741824ll
#define CRATES_BLOCK 512
#define CRATES_KEY 32
#define CRATES_PLACE_MOST 4096

namespace content {

	struct crate_item {

		stock::text key;
		stock::text place;
		const uint8_t* bytes = nullptr;
		const uint8_t* mark = nullptr;
		int32_t size = 0;
		int32_t mark_size = 0;

	};

	bool crates_is ( const stock::text& path );

	bool crates_number ( const uint8_t* from, int32_t digits, int64_t& out );

	bool crates_sound ( const uint8_t* block );

	stock::text crates_name ( const uint8_t* block );

	stock::text crates_place ( const uint8_t* bytes, int32_t size );

	bool crates_read ( const uint8_t* bytes, int32_t size, stock::list < crate_item >& out, stock::text& why );

	bool crates_open ( const stock::text& path, stock::list < uint8_t >& out, stock::text& why );

	bool crates_unpack ( const stock::list < crate_item >& items, const stock::text& folder, stock::text& why );

	void crates_bring ( const stock::text& path, const stock::text& into, const import_site& site, stock::list < import_result >& out, import_progress* seen );

}