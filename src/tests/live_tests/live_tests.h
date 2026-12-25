#pragma once

#include "tests/suite/suite.h"
#include "code/live/session/session.h"
#include "code/live/watch/watch.h"

namespace tests {

	struct live_bench {

		code::toolset tools;
		stock::text sdk;
		stock::text root;
		code::build_request asked;
		world::entity made [ 10 ] = { };
		int32_t ticks = 0;

	};

	struct live_notes {

		int32_t before = 0;
		int32_t after = 0;
		int32_t heard = 0;
		int32_t ticks = 0;

	};

	void live_count_ticks ( world::system_context& context );

	bool live_begin ( const char* test, live_bench& bench, world::world& game, world::schedule& plan, code::live_session& live, check& report );

	double live_x ( const world::world& game, world::entity which );

	int64_t live_points ( const world::world& game );

	bool live_all_x ( const world::world& game, const live_bench& bench, double wanted );

	bool live_write ( const live_bench& bench, const char* relative, const char* content );

	void live_swaps_code_and_keeps_state ( check& report );

	void live_converts_changed_components ( check& report );

	void live_tells_the_game_around_a_swap ( check& report );

	void live_rolls_back_a_bad_first_tick ( check& report );

	void live_keeps_running_code_when_a_build_fails ( check& report );

	void live_refuses_a_swap_that_cannot_schedule ( check& report );

	void live_watch_builds_changes_in_the_background ( check& report );

	bool live_take ( code::live_watch& watch, bool& fine, stock::text& library );

	void live_watch_builds_when_asked ( check& report );

	void live_watch_follows_new_and_deleted_files ( check& report );

	void live_tests ( suite& into );

}