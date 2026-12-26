#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "sdk/lathe/lathe.h"
#include "world/schedule/schedule.h"
#include "world/world/world.h"

#define SENSING_SYSTEM "lathe_sensing"
#define SENSING_STEP ( 1.0 / 60.0 )
#define SENSING_KNOWN_MOST 16
#define SENSING_CLOSE 0.05f
#define SENSING_TURN 6.2831853f

namespace play {

	struct sensing_mark {

		world::entity one;
		lathe::noticed made;
		stock::vector3 at;

	};

	struct sensing_run {

		world::world* in = nullptr;
		world::entity one;
		lathe::senses now;
		stock::vector3 at;
		stock::vector3 ahead;
		stock::list < lathe::sensed > known;

	};

	void sensing_add ( world::schedule& plan );

	void sensing_tick ( world::system_context& context );

	void sensing_one ( sensing_run& run, const stock::list < sensing_mark >& marks, const stock::list < lathe::noise_made >& noises, float step );

	bool sensing_sees ( sensing_run& run, const sensing_mark& mark );

	bool sensing_clear ( world::world& in, stock::vector3 from, stock::vector3 to, world::entity self, world::entity aim, uint32_t layers, bool flat );

	void sensing_note ( sensing_run& run, world::entity who, stock::vector3 place, uint32_t how );

	void sensing_forget ( sensing_run& run, float step );

	void sensing_choose ( sensing_run& run );

	void sensing_lead ( sensing_run& run, const lathe::senses& before );

	void sensing_known ( const world::world& in, world::entity one, stock::list < lathe::sensed >& out );

	stock::vector3 sensing_place ( const world::world& in, world::entity one );

}