#pragma once

#include "proof/suite/suite.h"
#include "base/atomic/atomic.h"
#include "base/text/text.h"
#include "host/threads/threads.h"
#include "host/locks/locks.h"
#include "host/events/events.h"
#include "host/thread_storage/thread_storage.h"

#define THREADS_PROOF_MOST 16
#define THREADS_PROOF_QUEUE 64
#define THREADS_PROOF_LIMIT 10000000000ll

namespace proof {

	struct threads_shared {

		host::lock guard;
		host::shared_lock shared;
		host::signal changed;
		host::semaphore permits;
		host::once_event gate;
		host::auto_event step;
		base::atomic < uint32_t > word;
		base::atomic < int32_t > inside;
		base::atomic < int32_t > most;
		base::atomic < int32_t > done;
		base::atomic < int32_t > wrong;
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
		host::thread_priority priority = host::thread_priority::NORMAL;
		host::thread_priority lowered = host::thread_priority::NORMAL;
		base::text name;
		host::thread_block* block = nullptr;
		bool fresh = false;
		bool kept = false;
		base::atomic < int32_t > ended;

	};

	struct threads_crew {

		host::thread threads [ THREADS_PROOF_MOST ];
		threads_slot slots [ THREADS_PROOF_MOST ];
		threads_shared shared;
		int32_t count = 0;

		bool start ( int32_t amount, host::thread_entry entry, const host::thread_settings& how = host::thread_settings ( ) );

		bool join ( check& report );

	};

	extern base::atomic < threads_crew* > threads_hooked;

	bool threads_until ( const base::atomic < int32_t >& value, int32_t wanted );

	void threads_count_an_end ( host::thread_block& block );

	void threads_start_run_and_join ( check& report );

	void threads_carry_their_name_stack_priority_and_core ( check& report );

	void thread_blocks_are_separate_and_start_from_the_template ( check& report );

	void thread_end_hooks_run_once_for_each_thread ( check& report );

	void locks_keep_a_count_exact_under_contention ( check& report );

	void shared_locks_let_readers_in_together_and_writers_alone ( check& report );

	void signals_time_out_and_pass_a_queue_between_threads ( check& report );

	void semaphores_count_permits_and_release_sleepers ( check& report );

	void once_events_release_every_waiter_and_stay_set ( check& report );

	void auto_events_release_one_waiter_for_each_set ( check& report );

	void address_waits_sleep_until_the_value_changes ( check& report );

	void threads_tests ( suite& into );

}