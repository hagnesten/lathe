#pragma once

#include "tests/suite/suite.h"
#include "tests/needs_tests/needs_tests.h"
#include "content/importing/importing.h"
#include "content/parcels/parcels.h"

#define PARCELS_TESTS_DAMAGED 1500

namespace tests {

	bool parcels_send ( const stock::text& root, const char* picked, const stock::text& to, check& report );

	int32_t parcels_left ( const stock::list < content::import_result >& done, content::import_left why );

	stock::text parcels_read ( const stock::text& folder, const char* name );

	void parcels_carry_what_a_file_needs ( check& report );

	void parcels_carry_ids_and_settings ( check& report );

	void parcels_stop_keep_or_take ( check& report );

	void parcels_leave_code_out ( check& report );

	void parcels_refuse_unsafe_places ( check& report );

	void parcels_survive_damage ( check& report );

	void parcels_run_as_actions ( check& report );

	void parcels_tests ( suite& into );

}