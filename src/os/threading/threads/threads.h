#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define THREADS_NAME_ROOM 64
#define THREADS_FOREVER -1

namespace os {

	typedef void ( *thread_entry ) ( void* given );

	enum class thread_priority : int32_t {

		LOWEST,
		LOW,
		NORMAL,
		HIGH,
		HIGHEST

	};

	struct thread_settings {

		const char* name = "lathe";
		int64_t stack_size = 0;
		thread_priority priority = thread_priority::NORMAL;
		int32_t core = -1;
		bool driver = false;

	};

	struct thread_launch {

		thread_entry entry = nullptr;
		void* given = nullptr;
		thread_priority priority = thread_priority::NORMAL;
		int32_t core = -1;
		char name [ THREADS_NAME_ROOM ] = { };

	};

	struct thread {

		void* handle = nullptr;
		uint32_t id = 0;

		bool start ( thread_entry entry, void* given, const thread_settings& how = thread_settings ( ) );

		bool join ( int64_t nanoseconds = THREADS_FOREVER );

		void forget ( );

		bool started ( ) const;

	};

	uint32_t thread_begin ( void* given );

	uint32_t thread_id ( );

	void thread_yield ( );

	bool thread_priority_set ( thread_priority priority );

	thread_priority thread_priority_now ( );

	bool thread_pin ( int32_t core );

	int32_t thread_core ( );

	void thread_name_set ( const char* name );

	stock::text thread_name ( );

	int64_t thread_stack_size ( );

	int64_t thread_stack_left ( );

	uint32_t thread_wait_span ( int64_t nanoseconds );

}