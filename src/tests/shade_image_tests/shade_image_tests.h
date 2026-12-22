#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"

#define SHADE_IMAGE_SIZE 16
#define SHADE_IMAGE_DEPTH 4

namespace tests {

	extern const char* const shade_image_write_source;

	extern const char* const shade_image_read_source;

	bool shade_image_run ( check& report, gpu::device on, float* sums, uint8_t* colors );

	void shade_image_check ( check& report, const float* sums, const uint8_t* colors, const char* where );

	void shade_images_are_written_and_read_on_the_processor ( check& report );

	void shade_images_are_written_and_read_on_the_graphics_card ( check& report );

	void shade_image_tests ( suite& into );

}