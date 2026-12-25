#pragma once

#include "tests/suite/suite.h"
#include "net/sessions/server_side/server_side.h"
#include "net/sessions/client_side/client_side.h"

#define PREDICTION_RATE 64
#define PREDICTION_SPEED 5.0f
#define PREDICTION_ACCELERATION 10.0f

namespace tests {

	struct prediction_bench {

		net::wire_hub hub;
		world::world server;
		world::world client;
		world::schedule server_plan;
		world::schedule client_plan;
		net::server_side authority;
		net::client_side player;
		int64_t now = 1000000000ll;
		int64_t step = 0;
		int32_t runner = TYPES_NONE;
		int32_t target = TYPES_NONE;
		int32_t tally = TYPES_NONE;
		world::entity avatar;
		uint64_t seed = 0;
		int32_t rate = PREDICTION_RATE;
		int32_t each = 1;
		int32_t watchers = 0;
		double watch_delay = 0.0;
		stock::list < stock::list < double > > positions;

	};

	void prediction_types ( world::world& in );

	void prediction_move ( world::system_context& context );

	void prediction_targets ( world::system_context& context );

	void prediction_fire ( world::system_context& context );

	void prediction_hides ( world::system_context& context );

	bool prediction_open ( prediction_bench& bench, const net::sim_settings* rough, double delay );

	void prediction_step ( prediction_bench& bench, const lathe::input& given );

	world::entity prediction_target ( prediction_bench& bench, double x, double z, float speed, float span );

	bool prediction_place ( const world::world& in, world::entity which, double* out );

	void prediction_tally ( const prediction_bench& bench, int32_t& shots, int32_t& hits, int32_t& plain );

	lathe::input prediction_shot ( prediction_bench& bench, const net::pose_sample& seen );

	int32_t prediction_five_shots ( prediction_bench& bench, world::entity at );

	int32_t prediction_stalls ( prediction_bench& bench, double seconds );

	lathe::input prediction_changes ( uint32_t start, uint32_t ends, uint32_t action, bool down );

	void late_presses_go_into_the_next_tick ( check& report );

	void prediction_kick ( world::system_context& context );

	void a_late_shot_is_judged_when_it_was_fired ( check& report );

	void prediction_holds ( world::system_context& context );

	void inputs_carry_repeats_and_views ( check& report );

	void predicted_player_tracks_the_server ( check& report );

	void a_player_the_server_holds_in_place_stays_there ( check& report );

	void interpolation_draws_others_at_a_delay ( check& report );

	void a_lost_snapshot_does_not_stop_others ( check& report );

	void lag_compensation_lands_the_hit_the_client_saw ( check& report );

	void lag_compensation_refuses_views_older_than_the_history ( check& report );

	void arrivals_cover_all_but_one_gap_in_two_hundred ( check& report );

	void an_uneven_connection_is_drawn_later_and_stalls_less ( check& report );

	void a_chosen_delay_is_kept_and_shots_answer_it ( check& report );

	void corrections_fade_without_a_jump ( check& report );

	void server_holds_a_view_from_the_future_to_its_present ( check& report );

	void a_client_draws_from_the_seed_the_server_started_with ( check& report );

	void every_tick_rate_holds_over_an_uneven_connection ( check& report );

	void client_refuses_a_server_with_other_game_code ( check& report );

	void prediction_tests ( suite& into );

}