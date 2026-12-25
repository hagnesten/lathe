#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"

namespace tests {

	void passage_go ( world::world& game, const char* scene );

	double passage_across ( const world::world& game, uint64_t id );

	void passage_keeps_what_stays ( check& report );

	void passage_makes_nobody_twice ( check& report );

	void passage_is_the_same_every_time ( check& report );

	void passage_leaves_the_world_when_a_scene_does_not_read ( check& report );

	int32_t passage_networked ( world::world& in );

	void passage_go_along ( world::world& game, const char* scene );

	void passage_reaches_late_watchers ( check& report );

	void passage_goes_with_the_next_host ( check& report );

	void passage_offer_both ( world::world& game );

	void passage_brings_clients_along ( check& report );

	void passage_is_told_to_who_joins_later ( check& report );

	void passage_a_client_without_the_scene_leaves ( check& report );

	void passage_tests ( suite& into );

}