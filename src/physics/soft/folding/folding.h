#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/soft/forms/forms.h"
#include "physics/soft/softness/softness.h"

#define FOLDING_ROOM 1.5f

namespace physics {

	struct fold_cells {

		float size = 1.0f;
		uint32_t mask = 0;
		stock::list < int32_t > firsts;
		stock::list < int32_t > points;

	};

	struct fold_near {

		float shares [ 3 ] = { };
		stock::vector3 point;

	};

	struct fold_cell {

		int32_t x = 0;
		int32_t y = 0;
		int32_t z = 0;

		bool operator== ( const fold_cell& other ) const = default;

	};

	void folding_gather ( const soft_form& form, const soft_rule& rule, const soft_state& of, float step, soft_run& run );

	void folding_sort ( const soft_state& of, fold_cells& cells );

	fold_cell folding_cell ( const fold_cells& cells, stock::vector3 at );

	uint32_t folding_slot ( const fold_cells& cells, const fold_cell& cell );

	void folding_look ( const soft_form& form, const soft_rule& rule, const soft_state& of, int32_t face, int32_t point, float reach, soft_run& run );

	fold_near folding_closest ( stock::vector3 a, stock::vector3 b, stock::vector3 c, stock::vector3 point );

	void folding_part ( const soft_form& form, const soft_rule& rule, soft_run& run );

}