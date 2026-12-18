#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"

#define EVENTS_FOREVER -1

namespace os {

	struct semaphore {

		stock::atomic < uint32_t > count;
		stock::atomic < int32_t > sleepers;

		void give ( int32_t amount = 1 );

		bool try_take ( );

		bool take ( int64_t nanoseconds = EVENTS_FOREVER );

	};

	struct once_event {

		stock::atomic < uint32_t > raised;
		stock::atomic < int32_t > sleepers;

		void set ( );

		void reset ( );

		bool is_set ( ) const;

		bool wait ( int64_t nanoseconds = EVENTS_FOREVER );

	};

	struct auto_event {

		stock::atomic < uint32_t > raised;
		stock::atomic < int32_t > sleepers;

		void set ( );

		bool wait ( int64_t nanoseconds = EVENTS_FOREVER );

	};

	int64_t wait_deadline ( int64_t nanoseconds );

	bool wait_left ( int64_t deadline, int64_t& left );

}