#pragma once

#include "tests/suite/suite.h"
#include "shade/program/program.h"

namespace tests {

	struct shade_case {

		const char* source = "";
		const char* wanted = "";

	};

	stock::text shade_first_error ( const char* source, const char* entry );

	bool shade_compiles ( const char* source, const char* entry, shade::result& into );

	const shade::member* shade_member_named ( const shade::resource& of, const char* name );

	void shade_checker_accepts_well_formed_shaders ( check& report );

	void shade_checker_reports_each_rule_with_its_message ( check& report );

	void shade_checker_folds_options_and_constants ( check& report );

	void shade_checker_reports_many_errors_in_one_run ( check& report );

	void shade_layout_follows_std140_for_uniforms ( check& report );

	void shade_layout_follows_std430_for_buffers ( check& report );

	void shade_layout_gives_sets_bindings_and_draw_constants ( check& report );

	void shade_layout_matches_locations_between_stages ( check& report );

	void shade_checker_tests ( suite& into );

}