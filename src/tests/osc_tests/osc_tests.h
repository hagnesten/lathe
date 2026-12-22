#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void osc_bytes_match_the_standard ( check& report );

	void osc_reads_every_kind_and_nested_bundles ( check& report );

	void osc_refuses_damaged_packets ( check& report );

	void osc_goes_between_two_games ( check& report );

	void osc_tests ( suite& all );

}