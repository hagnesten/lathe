#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "play/hearing/hearing.h"
#include "world/commands/commands.h"
#include "world/schedule/schedule.h"
#include "world/world/world.h"
#include "sdk/lathe/lathe.h"

#define STAGING_SYSTEM "lathe_cutscenes"
#define STAGING_STEP 0.0166666667
#define STAGING_RANK 1000000
#define STAGING_DEEP 8
#define STAGING_BELOW 64
#define STAGING_JUMP 0.25f

namespace play {

	struct staging_run {

		world::world* in = nullptr;
		world::command_list* commands = nullptr;
		hearing_state* heard = nullptr;
		bool jumped = false;

	};

	void staging_add ( world::schedule& plan, hearing_state* heard );

	void staging_tick ( world::system_context& context );

	void staging_parts ( const world::world& in, world::entity one, stock::list < world::entity >& out );

	void staging_step ( staging_run& run, world::entity one, float now, bool ends, int32_t deep );

	void staging_unseen ( world::world& in, world::entity one, bool hides, int32_t deep );

	void staging_begin ( staging_run& run, world::entity target, lathe::cut_part& part );

	void staging_during ( staging_run& run, world::entity target, const lathe::cut_part& part, float passed, bool ends, int32_t deep );

	void staging_end ( staging_run& run, world::entity target, lathe::cut_part& part );

}