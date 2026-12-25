#pragma once

#include "tests/suite/suite.h"
#include "code/build/driver/driver.h"

namespace tests {

	struct outside_mistake {

		const char* words = "";
		int32_t line = 0;
		const char* said = "";

	};

	const char* outside_words ( );

	bool outside_run ( const stock::text& program, const stock::list < stock::text >& arguments );

	bool outside_make ( const code::toolset& tools, const stock::text& root );

	void outside_ask ( const stock::text& root, const stock::text& sdk, code::build_compiler compiler, code::build_request& out );

	int32_t outside_plays ( check& report, const stock::text& library );

	void outside_game ( const stock::text& root );

	void outside_libraries_link_load_and_run ( check& report );

	void outside_libraries_ship_with_the_game ( check& report );

	void outside_switches_reach_every_build ( check& report );

	void outside_mistakes_name_their_line ( check& report );

	void outside_tests ( suite& into );

}