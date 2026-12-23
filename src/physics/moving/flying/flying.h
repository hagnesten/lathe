#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "physics/dynamics/space/space.h"
#include "physics/dynamics/queries/queries.h"
#include "physics/moving/arcs/arcs.h"

#define FLYING_PIECES 64
#define FLYING_MOMENT 0.000000001
#define FLYING_REACH 0.1
#define FLYING_LEVEL 0.7
#define FLYING_FELT 0.001
#define FLYING_ROLLS ( 2.0 / 7.0 )

namespace physics {

	struct fly_settings {

		double radius = 0.1;
		stock::vector3d gravity = { 0.0, -9.81, 0.0 };
		double bounce = 0.4;
		double friction = 0.3;
		double rest_speed = 0.3;
		query_filter filter;

	};

	struct fly_state {

		stock::vector3d place;
		stock::vector3d velocity;
		stock::vector3 ground;
		bool sliding = false;
		bool resting = false;

	};

	struct fly_event {

		double time = 0.0;
		uint64_t key = 0;
		stock::vector3 point;
		stock::vector3 normal;
		double speed = 0.0;
		bool rested = false;
		stock::vector3 block;

	};

	shape flying_shape ( const fly_settings& how );

	void flying_step ( const space& in, const fly_settings& how, double from, double step, fly_state& state, stock::list < fly_event >& events );

	double flying_free ( const space& in, const fly_settings& how, double time, double left, fly_state& state, stock::list < fly_event >& events );

	double flying_slide ( const space& in, const fly_settings& how, double time, double left, fly_state& state, stock::list < fly_event >& events );

	void flying_bounce ( const fly_settings& how, const arc_hit& met, double time, fly_state& state, stock::list < fly_event >& events );

}