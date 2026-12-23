#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"

namespace tests {

	struct spirv_facts {

		bool header = false;
		bool sizes = false;
		bool unique = false;
		bool bounded = false;
		int32_t entries = 0;
		uint32_t model = 0xFFFFFFFFu;
		int32_t instructions = 0;
		bool upper_left = false;
		uint32_t group [ 3 ] = { };
		int32_t kills = 0;
		int32_t loops = 0;
		int32_t selections = 0;

	};

	spirv_facts spirv_read ( const stock::list < uint32_t >& words );

	bool spirv_result_first ( uint32_t code );

	bool spirv_no_result ( uint32_t code );

	void shade_spirv_modules_are_well_formed ( check& report );

	int32_t spirv_types_twice ( const stock::list < uint32_t >& words );

	void shade_spirv_writes_each_type_once ( check& report );

	void shade_spirv_output_is_stable_and_follows_options ( check& report );

	void shade_spirv_tests ( suite& into );

}