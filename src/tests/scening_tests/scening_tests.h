#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"
#include "program/doing/doing.h"

namespace tests {

	bool scening_start ( program::doing_state& state, stock::text& root, check& report );

	stock::text scening_file ( const stock::text& root, const char* name );

	bool scening_does ( program::doing_state& state, const char* line, stock::text& said );

	void scening_edits_two_scenes_at_once ( check& report );

	void scening_saves_each_to_its_own_file ( check& report );

	void scening_closes_without_losing_steps ( check& report );

	void scening_keeps_scenes_apart ( check& report );

	void scening_never_saves_over_outside_changes ( check& report );

	void scening_tests ( suite& into );

}