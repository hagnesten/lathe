#pragma once

#include "tests/suite/suite.h"
#include "world/cells/cells.h"

namespace tests {

	struct keyed_tally {

		int32_t count = 0;
		int32_t sword = 0;
		int32_t bow = 0;
		int32_t order = 0;
		int32_t known = 0;
		int32_t refused = 0;
		float far = 0.0f;
		int32_t owed = 0;

	};

	bool keyed_reads ( check& report, world::world& in, const char* lines, const char* wanted, const char* why );

	void keyed_scene ( check& report, world::world& in );

	void keyed_maps_are_changed_by_a_game ( check& report );

	void keyed_maps_with_wrong_keys_are_refused ( check& report );

	int32_t keyed_entry ( world::world& in, const char* name, world::field_kind key, world::field_kind value, int32_t record );

	void keyed_type ( world::world& in );

	stock::text keyed_line ( const char* line, uint64_t one );

	void keyed_entries_change_by_actions ( check& report );

	void keyed_entries_are_edited_in_the_inspector ( check& report );

	void keyed_keys_are_picked_in_the_finder ( check& report );

	void keyed_tests ( suite& into );

}