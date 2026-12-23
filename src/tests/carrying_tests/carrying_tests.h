#pragma once

#include "tests/suite/suite.h"
#include "ship/bundle/bundle.h"

namespace tests {

	void carrying_write ( const stock::text& root, const char* path, const char* words );

	bool carrying_packed ( const ship::ship_result& in, const char* path );

	void ship_takes_all_that_animates_a_character ( check& report );

	stock::text carrying_grow ( const stock::text& root, const char* path, int64_t most );

	void files_of_a_character_say_when_they_are_too_large ( check& report );

	void carrying_tests ( suite& into );

}