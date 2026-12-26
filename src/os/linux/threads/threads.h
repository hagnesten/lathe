#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "os/linux/kernel/kernel.h"

#if defined ( __linux__ )

#define LINUX_FUTEX_WAIT 128
#define LINUX_FUTEX_WAKE 129
#define LINUX_FUTEX_WAKE_SHARED 1
#define LINUX_FUTEX_EVERYONE 0x7FFFFFFF
#define LINUX_LOCK_WRITER 0x80000000u

#define LINUX_CLONE_VM 0x100u
#define LINUX_CLONE_FS 0x200u
#define LINUX_CLONE_FILES 0x400u
#define LINUX_CLONE_SIGHAND 0x800u
#define LINUX_CLONE_VFORK 0x4000u
#define LINUX_CLONE_THREAD 0x10000u
#define LINUX_CLONE_SYSVSEM 0x40000u
#define LINUX_CLONE_SETTLS 0x80000u
#define LINUX_CLONE_PARENT_SETTID 0x100000u
#define LINUX_CLONE_CHILD_CLEARTID 0x200000u

#define LINUX_THREAD_STACK 8388608ll
#define LINUX_THREAD_BLOCK 64
#define LINUX_THREAD_HEAD 16
#define LINUX_THREAD_ATTRIBUTES 16
#define LINUX_THREAD_NAME_KERNEL 15
#define LINUX_NICE_STEP 5

namespace os {

	struct thread_launch;

	struct linux_tls_facts {

		const uint8_t* image = nullptr;
		uint64_t image_size = 0;
		uint64_t size = 0;
		uint64_t align = 1;

	};

	struct linux_thread {

		int32_t id = 0;
		uint8_t* region = nullptr;
		int64_t region_size = 0;
		uint8_t* stack_bottom = nullptr;
		int64_t stack_size = 0;
		thread_launch* launch = nullptr;
		linux_thread* next_forgotten = nullptr;
		uint64_t lent = 0;
		int32_t number = 0;

	};

	struct linux_thread_facts {

		uint8_t* stack_bottom = nullptr;
		int64_t stack_size = 0;
		bool named = false;
		char name [ 64 ] = { };

	};

	struct linux_lender {

		int32_t ( *create ) ( uint64_t* thread, const uint64_t* attributes, void* ( *entry ) ( void* ), void* given ) = nullptr;
		int32_t ( *join ) ( uint64_t thread, void** result ) = nullptr;
		int32_t ( *attributes_begin ) ( uint64_t* attributes ) = nullptr;
		int32_t ( *attributes_stack ) ( uint64_t* attributes, void* bottom, uint64_t size ) = nullptr;
		int32_t ( *attributes_end ) ( uint64_t* attributes ) = nullptr;

	};

	struct linux_thread_list {

		stock::spin lock;
		linux_thread* forgotten = nullptr;

	};

	extern linux_tls_facts linux_tls_now;

	extern linux_thread_list linux_threads_now;

	extern constinit thread_local linux_thread_facts linux_thread_here;

	inline bool linux_futex_wait ( const volatile uint32_t* word, uint32_t expected, int64_t nanoseconds ) {

		linux_time span = linux_span ( nanoseconds < 0 ? 0 : nanoseconds );
		int64_t result = linux_call ( LINUX_CALL_FUTEX, word, LINUX_FUTEX_WAIT, expected, nanoseconds < 0 ? nullptr : &span, nullptr, 0 );

		return result != -LINUX_ETIMEDOUT;

	}

	inline void linux_futex_wake ( const volatile uint32_t* word, int32_t count ) {

		linux_call ( LINUX_CALL_FUTEX, word, LINUX_FUTEX_WAKE, count, nullptr, nullptr, 0 );

	}

	inline bool linux_futex_wait_shared ( const volatile int32_t* word, int32_t expected, int64_t nanoseconds ) {

		linux_time span = linux_span ( nanoseconds < 0 ? 0 : nanoseconds );
		int64_t result = linux_call ( LINUX_CALL_FUTEX, word, 0, expected, nanoseconds < 0 ? nullptr : &span, nullptr, 0 );

		return result != -LINUX_ETIMEDOUT;

	}

	void linux_tls_find ( );

	int64_t linux_tls_room ( );

	int64_t linux_tls_above ( );

	uint8_t* linux_tls_place ( uint8_t* room );

	bool linux_tls_begin ( );

	void linux_threads_sweep ( );

	bool linux_lender_find ( linux_lender& out );

	bool linux_thread_lend ( linux_thread& record );

	void* linux_thread_lent ( void* given );

	void linux_thread_free ( linux_thread& record );

}

extern "C" {

	int64_t linux_thread_clone ( uint64_t flags, void* stack_top, int32_t* parent_id, int32_t* child_id, void* thread_pointer, void* given );

	void linux_thread_main ( void* given );

}

#endif