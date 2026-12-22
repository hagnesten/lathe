#pragma once

#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "play/readout/readout.h"

namespace tests {

	play::readout_body readout_row ( const play::readout& of, world::entity one );

	float readout_between ( const play::readout& of, world::entity a, world::entity b );

	bool readout_same ( const play::readout& a, const play::readout& b );

	void readout_weighs_a_stack ( check& report );

	void readout_groups_what_leans_together ( check& report );

	void readout_tells_the_load_of_a_joint ( check& report );

	void readout_reads_an_earlier_tick_as_it_was ( check& report );

	void readout_leaves_the_game_as_it_is ( check& report );

	void readout_places_what_is_in_an_enclosure ( check& report );

	void readout_draws_forces_and_speeds_to_scale ( check& report );

	void readout_actions_show_draw_and_read ( check& report );

	void readout_tests ( suite& into );

}