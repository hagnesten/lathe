#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "tools/profiler/frames/frames.h"

#define PROFILER_TESTS_MUTATIONS 3000
#define PROFILER_TESTS_LONG 3221225472ll

namespace tests {

	bool profiler_sample ( tools::profile_capture& capture );

	void profiler_reseal ( stock::list < uint8_t >& bytes );

	bool profiler_refused ( const stock::list < uint8_t >& bytes, const char* phrase, stock::text& why );

	bool profiler_same ( const tools::profile_capture& a, const tools::profile_capture& b );

	void profiler_captures_round_trip ( check& report );

	void profiler_refuses_long_files_before_reading ( check& report );

	void profiler_refuses_damaged_captures_with_reasons ( check& report );

	void profiler_survives_mutated_captures ( check& report );

	void profiler_files_tests ( suite& into );

}