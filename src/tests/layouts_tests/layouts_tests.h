#pragma once

#include "tests/suite/suite.h"
#include "world/types/types.h"
#include "world/layouts/rows/rows.h"
#include "code/reflect/model/model.h"

namespace tests {

	const char* layouts_differ ( const world::type_registry& types, const world::type_row& row, const world::type_record& type );

	bool layouts_mirrored ( const world::type_registry& types, int32_t id, const code::model& mirror, const code::model_type& type );

	void layouts_reach_the_registry ( check& report );

	void layouts_name_every_byte ( check& report );

	void layouts_reach_the_model ( check& report );

	void layouts_start_inside_their_ranges ( check& report );

	void layouts_tests ( suite& into );

}