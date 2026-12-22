#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void meeting_rules_read_write_and_refuse ( check& report );

	void meeting_parted_layers_pass_and_wake_what_slept ( check& report );

	void meeting_actions_change_the_project ( check& report );

	void meeting_tests ( suite& into );

}