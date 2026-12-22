#pragma once

#include "tests/suite/suite.h"
#include "tests/mixing_tests/mixing_tests.h"

namespace tests {

	void flow_step ( mixing_bench& made, int32_t frames );

	void flow_log_keeps_what_the_sound_did ( check& report );

	void flow_log_joins_what_is_asked_again ( check& report );

	void flow_lays_buses_toward_the_master ( check& report );

	void flow_view_measures_up ( check& report );

	void flow_wires_stay_clear_of_the_boxes ( check& report );

	void flow_fills_its_room ( check& report );

	void flow_lists_only_the_effects_that_run ( check& report );

	void flow_log_scrolls_and_filters ( check& report );

	const gui::node* flow_rows ( const mixing_bench& made, int32_t& shown );

	const gui::node* flow_picture ( const mixing_bench& made );

	void flow_tests ( suite& into );

}