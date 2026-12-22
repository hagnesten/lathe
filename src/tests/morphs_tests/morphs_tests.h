#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"
#include "world/world/world.h"

namespace tests {

	bool morphs_bench_open ( check& report, figures_bench& made );

	float morphs_drawn_weight ( figures_bench& made, const char* clip, float time );

	void morph_weights_are_set_by_name_in_one_step ( check& report );

	void morph_weights_blend_over_the_clip ( check& report );

	void morph_targets_rest_at_the_models_own_weights ( check& report );

	void morph_names_fill_and_free_their_places ( check& report );

	void morphs_tests ( suite& into );

}