#pragma once

#include "stock/essentials/integers/integers.h"
#include "jobs/pool/pool.h"
#include "physics/dynamics/space/space.h"

#define TOUCHING_BODIES 32
#define TOUCHING_PAIRS 16

namespace physics {

	bool touching_looks ( const body& one );

	bool touching_allowed ( const space& in, int32_t a, int32_t b );

	void touching_find_pairs ( space& in, jobs::pool* workers );

	void touching_find_of ( const space& in, int32_t index, step_hand& hand );

	void touching_add ( const space& in, body_pair pair, step_hand& hand );

	void touching_sort_pairs ( space& in );

	void touching_plan ( space& in );

	void touching_collide ( space& in, jobs::pool* workers );

	void touching_parts_of ( const space& in, const body& a, const body& b, step_hand& hand );

	void touching_mix ( const space& in, contact& out );

	stock::vector3 touching_block ( const body& a, const body& b );

	void touching_shapes ( const space& in, const body& a, const body& b, stock::vector3 block, int64_t part, collide_room& clip, manifold& out );

	void touching_pair ( const space& in, const touch_plan& plan, collide_room& clip, contact& out );

	int32_t touching_next_of_mesh ( const stock::list < contact >& in, int32_t from, int32_t& touched );

	void touching_parts ( space& in );

	void touching_change ( space& in, const contact& now, const contact* before );

	void touching_end ( space& in, const contact& old );

}