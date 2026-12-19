#pragma once

#include "tests/suite/suite.h"
#include "workshop/shell/shell.h"
#include "tests/journal_tests/journal_tests.h"
#include "world/ramps/ramps.h"

namespace tests {

	bool gradient_read ( journal_bench& bench, uint64_t id, world::ramp& out );

	void gradient_samples_between_keys ( check& report );

	void gradient_keys_are_added_moved_and_removed ( check& report );

	void gradient_tints_particles_over_their_life ( check& report );

	void gradient_is_edited_in_the_inspector ( check& report );

	void gradient_shows_while_playing ( check& report );

	const gui::node* gradient_bar ( const workshop::shell& made );

	void gradient_press ( workshop::shell& made, float across, float to );

	bool gradient_near ( float a, float b );

	void gradient_tests ( suite& into );

}