#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

#define BUMPY_TEST_TEXELS 64
#define BUMPY_TEST_BLOCK 8
#define BUMPY_TEST_RINGS 3
#define BUMPY_TEST_PICTURES 16

namespace tests {

	bool bumpy_write ( materials_case& one, const char* tiling );

	double bumpy_block ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y );

	bool bumpy_picture ( materials_case& one, uint64_t seed, float steep );

	bool bumpy_draw ( check& report, uint64_t seed, float steep, const char* tiling, double* rings );

	void bumpy_shine_stays_the_same_far_away ( check& report );

	void bumpy_smooth_pictures_stay_as_sharp ( check& report );

	void bumpy_tests ( suite& into );

}