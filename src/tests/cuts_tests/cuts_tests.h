#pragma once

#include "physics/breaking/cuts/cuts.h"
#include "tests/suite/suite.h"

namespace tests {

	bool cuts_made ( check& report, const physics::fill_surface& from, const char* recipe, physics::shard_set& out );

	void cuts_whole_and_closed ( check& report, const physics::shard_set& of, float volume );

	const physics::shard_piece* cuts_numbered ( const physics::shard_set& of, int32_t number );

	void cuts_fill_a_box_in_slabs_and_bricks ( check& report );

	void cuts_part_a_round_thing_in_wedges ( check& report );

	void cuts_go_through_one_piece_and_join_again ( check& report );

	void cuts_break_a_piece_as_the_whole_breaks ( check& report );

	void cuts_part_what_no_longer_hangs_together ( check& report );

	void cuts_are_written_as_they_are_read ( check& report );

	void cuts_tests ( suite& into );

}