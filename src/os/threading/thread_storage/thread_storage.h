#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"

#define THREAD_STORAGE_HOOK_MOST 8

namespace os {

	struct thread_block {

		uint32_t id = 0;
		int32_t index = -1;
		void* scratch = nullptr;
		void* memory = nullptr;
		void* worker = nullptr;
		void* fiber = nullptr;
		void* marks = nullptr;
		uint32_t marks_generation = 0;
		bool ending = false;

	};

	typedef void ( *thread_end_hook ) ( thread_block& block );

	typedef void ( *thread_storage_call ) ( void* module, uint32_t reason, void* reserved );

	struct thread_storage_state {

		stock::spin lock;
		thread_end_hook hooks [ THREAD_STORAGE_HOOK_MOST ] = { };
		int32_t hook_count = 0;

	};

	extern constinit thread_local thread_block thread_block_here;

	extern thread_storage_state thread_storage_now;

	extern const thread_storage_call thread_storage_callbacks [ 2 ];

	__attribute__ ( ( noinline ) ) thread_block& thread_block_now ( );

	bool thread_end_hook_add ( thread_end_hook hook );

	void thread_end_hook_remove ( thread_end_hook hook );

	void thread_storage_ended ( );

	void thread_storage_callback ( void* module, uint32_t reason, void* reserved );

}