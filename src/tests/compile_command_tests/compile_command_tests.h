#pragma once

#include "tests/suite/suite.h"

#define COMPILE_COMMAND_FILES 12

namespace tests {

	void compile_command_reads_options_from_a_file ( check& report );

	void compile_command_reads_c_by_name_and_by_option ( check& report );

	void compile_command_makes_the_same_program_with_any_number_of_jobs ( check& report );

	void compile_command_tells_errors_in_the_order_of_the_files ( check& report );

	void compile_command_keeps_objects_apart ( check& report );

	void compile_command_finds_the_headers_of_the_system ( check& report );

	void compile_command_refuses_wrong_options ( check& report );

	void compile_command_lists_what_the_preprocessor_makes ( check& report );

	void compile_command_lists_the_files_a_source_needs ( check& report );

	void compile_command_treats_warnings_as_told ( check& report );

	void compile_command_tests ( suite& into );

}