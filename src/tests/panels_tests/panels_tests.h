#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "graphics/canvas/canvas.h"

#define PANELS_TEST_SAMPLES 512
#define PANELS_TEST_STEPS 200
#define PANELS_TEST_THIN 0.01f
#define PANELS_TEST_SIZE 64
#define PANELS_TEST_POINTS 160
#define PANELS_TEST_TUBE 0.06f
#define PANELS_TEST_BALL 0.3f

namespace tests {

	struct panels_lobe {

		float inverse [ 4 ] = { };

	};

	struct panels_ray {

		stock::vector3 light;
		float given = 0.0f;
		float share = 0.0f;

	};

	struct panels_target {

		stock::vector3 seen;
		stock::vector3 middle;
		float spread = 1.0f;
		panels_ray rays [ PANELS_TEST_SAMPLES * 2 ];
		int32_t count = 0;

	};

	struct panels_case {

		float metal = 0.0f;
		float rough = 0.5f;
		float height = 0.8f;
		float light = 1.0f;
		int32_t form = MESH_LAMP_FLAT;
		bool away = false;
		stock::text root;

	};

	float panels_mirror ( stock::vector3 seen, stock::vector3 light, float spread );

	void panels_target_make ( float facing, float rough, panels_target& out );

	float panels_stretched ( const panels_lobe& lobe, stock::vector3 light );

	float panels_apart ( const panels_target& target, const panels_lobe& lobe );

	panels_lobe panels_fit ( const panels_target& target );

	bool panels_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool panels_draw ( check& report, gpu::device on, panels_case& one, stock::list < uint8_t >& pixels );

	stock::vector3 panels_floor ( int32_t x, int32_t y );

	float panels_summed ( const panels_case& one, stock::vector3 at, int32_t channel );

	bool panels_picture ( check& report, panels_case& one );

	void panels_off ( const panels_case& one, const stock::list < uint8_t >& pixels, int32_t channel, float* out );

	void panels_show_pictures ( check& report );

	void panels_table_fits_the_reflection ( check& report );

	void panels_shine_as_the_sum_of_their_points ( check& report );

	void panels_light_only_what_they_face ( check& report );

	void panels_match_on_the_graphics_card ( check& report );

	void panels_come_from_area_lights ( check& report );

	void panels_tests ( suite& into );

}