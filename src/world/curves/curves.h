#pragma once

#include "stock/essentials/integers/integers.h"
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

	void curve_order ( const curve& from, int32_t* order );

	float curve_slope ( float before, float after, float width_before, float width_after );

	float curve_sample ( const curve& from, float at );

}