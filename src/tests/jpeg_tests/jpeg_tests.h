#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"

#define JPEG_TESTS_BYTES 731

namespace tests {

	void jpeg_reads_a_baseline_picture ( check& report );

	void jpeg_refuses_what_it_cannot_read ( check& report );

	void jpeg_test_bytes ( stock::list < uint8_t >& out );

	void jpeg_tests ( suite& into );

}