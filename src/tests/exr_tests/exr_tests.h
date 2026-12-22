#pragma once

#include "tests/suite/suite.h"
#include "tests/exr_tools/exr_tools.h"

namespace tests {

	bool exr_holds ( const image::picture& read, const exr_paper& paper, const int32_t* sources );

	void exr_blocks ( image::exr_packing packing, stock::list < uint8_t >& into );

	void exr_reads_every_kind_of_number ( check& report );

	void exr_reads_every_packing ( check& report );

	void exr_reads_blocks_of_sixteen ( check& report );

	void exr_reads_tiles_and_leaves_smaller_levels ( check& report );

	void exr_shows_the_display_window ( check& report );

	void exr_reads_a_layer_and_the_first_part ( check& report );

	void exr_survives_damage ( check& report );

	void exr_tests ( suite& into );

}