#pragma once

#include "tests/prediction_tests/prediction_tests.h"
#include "net/prediction/ahead/ahead.h"

#define AHEAD_TESTS_SPEED 3.0f
#define AHEAD_TESTS_KEPT 1024

namespace tests {

	struct ahead_bench {

		prediction_bench match;
		world::entity player;
		world::entity crate;
		world::entity seen;
		stock::list < double > places;
		bool flat = false;
		bool soft = false;

		bool open ( check& report, bool flat, float reach );

		void step ( float move );

	};

	struct ahead_walk {

		double apart = 0.0;
		double last = 0.0;
		double jump = 0.0;
		double overlap = 0.0;
		double moved = 0.0;
		int64_t corrections = 0;

	};

	struct ahead_ride {

		prediction_bench match;
		world::entity car;
		world::entity wheels [ 4 ];
		world::entity seen;
		world::entity seen_wheels [ 4 ];
		stock::list < stock::vector3d > places;

		bool open ( check& report );

		void step ( float pedal, float steer );

		double apart ( ) const;

	};

	void ahead_drive ( world::system_context& context );

	void ahead_pedals ( world::system_context& context );

	double ahead_place ( const world::world& in, world::entity one );

	world::entity ahead_thing ( world::world& in, bool flat, bool still, double x, double y, float wide, float high );

	world::entity ahead_cushion ( world::world& in, double x, double y );

	ahead_walk ahead_push ( check& report, bool flat, float reach, bool soft = false );

	void ahead_a_pushed_cushion_moves_with_its_player ( check& report );

	void ahead_a_pushed_crate_moves_with_its_player ( check& report );

	void ahead_a_crate_left_behind_goes_back_to_the_server ( check& report );

	void ahead_shots_meet_it_where_the_player_saw_it ( check& report );

	void ahead_a_pushed_stack_falls_alike_for_all ( check& report );

	void ahead_a_driven_car_answers_at_once ( check& report );

	void ahead_a_struck_car_is_put_right_with_its_wheels ( check& report );

	void ahead_the_wheels_of_another_car_roll ( check& report );

	void ahead_is_added_and_outlined ( check& report );

	void ahead_tests ( suite& into );

}