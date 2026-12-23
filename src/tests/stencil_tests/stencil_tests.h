#pragma once

#include "tests/suite/suite.h"
#include "tests/lineup_tests/lineup_tests.h"
#include "tests/bodies_tests/bodies_tests.h"

#define STENCIL_TEST_MANY 18

namespace tests {

	struct stencil_told {

		int32_t count = 0;
		int32_t most = 0;
		stock::list < lathe::entity > which;

	};

	world::entity stencil_box ( lineup_bench& bench, double x, double z, float across, float up, const lathe::vector4& color );

	void stencil_cut ( lineup_bench& bench, world::entity one, world::entity by, bool outside );

	int32_t stencil_red ( lineup_bench& bench, gpu::device on, int32_t x, int32_t y );

	void stencil_shows_inside_or_outside ( check& report );

	void stencil_edges_are_soft_or_hard ( check& report );

	void stencil_cuts_all_under_an_entity ( check& report );

	void stencil_gone_or_off_leaves_it_whole ( check& report );

	void stencil_sheaves_and_pictures_cut_alike ( check& report );

	void stencil_past_the_most_draws_whole ( check& report );

	void stencil_hear ( void* teller, const code::module_report& one );

	void stencil_is_cut_by_another ( check& report );

	void stencil_most_is_a_setting ( check& report );

	void stencil_casters ( check& report, bodies_bench& bench, world::entity wall, world::entity gate, const char* kind );

	void stencil_trims_the_shadow_when_asked ( check& report );

	bool stencil_scene_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void stencil_scene_view_shows_the_cut ( check& report );

	void stencil_action_cuts_the_selected ( check& report );

	void stencil_types_match_the_sdk ( check& report );

	void stencil_tests ( suite& into );

}