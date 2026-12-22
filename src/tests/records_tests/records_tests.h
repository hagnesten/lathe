#pragma once

#include "tests/suite/suite.h"
#include "tests/scene_tests/scene_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/actions/actions.h"
#include "world/records/records.h"

namespace tests {

	stock::text records_json ( const world::world& game, int32_t type, const uint8_t* cell );

	bool records_take ( world::world& game, int32_t type, uint8_t* cell, const char* letters, stock::text& why, bool extras = false );

	void records_write_components_as_json ( check& report );

	void records_come_back_the_same ( check& report );

	void records_keep_what_json_cannot_hold ( check& report );

	void records_refuse_what_does_not_fit ( check& report );

	void records_round_trip_every_built_in_type ( check& report );

	void records_fill_components_through_actions ( check& report );

	void records_tests ( suite& into );

}