#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"
#include "graphics/canvas/canvas.h"
#include "models/model/model.h"
#include "models/trees/growing/growing.h"
#include "models/trees/recipes/recipes.h"
#include "stock/math/vectors/vectors.h"

#define TREES_TESTS_ROUNDS 3000
#define TREES_TESTS_AGES 40
#define TREES_TESTS_VARIANTS 24
#define TREES_CARD_SIZE 96
#define TREES_CARD_AWAY 10.0f

namespace tests {

	struct trees_card {

		stock::text root;
		stock::text file;
		stock::vector3 eye;
		stock::vector3 middle;
		stock::vector3 along;
		stock::vector3 facing;
		stock::vector3 up;

	};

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

	bool trees_card_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	int32_t trees_card_seen ( gpu::device on, trees_card& one, const char* file, float degrees, stock::text& why );

	void trees_fade_cards_seen_from_their_edge ( check& report );

	void trees_survive_damage ( check& report );

	void trees_tests ( suite& into );

}