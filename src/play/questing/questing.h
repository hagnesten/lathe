#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sdk/lathe/lathe.h"
#include "world/commands/commands.h"
#include "world/schedule/schedule.h"
#include "world/world/world.h"

#define QUESTING_SYSTEM "lathe_quests"
#define QUESTING_PICKING "lathe_pickups"
#define QUESTING_STEP ( 1.0 / 60.0 )

namespace play {

	struct questing_touch {

		world::entity a;
		world::entity b;

	};

	void questing_add ( world::schedule& plan );

	void questing_tick ( world::system_context& context );

	float questing_seconds ( const world::world& in );

	bool questing_ruled ( const world::world& in );

	void questing_send ( world::command_list& to, const world::world& in, uint32_t word, float value, world::entity from );

	void questing_one ( world::command_list& to, const world::world& in, world::entity one, lathe::quests& of, const stock::list < lathe::deed_sent >& words, float step );

	void questing_talks ( world::world& in, world::command_list& to, float step );

	void questing_away ( world::world& in, stock::list < world::entity >& out );

	void questing_pick ( world::system_context& context );

	void questing_touches ( const world::world& in, stock::list < questing_touch >& out );

	world::entity questing_holder ( const world::world& in, world::entity from, int32_t type );

	void questing_give ( world::world& in, world::command_list& to, world::entity bag, world::entity from );

}