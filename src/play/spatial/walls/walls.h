#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/vectors/vectors.h"
#include "play/probing/probing.h"
#include "play/sharing/sharing.h"
#include "sound/effects/bands/bands.h"
#include "world/world/world.h"

#define WALLS_EVERY 0.05
#define WALLS_RAYS 5
#define WALLS_SPREAD 0.5f
#define WALLS_LOSS_MOST 96.0f
#define WALLS_MASS_CONSTANT 47.0f
#define WALLS_POINT 0.001f

namespace play {

	struct wall_matter {

		uint32_t kind = lathe::SURFACE_STONE;
		float density = 0.0f;
		int32_t body = SPACE_NONE;
		bool told = false;

	};

	struct walls {

		shared_space own;
		stock::list < probing_room > rooms;
		stock::list < wall_matter > matters;
		double age = 0.0;
		bool ready = false;

	};

	struct wall_met {

		uint32_t kind = lathe::SURFACE_STONE;
		float fraction = 0.0f;
		stock::vector3 point;
		stock::vector3 normal;

	};

	struct wall_crossing {

		float density = 0.0f;
		float enter = 0.0f;
		float leave = 0.0f;

	};

	void walls_follow ( walls& state, double seconds );

	void walls_build ( walls& state, world::world& in );

	void walls_need ( walls& state, world::world& in );

	wall_matter walls_matter ( const walls& state, int32_t body, uint64_t source );

	int32_t walls_body ( const walls& state, world::entity one );

	stock::vector3 walls_into ( const probing_room& room, stock::vector3 point );

	float walls_density ( uint32_t kind );

	float walls_loss ( float density, float thickness, float frequency );

	void walls_crossed ( const walls& state, stock::vector3 from, stock::vector3 to, world::entity skip, stock::list < wall_crossing >& out );

	bool walls_ray ( const walls& state, stock::vector3 from, stock::vector3 to, world::entity skip, world::entity also, wall_met& out );

	bool walls_clear ( const walls& state, stock::vector3 from, stock::vector3 to, world::entity skip, world::entity also = world::entity ( ) );

	world::entity walls_holding ( const walls& state, stock::vector3 point, world::entity skip );

	void walls_muffle ( const walls& state, const stock::vector3d& from, const stock::vector3d& to, world::entity skip, float amount, sound::band_levels& levels );

}