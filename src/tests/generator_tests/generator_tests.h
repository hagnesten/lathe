#pragma once

#include "tests/suite/suite.h"
#include "code/reflect/model/model.h"

namespace tests {

	const char* generator_header ( );

	const char* generator_code ( );

	bool generator_build ( const char* header, const char* code, code::model& out, code::problems& report );

	bool generator_refuses ( const char* header, const char* code, const char* says );

	void generator_model_reads_a_module ( check& report );

	void generator_reads_rays_as_physics_reads ( check& report );

	void generator_gives_systems_random_numbers ( check& report );
	void generator_reads_tiles_with_their_places ( check& report );

	void generator_model_reports_mistakes ( check& report );

	void generator_warns_of_what_saves_leave_out ( check& report );

	void generator_suggests_close_names ( check& report );

	void generator_emits_registration_and_glue ( check& report );

	void generator_orders_records_first ( check& report );

	void generator_tests ( suite& into );

}