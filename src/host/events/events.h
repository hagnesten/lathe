#pragma once

#include "base/types/types.h"
#include "base/atomic/atomic.h"

#define EVENTS_FOREVER -1

namespace host {

	struct semaphore {

		base::atomic < uint32_t > count;
		base::atomic < int32_t > sleepers;

		void give ( int32_t amount = 1 );

		bool try_take ( );

		bool take ( int64_t nanoseconds = EVENTS_FOREVER );

	};

	struct once_event {

		base::atomic < uint32_t > raised;
		base::atomic < int32_t > sleepers;

		void set ( );

		void reset ( );

		bool is_set ( ) const;

		bool wait ( int64_t nanoseconds = EVENTS_FOREVER );

	};

	struct auto_event {

		base::atomic < uint32_t > raised;
		base::atomic < int32_t > sleepers;

		void set ( );

		bool wait ( int64_t nanoseconds = EVENTS_FOREVER );

	};

	int64_t wait_deadline ( int64_t nanoseconds );

	bool wait_left ( int64_t deadline, int64_t& left );

}