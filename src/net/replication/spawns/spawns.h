#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "world/world/world.h"
#include "net/replication/catalog/catalog.h"
#include "net/replication/states/states.h"

namespace net {

	bool spawn_skipped ( const world::type_registry& types, int32_t type );

	int32_t spawn_sent ( const world::type_registry& types, int32_t type );

	void spawn_write ( const world::world& in, world::entity which, uint32_t net, int32_t owner, const id_map& ids, stock::pack_writer& out );

	bool spawn_read ( stock::pack_reader& in, world::world& into, const id_map& ids, uint32_t& net, int32_t& owner, world::entity& made );

	void spawn_scrub ( const world::world& in, const world::type_record& record, uint8_t* cell, int32_t base, const id_map& ids, stock::pack_writer& handles, int32_t& count );

	void spawn_links ( const world::world& in, const world::type_record& record, uint8_t* cell, int32_t base, const id_map& ids );

	bool spawn_handle ( world::world& into, uint8_t* cell, int32_t size, uint32_t offset, uint8_t kind, const uint8_t* bytes, int32_t length );

}