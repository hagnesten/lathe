#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "jobs/pool/pool.h"
#include "net/transport/endpoint/endpoint.h"
#include "net/replication/publisher/publisher.h"
#include "net/replication/remote/remote.h"
#include "net/prediction/inputs/inputs.h"
#include "net/prediction/rewinding/rewinding.h"
#include "input/moments/moments.h"
#include "sdk/lathe/lathe.h"

#define SERVER_SIDE_HISTORY 250000000ll
#define SERVER_SIDE_BUDGET_LEAST 200

namespace net {

	struct server_settings {

		link_settings link;
		sim_settings conditions;
		bool simulate = false;
		int32_t snapshot_every = 1;
		float relevance = 0.0f;
		int64_t history = SERVER_SIDE_HISTORY;
		input::moment_rules moments;

	};

	struct seat {

		bool active = false;
		input_ring inputs;
		input_command last;
		int64_t applied = -1;
		int64_t newest = -1;
		int64_t missing = 0;
		int64_t early_views = 0;
		int64_t view_tick = 0;
		double view_fraction = 0.0;
		bool viewing = false;

	};

	struct server_side {

		world::world* in = nullptr;
		world::schedule* plan = nullptr;
		jobs::pool* jobs = nullptr;
		endpoint link;
		publisher replicas;
		remote_box events;
		rewind_history history;
		shot_log shots;
		stock::list < seat > seats;
		server_settings settings;
		int64_t tick = 0;
		double step = 0.0;
		bool open = false;
		stock::pack_writer scratch;
		stock::text problem;
		int64_t snapshots = 0;
		int64_t snapshot_bytes = 0;
		int32_t last_snapshot = 0;

		server_side ( ) = default;

		server_side ( const server_side& ) = delete;

		server_side& operator = ( const server_side& ) = delete;

	};

	bool server_side_open ( server_side& of, world::world& in, world::schedule& plan, const server_settings& settings, const os::net_address* at, wire_hub* hub, stock::text& why );

	bool server_side_tick ( server_side& of, int64_t now );

	void server_side_listen ( server_side& of, int64_t now );

	void server_side_message ( server_side& of, int32_t slot, const stock::list < uint8_t >& bytes );

	void server_side_inputs ( server_side& of );

	void server_side_view ( const server_side& of, seat& one );

	void server_side_replicate ( server_side& of, int64_t now );

	bool server_side_tells ( const server_side& of, const remote_out& one, int32_t slot );

	void server_side_welcome ( server_side& of, int32_t slot );

	void server_side_close ( server_side& of, int64_t now );

	bool server_side_ray ( server_side& of, world::entity seer, const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore, float moment, lathe::hit& out );

	bool server_side_ray_given ( void* given, world::world& in, world::entity seer, const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore, float moment, lathe::hit& out );

	int32_t server_side_clients ( const server_side& of );

}