#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"

namespace workshop {

	struct rejoining_shapes {

		world::type_registry types;

	};

	bool rejoining_plain ( void* given, const stock::text& from, stock::text& out );

}