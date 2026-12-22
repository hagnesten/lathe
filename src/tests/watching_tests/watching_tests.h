#pragma once

#include "tests/suite/suite.h"
#include "play/watching/watching.h"

namespace tests {

	double watching_place ( const world::world& in, world::entity which );

	void a_recording_is_watched_after_its_code_is_gone ( check& report );

	void a_networked_recording_shows_what_each_side_had ( check& report );

	void only_the_marked_parts_are_played ( check& report );

	void a_recording_plays_the_sounds_of_its_ticks ( check& report );

	void a_recording_is_named_from_the_games_folder ( check& report );

	void watching_tests ( suite& into );

}