#pragma once

#include "tests/suite/suite.h"
#include "code/build/driver/driver.h"

namespace tests {

	const char* driver_header ( );

	const char* driver_code ( bool doubled );

	bool driver_prepare ( const char* test, code::toolset& tools, stock::text& sdk, stock::text& root );

	void driver_reads_dependency_files ( check& report );

	void driver_reads_clang_and_lld_diagnostics ( check& report );

	void driver_builds_loads_and_runs_a_module ( check& report );

	void driver_builds_only_what_changed ( check& report );

	void driver_reports_errors_with_places ( check& report );

	void driver_tests ( suite& into );

}