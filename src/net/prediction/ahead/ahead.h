#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "net/replication/states/states.h"
#include "sdk/lathe/lathe.h"

#define AHEAD_LEAVES 1.25
#define AHEAD_SETTLED 0.001
#define AHEAD_TURNED 0.99999f
#define AHEAD_HANDOVER 0.25

namespace net {

	struct client_side;

	struct ahead_wheel {

		world::entity one;
		lathe::vehicle_wheel wheel;
		lathe::position place;
		lathe::rotation turn;

	};

	struct ahead_drive {

		bool on = false;
		lathe::vehicle car;
		stock::list < ahead_wheel > wheels;

	};

	struct ahead_state {

		int64_t tick = -1;
		entity_state state;
		ahead_drive drive;
		stock::list < uint8_t > shape;

	};

	struct ahead_spot {

		stock::vector3d place;
		stock::quaternion turn;

	};

	struct ahead_body {

		uint32_t net = 0;
		world::entity local;
		stock::list < ahead_state > history;
		ahead_spot drawn;
		stock::vector3 moved;
		stock::quaternion turned;
		bool leaving = false;
		bool crossing = false;

	};

	struct ahead_saved {

		world::entity one;
		ahead_spot spot;
		lathe::rotation_2d angle;

	};

	struct ahead_motion {

		bool walks = false;
		bool solid = false;
		bool flat = false;
		lathe::walker walker;
		lathe::rigid_body_3d body;
		lathe::rigid_body_2d body_2d;
		ahead_drive drive;

	};

	struct ahead_group {

		stock::list < ahead_body > bodies;
		stock::list < ahead_saved > saved;
		int64_t corrections = 0;

	};

	bool ahead_covers ( const world::world& in, world::entity player, world::entity one, double slack );

	bool ahead_spot_read ( const world::world& in, world::entity one, ahead_spot& out );

	void ahead_spot_write ( world::world& in, world::entity one, const ahead_spot& from );

	void ahead_tell ( world::world& in );

	void ahead_tell_one ( world::world& in, world::entity one );

	void ahead_hear ( world::world& in, world::entity one );

	void ahead_drive_read ( const world::world& in, world::entity one, ahead_drive& out );

	void ahead_drive_write ( world::world& in, world::entity one, const ahead_drive& from );

	void ahead_shape_read ( const world::world& in, world::entity one, stock::list < uint8_t >& out );

	void ahead_shape_write ( world::world& in, world::entity one, const stock::list < uint8_t >& from );

	void ahead_motion_read ( const world::world& in, world::entity one, ahead_motion& out );

	void ahead_motion_write ( world::world& in, world::entity one, const ahead_motion& from );

	int32_t ahead_find ( const ahead_group& of, uint32_t net );

	void ahead_choose ( client_side& of );

	void ahead_join ( client_side& of, uint32_t net, world::entity one );

	void ahead_leave ( client_side& of, ahead_body& one );

	const entity_state* ahead_truth ( const client_side& of, uint32_t net );

	bool ahead_right ( const client_side& of, int64_t tick );

	ahead_spot ahead_here ( const client_side& of, const ahead_body& one, bool late );

	ahead_spot ahead_shifted ( const ahead_spot& from, const ahead_body& by, double left );

	void ahead_look ( client_side& of );

	void ahead_put ( client_side& of, int64_t tick );

	void ahead_keep ( client_side& of, int64_t tick );

	void ahead_write ( client_side& of, int64_t tick );

	void ahead_finish ( client_side& of );

	double ahead_left ( const client_side& of, const ahead_body& one, double ticks );

	void ahead_settle ( client_side& of );

	void ahead_draw ( client_side& of, double part );

	void ahead_draw_end ( client_side& of );

}