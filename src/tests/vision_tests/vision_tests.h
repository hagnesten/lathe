#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"
#include "graphics/canvas/canvas.h"
#include "graphics/vision/vision.h"

#define VISION_TESTS_WIDTH 64
#define VISION_TESTS_HEIGHT 32
#define VISION_TESTS_PATCHES 4

namespace tests {

	extern const float vision_patches [ VISION_TESTS_PATCHES ] [ 4 ];

	float vision_apart ( const graphics::vision_filter& seen, const float* one, const float* other );

	void vision_filters_keep_grays_and_part_confused_colors ( check& report );

	bool vision_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void vision_look ( check& report, gpu::device on );

	void vision_filters_one_part_of_the_picture ( check& report );

	void vision_filters_match_on_the_graphics_card ( check& report );

	void vision_is_picked_by_games_and_in_the_game_view ( check& report );

	void vision_tests ( suite& into );

}