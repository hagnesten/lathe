#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "stock/containers/list/list.h"

#define BENDING_TEST_FRAMES 6
#define BENDING_TEST_STEADY 32
#define BENDING_TEST_PLAYED 32

namespace tests {

	bool bending_files ( const materials_case& one );

	void bending_thing ( materials_case& one, const char* file, const char* clip, float time );

	void bending_shade ( materials_case& one );

	int32_t bending_differ ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b, int32_t step );

	double bending_worst ( const stock::list < uint8_t >& a, const stock::list < uint8_t >& b );

	int32_t bending_covered ( const stock::list < uint8_t >& pixels );

	void bending_same ( check& report, const char* what, const stock::list < uint8_t >& bent, const stock::list < uint8_t >& still, const stock::list < uint8_t >& straight );

	void bending_shows_posed_models_in_mirrors ( check& report );

	void bending_shows_morphed_models_in_mirrors ( check& report );

	void bending_follows_a_playing_clip ( check& report );

	void bending_stays_steady_in_mirrors ( check& report );

	void bending_casts_traced_shadows ( check& report );

	void bending_matches_on_the_graphics_card ( check& report );

	void bending_tests ( suite& into );

}