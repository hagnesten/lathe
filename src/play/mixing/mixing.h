#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "jobs/pool/pool.h"
#include "physics/mingling/mingling.h"
#include "play/sharing/sharing.h"
#include "world/world/world.h"

namespace play {

	struct mix_item {

		physics::soft_mate mate;
		uint64_t key = 0;
		uint64_t mark = 0;
		uint64_t* set = nullptr;

	};

	void mixing_run ( world::world& in, shared_space& of, float step, jobs::pool* workers );

	void mixing_add ( const physics::soft_mate& mate, uint64_t key, uint64_t mark, uint64_t& set, float step, stock::list < mix_item >& out );

	uint64_t mixing_set ( const mix_item& one, const shared_space& of );

	void mixing_group ( const shared_space& of, const stock::list < mix_item >& items, stock::list < stock::list < physics::soft_mate > >& out );

}