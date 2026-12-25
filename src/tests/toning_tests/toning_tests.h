#pragma once

#include "tests/suite/suite.h"
#include "tests/mixing_tests/mixing_tests.h"

namespace tests {

	stock::text toning_file ( const mixing_bench& made );

	void toning_show ( mixing_bench& made, float width, float height, workshop::dock_view view = workshop::dock_view::TONE );

	void toning_drag ( mixing_bench& made, float from_x, float from_y, float to_x, float to_y );

	void toning_pin ( const mixing_bench& made, const char* node, const char* input, float& x, float& y );

	void toning_rows ( const mixing_bench& made, int32_t& rows, int32_t& off );

	void toning_actions_edit_and_undo ( check& report );

	void toning_actions_refuse_what_would_break_it ( check& report );

	void toning_view_wires_nodes_and_undoes ( check& report );

	void toning_view_measures_up ( check& report );

	void toning_tries_a_sound_in_the_editor ( check& report );

	void toning_reads_text_aloud_in_the_editor ( check& report );

	void toning_tests ( suite& into );

}