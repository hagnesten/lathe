#pragma once

#include "proof/suite/suite.h"

namespace proof {

	void library_opens_and_finds_symbols ( check& report );

	void machine_lock_takes_and_gives_back ( check& report );

	void environment_sets_reads_and_clears ( check& report );

	void clock_moves_forward ( check& report );

	void host_tests ( suite& into );

}