#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"

#define PICTURE_TABLES_SIZE 32
#define PICTURE_TABLES_PLACES 1024

namespace tests {

	extern const char* const picture_tables_source;

	bool picture_tables_run ( check& report, gpu::device on, float* first, float* second );

	int32_t picture_tables_wrong ( const float* found, float middle );

	void picture_tables_pick_by_number ( check& report );

	void picture_tables_say_what_is_wrong ( check& report );

	void picture_tables_match_on_the_graphics_card ( check& report );

	void picture_tables_tests ( suite& into );

}