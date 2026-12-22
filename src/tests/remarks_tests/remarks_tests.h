#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void remarks_stay_in_the_asset_file ( check& report );

	void remarks_change_with_undo ( check& report );

	void remarks_show_and_labels_follow_a_move ( check& report );

	void remarks_tests ( suite& into );

}