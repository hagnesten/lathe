#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"

#define PLUGGING_CLOSE 0.01f

namespace workshop {

	struct plug_point {

		world::entity one;
		world::placed_transform placed;
		const char* kind = "";
		const char* fits = "";
		float reach = 1.0f;
		bool turn = true;

	};

	struct plug_fit {

		world::entity from;
		world::entity to;
		stock::vector3d position;
		stock::quaternion rotation;
		float gap = 0.0f;

	};

	void plugging_register ( action_registry& registry );

	void plugging_points ( const world::world& in, uint32_t scene, world::entity moving, stock::list < plug_point >& own, stock::list < plug_point >& others );

	bool plugging_accepts ( const plug_point& one, const plug_point& other );

	bool plugging_find ( const world::world& in, uint32_t scene, world::entity moving, float most, plug_fit& out );

	bool plugging_set ( document& doc, uint64_t id, const plug_fit& fit );

	bool plugging_join ( document& doc, uint64_t id );

	bool plugging_run ( action_context& at, const action_values& given, action_result& out );

}