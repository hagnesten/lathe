#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"

namespace world {

	struct smoothing_entry {

		uint32_t generation = 0;
		placed_transform placed;

	};

	struct smoothing {

		stock::list < smoothing_entry > before;
		float blend = 1.0f;
		uint64_t edition = 0;
		uint64_t tick = 0;
		int64_t captured = 0;

	};

	void smoothing_capture ( smoothing& into, world& in );

	placed_transform smoothing_mix ( const placed_transform& from, const placed_transform& to, float blend );

	placed_transform smoothing_place ( const world& in, entity one );

}