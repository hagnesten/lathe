#pragma once

#include "tests/suite/suite.h"
#include "os/process/machine/machine.h"
#include "stock/strings/writer/writer.h"

namespace tests {

	bool whole_build_asked ( check& report );

	bool whole_build_sources ( const stock::text& root, os::system_kind system, stock::writer& out );

	bool whole_build_options ( check& report, const stock::text& folder, os::system_kind system, stock::text& out );

	bool whole_build_here ( check& report, const stock::text& options, const stock::text& output );

	bool whole_build_again ( check& report, const stock::text& program, const stock::text& options, const stock::text& output );

	void whole_engine_builds_itself_the_same_twice ( check& report );

	void whole_engine_builds_for_linux ( check& report );

	void system_headers_compile_alone ( check& report );

	void whole_build_tests ( suite& into );

}