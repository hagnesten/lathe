#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/snapshots/snapshots.h"
#include "jobs/pool/pool.h"
#include "net/transport/endpoint/endpoint.h"
#include "net/sessions/seating/seating.h"
#include "net/sessions/rights/rights.h"
#include "net/sessions/speaking/speaking.h"
#include "net/sessions/heirs/heirs.h"
#include "net/sessions/levels/levels.h"
#include "net/replication/mirror/mirror.h"
#include "net/replication/remote/remote.h"
#include "net/prediction/ahead/ahead.h"
#include "net/prediction/inputs/inputs.h"
#include "net/prediction/arrivals/arrivals.h"
#include "net/prediction/carrying/carrying.h"
#include "net/prediction/interpolator/interpolator.h"
#include "net/prediction/mending/mending.h"
#include "net/prediction/rewinding/rewinding.h"
#include "net/prediction/tracing/tracing.h"
#include "net/peers/following/following.h"
#include "input/moments/moments.h"

#define CLIENT_SIDE_PREDICTED 128
#define CLIENT_SIDE_PREDICTED_MOST 1024
#define CLIENT_SIDE_RESYNC 16
#define CLIENT_SIDE_RESYNC_SECONDS 0.1
#define CLIENT_SIDE_LEAD_SECONDS 0.015
#define CLIENT_SIDE_LEAD_MOST 0.05
#define CLIENT_SIDE_CATCH 0.1
#define CLIENT_SIDE_EASE 0.05
#define CLIENT_SIDE_STEER 0.05
#define CLIENT_SIDE_STEER_SECOND 3.2
#define CLIENT_SIDE_STEER_MOST 0.25

namespace net {

	struct client_settings {

		link_settings link;
		sim_settings conditions;
		bool simulate = false;
		double delay = 2.0;
		double delay_most = 0.0;
		double delay_chosen = 0.0;
		int32_t repeat = 4;
		int32_t lead = 2;
		float snap = 1.0f;
		double settle = 0.05;
		double close = 0.002;
		stock::text password;
		join_message join;
		bool may_host = false;
		speaking_rules voice;

	};

	struct input_source {

		void* given = nullptr;
		void ( *sample ) ( void* given, int64_t start, int64_t length, lathe::input& out ) = nullptr;

	};

	struct steady_input {

		lathe::input given;

	};

	struct predicted_part {

		uint32_t net = 0;
		world::entity local;
		entity_state state;
		play::character_work acting;
		bool acts = false;
		ahead_motion motion;

	};

	struct told_part {

		predicted_part now;
		const predicted_part* guess = nullptr;
		bool answered = false;
		bool alike = true;
		bool wrong = false;

	};

	struct predicted {

		int64_t tick = -1;
		stock::list < predicted_part > parts;

	};

	struct client_side {

		world::world* in = nullptr;
		world::schedule* plan = nullptr;
		jobs::pool* jobs = nullptr;
		endpoint link;
		mirror replicas;
		interpolator poses;
		remote_box events;
		input_ring commands;
		stock::list < predicted > history;
		ahead_group ahead;
		mend_book mends;
		client_settings settings;
		bool open = false;
		bool welcomed = false;
		bool refused = false;
		int32_t coming = 0;
		link_end ended = link_end::NONE;
		int32_t slot = -1;
		int32_t room = 1;
		bool watching = false;
		uint8_t ticket [ SEATING_TICKET_BYTES ] = { };
		rights_held rights;
		stock::list < spoken > spoken_by;
		heir_keeping heir;
		next_host next;
		level_pack level;
		double step = 0.0;
		double speed = 1.0;
		bool still = false;
		int32_t snapshot_every = 1;
		input::moment_rules moments;
		int64_t tick = 0;
		int64_t jumped = 0;
		int64_t next_at = 0;
		int64_t sampled_to = 0;
		arrivals arriving;
		double behind = 0.0;
		double view_time = 0.0;
		double seen_time = 0.0;
		double drawn_time = 0.0;
		int64_t snapshot_tick = 0;
		int32_t snapshot_age = 0;
		int64_t slack = 0;
		bool slack_known = false;
		uint32_t owned_net = 0;
		world::entity owned;
		double offset [ 3 ] = { };
		stock::list < rewind_saved > drawn;
		shot_log shots;
		guess_trace traced;
		peer_follow peers;
		int64_t corrections = 0;
		int64_t snaps = 0;
		int64_t resyncs = 0;
		double correction_most = 0.0;
		double correction_last = 0.0;
		bool* rerunning = nullptr;
		stock::pack_writer scratch;
		stock::text problem;

		client_side ( ) = default;

		client_side ( const client_side& ) = delete;

		client_side& operator = ( const client_side& ) = delete;

	};

	struct client_posing {

		client_side* of = nullptr;
		double time = 0.0;
		play::posed_sight sight;

	};

	bool client_side_open ( client_side& of, world::world& in, world::schedule& plan, const client_settings& settings, const os::net_address& server, wire_hub* hub, int64_t now, stock::text& why );

	int32_t client_side_update ( client_side& of, int64_t now, const input_source& from );

	double client_side_interval ( const client_side& of );

	int64_t client_side_ticks ( const client_side& of, double seconds, int64_t least );

	int64_t client_side_lead ( const client_side& of );

	int32_t client_side_update ( client_side& of, int64_t now, const lathe::input* local );

	void client_side_steady ( void* given, int64_t start, int64_t length, lathe::input& out );

	void client_side_inputs ( client_side& of, int64_t newest, int32_t count, channel on );

	void client_side_listen ( client_side& of, int64_t now );

	void client_side_message ( client_side& of, const stock::list < uint8_t >& bytes, int64_t now );

	void client_side_speak ( client_side& of, uint32_t number, const stock::list < uint8_t >& bytes );

	void client_side_heir ( client_side& of, stock::pack_reader& in );

	void client_side_snapshot ( client_side& of );

	void client_side_keep ( client_side& of, world::entity owned, int64_t tick );

	bool client_side_steer ( client_side& of, int64_t tick, int64_t heard );

	bool client_side_ready ( const client_side& of );

	bool client_side_tick ( client_side& of, const lathe::input& local );

	double client_side_wanted ( const client_side& of );

	void client_side_scene ( client_side& of, stock::pack_reader& in, int64_t now );

	void client_side_beside ( client_side& of, stock::pack_reader& in, int64_t now );

	void client_side_arrived ( client_side& of );

	void client_side_lost ( client_side& of, int64_t now );

	void client_side_give ( client_side& of, world::entity who, const lathe::input& given );

	bool client_side_mine ( const client_side& of, const mirrored& one );

	void client_side_own ( client_side& of, stock::list < predicted_part >& out );

	void client_side_put ( client_side& of, const stock::list < predicted_part >& from, bool told );

	void client_side_told ( client_side& of, int64_t tick, stock::list < told_part >& out );

	world::entity client_side_carrier ( client_side& of );

	void client_side_reconcile ( client_side& of, int64_t tick, bool turned );

	world::entity client_side_owned ( client_side& of );

	double client_side_settled ( const client_side& of, double ticks );

	void client_side_lent ( client_side& of );

	void client_side_seen ( const client_side& of, double time, stock::list < world::moved_transform >& out );

	void client_side_others ( client_side& of, double time );

	void client_side_figures ( client_side& of );

	bool client_side_figure ( const client_side& of, const mirrored& one, double time, figure_run& run, play::character_work& out );

	void client_side_pose_put ( void* given, world::world& in, world::entity one );

	void client_side_noted ( client_side& of, float moment, const float* from, const float* direction, float distance, uint32_t layers, bool hit, const lathe::hit& found, const stock::list < world::moved_transform >& others );

	bool client_side_parts_given ( void* given, world::world& in, const lathe::part_ray& ray, lathe::part_hit& out );

	int32_t client_side_probe ( void* given, world::world& in, const lathe::probe& what, lathe::hit* hits, lathe::passage* passages, int32_t most );

	bool client_side_seat_ask ( void* given, const lathe::seat_request& one );

	void client_side_ask ( client_side& of, const shot& ruled );

	void client_side_view_begin ( client_side& of, double part );

	void client_side_view_end ( client_side& of );

	void client_side_close ( client_side& of, int64_t now );

	bool client_side_place ( const world::world& in, world::entity which, double* out );

}