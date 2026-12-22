#pragma once

#include "tests/replays_tests/replays_tests.h"
#include "world/reels/reels.h"

namespace tests {

	void reels_record ( world::reel& into, stock::list < uint64_t >& hashes, int32_t ticks );

	uint64_t reels_hash ( const world::reel& from, world::reel_view& view, int32_t index );

	void a_reel_gives_back_the_world_of_any_tick ( check& report );

	void a_reel_keeps_only_what_changed ( check& report );

	void a_reel_goes_on_from_where_it_was_cut ( check& report );

	void a_damaged_reel_is_refused ( check& report );

	void events_on_their_way_are_part_of_a_saved_world ( check& report );

	void reels_tests ( suite& into );

}