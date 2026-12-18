#pragma once

#include "tests/suite/suite.h"
#include "image/picture/picture.h"

namespace tests {

	struct png_plan {

		int32_t width = 0;
		int32_t height = 0;
		int32_t depth = 8;
		int32_t color = 0;
		int32_t interlace = 0;
		stock::list < uint8_t > palette;
		stock::list < uint8_t > transparency;

	};

	void png_build ( const png_plan& plan, const uint16_t* samples, stock::list < uint8_t >& out );

	void png_round_trips_every_layout ( check& report );

	void png_reads_small_depths_palettes_and_keys ( check& report );

	void png_reads_interlaced_files ( check& report );

	void png_refuses_damaged_files ( check& report );

	void png_tests ( suite& into );

}