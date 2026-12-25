#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "tests/suite/suite.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "net/replication/folds/folds.h"
#include "sdk/lathe/lathe.h"

#define MENDING_TESTS_KEPT 256

namespace tests {

	struct mending_seen {

		int64_t tick = -1;
		stock::list < stock::vector3 > points;
		stock::list < int32_t > serials;

	};

	struct mending_apart {

		double middle = 0.0;
		double most = 0.0;
		int32_t ticks = 0;
		int32_t uneven = 0;
		int32_t missing = 0;

	};

	struct mending_player {

		world::world in;
		world::schedule plan;
		net::client_side player;

		bool open ( prediction_bench& match, uint64_t seed, bool watching );

	};

	struct mending_bench {

		prediction_bench match;
		mending_player late;
		bool joined = false;
		world::entity watched;
		stock::list < mending_seen > seen;

		mending_bench ( ) = default;

		~mending_bench ( );

		bool open ( check& report );

		void share ( world::entity one, bool mends );

		void step ( int32_t ticks );

		mending_apart compare ( int32_t ticks );

	};

	void mending_say ( const char* what );

	void mending_scenery ( world::world& game );

	bool mending_lift ( const world::world& in, world::entity one, mending_seen& out );

	mending_apart mending_measure ( const mending_seen& a, const mending_seen& b );

	void mending_cloth_flies_alike_for_all ( check& report );

	void mending_only_the_server_tears ( check& report );

	void mending_is_silent_at_rest ( check& report );

	void mending_pours_alike_for_all ( check& report );

	void mending_reaches_who_comes_late ( check& report );

	void mending_costs_no_more_than_allowed ( check& report );

	void mending_refuses_broken_messages ( check& report );

	void mending_is_drawn_without_jumps ( check& report );

	void mending_is_added_by_an_action ( check& report );

	void mending_tests ( suite& into );

}