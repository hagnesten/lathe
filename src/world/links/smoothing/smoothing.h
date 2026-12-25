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
		stock::list < uint32_t > exact;
		stock::list < uint32_t > turned;
		uint64_t edition = 0;
		uint64_t tick = 0;
		int64_t captured = 0;

	};

	void smoothing_capture ( smoothing& into, world& in );

	void smoothing_exact ( smoothing& into, const stock::list < entity >& moved, const stock::list < entity >& turned );

	void smoothing_mark ( stock::list < uint32_t >& marks, const stock::list < entity >& which );

	bool smoothing_marked ( const stock::list < uint32_t >& marks, entity one );

	bool smoothing_is_exact ( const world& in, const smoothing& of, entity one );

	entity smoothing_turner ( const world& in, const smoothing& of, entity one );

	placed_transform smoothing_mix ( const placed_transform& from, const placed_transform& to, float blend );

	placed_transform smoothing_from ( const world& in, entity one, const placed_transform& now );

	placed_transform smoothing_place ( const world& in, entity one );

}