#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"

namespace play {

	struct strike {

		world::entity who;
		int32_t body = SPACE_NONE;
		stock::vector3 block;
		stock::vector3 point;
		stock::vector3 impulse;

	};

	void striking_read ( const world::world& in, const shared_space& of, stock::list < strike >& out );

	void striking_push ( const world::world& in, shared_space& of );

}