#pragma once

#include "tests/suite/suite.h"

#define INSTANCES_TEST_BYTES 256
#define INSTANCES_TEST_FRAMES 6
#define INSTANCES_TEST_LARGE 4000000

namespace tests {

	void instances_leave_the_frame_before_alone ( check& report );

	void instances_shrink_after_a_large_scene ( check& report );

	void instances_tell_what_a_frame_still_reads ( check& report );

	void instances_tests ( suite& into );

}