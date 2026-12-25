#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "sdk/lathe/lathe.h"

#define PROBING_PROBES 1000

namespace tests {

	struct probing_bench {

		bodies_bench bodies;
		world::entity wall;
		world::entity slab;
		world::entity ball;

	};

	struct probing_answers {

		world::entity seer;
		lathe::hit swept;
		lathe::hit swept_flat;
		lathe::hit near;
		lathe::hit near_flat;
		lathe::hit batch [ 2 ];
		lathe::passage across [ 3 ];
		lathe::passage across_flat;
		lathe::passage seen [ 1 ];
		int32_t touched = 0;
		int32_t touched_flat = 0;
		int32_t crossed = 0;
		int32_t crossed_flat = 0;
		int32_t crossed_seen = 0;
		lathe::hit water;
		lathe::hit water_flat;
		bool wet = false;
		bool wet_flat = false;

	};

	extern probing_answers probing_answered;

	void probing_bench_start ( probing_bench& bench );

	void probing_name_surface ( world::world& game, world::entity one, bool flat, const char* name );

	bool probing_is ( lathe::entity found, world::entity wanted );

	bool probing_near ( float value, float wanted );

	void probing_lines_list_every_entry_and_exit ( check& report );

	void probing_lines_tell_which_end_is_inside ( check& report );

	void probing_sweeps_stop_at_first_touch ( check& report );

	void probing_touching_lists_each_entity_once ( check& report );

	void probing_nearest_measures_to_the_surface ( check& report );

	void probing_flat_probes_ask_the_2d_world ( check& report );

	void probing_batches_match_probes_asked_alone ( check& report );

	world::entity probing_pool ( world::world& game, world::entity one );

	void probing_water_tells_surface_and_depth ( check& report );

	void probing_ask ( lathe::context& at );

	int32_t probing_entry ( lathe::registry* into );

	int32_t probing_rewound ( void* rewinder, world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most );

	void probing_game_code_asks_every_kind ( check& report );

	void probing_tests ( suite& into );

}