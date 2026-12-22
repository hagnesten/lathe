#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/shapes/shapes.h"
#include "physics/collision/casting/casting.h"
#include "physics/dynamics/space/space.h"

#define SURFACES_RISING 0.001f
#define SURFACES_DEEP 0.01f

namespace physics {

	enum class one_way_rule : uint32_t {

		SOLID,
		OBEY,
		IGNORE

	};

	bool surfaces_run ( const shape& one );

	bool surfaces_one_way ( const shape& one );

	stock::vector3 surfaces_rate ( const body& one, const shape& form, stock::vector3 point, float step );

	void surfaces_under ( const pose& place, shape& one );

	bool surfaces_block ( const body& one, const shape& form, stock::vector3 normal, stock::vector3 way );

	bool surfaces_meet ( const body& one, const shape& form, one_way_rule rule, const ray_hit& hit, stock::vector3 way );

	bool surfaces_driven ( const space& in, const contact& touch );

	stock::vector3 surfaces_slip ( const space& in, const contact& touch, stock::vector3 point );

	void surfaces_lanes ( const space& in, contact_lanes& one );

	bool surfaces_pass ( const space& in, const contact& touch, bool held );

	void surfaces_wake ( space& in );

}