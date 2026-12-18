#pragma once

#include "tests/suite/suite.h"
#include "gpu/device/device.h"

#define SPRITES_SCENE_SIZE 64

namespace tests {

	bool sprites_scene_draw ( gpu::device on, uint8_t* pixels, int32_t& draws );

	void sprites_sort_by_layer_and_batch_by_page ( check& report );

	void sprite_instances_pack_into_32_bytes ( check& report );

	void sprites_draw_exactly_on_the_reference ( check& report );

	void sprites_match_vulkan ( check& report );

	void sprites_tests ( suite& into );

}