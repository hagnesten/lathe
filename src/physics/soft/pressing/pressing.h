#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/dynamics/space/space.h"
#include "physics/soft/forms/forms.h"
#include "physics/soft/softness/softness.h"

namespace physics {

	void pressing_near ( const space& in, const soft_rule& rule, const bounds& box, stock::list < int32_t >& out );

	void pressing_gather ( const space& in, const soft_form& form, const soft_rule& rule, const soft_state& of, float step, soft_run& run );

	soft_body pressing_body ( const space& in, int32_t index, stock::vector3 block );

	void pressing_pick ( const soft_form& form, const soft_rule& rule, const soft_state& of, float step, const bounds& box, soft_run& run );

	bool pressing_feel ( const press_piece& piece, const press_spot& spot, stock::vector3 point, float thickness, stock::vector3& normal, float& apart );

	void pressing_part ( const space& in, const soft_form& form, const soft_rule& rule, soft_run& run );

	void pressing_push ( const soft_spot& touch, stock::vector3 change, stock::vector3 arm, soft_body& one, soft_run& run );

	float pressing_light ( const soft_body& one, stock::vector3 arm, stock::vector3 way );

	soft_spot pressing_touch ( const soft_form& form, int32_t index );

}