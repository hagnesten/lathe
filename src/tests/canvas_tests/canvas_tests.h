#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"
#include "fonts/file/face/face.h"

#define CANVAS_SCENE_SIZE 64

namespace tests {

	bool canvas_scene_draw ( gpu::device on, const fonts::face& font, uint8_t* pixels, int32_t& items );

	void canvas_keeps_order_clips_and_transforms ( check& report );

	void canvas_matches_vulkan ( check& report );

	void canvas_tests ( suite& into );

}