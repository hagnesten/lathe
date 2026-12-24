#pragma once

#include "tests/suite/suite.h"
#include "workshop/arranging/arranging.h"

namespace tests {

	void arranging_moves_shows_and_closes_views ( check& report );

	void arranging_saves_and_uses_workspaces ( check& report );

	void arranging_zooms_the_interface ( check& report );

	void arranging_undoes_and_resets_the_panels ( check& report );

	void arranging_tests ( suite& into );

}