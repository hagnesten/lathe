#pragma once

#include "tests/suite/suite.h"
#include "workshop/layering/layering.h"

namespace tests {

	void layering_hides_and_locks_by_tag ( check& report );

	void layering_actions_toggle_select_and_are_kept ( check& report );

	void layering_view_lists_tags_with_eye_and_lock ( check& report );

	void layering_tests ( suite& into );

}