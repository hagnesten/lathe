#pragma once

#include "tests/suite/suite.h"
#include "tests/draping_tests/draping_tests.h"

#define FAR_TICKS 240

namespace tests {

	void far_scene ( draping_bench& bench, stock::vector3d origin, bool calm = false );

	void far_points ( const world::world& game, stock::vector3d origin, stock::list < stock::vector3d >& out );

	double far_apart ( const stock::list < stock::vector3d >& a, const stock::list < stock::vector3d >& b );

	double far_parted ( stock::vector3d a, stock::vector3d b );

	double far_ride ( double start, int32_t ticks );

	bool far_doll ( check& report, stock::vector3d at, stock::list < uint8_t >& posed );

	void far_scenes_run_as_they_do_near_the_origin ( check& report );

	void far_scenes_rewind_and_load_to_the_same_bits ( check& report );

	void far_things_reach_over_the_edge_of_a_block ( check& report );

	void far_sheets_and_liquids_start_where_they_are_put ( check& report );

	void far_cars_drive_from_block_to_block ( check& report );

	void far_dolls_fall_as_they_do_near_the_origin ( check& report );

	void far_dolls_stand_over_the_edge_of_a_block ( check& report );

	void far_tests ( suite& into );

}