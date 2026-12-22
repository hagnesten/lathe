#pragma once

#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"
#include "tests/figures_tests/figures_tests.h"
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

	bool roving_bench_open ( check& report, figures_bench& made );

	bool roving_plays ( const animation::shelf_roving& kept, int32_t frame, const char* clip );

	stock::text roving_file ( const figures_bench& made );

	void rove_actions_edit_the_file_and_undo ( check& report );

	void rove_view_tries_speeds_on_the_clips ( check& report );

	void roving_tests ( suite& into );

}