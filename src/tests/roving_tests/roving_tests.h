#pragma once

#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "animation/skeletal/roving/roving.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"

namespace tests {

	extern const char* const roving_test_file;

	bool roving_open ( check& report, const char* letters, animation::roving& made );

	void roving_refused ( check& report, const char* letters, const char* wanted );

	void rove_files_read_write_and_refuse ( check& report );

	bool roving_stage_open ( check& report, animator_stage& stage, const char* letters );

	const animation::shelf_roving* roving_kept ( const animator_stage& stage );

	void roving_wants ( animator_stage& stage, float x, float z );

	stock::text roving_playing ( animator_stage& stage );

	bool roving_fading ( const animator_stage& stage );

	void rove_tables_measure_poses_and_travel ( check& report );

	void roving_finds_what_a_full_look_finds ( check& report );

	void roving_goes_as_it_is_asked ( check& report );

	void roving_leaves_clips_that_play_once ( check& report );

	void roving_rewinds_with_the_world ( check& report );

	void roving_tests ( suite& into );

}