#pragma once

#include "tests/suite/suite.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"

namespace tests {

	void links_place ( world::world& in, world::entity which, stock::vector3d position, stock::quaternion rotation, float size );

	void links_keep_ordered_children ( check& report );

	void links_refuse_loops_and_read_dead_as_none ( check& report );

	void links_destroy_whole_trees ( check& report );

	void transforms_combine_parents_first ( check& report );

	void transforms_work_in_2d ( check& report );

	void links_tests ( suite& into );

}