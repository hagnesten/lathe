#pragma once

#include "tests/suite/suite.h"
#include "world/leftovers/leftovers.h"
#include "world/older/older.h"
#include "world/world/world.h"

namespace tests {

	int32_t older_type ( world::world& into, const char* name, world::type_role role, int32_t size, const stock::list < world::field_record >& fields );

	stock::text older_words ( const world::world& in, uint32_t scene );

	double older_value ( const world::world& in, world::entity one, const char* path );

	void older_mend_foe ( const lathe::older& from, void* now );

	void older_mend_stats ( const lathe::older& from, void* now );

	void older_start ( world::world& into, int32_t age );

	void older_values_without_code_stay_in_the_scene ( check& report );

	void older_fields_change_kind_name_and_length ( check& report );

	void older_records_are_read_by_their_shape ( check& report );

	void older_upgrades_run_once_from_text_and_binary ( check& report );

	void older_values_undo_with_their_entity ( check& report );

	void older_code_comes_and_goes_while_it_runs ( check& report );

	void older_upgrades_are_read_from_code ( check& report );

	void older_scenes_survive_damage ( check& report );

	void older_tests ( suite& into );

}