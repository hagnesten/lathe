#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"

#define LIGHTING_TESTS_SIZE 32

namespace tests {

	struct lighting_seen {

		int32_t layers = 0;
		float ambient [ 4 ] = { };
		float width = 0.0f;
		stock::list < graphics::flat_light > lights;
		stock::list < float > points;

	};

	struct lighting_faces {

		stock::text root;
		bool normals = true;
		float angle = 0.0f;
		bool flip_x = false;
		float height = 0.0f;
		bool shadowed = false;

	};

	void lighting_record ( void* given, const float* ambient, const graphics::flat_light* lights, int32_t count, const float* points, int32_t point_count, float width, float height );

	bool lighting_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void lighting_falloff_fades_smoothly ( check& report );

	void lighting_lights_come_from_the_world ( check& report );

	void lighting_layer_multiplies_the_picture ( check& report );

	bool lighting_inside ( const stock::list < double >& polygon, double x, double y );

	bool lighting_half_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void lighting_shadows_stop_at_casters ( check& report );

	void lighting_shadowed_lights_come_from_the_world ( check& report );

	void lighting_shadowed_light_fills_only_its_polygon ( check& report );

	bool lighting_faces_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool lighting_faces_draw ( check& report, lighting_faces& scene, stock::list < uint8_t >& pixels );

	int32_t lighting_red ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y );

	void lighting_normals_turn_sprites_toward_lights ( check& report );

	void lighting_normals_turn_and_flip_with_the_sprite ( check& report );

	void lighting_normals_and_height_come_from_the_world ( check& report );

	void lighting_tests ( suite& into );

}