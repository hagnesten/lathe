#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/vectors/vectors.h"
#include "sound/effects/bands/bands.h"
#include "world/world/world.h"

#define WALLS_EVERY 0.05
#define WALLS_RAYS 5
#define WALLS_SPREAD 0.5f
#define WALLS_LOSS_MOST 96.0f
#define WALLS_MASS_CONSTANT 47.0f

namespace physics {

	struct space;

}

namespace play {

	struct walls {

		physics::space* space = nullptr;
		stock::list < world::entity > owners;
		stock::list < float > densities;
		stock::list < uint32_t > kinds;
		double age = 0.0;
		bool ready = false;

		walls ( ) = default;

		walls ( const walls& ) = delete;

		walls& operator = ( const walls& ) = delete;

		~walls ( );

	};

	struct wall_crossing {

		int32_t body = -1;
		float enter = 0.0f;
		float leave = 0.0f;

	};

	void walls_follow ( walls& state, double seconds );

	void walls_build ( walls& state, world::world& in );

	void walls_need ( walls& state, world::world& in );

	float walls_density ( uint32_t kind );

	float walls_loss ( float density, float thickness, float frequency );

	void walls_crossed ( const walls& state, stock::vector3 from, stock::vector3 to, world::entity skip, stock::list < wall_crossing >& out );

	bool walls_clear ( const walls& state, stock::vector3 from, stock::vector3 to, world::entity skip, world::entity also = world::entity ( ) );

	world::entity walls_holding ( const walls& state, stock::vector3 point, world::entity skip );

	void walls_muffle ( const walls& state, const stock::vector3d& from, const stock::vector3d& to, world::entity skip, float amount, sound::band_levels& levels );

}