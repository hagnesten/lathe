#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/geometry/shapes/shapes.h"

#define SINKING_SIDES 12
#define SINKING_RINGS 6
#define SINKING_ROUND 1.0233267f

namespace physics {

	struct sunk {

		float volume = 0.0f;
		stock::vector3 center;

	};

	struct water_line {

		stock::vector3 up = { 0.0f, 1.0f, 0.0f };
		float height = 0.0f;

	};

	struct sink_sum {

		water_line line;
		stock::vector3 middle;
		stock::vector3 on_line;
		float whole = 0.0f;
		float volume = 0.0f;
		stock::vector3 moment;

	};

	sunk sinking_shape ( const shape& one, const hull* solid, const pose& at, const water_line& line );

	sunk sinking_ball ( stock::vector3 middle, float radius, const water_line& line );

	sunk sinking_disc ( stock::vector3 middle, float radius, const water_line& line );

	void sinking_face ( sink_sum& sum, stock::vector3 a, stock::vector3 b, stock::vector3 c );

	void sinking_side ( sink_sum& sum, stock::vector3 a, stock::vector3 b );

	void sinking_hull ( sink_sum& sum, const hull_view& form, const pose& at );

	void sinking_capsule ( sink_sum& sum, const shape& one, const pose& at );

	void sinking_outline ( sink_sum& sum, const shape& one, const pose& at );

}