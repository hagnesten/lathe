#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/math/positions/positions.h"
#include "models/materials/materials.h"
#include "play/sculpting/sculpting.h"
#include "workshop/actions/actions.h"

#define LANDSCAPING_LEVEL 0.25f
#define LANDSCAPING_RADIUS_LEAST 0.01f
#define LANDSCAPING_RADIUS_MOST 10000.0f
#define LANDSCAPING_PAINT 512
#define LANDSCAPING_LOOKS 4
#define LANDSCAPING_POINTS_LEAST 17
#define LANDSCAPING_POINTS_MOST 4097

namespace workshop {

	struct landscape_place {

		uint64_t id = 0;
		world::entity one;
		stock::text picture;
		world::placed_transform placed;
		stock::vector3 size;

	};

	struct landscape_look {

		const char* name = nullptr;
		float color [ 3 ] = { };
		float rough = 0.9f;

	};

	extern const landscape_look landscaping_looks [ LANDSCAPING_LOOKS ];

	extern const char* const landscaping_modes [ SCULPTING_MODES ];

	void landscaping_register ( action_registry& registry );

	bool landscaping_write ( const stock::text& path, const stock::text& text, stock::text& why );

	bool landscaping_find ( const world::world& in, world::entity one, landscape_place& out, stock::text& why );

	bool landscaping_load ( const landscape_place& at, stock::text& before, play::sculpt_ground& out, stock::text& why );

	bool landscaping_paint_find ( const world::world& in, world::entity one, const stock::text& root, stock::text& path, stock::text& why );

	bool landscaping_paint_load ( const stock::text& path, stock::text& before, play::sculpt_paint& out, stock::text& why );

	stock::vector3 landscaping_into ( const landscape_place& at, const stock::vector3d& point );

	int32_t landscaping_mode ( const char* name );

	const char* landscaping_title ( play::sculpt_mode mode );

	bool landscaping_make ( action_context& at, const action_values& given, action_result& out );

	bool landscaping_brush ( action_context& at, const action_values& given, action_result& out );

	bool landscaping_dab ( action_context& at, const action_values& given, action_result& out );

	bool landscaping_hills ( action_context& at, const action_values& given, action_result& out );

}