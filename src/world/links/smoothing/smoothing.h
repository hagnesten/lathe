#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"

namespace world {

	struct smoothing_entry {

		uint32_t generation = 0;
		bool kept = false;
		placed_transform placed;

	};

	struct smoothing {

		stock::list < smoothing_entry > before;
		float blend = 1.0f;

	};

	void smoothing_capture ( smoothing& into, world& in );

	placed_transform smoothing_mix ( const placed_transform& from, const placed_transform& to, float blend );

	placed_transform smoothing_place ( const world& in, entity one );

}