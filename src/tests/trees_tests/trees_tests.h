#pragma once

#include "tests/suite/suite.h"
#include "models/model/model.h"
#include "models/trees/growing/growing.h"
#include "models/trees/recipes/recipes.h"

#define TREES_TESTS_ROUNDS 3000
#define TREES_TESTS_AGES 40
#define TREES_TESTS_VARIANTS 24

namespace tests {

	models::tree_recipe trees_recipe ( const char* name );

	bool trees_same ( const models::model& a, const models::model& b );

	int32_t trees_turned_in ( const models::model& made, int32_t part );

	void trees_keep_their_recipe ( check& report );

	void trees_say_what_is_wrong ( check& report );

	void trees_grow_by_rule ( check& report );

	void trees_shed_low_branches ( check& report );

	void trees_come_in_variants ( check& report );

	void trees_have_levels_of_detail ( check& report );

	void trees_put_leaves_on_branches ( check& report );

	void trees_paint_twigs_of_small_leaves ( check& report );

	void trees_bend_their_leaf_cards ( check& report );

	void trees_hold_their_lower_levels_down ( check& report );

	void trees_carry_bend_weights ( check& report );

	void trees_face_outward ( check& report );

	void trees_open_as_models ( check& report );

	void trees_keep_their_cover_from_afar ( check& report );

	void trees_survive_damage ( check& report );

	void trees_tests ( suite& into );

}