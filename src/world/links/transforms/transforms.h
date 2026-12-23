#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "world/world/world.h"

#define TRANSFORMS_DEPTH 64

namespace world {

	struct placed_transform {

		stock::vector3d position;
		stock::quaternion rotation;
		stock::vector3 scale = { 1.0f, 1.0f, 1.0f };
		float spare = 0.0f;

	};

	struct moved_transform {

		entity one;
		stock::vector3d position;
		stock::quaternion rotation;
		bool turned = false;

	};

	bool transforms_placed ( const world& in, entity which );

	bool transforms_touched ( const world& in, const table& rows, const table_chunk& chunk, uint64_t since );

	bool transforms_any_touched ( const world& in, uint64_t since );

	placed_transform transforms_local ( const world& in, entity which, const stock::list < moved_transform >* moved = nullptr );

	placed_transform transforms_combine ( const placed_transform& parent, const placed_transform& local );

	placed_transform transforms_under ( const placed_transform& parent, const placed_transform& placed );

	void transforms_put ( world& in, entity which, const placed_transform& local );

	bool transforms_attach ( world& in, entity child, entity parent, bool stay );

	int32_t transforms_update ( world& in );

	placed_transform transforms_read ( const world& in, entity which );

	placed_transform transforms_world ( const world& in, entity which, const stock::list < moved_transform >* moved = nullptr );

}