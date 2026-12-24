#pragma once

#include "tests/suite/suite.h"
#include "world/world/world.h"
#include "graphics/canvas/canvas.h"
#include "play/drawing/drawing.h"

#define FRAMING_TEST_LAYER 3
#define FRAMING_TEST_SIZE 64
#define FRAMING_TEST_FRAMES 6
#define FRAMING_TEST_TURN 3

namespace tests {

	struct framing_case {

		graphics::scene_view view;
		uint32_t sees [ 2 ] = { LATHE_LAYERS_ALL, LATHE_LAYERS_ALL };
		int32_t draws [ FRAMING_TEST_FRAMES ] = { };
		int32_t frame = 0;

	};

	bool framing_lamp_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	world::entity framing_mesh ( world::world& in, uint32_t shape, double y, float size );

	void framing_put ( world::world& in, world::entity one, uint32_t layer );

	int32_t framing_picked ( const graphics::solid_batch& kept, uint32_t sees );

	void framing_views_gather_only_their_layers ( check& report );

	void framing_cameras_say_what_they_draw ( check& report );

	void framing_flat_cameras_follow_layers_as_they_change ( check& report );

	void framing_unseen_things_leave_no_shadow ( check& report );

	void framing_lamp_shadows_follow_layers ( check& report );

	void framing_masks_name_what_they_leave_out ( check& report );

	void framing_tests ( suite& into );

}