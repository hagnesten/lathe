#pragma once

#include "tests/suite/suite.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "sdk/lathe/lathe.h"

#define OUTLINING_SCENE_HASH 0x7A7D471DB1DC2E07ull

namespace tests {

	world::entity outlining_add ( world::world& game, double x, double y, const lathe::vector2* points, int32_t count, bool closed, bool moving );

	stock::vector2 outlining_where ( const world::world& game, world::entity one );

	void outlining_scene ( world::world& game );

	void outlining_splits_into_few_convex_loops ( check& report );

	void outlining_ground_never_catches_what_slides ( check& report );

	void outlining_ground_is_open_on_its_left ( check& report );

	void outlining_cups_hold_what_falls_in ( check& report );

	void outlining_follows_a_changed_point ( check& report );

	void outlining_casts_shadows ( check& report );

	void outlining_scene_ends_in_fixed_bits ( check& report );

	void outlining_tests ( suite& into );

}