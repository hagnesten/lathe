#pragma once

#include "tests/suite/suite.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/strings/text/text.h"
#include "os/threading/threads/threads.h"
#include "os/threading/locks/locks.h"
#include "os/threading/events/events.h"
#include "os/threading/thread_storage/thread_storage.h"

#define THREADS_PROOF_MOST 16
#define THREADS_PROOF_QUEUE 64
#define THREADS_PROOF_LIMIT 10000000000ll

namespace tests {

	struct threads_shared {

		os::lock guard;
		os::shared_lock shared;
		os::signal changed;
		os::semaphore permits;
		os::once_event gate;
		os::auto_event step;
		stock::spin brief;
		stock::atomic < uint32_t > word;
		stock::atomic < int32_t > inside;
		stock::atomic < int32_t > most;
		stock::atomic < int32_t > done;
		stock::atomic < int32_t > wrong;
		int64_t plain = 0;
		int64_t twin = 0;
		int64_t queued [ THREADS_PROOF_QUEUE ] = { };
		int32_t queue_used = 0;
		int32_t mode = 0;
		bool closed = false;

	};

	struct threads_slot {

		threads_shared* shared = nullptr;
		int32_t number = 0;
		uint32_t id = 0;
		int32_t ran = 0;
		int64_t sum = 0;
		int64_t stack = 0;
		int64_t stack_left = 0;
		int32_t core = -1;
		os::thread_priority priority = os::thread_priority::NORMAL;
		os::thread_priority lowered = os::thread_priority::NORMAL;
		stock::text name;
		os::thread_block* block = nullptr;
		bool fresh = false;
		bool kept = false;
		stock::atomic < int32_t > ended;

	};

	struct threads_crew {

		os::thread threads [ THREADS_PROOF_MOST ];
		threads_slot slots [ THREADS_PROOF_MOST ];
		threads_shared shared;
		int32_t count = 0;

		bool start ( int32_t amount, os::thread_entry entry, const os::thread_settings& how = os::thread_settings ( ) );

		bool join ( check& report );

	};

	extern stock::atomic < threads_crew* > threads_hooked;

	bool threads_until ( const stock::atomic < int32_t >& value, int32_t wanted );

	void threads_count_an_end ( os::thread_block& block );

	void threads_start_run_and_join ( check& report );

	void threads_carry_their_name_stack_priority_and_core ( check& report );

	void threads_for_a_driver_use_the_c_library ( check& report );

	void threads_take_blocks ( void* given );

	void thread_blocks_are_separate_and_start_from_the_template ( check& report );

	void thread_end_hooks_run_once_for_each_thread ( check& report );

	void locks_keep_a_count_exact_under_contention ( check& report );

	void shared_locks_let_readers_in_together_and_writers_alone ( check& report );

	void signals_time_out_and_pass_a_queue_between_threads ( check& report );

	void semaphores_count_permits_and_release_sleepers ( check& report );

	void once_events_release_every_waiter_and_stay_set ( check& report );

	void auto_events_release_one_waiter_for_each_set ( check& report );

	void address_waits_sleep_until_the_value_changes ( check& report );

	void spins_keep_a_count_exact_and_give_the_core_away ( check& report );

	void threads_tests ( suite& into );

}