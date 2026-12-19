#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define FRAGMENTS_PART_BYTES 1024
#define FRAGMENTS_PARTS_MOST 4096

namespace net {

	enum class fragment_result : uint8_t {

		HELD,
		DONE,
		BROKEN

	};

	struct fragment_assembly {

		stock::list < uint8_t > bytes;
		uint16_t parts = 0;
		uint16_t next = 0;
		bool open = false;

	};

	int32_t fragments_count ( int32_t size );

	bool fragments_fit ( int32_t size, int32_t most );

	fragment_result fragments_add ( fragment_assembly& into, uint16_t part, uint16_t parts, const uint8_t* bytes, int32_t size, int32_t most );

	void fragments_reset ( fragment_assembly& of );

}