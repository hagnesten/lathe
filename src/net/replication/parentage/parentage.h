#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "net/replication/states/states.h"

#define PARENTAGE_NOBODY -1

namespace net {

	struct moved_pose {

		int32_t at = 0;
		world::entity then;
		int32_t depth = 0;

	};

	entity_link parentage_read ( const world::world& in, world::entity which, const id_map& ids );

	bool parentage_same ( const entity_link& a, const entity_link& b );

	bool parentage_known ( const world::world& in, const entity_link& link, const id_map& ids );

	world::entity parentage_find ( const world::world& in, world::entity which, const entity_link& link, const id_map& ids );

	void parentage_loosen ( world::world& in, world::entity which, const entity_link& link, const id_map& ids );

	void parentage_write ( world::world& in, world::entity which, const entity_link& link, const id_map& ids );

	void parentage_put ( const entity_link& link, stock::pack_writer& out );

	bool parentage_take ( stock::pack_reader& in, entity_link& out );

	bool parentage_part ( const world::world& in, world::entity which );

	bool parentage_off ( const world::world& in, world::entity which, const entity_link& link );

	int32_t parentage_owner ( const world::world& in, world::entity which );

	int32_t parentage_depth ( const world::world& in, world::entity which );

	int32_t parentage_height ( const world::world& in, world::entity which );

	void parentage_mark ( world::world& in );

	void parentage_mark_one ( world::world& in, world::entity which, bool whole );

	void parentage_carry ( const world::world& in, stock::list < moved_pose >& carried, stock::list < world::moved_transform >& moved );

}