#pragma once

#include "tests/suite/suite.h"
#include "ship/bundle/bundle.h"
#include "stock/strings/text/text.h"

namespace tests {

	void parts_are_read_and_checked ( check& report );

	bool parts_ship ( const ship::ship_request& asked, const char* scene, ship::ship_result& made );

	void parts_ship_in_packs_of_their_own ( check& report );

	void parts_patch_on_their_own ( check& report );

	void parts_store_a_shared_file_once ( check& report );

	void parts_arrive_while_a_game_runs ( check& report );

	void parts_that_may_be_missing_are_told ( check& report );

	void parts_are_set_in_the_ship_view ( check& report );

	void parts_tests ( suite& into );

}