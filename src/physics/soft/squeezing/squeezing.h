#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "physics/geometry/frames/frames.h"
#include "physics/soft/forms/forms.h"
#include "physics/soft/softness/softness.h"

#define SQUEEZING_BULGE_MOST 0.495f
#define SQUEEZING_BULK_LEAST 0.1f
#define SQUEEZING_STIFF_LEAST 1.0f
#define SQUEEZING_TURNS 3
#define SQUEEZING_FIT_STEPS 8

namespace physics {

	void squeezing_pack ( soft_form& of, float stiffness, float bulge );

	void squeezing_cells ( const stock::list < cell_lanes >& rows, soft_run& run );

	void squeezing_turn ( const stock::wide_vector3* from, stock::wide_vector3* out );

	far_pose squeezing_fit ( const soft_form& form, const soft_state& of, stock::quaternion near );

}