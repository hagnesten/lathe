#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "os/threading/threads/threads.h"
#include "jobs/queue/queue.h"

#define POOL_MOST 64
#define POOL_FOREVER -1
#define POOL_SPINS 64

namespace jobs {

	struct pool;

	struct counter {

		stock::atomic < int64_t > left;

		bool done ( ) const {

			return left.load ( ) == 0;

		}

	};

	struct worker {

		queue work;
		pool* owner = nullptr;
		int32_t index = 0;
		uint64_t random = 0;
		os::thread thread;
		void* before = nullptr;

	};

	struct pool {

		worker* workers = nullptr;
		int32_t count = 0;
		stock::spin outside_lock;
		stock::list < job > outside;
		int32_t outside_head = 0;
		stock::atomic < int32_t > outside_count;
		stock::atomic < uint32_t > epoch;
		stock::atomic < int32_t > sleepers;
		stock::atomic < int32_t > waiters;
		stock::atomic < int64_t > pending;
		stock::atomic < int32_t > stopping;
		stock::atomic < int32_t > started;

		bool start ( int32_t total = 0 );

		void stop ( );

		bool running ( ) const;

		int32_t size ( ) const;

		void add ( job_entry entry, void* given, counter* done = nullptr );

		void add ( const job& work );

		bool wait ( counter& until, int64_t nanoseconds = POOL_FOREVER );

		bool wait_for ( const stock::atomic < int64_t >& left, int64_t nanoseconds );

		bool help ( );

		worker* here ( ) const;

		void run ( const job& work );

		bool take ( worker* mine, job& work );

		bool outside_take ( job& work );

		void outside_add ( const job& work );

		bool any_work ( ) const;

		void nudge ( );

		void finished ( );

		void sleep ( const stock::atomic < int64_t >* left, int64_t nanoseconds );

	};

	void worker_main ( void* given );

	pool* pool_here ( );

	int32_t pool_default_size ( );

	uint64_t pool_random ( uint64_t& state );

}