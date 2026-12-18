#pragma once

#include "tests/suite/suite.h"
#include "workshop/views/space/space.h"

namespace tests {

	void space_boxes_are_hit_by_rays ( check& report );

	void space_view_orbits_picks_and_moves ( check& report );

	void space_makes_3d_objects ( check& report );

	void space_opens_code_in_visual_studio ( check& report );

	void space_tests ( suite& into );

}