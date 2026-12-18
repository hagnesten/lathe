#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"

#define LIVE_CHECK_DEPTH 16

namespace code {

	bool live_finite ( const world::world& in, stock::text& where );

	bool live_finite_value ( const world::world& in, int32_t type, const uint8_t* bytes, int32_t depth );

	void live_place ( const world::world& in, int32_t type, const char* what, stock::text& where );

}