#pragma once

#include "tests/suite/suite.h"
#include "code/build/tools/tools.h"
#include "ship/player/player.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define COMPILE_SAMPLES_TICKS 900

namespace tests {

	struct samples_run {

		stock::list < uint64_t > hashes;
		int32_t changes = 0;
		bool fine = false;
		stock::text problem;

	};

	bool samples_play ( const char* sample, code::build_compiler which, const code::toolset& tools, const stock::text& root, samples_run& out );

	void samples_script ( ship::player_state& played, int32_t tick );

	void samples_compare ( const char* sample, check& report );

	void projects_record_the_compiler_choice ( check& report );

	void lathe_built_glean_ticks_like_clang ( check& report );

	void lathe_built_ember_ticks_like_clang ( check& report );

	void lathe_built_ledge_ticks_like_clang ( check& report );

	void compile_samples_tests ( suite& into );

}