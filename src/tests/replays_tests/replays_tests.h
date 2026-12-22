#pragma once

#include "tests/suite/suite.h"
#include "tests/world_tests/world_tests.h"
#include "world/replays/replays.h"
#include "world/queries/queries.h"

namespace tests {

	struct replays_driver {

		world::query rows;
		int32_t input = TYPES_NONE;
		int32_t health = TYPES_NONE;
		int32_t spot = TYPES_NONE;
		int32_t runs = 0;
		int32_t break_at = -1;

	};

	struct replays_setup {

		world_test_types types;
		int32_t input = TYPES_NONE;
		replays_driver driver;
		world::schedule plan;

	};

	void replays_drive ( world::system_context& context );

	void replays_prepare ( world::world& game, replays_setup& setup, bool populate );

	void replays_record ( world::world_replay& tape, int32_t ticks );

	void replays_play_back_to_the_same_hashes ( check& report );

	void replays_find_the_first_tick_that_differs ( check& report );

	void replays_refuse_damaged_files ( check& report );

	void replays_read_files_from_before_worlds_were_kept ( check& report );

	void a_recording_written_in_pieces_survives_being_cut_short ( check& report );

	void replays_tests ( suite& into );

}