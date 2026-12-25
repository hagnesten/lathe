#pragma once

#include "tests/suite/suite.h"
#include "sim/voxels/carving/carving.h"
#include "sim/voxels/parting/parting.h"
#include "sim/voxels/covering/covering.h"
#include "sim/voxels/seeking/seeking.h"
#include "sim/voxels/skinning/skinning.h"
#include "sim/voxels/matter/matter.h"
#include "physics/dynamics/space/space.h"

namespace tests {

	struct voxels_bench {

		stock::list < uint8_t > bytes;
		sim::chunk_grid grid;

	};

	bool voxels_start ( voxels_bench& bench, int32_t across, int32_t up, int32_t deep );

	bool voxels_box ( voxels_bench& bench, sim::chunk_place low, sim::chunk_place high, uint32_t kind );

	sim::chunk_place voxels_cells ( const voxels_bench& bench );

	int32_t voxels_count ( const voxels_bench& bench );

	void voxels_start_as_a_block ( check& report );

	bool voxels_sound ( const voxels_bench& bench );

	void voxels_keep_what_is_set ( check& report );

	void voxels_pack_and_unpack ( check& report );

	void voxels_refuse_broken_files ( check& report );

	void voxels_are_cut_exactly ( check& report );

	void voxels_hold_against_weak_blows ( check& report );

	void voxels_come_loose_when_cut_off ( check& report );

	void voxels_are_covered_with_boxes ( check& report );

	void voxels_answer_rays ( check& report );

	void voxels_are_skinned_without_gaps ( check& report );

	void voxels_let_a_ball_roll_smoothly ( check& report );

	void voxels_read_their_kinds ( check& report );

	void voxels_ball ( stock::vector3 middle, float radius, stock::list < stock::vector3 >& points, stock::list < int32_t >& corners );

	void voxels_take_the_shape_of_a_model ( check& report );

	void voxels_end_in_fixed_bits ( check& report );

	void voxels_tests ( suite& into );

}