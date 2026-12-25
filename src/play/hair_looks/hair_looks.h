#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "graphics/sheets/sheets.h"
#include "physics/soft/forms/forms.h"

#define HAIR_LOOKS_SIDES 3
#define HAIR_LOOKS_ROUND 0.35f

namespace play {

	void hair_looks_sheet ( const physics::soft_form& form, const stock::list < stock::vector3 >& points, stock::vector3 from, stock::quaternion turned, bool strands, graphics::mesh_sheet& out );

	void hair_looks_lock ( const stock::list < stock::vector3 >& line, float width, float across, stock::vector3 middle, bool strands, graphics::mesh_sheet& out );

	void hair_looks_lines ( const physics::soft_form& form, const stock::list < stock::vector3 >& points, stock::vector3 block, stock::list < stock::vector3d >& out );

}