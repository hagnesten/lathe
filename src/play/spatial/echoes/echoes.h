#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/positions/positions.h"
#include "stock/math/vectors/vectors.h"
#include "stock/numbers/random/random.h"
#include "play/spatial/air/air.h"
#include "play/spatial/walls/walls.h"
#include "sound/effects/bands/bands.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

#define ECHOES_RAYS_FIRST 64
#define ECHOES_RAYS_EACH 8
#define ECHOES_RAYS_BAKED 1024
#define ECHOES_BOUNCES 12
#define ECHOES_REACH 200.0f
#define ECHOES_OFF_WALL 0.001f
#define ECHOES_FORGET 0.5
#define ECHOES_DECAY_LEAST 0.05f
#define ECHOES_DECAY_MOST 20.0f
#define ECHOES_LEVEL_LEAST -60.0f
#define ECHOES_LEVEL_MOST 12.0f
#define ECHOES_NEAR 0.25f
#define ECHOES_HIDDEN 0.01f

namespace play {

	struct echo_facts {

		bool any = false;
		float decay [ BANDS_COUNT ] = { };
		float span = 1.0f;
		float level = ECHOES_LEVEL_LEAST;

	};

	struct echo_tally {

		double hits = 0.0;
		double escaped = 0.0;
		double lengths = 0.0;
		double soaked [ BANDS_COUNT ] = { };
		double firsts = 0.0;
		double cubes = 0.0;

	};

	struct echoes {

		echo_tally heard;
		stock::random_state turn;
		echo_facts now;

	};

	float echoes_soaks ( uint32_t kind, int32_t band );

	stock::vector3 echoes_aim ( stock::random_state& turn );

	void echoes_trace ( const walls& between, stock::vector3 from, int32_t rays, stock::random_state& turn, echo_tally& into );

	void echoes_fade ( echo_tally& tally, double kept );

	echo_facts echoes_sum ( const echo_tally& tally, const air& around );

	echo_facts echoes_points ( world::world& in, const walls& between, const stock::vector3d& ear );

	echo_facts echoes_live ( echoes& state, const walls& between, const stock::vector3d& ear, const air& around, double seconds );

	lathe::echo_point_3d echoes_bake ( const walls& between, const stock::vector3d& place, const air& around );

}