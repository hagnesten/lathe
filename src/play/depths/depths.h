#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "sdk/lathe/lathe.h"

namespace play {

	struct depths_mark {

		int64_t layer = 0;
		double z = 0.0;
		double along = 0.0;
		uint64_t key = 0;
		uint32_t index = 0;

	};

	struct depths_place {

		depths_mark group;
		depths_mark own;

	};

	depths_place depths_of ( const world::world& in, world::entity one, const world::placed_transform& placed, uint64_t key );

	double depths_along ( const world::placed_transform& placed, const lathe::vector2& foot, const lathe::vector2& axis );

	int32_t depths_compare ( const depths_place& a, const depths_place& b );

	int32_t depths_compare_marks ( const depths_mark& a, const depths_mark& b );

	bool depths_touched ( const world::world& in, int32_t type, uint64_t since );

}