#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/numbers/random/random.h"
#include "world/world/world.h"

namespace world {

	enum class stream_owner : uint64_t {

		SYSTEM,
		NETWORK_ID,
		SCENE_ID

	};

	stock::random_state stream_start ( const world& in, const stock::text& system, entity one );

}