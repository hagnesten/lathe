#pragma once

#include "tests/suite/suite.h"
#include "image/picture/picture.h"

#define INK_TEST_SIDE 64

namespace tests {

	bool ink_draw ( check& report, const char* file, int32_t side, image::picture& out );

	bool ink_is ( const image::picture& of, int32_t x, int32_t y, int32_t red, int32_t green, int32_t blue, int32_t alpha, int32_t slack = 2 );

	double ink_area ( const image::picture& of );

	void ink_reads_colors_every_way ( check& report );

	void ink_reads_paths_every_way ( check& report );

	void ink_fills_by_both_rules ( check& report );

	void ink_covers_exact_areas ( check& report );

	void ink_strokes_join_and_end_as_asked ( check& report );

	void ink_dashes_follow_the_line ( check& report );

	void ink_gradients_run_and_repeat ( check& report );

	void ink_groups_fade_as_one ( check& report );

	void ink_clips_and_copies ( check& report );

	void ink_styles_win_in_order ( check& report );

	void ink_is_the_same_on_every_worker_count ( check& report );

	void ink_says_what_is_wrong_or_left_out ( check& report );

	void ink_survives_damage ( check& report );

	void ink_tests ( suite& into );

}