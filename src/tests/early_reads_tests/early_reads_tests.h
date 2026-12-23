#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void chosen_references_need_no_memory ( check& report );

	void chosen_reads_stay_behind_writes ( check& report );

	void early_reads_tests ( suite& into );

}