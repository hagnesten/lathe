#pragma once

#include "tests/suite/suite.h"
#include "image/picture/picture.h"

namespace tests {

	const uint8_t* glimpses_at ( const image::picture& of, int32_t x, int32_t y );

	int32_t glimpses_covered ( const image::picture& of );

	void glimpses_draw_a_model ( check& report );

	void glimpses_keep_the_shape_of_a_white_box ( check& report );

	void glimpses_follow_what_a_material_names ( check& report );

	void glimpses_wait_for_no_slow_file ( check& report );

	void glimpses_draw_colors_and_pictures ( check& report );

	void glimpses_draw_a_material ( check& report );

	void glimpses_draw_a_font ( check& report );

	void glimpses_draw_a_sound ( check& report );

	void glimpses_survive_damage ( check& report );

	void glimpses_tests ( suite& into );

}