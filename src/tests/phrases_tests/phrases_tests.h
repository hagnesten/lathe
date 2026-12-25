#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void phrases_read_and_write ( check& report );

	void phrases_name_what_is_wrong ( check& report );

	void phrases_change_words_and_not_ids ( check& report );

	void phrases_are_found_and_gathered ( check& report );

	void phrases_that_come_along_can_be_read ( check& report );

	void phrases_tests ( suite& into );

}