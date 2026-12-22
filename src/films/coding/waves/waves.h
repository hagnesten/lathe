#pragma once
#include "stock/essentials/integers/integers.h"

#define WAVES_SIDE 8
#define WAVES_BLOCK 64
#define WAVES_MOST 2047

namespace films {

	extern const uint8_t waves_order [ WAVES_BLOCK ];

	void waves_apart ( const uint8_t* from, int64_t stride, int32_t* out );

	void waves_together ( int32_t* values, uint8_t* to, int64_t stride );

	void waves_flat ( int32_t first, uint8_t* to, int64_t stride );

	void waves_split ( int32_t* v, int32_t shift );

	void waves_join ( int32_t* v, int32_t shift );

	void waves_turn ( int32_t* v );

	void waves_steps ( int32_t plane, int32_t quality, int32_t* steps );

}