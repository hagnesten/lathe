#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/types/types.h"

namespace world {

	struct curve {

		uint32_t keys = 0;
		float at [ TYPES_CURVE_KEYS ] = { };
		float level [ TYPES_CURVE_KEYS ] = { };

	};

	void curve_read ( const uint8_t* bytes, curve& out );

	void curve_write ( const curve& from, uint8_t* bytes );

	int32_t curve_count ( const curve& from );

	float curve_sample ( const curve& from, float at );

	bool curve_scan ( const stock::text& words, curve& out, stock::text& why );

	stock::text curve_words ( const curve& from );

	int32_t curve_sort ( curve& made, int32_t followed );

}