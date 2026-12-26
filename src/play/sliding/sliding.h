#pragma once

#include "stock/essentials/integers/integers.h"
#include "world/world/world.h"

namespace play {

	struct sliding_state {

		double x = 0.0;
		double y = 0.0;
		int32_t count = 0;
		bool anew = false;
		bool moved = false;

	};

	void sliding_update ( sliding_state& state, world::world& in, double x, double y, uint64_t since );

	bool sliding_of ( const world::world& in, world::entity one, double x, double y, double* out );

}