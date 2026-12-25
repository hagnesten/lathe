#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/codecs/packing/packing.h"
#include "world/world/world.h"
#include "net/replication/catalog/catalog.h"
#include "net/replication/states/states.h"
#include "net/replication/publisher/publisher.h"

#define MIRROR_RING 64
#define MIRROR_STALE 128
#define MIRROR_ENTITIES_MOST 65535

namespace net {

	struct mirrored {

		uint32_t net = 0;
		world::entity local;
		bool spawned = false;
		bool ahead = false;
		bool part = false;
		int32_t owner = -1;
		stock::list < published_state > received;
		uint32_t applied = 0;
		uint32_t newest = 0;
		figure_run acting;

	};

	struct decoded {

		uint32_t net = 0;
		entity_state state;

	};

	struct mirror {

		net_catalog catalog;
		id_map ids;
		stock::table < uint32_t, int32_t > by_net;
		stock::list < mirrored > entities;
		stock::list < int32_t > free_rows;
		uint32_t newest = 0;
		uint32_t bits = 0;
		int64_t server_tick = 0;
		uint32_t input_ack = 0;
		float server_load = 0.0f;
		bool own_left = false;
		bool told_all = false;
		lathe::flow flow;
		halting still;
		uint16_t answers = 0;
		bool apply = true;
		int32_t slot = -1;
		int64_t snapshots = 0;
		int64_t broken = 0;
		int64_t spawns = 0;
		int64_t despawns = 0;
		int64_t bytes = 0;
		int32_t last_size = 0;
		stock::list < decoded > scratch;
		stock::list < uint32_t > waiting;
		stock::list < unmet_link > unmet;

	};

	void mirror_start ( mirror& of, world::world& in );

	void mirror_clear ( const mirror& of, world::world& in );

	void mirror_settle ( mirror& of, world::world& in );

	bool mirror_take ( mirror& of, world::world& in, const uint8_t* bytes, int32_t size );

	bool mirror_snapshot ( mirror& of, world::world& in, const uint8_t* bytes, int32_t size );

	bool mirror_spawn ( mirror& of, world::world& in, const uint8_t* bytes, int32_t size );

	bool mirror_despawn ( mirror& of, world::world& in, const uint8_t* bytes, int32_t size );

	bool mirror_turn ( mirror& of, world::world& in, const uint8_t* bytes, int32_t size );

	bool mirror_note ( mirror& of, uint32_t snapshot );

	bool mirror_seen ( const mirror& of, uint32_t snapshot );

	void mirror_ack ( const mirror& of, stock::pack_writer& out );

	mirrored* mirror_find ( mirror& of, uint32_t net, bool make );

	const entity_state* mirror_state_of ( const mirrored& one, uint32_t snapshot );

	const published_state* mirror_newest ( const mirrored& one );

	void mirror_keep ( mirrored& one, uint32_t snapshot, const entity_state& state );

	const published_state* mirror_due ( mirror& of, const world::world& in, const mirrored& one );

	void mirror_apply ( mirror& of, world::world& in, mirrored& one, const published_state& from );

	void mirror_meet ( mirror& of, world::world& in, uint32_t net );

	void mirror_release ( mirror& of, world::world& in, world::entity which );

	void mirror_forget ( mirror& of, world::world& in, uint32_t net );

	void mirror_prune ( mirror& of, world::world& in );

}