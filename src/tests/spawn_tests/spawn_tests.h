#pragma once

#include "tests/suite/suite.h"
#include "os/process/spawn/spawn.h"

#define SPAWN_TESTS_FLOOD 1048576
#define SPAWN_TESTS_CHUNK 4096
#define SPAWN_TESTS_SLEEP "600000"

namespace tests {

	int32_t spawn_helper ( const stock::list < stock::text >& arguments );

	int64_t spawn_number ( const stock::text& from );

	char spawn_pattern ( int64_t at, int32_t stream );

	os::spawn_settings spawn_self ( const char* mode );

	void spawn_quotes_hostile_arguments_back_exactly ( check& report );

	void spawn_captures_a_megabyte_on_both_streams ( check& report );

	void spawn_finds_programs_by_name ( check& report );

	void spawn_feeds_input_larger_than_the_pipe ( check& report );

	void spawn_reports_the_exit_code ( check& report );

	void spawn_waits_with_a_time_limit_and_kills ( check& report );

	void spawn_passes_the_folder_and_environment ( check& report );

	void spawn_kills_children_when_their_parent_exits ( check& report );

	void spawn_runs_many_at_once_on_one_hub ( check& report );

	void spawn_fails_cleanly_for_a_missing_program ( check& report );

	void spawn_tests ( suite& into );

}