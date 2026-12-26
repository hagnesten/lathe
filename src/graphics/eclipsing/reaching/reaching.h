#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/batches/batches.h"

#define REACHING_SIDES 5
#define REACHING_WIDER 0.98f
#define REACHING_TEXELS 10.0f
#define REACHING_SOFT 0.25f
#define REACHING_FADED 1.5f
#define REACHING_WHOLE 3.0f

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct mesh_lamp;

	struct mesh_light;

	struct shadow_kept {

		uint64_t drawn = 0;
		uint64_t part = 0;
		uint64_t asked = 0;
		uint64_t view = 0;
		uint64_t still = 0;
		uint64_t still_asked = 0;
		uint64_t batch = 0;
		uint64_t seen = 0;
		uint64_t touched = 0;

	};

	struct reach_state {

		bool on = false;
		bool lamps = false;
		uint64_t view = 0;
		float sides [ REACHING_SIDES ] [ 4 ] = { };
		solid_beyond beyond;
		int64_t told [ 2 ] = { };

	};

	void reaching_view ( mesh_drawer& drawer, const float* view_projection, const double* origin, bool alone );

	void reaching_sun ( mesh_drawer& drawer, const mesh_light& light, int32_t ring );

	void reaching_lamp ( mesh_drawer& drawer, const mesh_lamp& lamp, int32_t side );

	void reaching_end ( mesh_drawer& drawer );

	bool reaching_face ( const mesh_drawer& drawer, const mesh_lamp& lamp, int32_t face, int32_t side );

	bool reaching_fresh ( mesh_drawer& drawer, shadow_kept& held, uint64_t key );

	void reaching_told ( const mesh_drawer& drawer, shadow_kept& held, uint64_t key );

	float reaching_share ( const float* view_projection, const float* eye, float pixels_high, const mesh_lamp& lamp );

	void reaching_lamps ( mesh_drawer& drawer, const float* view_projection, const float* eye, float pixels_high, mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count );

}