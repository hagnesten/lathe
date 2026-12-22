#pragma once

#include "tests/suite/suite.h"
#include "play/drawing/drawing.h"

namespace tests {

	struct drawing_seen {

		stock::list < lathe::shape > shapes;
		int32_t scenes = 0;
		int32_t items = 0;
		float width = 0.0f;
		float view_projection [ 16 ] = { };
		stock::list < float > parts;
		float first_place [ 3 ] = { };
		float clear [ 4 ] = { };
		stock::list < code::module_picture > pictures;
		stock::list < stock::text > picture_paths;
		stock::list < int32_t > order;

	};

	void drawing_record ( void* given, const lathe::shape& one );

	void drawing_scene_record ( void* given, const graphics::scene_view& view, float x, float y, float width, float height );

	void drawing_places_meshes_for_a_camera ( check& report );

	world::entity drawing_entity ( world::world& game, double x, double y, double z );

	bool drawing_near ( float a, float b );

	void drawing_places_shapes_in_the_view ( check& report );

	void drawing_camera_background_fills_the_view ( check& report );

	void drawing_pixel_cameras_land_on_whole_pixels ( check& report );

	void drawing_cameras_draw_without_perspective ( check& report );

	void drawing_cameras_share_the_window ( check& report );

	void drawing_types_match_the_sdk ( check& report );

	void drawing_sun_rings_stay_in_bounds ( check& report );

	void drawing_a_night_scene_has_no_sun ( check& report );

	void drawing_picture_record ( void* given, const code::module_picture& one );

	void drawing_places_sprites_with_shapes ( check& report );

	bool drawing_crisp_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void drawing_sprites_stay_crisp_or_smooth ( check& report );

	void drawing_flipbooks_step_sprite_frames ( check& report );

	void drawing_tests ( suite& into );

}