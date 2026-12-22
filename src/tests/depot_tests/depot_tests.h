#pragma once

#include "tests/suite/suite.h"
#include "content/depot/courier/courier.h"
#include "content/depot/keeper/keeper.h"
#include "os/threading/threads/threads.h"
#include "stock/threading/atomic/atomic.h"

#define DEPOT_TESTS_STEP 5000000ll
#define DEPOT_TESTS_PATIENCE 10000000000ll
#define DEPOT_TESTS_ROUNDS 200
#define DEPOT_TESTS_BIG 3000000

namespace tests {

	struct depot_bench {

		stock::text root;
		content::keeper keeper;
		os::thread thread;
		stock::atomic < int32_t > stop;

		~depot_bench ( );

	};

	void depot_work ( void* given );

	bool depot_start ( depot_bench& bench, const char* word, check& report );

	void depot_stop ( depot_bench& bench );

	stock::text depot_place ( const depot_bench& bench );

	void depot_fill ( stock::list < uint8_t >& out, int32_t size, int32_t salt );

	void depot_gives_back_what_it_was_given ( check& report );

	void depot_asks_for_its_word ( check& report );

	void depot_keeps_to_its_room ( check& report );

	void depot_survives_strangers ( check& report );

	void depot_away_costs_little ( check& report );

	void depot_shares_imports_between_two_games ( check& report );

	void depot_tests ( suite& into );

}