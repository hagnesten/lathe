#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "physics/takes/takes.h"
#include "play/breaking/breaking.h"
#include "play/draping/draping.h"
#include "play/pouring/pouring.h"

namespace play {

	struct filming_body {

		world::entity one;
		int32_t track = 0;
		bool gone = false;

	};

	struct filming_soft {

		world::entity one;
		bool liquid = false;
		physics::take_rough rough;
		int32_t still = 0;

	};

	struct filming {

		world::entity root;
		world::entity within;
		world::placed_transform place;
		int32_t every = 1;
		physics::take made;
		stock::list < filming_body > bodies;
		stock::list < filming_soft > softs;

	};

	void filming_start ( const world::world& in, world::entity root, double step, int32_t every, filming& out );

	void filming_add ( const world::world& in, world::entity one, filming& to );

	void filming_tick ( const world::world& in, filming& of );

	void filming_sample ( const world::world& in, filming& of );

	void filming_bodies ( const world::world& in, filming& of );

	void filming_pieces ( const world::world& in, filming& of );

	void filming_softs ( const world::world& in, filming& of );

	void filming_frame ( const stock::list < stock::vector3 >& points, int32_t tick, filming_soft& to );

	void filming_mask ( const lathe::broken_3d& state, int32_t tick, physics::take_body& to );

	void filming_finish ( filming& of );

}