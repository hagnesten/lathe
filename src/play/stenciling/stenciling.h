#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"

#define STENCILING_MOST 16
#define STENCILING_LARGEST 256

namespace play {

	struct stenciling_by {

		world::entity stencil;
		bool outside = false;
		bool trims = false;

	};

	stenciling_by stenciling_of ( const world::world& in, world::entity one );

	bool stenciling_read ( const world::world& in, world::entity one, bool& shown );

	float stenciling_edge ( const world::world& in, world::entity stencil );

	bool stenciling_cuts ( const world::world& in, world::entity stencil );

	void stenciling_add ( const world::world& in, world::entity stencil, stock::list < world::entity >& path, stock::list < world::entity >& out );

}