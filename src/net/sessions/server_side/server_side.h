#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "jobs/pool/pool.h"
#include "net/transport/endpoint/endpoint.h"
#include "net/sessions/seating/seating.h"
#include "net/sessions/habits/habits.h"
#include "net/sessions/rights/rights.h"
#include "net/sessions/speaking/speaking.h"
#include "net/sessions/causes/causes.h"
#include "net/sessions/delaying/delaying.h"
#include "net/sessions/heirs/heirs.h"
#include "net/sessions/levels/levels.h"
#include "net/replication/lending/lending.h"
#include "net/replication/publisher/publisher.h"
#include "net/replication/remote/remote.h"
#include "net/replication/volumes/volumes.h"
#include "net/replication/folds/folds.h"
#include "net/prediction/carrying/carrying.h"
#include "net/prediction/inputs/inputs.h"
#include "net/prediction/rewinding/rewinding.h"
#include "net/peers/ordering/ordering.h"
#include "input/moments/moments.h"
#include "sdk/lathe/lathe.h"

#define SERVER_SIDE_HISTORY 300000000ll
#define SERVER_SIDE_BUDGET_LEAST 200
#define SERVER_SIDE_TOGETHER "a game every computer runs takes at most 16 players, no watch delay and no hand over"

namespace net {

	struct server_settings {

		link_settings link;
		sim_settings conditions;
		bool simulate = false;
		int32_t players = 64;
		int32_t watchers = 0;
		double watch_delay = 0.0;
		int64_t held = 0;
		stock::text password;
		stock::text host_password;
		stock::text root;
		level_pack level;
		int32_t level_rate = 0;
		int32_t snapshot_every = 1;
		bool hand_over = false;
		bool together = false;
		int32_t input_delay = 0;
		int32_t guesses = 0;
		float relevance = 0.0f;
		int64_t history = SERVER_SIDE_HISTORY;
		input::moment_rules moments;
		speaking_rules voice;
		double speed = 1.0;

	};

	enum class seat_state : uint8_t {

		FREE,
		TAKEN,
		AWAY

	};

	struct seat {

		seat_state state = seat_state::FREE;
		int32_t link = ENDPOINT_NONE;
		int64_t until = 0;
		bool ticketed = false;
		uint8_t ticket [ SEATING_TICKET_BYTES ] = { };
		input_ring inputs;
		input_command last;
		carried_presses carried;
		int64_t applied = -1;
		int64_t newest = -1;
		int64_t missing = 0;
		int64_t early_views = 0;
		int64_t view_tick = 0;
		double view_fraction = 0.0;
		bool viewing = false;
		input::press_watch watch;
		habits hands;
		int64_t odd = 0;
		rights_held rights;
		seat_voice voice;
		bool rights_told = false;
		bool removed = false;
		bool welcomed = false;
		bool next_told = false;
		uint32_t scene = 0;
		uint32_t beside = 0;

	};

	struct server_side {

		world::world* in = nullptr;
		world::schedule* plan = nullptr;
		jobs::pool* jobs = nullptr;
		endpoint link;
		publisher replicas;
		volume_book volumes;
		fold_book folds;
		delayed_game delayed;
		remote_box events;
		rewind_history history;
		stock::list < lent_entity > lent;
		shot_log shots;
		stock::list < seat > seats;
		stock::list < odd_timing > odd;
		cause_log causes;
		uint8_t host_ticket [ SEATING_TICKET_BYTES ] = { };
		bool host_expected = false;
		int64_t level_sent = 0;
		int32_t host_slot = HEIRS_NOBODY;
		heir_sending heir;
		peer_order order;
		stock::list < door > doors;
		server_settings settings;
		int64_t tick = 0;
		double step = 0.0;
		int64_t clock = 0;
		int64_t length = 0;
		lathe::random_settings random;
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

	double server_side_interval ( const server_side& of );

	bool server_side_tick ( server_side& of, int64_t now );

	void server_side_listen ( server_side& of, int64_t now );

	void server_side_doors ( server_side& of, int64_t now );

	void server_side_ask ( server_side& of, int32_t at, const stock::list < uint8_t >& bytes, int64_t now );

	void server_side_offer ( server_side& of, int32_t at, bool fetching, int64_t now );

	void server_side_piece ( server_side& of, int32_t at, const stock::list < uint8_t >& bytes, int64_t now );

	int32_t server_side_seat ( const server_side& of, bool watching );

	void server_side_sit ( server_side& of, int32_t slot, int32_t at, bool host, int64_t now );

	bool server_side_host ( server_side& of, join_message& out );

	void server_side_resume ( server_side& of, const heir_copy& from, int32_t host, bool left, int64_t now );

	void server_side_heir ( server_side& of, int64_t now );

	void server_side_heir_door ( server_side& of, stock::pack_reader& in );

	void server_side_next ( server_side& of );

	bool server_side_seat_ask ( void* given, const lathe::seat_request& one );

	void server_side_remove ( server_side& of, int32_t slot, int64_t now );

	void server_side_empty ( server_side& of, int32_t slot );

	void server_side_tell ( server_side& of, int32_t slot, seat_news what );

	bool server_side_watching ( const server_side& of, int32_t slot );

	void server_side_message ( server_side& of, int32_t slot, const stock::list < uint8_t >& bytes, int64_t now );

	void server_side_lose ( server_side& of, int32_t slot, int64_t now );

	void server_side_repeat ( server_side& of, const cause& one, int64_t now );

	void server_side_given ( server_side& of, int32_t slot, const input_command& command );

	void server_side_request ( server_side& of, int32_t slot, const stock::list < uint8_t >& bytes );

	void server_side_overdue ( server_side& of, int32_t slot, const input_command& command );

	void server_side_lent ( server_side& of, int32_t slot, const stock::list < uint8_t >& bytes );

	void server_side_lend ( server_side& of );

	void server_side_spoken ( server_side& of, int32_t slot, stock::pack_reader& in, int64_t now );

	bool server_side_hears ( const server_side& of, int32_t listener, int32_t speaker, uint8_t& away );

	void server_side_inputs ( server_side& of );

	void server_side_presses ( server_side& of, int32_t slot, bool heard );

	void server_side_view ( const server_side& of, seat& one );

	void server_side_replicate ( server_side& of, int64_t now );

	void server_side_scene ( server_side& of, int32_t slot, const world::world& shown );

	void server_side_beside ( server_side& of, int32_t slot, const world::world& shown );

	void server_side_snapshot ( server_side& of, int32_t slot );

	void server_side_volumes ( server_side& of, bool late );

	void server_side_delayed ( server_side& of );

	bool server_side_late ( const server_side& of, int32_t slot );

	publisher& server_side_replicas ( server_side& of, int32_t slot );

	bool server_side_tells ( const server_side& of, const remote_out& one, int32_t slot );

	void server_side_welcome ( server_side& of, int32_t slot );

	void server_side_close ( server_side& of, int64_t now );

	bool server_side_seen ( server_side& of, world::entity seer, float moment, int32_t& owner, double& when, bool& limited );

	bool server_side_ray ( server_side& of, world::entity seer, const float* from, const float* direction, float distance, uint32_t layers, world::entity ignore, float moment, lathe::hit& out );

	bool server_side_parts ( server_side& of, const lathe::part_ray& ray, lathe::part_hit& out );

	void server_side_fired ( server_side& of, shot& fired, bool limited );

	bool server_side_parts_given ( void* given, world::world& in, const lathe::part_ray& ray, lathe::part_hit& out );

	int32_t server_side_probe ( void* given, world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most );

	int32_t server_side_clients ( const server_side& of );

}