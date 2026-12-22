#pragma once

#include "tests/suite/suite.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "sdk/lathe/lathe.h"

#define ACTING_FAR 3.0
#define ACTING_KNEE 0.45f

namespace tests {

	struct acting_bench {

		prediction_bench duel;
		stock::text root;
		world::entity hero;
		stock::list < lathe::part_hit > seen;
		stock::list < lathe::part_hit > ruled;
		stock::list < lathe::part_hit > plain;

	};

	bool acting_open ( check& report, acting_bench& bench, const net::sim_settings* rough );

	void acting_close ( acting_bench& bench );

	lathe::part_ray acting_ray ( const world::world& in, world::entity shooter );

	void acting_server_fire ( world::system_context& context );

	void acting_client_fire ( world::system_context& context );

	void a_steady_walk_is_sent_once_a_second ( check& report );

	void a_shot_hits_the_part_the_shooter_saw ( check& report );

	void damaged_figures_are_refused ( check& report );

	void acting_tests ( suite& into );

}