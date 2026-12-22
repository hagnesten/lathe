#pragma once

#include "tests/suite/suite.h"
#include "stock/threading/atomic/atomic.h"

#define MEMORY_TESTS_THREADS 8
#define MEMORY_TESTS_BLOCKS 3000

namespace tests {

	struct memory_crew {

		void* blocks [ MEMORY_TESTS_BLOCKS ] = { };
		stock::atomic < int32_t >* ready = nullptr;
		stock::atomic < int32_t >* go = nullptr;
		uint64_t random = 0;
		int64_t steps = 0;
		int32_t broken = 0;

	};

	void memory_hold_run ( void* given );

	void memory_churn_run ( void* given );

	void memory_fill_run ( void* given );

	void blocks_freed_on_another_thread_come_back ( check& report );

	void counts_stay_exact_while_threads_hold_blocks ( check& report );

	void thread_caches_return_their_blocks_when_threads_end ( check& report );

	void thread_caches_stay_within_their_limit ( check& report );

	void threads_churning_blocks_never_share_one ( check& report );

	void remains_name_each_kind_left_behind ( check& report );

	void memory_tests ( suite& into );

}