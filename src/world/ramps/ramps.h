#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/types/types.h"

namespace world {

	struct ramp {

		uint32_t keys = 0;
		float at [ TYPES_GRADIENT_KEYS ] = { };
		float colors [ TYPES_GRADIENT_KEYS ] [ 4 ] = { };

	};

	void ramp_read ( const uint8_t* bytes, ramp& out );

	void ramp_write ( const ramp& from, uint8_t* bytes );

	int32_t ramp_count ( const ramp& from );

	void ramp_sample ( const ramp& from, float at, float* rgba );

}