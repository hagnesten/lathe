#pragma once

#include "tests/suite/suite.h"
#include "sdk/lathe/lathe.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/shell/shell.h"
#include "fonts/builtin/pixel/pixel.h"

#define DRESSING_MEASURES 8

namespace tests {

	struct dressing_bench {

		journal_bench scene;
		workshop::action_registry registry;
		workshop::action_context at;
		workshop::shell made;
		stock::list < uint8_t > bytes;
		fonts::face font;
		uint64_t entity = 0;

	};

	void dressing_open ( dressing_bench& bench );

	void dressing_frame ( dressing_bench& bench, float width, float height );

	int32_t dressing_row ( const dressing_bench& bench, const char* label );

	bool dressing_rows_are_even ( check& report, dressing_bench& bench, const char* label, int32_t rows );

	void dressing_lights_show_only_their_fields ( check& report );

	void dressing_camera_effects_line_up ( check& report );

	void dressing_numbers_stand_in_columns ( check& report );

	void dressing_press ( dressing_bench& bench, const char* label );

	bool dressing_reads ( const dressing_bench& bench, const char* words );

	void dressing_long_numbers_are_shown_short ( check& report );

	void dressing_layers_have_boxes ( check& report );

	lathe::grading_3d dressing_grading ( const dressing_bench& bench );

	void dressing_dropper_picks_white ( check& report );

	void dressing_pull ( dressing_bench& bench, float x, float y, float to_x, float to_y, bool twice );

	int32_t dressing_wheels_row ( const dressing_bench& bench );

	void dressing_wheels_line_up ( check& report, dressing_bench& bench );

	void dressing_wheels_color_the_picture ( check& report );

	void dressing_tests ( suite& into );

}