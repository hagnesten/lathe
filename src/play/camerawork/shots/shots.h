#pragma once

#include "stock/essentials/integers/integers.h"
#include "code/loader/host/host.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"

#define SHOTS_SYSTEM "lathe_shots"
#define SHOTS_STEP ( 1.0 / 60.0 )

namespace play {

	struct shot_seen {

		world::entity live;
		float gone = 1.0f;

	};

	void shots_add ( world::schedule& plan, const world::type_registry* types );

	void shots_tick ( world::system_context& context );

	float shots_step_of ( const world::world& in );

	void shots_advance ( world::world& in, int32_t cameras, float step );

	bool shots_read ( const world::world& in, world::entity one, lathe::shot& out );

	world::entity shots_best ( world::world& in, int32_t cameras );

	bool shots_whole ( const world::world& in, world::entity one, int32_t cameras );

	world::entity shots_live ( world::world& in, int32_t cameras );

	float shots_ease ( float passed );

	float shots_passed_seen ( const world::world& in, float passed, float seconds );

	shot_seen shots_seen ( world::world& in, int32_t cameras );

	float shots_share ( const world::world& in, const shot_seen& seen, world::entity one );

}