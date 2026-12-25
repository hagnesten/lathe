#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define QUICK_TESTS_ROUNDS 3000
#define QUICK_TESTS_KINDS 9

namespace tests {

	void quick_bytes ( const char* digits, stock::list < uint8_t >& out );

	image::status quick_try ( const char* name, int32_t width, int32_t height, int32_t depth, const char* digits, const stock::list < uint32_t >& colors, image::picture& out );

	bool quick_shows ( const image::picture& made, const char* rows, const uint32_t* colors );

	void quick_codes_read_plain_and_runs ( check& report );

	void quick_codes_read_blocks ( check& report );

	void quick_codes_have_the_usual_colors ( check& report );

	void quick_codes_show_inside_a_drawing ( check& report );

	void quick_codes_survive_damage ( check& report );

	void quick_codes_tests ( suite& into );

}