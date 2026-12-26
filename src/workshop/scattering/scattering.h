#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "play/sculpting/sculpting.h"
#include "sdk/lathe/lathe.h"
#include "workshop/actions/actions.h"
#include "workshop/grounding/grounding.h"
#include "workshop/journal/journal.h"

#define SCATTERING_MOST 2000
#define SCATTERING_PATTERNS_MOST 200
#define SCATTERING_TRIES 40
#define SCATTERING_KEYS 64
#define SCATTERING_CELLS_MOST 4194304
#define SCATTERING_LEAST 0.05f

namespace workshop {

	struct scatter_plot {

		int32_t plot = 0;
		play::sculpt_paint paint;

	};

	struct scatter_path {

		stock::list < stock::vector3d > spots;
		float reach = 0.0f;
		stock::vector3d low;
		stock::vector3d high;

	};

	struct scatter_ground {

		stock::list < ground_plot > plots;
		stock::list < scatter_plot > paints;
		stock::list < scatter_path > paths;

	};

	struct scatter_spot {

		stock::vector3d at;
		stock::vector3 normal = { 0.0f, 1.0f, 0.0f };
		float turn = 0.0f;
		float size = 1.0f;
		int32_t file = 0;
		uint32_t which = 0;

	};

	void scattering_register ( action_registry& registry );

	float scattering_chance ( uint32_t seed, uint32_t which, uint32_t what );

	void scattering_look ( action_context& at, const lathe::scatter_3d& rule, scatter_ground& out );

	uint32_t scattering_layer ( const scatter_ground& ground, double x, double z );

	bool scattering_clear ( const scatter_ground& ground, double x, double z, float clear );

	bool scattering_spots ( const lathe::scatter_3d& rule, const float* shares, const world::placed_transform& placed, const scatter_ground& ground, int32_t most, stock::list < scatter_spot >& out, stock::text& why );

	void scattering_build ( lathe::desk& at, const void* const* parts );

	bool scattering_make ( action_context& at, const action_values& given, action_result& out );

}