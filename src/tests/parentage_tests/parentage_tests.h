#pragma once

#include "tests/ahead_tests/ahead_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "tests/replication_tests/replication_tests.h"
#include "tests/runner/runner.h"

#define PARENTAGE_TESTS_SETTLE 90

namespace tests {

	world::entity parentage_child ( world::world& in, world::entity above, int32_t order, double x, double y, double z );

	bool parentage_under ( replication_bench& bench, world::entity child, world::entity parent );

	double parentage_apart ( const world::world& a, world::entity one, const world::world& b, world::entity other );

	void parentage_run ( replication_bench& bench, int32_t ticks );

	void parentage_give ( replication_bench& bench, bool backward );

	void a_networked_entity_brings_what_is_below_it ( check& report );

	void attaching_and_changing_parents_reaches_clients ( check& report );

	void a_parent_from_the_scene_is_found_by_its_place_in_it ( check& report );

	void a_destroyed_parent_takes_only_what_is_still_below_it ( check& report );

	void a_player_who_joins_late_gets_whole_trees ( check& report );

	void children_out_of_reach_leave_their_parents_behind ( check& report );

	void a_child_waits_for_a_parent_that_arrives_later ( check& report );

	void entity_fields_find_what_arrives_after_them ( check& report );

	void parent_links_from_strangers_stay_a_tree ( check& report );

	void what_a_player_drives_is_guessed_with_its_parts ( check& report );

	void what_a_pushed_body_carries_stays_on_it ( check& report );

	void a_seat_taken_on_the_server_is_taken_on_the_client ( check& report );

	void others_are_drawn_on_the_parent_they_had ( check& report );

	void a_shot_finds_what_rode_on_something_when_it_was_fired ( check& report );

	void parentage_tests ( suite& into );

}