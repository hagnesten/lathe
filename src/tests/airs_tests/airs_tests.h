#pragma once

#include "tests/suite/suite.h"
#include "graphics/canvas/canvas.h"
#include "graphics/meshes/meshes.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"

#define AIRS_SIDE 48

namespace tests {

	struct airs_case {

		int32_t size = AIRS_SIDE;
		graphics::mesh_light light;
		stock::list < graphics::mesh_item > items;
		stock::vector3 eye;
		stock::vector3 target = { 0.0f, 0.0f, -1.0f };
		stock::vector3 up = { 0.0f, 1.0f, 0.0f };
		float turning = 0.0f;
		int32_t frames = 0;
		int32_t paints = 0;

	};

	airs_case airs_day ( float sun_rise );

	bool airs_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	stock::vector3 airs_look ( int32_t x, int32_t y );

	int32_t airs_shown ( float light );

	int32_t airs_apart ( const airs_case& from, const stock::list < uint8_t >& pixels );

	bool airs_near ( const stock::vector3& a, const stock::vector3& b, float limit );

	void airs_through_adds_up ( check& report );

	void airs_tables_say_the_same ( check& report );

	void airs_thin_air_scatters_once ( check& report );

	void airs_turn_red_at_dusk ( check& report );

	void airs_sky_is_drawn ( check& report );

	void airs_light_what_is_under_them ( check& report );

	void airs_are_painted_when_they_change ( check& report );

	void airs_come_from_the_component ( check& report );

	void airs_match_on_the_graphics_card ( check& report );

	void airs_tests ( suite& into );

}