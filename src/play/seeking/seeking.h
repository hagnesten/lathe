#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "play/minds/minds.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

#define SEEKING_RINGS 3
#define SEEKING_WAYS 12
#define SEEKING_APART 5.0f
#define SEEKING_EYES 1.4f
#define SEEKING_A_TICK 4

namespace play {

	struct seeking_place {

		stock::vector3 at;
		float score = 0.0f;

	};

	void seeking_step ( world::world& in, float step );

	bool seeking_find ( world::world& in, world::entity one, const mind_node& how, const stock::list < world::entity >& others, lathe::mind& now );

	bool seeking_stands ( world::world& in, world::entity one, stock::vector3& at );

	bool seeking_take ( world::world& in, world::entity one, const mind_node& how, lathe::mind& now );

	void seeking_leave ( world::world& in, world::entity one, world::entity but );

	bool seeking_holds ( world::world& in, world::entity one );

}