#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void vector_code_runs ( const char* letters, const char* rule, check& report );

	void vector_code_computes_every_lane ( check& report );

	void vector_code_compares_into_masks ( check& report );

	void vector_code_builds_reads_and_changes_lanes ( check& report );

	void vector_code_shuffles_and_converts ( check& report );

	void vector_code_passes_vectors_to_functions ( check& report );

	void vector_code_is_refused_with_reasons ( check& report );

	void vector_code_tests ( suite& into );

}