#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void budgets_warn_once_until_memory_falls ( check& report );

	void budgets_read_what_they_write ( check& report );

	void budgets_are_set_and_reported_in_the_editor ( check& report );

	void budgets_tests ( suite& into );

}