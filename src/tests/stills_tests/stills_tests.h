#pragma once

#include "tests/suite/suite.h"
#include "graphics/canvas/canvas.h"
#include "graphics/stills/gathering/gathering.h"
#include "graphics/stills/paths/paths.h"
#include "graphics/stills/scenes/scenes.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"

#define STILLS_TEST_SIZE 64
#define STILLS_TEST_TRIANGLES 3000
#define STILLS_TEST_RAYS 2000
#define STILLS_TEST_PATIENCE 300000000000ll

namespace tests {

	struct stills_case {

		stock::text root;
		graphics::scene_view view;
		graphics::still_order* still = nullptr;

	};

	void stills_look ( graphics::scene_view& view, stock::vector3 eye, stock::vector3 at );

	graphics::mesh_item& stills_add ( graphics::scene_view& view, graphics::solid shape, stock::vector3 at, stock::vector3 size, stock::vector3 color );

	bool stills_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool stills_trace ( check& report, const stills_case& one, int32_t samples, int32_t bounces, image::picture& out );

	void stills_compare ( check& report, stills_case& one, const char* what );

	void stills_even_sky ( graphics::scene_view& view );

	bool stills_picture ( const stills_case& one, const char* name, const uint8_t* first, const uint8_t* second );

	stock::vector3 stills_middle ( const image::picture& from, int32_t x, int32_t y, int32_t around );

	void stills_rays_find_the_nearest_triangle ( check& report );

	void stills_mirrors_lose_no_light ( check& report );

	void stills_match_the_drawn_picture ( check& report );

	void stills_materials_match_the_drawn_picture ( check& report );

	void stills_models_match_the_drawn_picture ( check& report );

	void stills_glass_loses_no_light ( check& report );

	void stills_see_through_things ( check& report );

	void stills_area_lights_add_up ( check& report );

	void stills_throw_light_between_surfaces ( check& report );

	void stills_repeat_exactly ( check& report );

	bool stills_gather ( const stills_case& one, int32_t samples, int32_t enough, graphics::still_gathering& made, image::picture& out );

	void stills_gather_in_rounds ( check& report );

	void stills_gathering_stops_when_told ( check& report );

	void stills_tests ( suite& into );

}