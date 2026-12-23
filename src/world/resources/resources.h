#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"

namespace world {

	uint8_t* resource_add ( world& in, int32_t type );

	world_resource* resource_find ( world& in, int32_t type );

	const world_resource* resource_find ( const world& in, int32_t type );

	const uint8_t* resource_read ( const world& in, int32_t type );

	uint8_t* resource_write ( world& in, int32_t type );

	void resources_replace ( world& into, const stock::list < world_resource >& from );

}