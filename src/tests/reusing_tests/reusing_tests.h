#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"
#include "program/reusing/reusing.h"

#define REUSING_PROOF_WHILE 1000000000ll

namespace tests {

	bool reusing_ready_job ( check& report, const stock::text& folder, program::reusing_job& job );

	stock::text reusing_begun_with ( check& report, const stock::text& folder, const program::reusing_job& job, const char* option );

	void reusing_reads_the_names_a_compiler_lists ( check& report );

	void reusing_reads_one_compile_and_leaves_the_rest ( check& report );

	void reusing_keys_follow_every_file_and_option ( check& report );

	void reusing_refuses_damaged_objects ( check& report );

	void reusing_keeps_only_what_stood_still ( check& report );

	void reusing_trims_the_oldest_first ( check& report );

	void reusing_tests ( suite& into );

}