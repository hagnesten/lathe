#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"

#define CROSSING_SYSTEM "lathe_crossing"
#define CROSSING_SLACK 0.1f

namespace play {

	struct crossing_side {

		world::entity one;
		world::entity outer;
		lathe::enclosure what;
		stock::vector3d place;
		stock::quaternion turn;
		stock::vector3 scale;
		stock::vector3 velocity;
		stock::vector3 spin;

	};

	struct crossing_move {

		world::entity one;
		int32_t from = 0;
		int32_t to = 0;
		stock::vector3d center;

	};

	void crossing_add ( world::schedule& plan, const world::type_registry* types );

	void crossing_tick ( world::system_context& context );

	void crossing_run ( world::world& in, bool flat );

	void crossing_sides ( world::world& in, bool flat, stock::list < crossing_side >& out );

	bool crossing_pushed ( const world::world& in, const shared_space& of, world::entity one );

	int32_t crossing_side_of ( const stock::list < crossing_side >& sides, world::entity one );

	void crossing_gather ( const world::world& in, bool flat, stock::list < world::entity >& out );

	void crossing_tied ( const world::world& in, bool flat, stock::list < world::entity >& out );

	bool crossing_inside ( const crossing_side& side, stock::vector3 point, bool flat, float slack );

	int32_t crossing_where ( const world::world& in, const stock::list < crossing_side >& sides, world::entity one, int32_t from, stock::vector3d at, bool flat );

	void crossing_go ( world::world& in, const crossing_move& move, const crossing_side& from, const crossing_side& to );

	void crossing_legs ( world::world& in, world::entity one, const crossing_side& from, const crossing_side& to );

	stock::vector3d crossing_point ( stock::vector3d point, const crossing_side& from, const crossing_side& to );

	stock::vector3d crossing_velocity ( stock::vector3d velocity, stock::vector3d at, const crossing_side& from, const crossing_side& to );

	stock::vector3 crossing_way ( stock::vector3 way, const crossing_side& from, const crossing_side& to );

	stock::quaternion crossing_upright ( stock::quaternion turn );

}