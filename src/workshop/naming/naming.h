#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"

namespace workshop {

	stock::text naming_title ( const world::world& in, world::entity one );

	stock::text naming_label ( const char* name );

	uint64_t naming_find ( const world::world& in, uint32_t scene, const char* name );

}