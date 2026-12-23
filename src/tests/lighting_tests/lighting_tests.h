#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"
#include "stock/math/positions/positions.h"
#include "world/world/world.h"
#include "sdk/lathe/lathe.h"

#define LIGHTING_TESTS_SIZE 32
#define LIGHTING_TESTS_BOXES 60

namespace tests {

	struct lighting_seen {

		int32_t layers = 0;
		float ambient [ 3 ] = { };
		float width = 0.0f;
		stock::list < graphics::flat_light > lights;
		stock::list < float > points;
		stock::list < int32_t > casters;

	};

	struct lighting_stage {

		stock::text root;
		float floor = 1.0f;
		float ambient = 0.25f;
		graphics::flat_light lamp;
		stock::list < float > points;
		stock::list < int32_t > casters;

	};

	struct lighting_faces {

		stock::text root;
		bool normals = true;
		float angle = 0.0f;
		bool flip_x = false;
		float height = 0.0f;
		bool shadowed = false;

	};

	void lighting_record ( void* given, const graphics::flat_lighting& lighting, float width, float height );

	void lighting_box ( lighting_stage& stage, float low_x, float low_y, float high_x, float high_y );

	bool lighting_stage_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool lighting_stage_draw ( check& report, lighting_stage& stage, stock::list < uint8_t >& pixels );

	int32_t lighting_red ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y );

	bool lighting_blocked ( const lighting_stage& stage, float x, float y, float to_x, float to_y );

	void lighting_falloff_fades_smoothly ( check& report );

	void lighting_lights_come_from_the_world ( check& report );

	void lighting_every_kind_comes_from_the_world ( check& report );

	void lighting_layer_multiplies_the_picture ( check& report );

	void lighting_brightens_up_to_twice ( check& report );

	void lighting_spot_shines_in_its_cone ( check& report );

	void lighting_area_shines_from_its_whole_box ( check& report );

	void lighting_sun_casts_shadows_of_one_length ( check& report );

	bool lighting_outline ( world::world& game, world::entity one, const lathe::light_2d& lamp, stock::list < stock::vector3d >& lines );

	bool lighting_spans ( const stock::list < stock::vector3d >& lines, double low_x, double low_y, double high_x, double high_y );

	void lighting_outlines_show_each_kind ( check& report );

	void lighting_picture_shapes_the_light ( check& report );

	void lighting_shadows_stop_at_casters ( check& report );

	void lighting_shadows_match_rays_among_many_casters ( check& report );

	void lighting_soft_shadows_widen_with_the_light ( check& report );

	void lighting_casters_come_from_the_world ( check& report );

	bool lighting_faces_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool lighting_faces_draw_on ( check& report, gpu::device on, lighting_faces& scene, stock::list < uint8_t >& pixels );

	bool lighting_faces_draw ( check& report, lighting_faces& scene, stock::list < uint8_t >& pixels );

	void lighting_normals_turn_sprites_toward_lights ( check& report );

	void lighting_normals_turn_and_flip_with_the_sprite ( check& report );

	void lighting_normals_and_height_come_from_the_world ( check& report );

	void lighting_tests ( suite& into );

}