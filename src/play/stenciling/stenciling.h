#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"

namespace play {

	struct stenciling_by {

		world::entity stencil;
		bool outside = false;

	};

	stenciling_by stenciling_of ( const world::world& in, world::entity one );

	bool stenciling_read ( const world::world& in, world::entity one, bool& shown );

	float stenciling_edge ( const world::world& in, world::entity stencil );

}