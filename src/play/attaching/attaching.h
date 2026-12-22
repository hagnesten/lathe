#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "physics/dynamics/space/space.h"

namespace play {

	struct attached_part {

		world::entity one;
		world::placed_transform place;

	};

	bool attaching_marked ( const world::world& in, world::entity one, bool flat );

	world::entity attaching_holder ( const world::world& in, world::entity one, bool flat );

	const uint8_t* attaching_rigid ( const world::world& in, world::entity one, bool flat );

	void attaching_find ( const world::world& in, world::entity holder, stock::vector3 scale, bool flat, stock::list < attached_part >& out, const stock::list < world::moved_transform >* moved = nullptr );

	uint64_t attaching_hash ( const world::world& in, const stock::list < attached_part >& parts, bool flat );

	void attaching_shapes ( const world::world& in, const stock::list < attached_part >& parts, bool flat, physics::space& into, physics::body_definition& out );

	void attaching_leave_out ( const world::world& in, stock::list < world::entity >& owners, bool flat );

}