#pragma once

#include "graphics/meshes/meshes.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"

#define HEAVENS_MOON_DAY 0.15f
#define HEAVENS_MOON_NIGHT 0.6f
#define HEAVENS_MOON_RISES -0.2f
#define HEAVENS_MOON_WHOLE -0.26f
#define HEAVENS_STARS_RISE -0.08f
#define HEAVENS_STARS_WHOLE -0.22f

namespace play {

	struct heavens_place {

		double across = 0.0;
		double up = 0.0;

	};

	struct heavens_view {

		stock::vector3 sun;
		stock::vector3 moon;
		stock::vector3 pole;
		stock::vector3 spring;

	};

	double heavens_days ( const lathe::day_3d& of, double seconds );

	heavens_place heavens_turned ( double along, double beside, double days );

	heavens_place heavens_sun ( double days );

	heavens_place heavens_moon ( double days );

	stock::vector3 heavens_toward ( const lathe::day_3d& of, double days, const heavens_place& place );

	heavens_view heavens_seen ( const lathe::day_3d& of, double seconds );

	void heavens_apply ( const lathe::day_3d& of, double seconds, graphics::mesh_light& out );

}