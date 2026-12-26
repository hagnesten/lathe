#pragma once

#include "physics/dynamics/zones/zones.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"

namespace play {

	struct swell {

		int32_t zone = 0;
		lathe::water_waves waves;
		double place [ 2 ] = { };
		double half [ 2 ] = { };
		double seconds = 0.0;

	};

	bool swelling_height ( const void* given, double x, double z, float ago, float& out );

	bool swelling_read ( const world::world& in, world::entity one, double seconds, swell& out );

}