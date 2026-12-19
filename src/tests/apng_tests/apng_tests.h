#pragma once

#include "tests/suite/suite.h"
#include "image/apng/apng.h"

namespace tests {

	void apng_pattern ( int32_t width, int32_t height, int32_t seed, stock::list < uint8_t >& out );

	int64_t apng_find ( const stock::list < uint8_t >& file, const char* name, int32_t nth );

	void apng_seal ( stock::list < uint8_t >& file, int64_t chunk );

	bool apng_matches ( const image::picture& got, const uint8_t* wanted );

	void apng_writes_frames_that_read_back_exactly ( check& report );

	void apng_stores_only_the_changed_box ( check& report );

	void apng_tolerance_keeps_near_pixels_without_drift ( check& report );

	void apng_reads_blending_and_disposal ( check& report );

	void apng_refuses_damaged_files ( check& report );

	void apng_tests ( suite& into );

}