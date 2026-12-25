#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"
#include "play/tilerims/tilerims.h"

namespace tests {

	double tilerims_area ( const play::tilerims_rims& rims, int32_t which );

	double tilerims_total ( const play::tilerims_rims& rims );

	double tilerims_solid_area ( const play::tiling_map& map );

	void tilerims_join ( world::world& game, world::entity map );

	void tilerims_go_around_tiles_once ( check& report );

	void tilerims_fit_every_grid ( check& report );

	void tilerims_follow_tile_shapes ( check& report );

	void tilerims_hold_bodies_like_boxes ( check& report );

	void tilerims_let_boxes_slide_over_seams ( check& report );

	void tilerims_tests ( suite& into );

}