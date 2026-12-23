#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"
#include "code/loader/host/host.h"

#define FLOODING_TESTS_SIZE 64

namespace tests {

	struct flooding_stage {

		float ambient = 0.0f;
		stock::list < graphics::flat_light > lights;
		stock::list < graphics::flat_glow > glows;
		stock::list < float > points;
		stock::list < int32_t > casters;
		graphics::flat_flood flood;

	};

	struct flooding_seen {

		int32_t layers = 0;
		int32_t casters = 0;
		graphics::flat_flood flood;
		stock::list < graphics::flat_glow > glows;

	};

	graphics::flat_glow flooding_disc ( float x, float y, float across, float shine );

	graphics::flat_glow flooding_box ( float x, float y, float width, float height );

	bool flooding_stage_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool flooding_stage_draw ( check& report, flooding_stage& stage, stock::list < uint8_t >& pixels );

	int32_t flooding_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y, int32_t channel );

	void flooding_shape_skip ( void* given, const lathe::shape& one );

	void flooding_record ( void* given, const graphics::flat_lighting& lighting, float width, float height );

	void flooding_disc_lights_by_the_angle_it_fills ( check& report );

	void flooding_walls_stop_the_light ( check& report );

	void flooding_colored_walls_tint_the_light_they_pass_on ( check& report );

	void flooding_sky_shines_in_from_the_edges ( check& report );

	void flooding_glows_show_at_full_color_in_the_dark ( check& report );

	void flooding_glows_and_flood_come_from_the_world ( check& report );

	void flooding_types_match_the_sdk ( check& report );

	void flooding_tests ( suite& into );

}