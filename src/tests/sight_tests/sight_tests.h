#pragma once

#include "tests/prediction_tests/prediction_tests.h"
#include "net/replication/sight/sight.h"

namespace tests {

	net::sight_body sight_standing ( double x, double y, double z, uint32_t net );

	bool sight_inside ( const net::sight_wall& wall, const double* place );

	bool sight_line_blocked ( const net::sight_wall& wall, const double* from, const double* to );

	void a_wall_hides_only_what_nobody_can_see_soon ( check& report );

	void a_wall_on_a_floor_hides_who_stands_there ( check& report );

	void still_ground_closes_the_gap_under_a_wall ( check& report );

	void a_hidden_player_could_not_have_been_seen ( check& report );

	void a_player_behind_a_wall_is_not_sent_until_just_before_it_shows ( check& report );

	void teammates_are_always_sent ( check& report );

	void the_wall_that_hid_a_pair_is_tried_first ( check& report );

	void sight_tests ( suite& into );

}