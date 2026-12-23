#pragma once

#include "tests/suite/suite.h"

#define INSTANCES_TEST_BYTES 256
#define INSTANCES_TEST_FRAMES 6

namespace tests {

	void instances_leave_the_frame_before_alone ( check& report );

	void instances_tests ( suite& into );

}