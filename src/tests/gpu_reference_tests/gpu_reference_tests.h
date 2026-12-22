#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"

#define REFERENCE_SCENE_SIZE 64

namespace tests {

	extern const char* const reference_scene_source;

	gpu::device reference_device_open ( check& report );

	gpu::buffer reference_upload_buffer ( gpu::device on, const void* data, int64_t size, uint32_t uses );

	bool reference_scene_draw ( gpu::device on, int32_t scene, uint8_t* pixels );

	bool reference_scene_on_vulkan ( int32_t scene, uint8_t* pixels, check& report );

	void reference_device_opens_without_hardware ( check& report );

	void reference_copies_round_trip_exactly ( check& report );

	void reference_draws_the_triangle_test ( check& report );

	void reference_passes_over_an_area_leave_the_rest ( check& report );

	void reference_matches_vulkan_on_scenes ( check& report );

	void uploads_start_small_and_grow ( check& report );

	void gpu_reference_tests ( suite& into );

}