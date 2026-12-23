#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"
#include "gpu/rays/rays.h"

#define RAY_SCENES_WIDE 16

namespace tests {

	struct ray_scenes_found {

		float first [ RAY_SCENES_WIDE * RAY_SCENES_WIDE * 4 ] = { };
		float second [ RAY_SCENES_WIDE * RAY_SCENES_WIDE * 4 ] = { };

	};

	extern const char* const ray_scenes_source;

	gpu::buffer ray_scenes_buffer ( gpu::device on, const char* name, int64_t bytes );

	bool ray_scenes_run ( check& report, gpu::device on, ray_scenes_found& found );

	void ray_scenes_check ( check& report, const float* found, float lift );

	void ray_scenes_find_the_nearest_triangle ( check& report );

	void ray_scenes_refuse_what_cannot_be_built ( check& report );

	void ray_scenes_say_what_is_wrong ( check& report );

	void ray_scenes_match_on_the_graphics_card ( check& report );

	void ray_scenes_tests ( suite& into );

}