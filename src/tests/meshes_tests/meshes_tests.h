#pragma once

#include "tests/suite/suite.h"
#include "graphics/canvas/canvas.h"

#define MESHES_TEST_SIZE 64
#define MESHES_GROUND_HEIGHT 4.0f

namespace tests {

	struct meshes_finish {

		graphics::mesh_light light;
		float metal = 0.0f;
		float rough = 0.5f;

	};

	struct meshes_panorama_case {

		graphics::mesh_light light;
		stock::text root;
		bool floor = false;

	};

	struct meshes_shadow_case {

		graphics::mesh_light light;
		float shift = 0.0f;
		bool roof = false;

	};

	void meshes_surfaces_shine_by_metal_and_rough ( check& report );

	bool meshes_finish_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	int32_t meshes_finish_draw ( gpu::device on, float metal, float rough, int32_t at, stock::text& why );

	void meshes_solids_are_closed_and_unit_sized ( check& report );

	void meshes_solids_lay_pictures_upright ( check& report );

	float meshes_solid_volume ( const graphics::solid_set& of, const graphics::solid_range& range );

	void meshes_draw_lit_solids_with_depth ( check& report );

	void meshes_lamps_light_what_they_reach ( check& report );

	void meshes_lamps_add_up_as_light ( check& report );

	void meshes_sun_casts_shadows ( check& report );

	void meshes_shadows_stay_on_the_world_grid ( check& report );

	float meshes_shadow_texel ( const graphics::mesh_light& light, const double* point, int32_t axis );

	bool meshes_shadow_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool meshes_shadow_case_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void meshes_rings_reach_far ( check& report );

	void meshes_larger_rings_sharpen_shadows ( check& report );

	void meshes_shadow_rings_blend_and_fade ( check& report );

	void meshes_far_shadows_stay ( check& report );

	void meshes_lamps_share_the_shadow_tiles ( check& report );

	void meshes_lamps_cast_shadows ( check& report );

	bool meshes_sky_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void meshes_sky_fills_the_background ( check& report );

	void meshes_sky_lights_surfaces ( check& report );

	void meshes_sky_comes_from_the_world ( check& report );

	float meshes_sh_at ( const float* sh, float x, float y, float z, int32_t channel );

	void meshes_sky_pictures_light_by_harmonics ( check& report );

	bool meshes_panorama_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void meshes_sky_pictures_draw_and_light ( check& report );

	void meshes_sprites_face_their_way ( check& report );

	bool meshes_card_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void meshes_sprites_cut_and_shade ( check& report );

	void meshes_particles_follow_their_formula ( check& report );

	bool meshes_blend_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void meshes_blended_cards_sort_and_add ( check& report );

	bool meshes_test_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool meshes_ground_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void meshes_test_view ( graphics::scene_view& view );

	float meshes_light ( uint8_t shown );

	int32_t meshes_ground_x ( float meters );

	bool meshes_ground_draw ( gpu::device on, const graphics::mesh_light& light, stock::list < uint8_t >& pixels, stock::text& why );

	void meshes_tests ( suite& into );

}