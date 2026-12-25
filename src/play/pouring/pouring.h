#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "physics/geometry/frames/frames.h"
#include "physics/liquid/flowing/flowing.h"
#include "play/mixing/mixing.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"

#define POURING_HEAD_BYTES 48
#define POURING_SPACING_LEAST 0.01f
#define POURING_RATE_LEAST 60.0f
#define POURING_RATE_MOST 1920.0f
#define POURING_LIGHTEST 0.001f
#define POURING_TURN 2.399963229728653
#define POURING_LITERS 1000.0f

namespace play {

	struct pour_head {

		uint64_t key = 0;
		uint64_t box = 0;
		uint64_t set = 0;
		stock::vector3 from;
		int32_t count = 0;
		float quiet = 0.0f;
		int32_t born = 0;

	};

	struct pour {

		pour_head head;
		physics::soft_state state;
		stock::list < float > ages;
		stock::list < int32_t > serials;

	};

	struct pour_liquid {

		lathe::drops_3d what;
		physics::flow_rule rule;
		physics::far_pose place;
		stock::vector3 size;
		uint64_t box = 0;
		uint64_t mark = 0;

	};

	struct pour_spout {

		world::entity liquid;
		lathe::liquid_spout_3d what;
		physics::far_pose place;

	};

	struct pour_work {

		pour_liquid what;
		stock::list < physics::soft_pin > pins;
		physics::flow_run run;
		bool taken = false;

	};

	struct pour_tick {

		stock::list < world::entity > found;
		stock::list < pour > now;
		stock::list < pour_work > work;
		bool any = false;

	};

	void pouring_ready ( world::world& in, shared_space& of, float step, int64_t tick, stock::list < pour >& before, pour_tick& out );

	void pouring_items ( pour_tick& from, float step, stock::list < mix_item >& out );

	void pouring_end ( world::world& in, shared_space& of, float step, pour_tick& from );

	bool pouring_look_up ( const world::world& in, world::entity one, pour_liquid& out );

	void pouring_fill ( const pour_liquid& what, pour& of );

	void pouring_add ( const physics::far_pose& from, stock::vector3 at, stock::vector3 velocity, float age, pour& to );

	void pouring_number ( pour& of );

	void pouring_drop ( pour& of, auto&& gone );

	void pouring_spouts ( const world::world& in, stock::list < pour_spout >& out );

	void pouring_spout ( const pour_liquid& what, const pour_spout& from, int64_t tick, float step, pour& of );

	void pouring_measure ( world::world& in, const stock::list < world::entity >& liquids, const stock::list < pour >& all );

	void pouring_read ( const world::world& in, stock::list < pour >& out );

	void pouring_save ( world::world& in, const stock::list < pour >& from );

	bool pouring_shown ( const world::world& in, world::entity one, const stock::list < pour >& all, stock::list < stock::vector3 >& points, stock::vector3& from );

}