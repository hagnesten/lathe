#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"

#define QUEUE_ROOM 4096

namespace jobs {

	struct counter;

	typedef void ( *job_entry ) ( void* given );

	struct job {

		job_entry entry = nullptr;
		void* given = nullptr;
		counter* done = nullptr;

	};

	struct queue_slot {

		stock::atomic < job_entry > entry;
		stock::atomic < void* > given;
		stock::atomic < counter* > done;

	};

	struct queue {

		stock::atomic < int64_t > top;
		int64_t apart [ 7 ] = { };
		stock::atomic < int64_t > bottom;
		queue_slot* slots = nullptr;
		int64_t mask = 0;

		bool make ( int32_t room );

		void drop ( );

		bool push ( const job& work );

		bool pop ( job& work );

		bool steal ( job& work );

		int64_t waiting ( ) const;

	};

}