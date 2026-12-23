#pragma once

#include "tests/suite/suite.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "sdk/lathe/lathe.h"

#define ACTING_FAR 3.0
#define ACTING_KNEE 0.45f
#define ACTING_BEHIND 1.5
#define ACTING_APART 30.0
#define ACTING_RAISED 1.2f
#define ACTING_ASIDE 1.0
#define ACTING_TORSO 1.2
#define ACTING_STRIDE 4.0f
#define ACTING_HISTORY 340000000ll

namespace tests {

	struct acting_bench {

		prediction_bench duel;
		stock::text root;
		world::entity hero;
		stock::list < lathe::part_hit > seen;
		stock::list < lathe::part_hit > ruled;
		stock::list < lathe::part_hit > plain;
		int32_t written = 0;

	};

	bool acting_open ( check& report, acting_bench& bench, const net::sim_settings* rough );

	void acting_close ( acting_bench& bench );

	lathe::part_ray acting_ray ( const world::world& in, world::entity shooter );

	void acting_server_fire ( world::system_context& context );

	void acting_client_fire ( world::system_context& context );

	void acting_aim ( acting_bench& bench, const double* at, lathe::input& out );

	void a_steady_walk_is_sent_once_a_second ( check& report );

	void a_shot_hits_the_part_the_shooter_saw ( check& report );

	void a_shot_hits_a_walker_without_a_collider_where_it_was_seen ( check& report );

	void a_shot_hits_an_arm_where_what_it_is_tied_to_was_seen ( check& report );

	void damaged_figures_are_refused ( check& report );

	void acting_tests ( suite& into );

}