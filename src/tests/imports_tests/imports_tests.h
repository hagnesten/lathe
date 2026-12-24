#pragma once

#include "tests/suite/suite.h"
#include "code/compile/link/coff/coff.h"
#include "code/reflect/problems/problems.h"

namespace tests {

	struct module_file {

		const char* name = "";
		const char* letters = "";

	};

	bool imports_write ( const stock::text& root, const module_file* files, int32_t count, check& report );

	bool imports_compile ( const stock::text& root, const char* name, os::system_kind system, code::coff_object& out, code::problems& problems );

	void imports_run ( check& report, const module_file* files, int32_t count, int32_t expected, const char* what );

	void imports_refused ( check& report, const module_file* files, int32_t count, const char* letters, const char* message, int32_t line, int32_t column );

	void imports_share_names_between_files ( check& report );

	void imports_see_a_header_once ( check& report );

	void imports_keep_macros_and_helpers_inside ( check& report );

	void imports_share_lambdas_and_statics ( check& report );

	void imports_refuse_names_that_are_not_exported ( check& report );

	void imports_refuse_imports_that_cannot_be ( check& report );

	void imports_start_before_their_importers ( check& report );

	void imports_name_their_functions_as_other_compilers_do ( check& report );

	void imports_tests ( suite& into );

}