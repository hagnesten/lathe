#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "gpu/device/device.h"
#include "models/wires/weaving/weaving.h"

namespace tests {

	struct wires_sum {

		const char* said = nullptr;
		const char* lines = nullptr;

	};

	struct wires_wrong {

		const char* lines = nullptr;
		uint64_t at = 0;
		const char* said = nullptr;

	};

	bool wires_write ( materials_case& one, const char* lines );

	bool wires_begin ( check& report, materials_case& one );

	void wires_files_read_and_write_the_same ( check& report );

	void wires_every_node_compiles ( check& report );

	void wires_work_out_what_they_say ( check& report );

	void wires_named_values_belong_to_the_material ( check& report );

	void wires_parts_are_graphs_of_their_own ( check& report );

	void wires_functions_are_nodes ( check& report );

	void wires_choose_by_quality ( check& report );

	void wires_say_which_node_is_wrong ( check& report );

	bool wires_band ( const materials_case& one, const char* name, float from, float to );

	void wires_deepen_shifts_by_the_slant ( check& report );

	void wires_deepen_hides_what_is_behind ( check& report );

	void wires_match_on_the_graphics_card ( check& report );

	void wires_tests ( suite& into );

}