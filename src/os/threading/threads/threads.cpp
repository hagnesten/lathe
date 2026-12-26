#include "os/threading/threads/threads.h"
#include "os/threading/thread_storage/thread_storage.h"
#include "os/windows/threads/threads.h"
#include "os/linux/threads/threads.h"
#include "os/process/library/library.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/utf/utf.h"
#include "stock/essentials/basics/basics.h"

bool os::thread::started ( ) const {

	return handle != nullptr;

}

#if defined ( _WIN32 )

bool os::thread::start ( thread_entry entry, void* given, const thread_settings& how ) {

	if ( handle || !entry )
		return false;

	void* room = stock::allocate ( sizeof ( thread_launch ), stock::memory_tag::GENERAL );

	if ( !room )
		return false;

	thread_launch* launch = stock::construct < thread_launch > ( room );
	int32_t size = stock::min ( stock::length ( how.name ), THREADS_NAME_ROOM - 1 );

	launch->entry = entry;
	launch->given = given;
	launch->priority = how.priority;
	launch->core = how.core;

	for ( int32_t i = 0; i < size; i++ )
		launch->name [ i ] = how.name [ i ];

	handle = CreateThread ( nullptr, static_cast < size_t > ( how.stack_size > 0 ? how.stack_size : 0 ), thread_begin, launch, how.stack_size > 0 ? WIN32_STACK_SIZE_IS_RESERVATION : 0u, &id );

	if ( !handle ) {

		stock::release ( launch );
		id = 0;

		return false;

	}

	return true;

}

bool os::thread::join ( int64_t nanoseconds ) {

	if ( !handle )
		return true;

	if ( WaitForSingleObject ( handle, thread_wait_span ( nanoseconds ) ) != WIN32_WAIT_DONE )
		return false;

	CloseHandle ( handle );
	handle = nullptr;

	return true;

}

void os::thread::forget ( ) {

	if ( handle )
		CloseHandle ( handle );

	handle = nullptr;

}

uint32_t os::thread_begin ( void* given ) {

	thread_launch* launch = static_cast < thread_launch* > ( given );
	thread_entry entry = launch->entry;
	void* passed = launch->given;

	thread_block_now ( ).id = GetCurrentThreadId ( );
	thread_name_set ( launch->name );

	if ( launch->priority != thread_priority::NORMAL )
		thread_priority_set ( launch->priority );

	if ( launch->core >= 0 )
		thread_pin ( launch->core );

	stock::release ( launch );
	entry ( passed );

	return 0;

}

uint32_t os::thread_id ( ) {

	thread_block& block = thread_block_now ( );

	if ( block.id == 0 )
		block.id = GetCurrentThreadId ( );

	return block.id;

}

void os::thread_yield ( ) {

	SwitchToThread ( );

}

bool os::thread_priority_set ( thread_priority priority ) {

	const int32_t levels [ 5 ] = { WIN32_PRIORITY_LOWEST, WIN32_PRIORITY_BELOW, WIN32_PRIORITY_NORMAL, WIN32_PRIORITY_ABOVE, WIN32_PRIORITY_HIGHEST };

	return SetThreadPriority ( GetCurrentThread ( ), levels [ static_cast < int32_t > ( priority ) ] ) != 0;

}

os::thread_priority os::thread_priority_now ( ) {

	int32_t level = GetThreadPriority ( GetCurrentThread ( ) );

	return static_cast < thread_priority > ( stock::clamp ( level, WIN32_PRIORITY_LOWEST, WIN32_PRIORITY_HIGHEST ) + 2 );

}

bool os::thread_pin ( int32_t core ) {

	if ( core < 0 || core >= 64 )
		return false;

	return SetThreadAffinityMask ( GetCurrentThread ( ), static_cast < uintptr_t > ( 1 ) << core ) != 0;

}

int32_t os::thread_core ( ) {

	return static_cast < int32_t > ( GetCurrentProcessorNumber ( ) );

}

void os::thread_name_set ( const char* name ) {

	int32_t size = stock::length ( name );

	if ( size == 0 )
		return;

	stock::list < wchar_t > wide;

	stock::widen ( name, size, wide );
	SetThreadDescription ( GetCurrentThread ( ), wide.data ( ) );

}

stock::text os::thread_name ( ) {

	wchar_t* wide = nullptr;

	if ( GetThreadDescription ( GetCurrentThread ( ), &wide ) < 0 || !wide )
		return stock::text ( );

	stock::text name = stock::narrow ( wide, stock::wide_length ( wide ) );

	LocalFree ( wide );

	return name;

}

int64_t os::thread_stack_size ( ) {

	uint64_t top = 0;
	uint64_t bottom = 0;

#if defined ( __aarch64__ )
	__asm__ ( "ldr %0, [x18, #0x8]" : "=r" ( top ) );
	__asm__ ( "ldr %0, [x18, #0x1478]" : "=r" ( bottom ) );
#else
	__asm__ ( "movq %%gs:0x8, %0" : "=r" ( top ) );
	__asm__ ( "movq %%gs:0x1478, %0" : "=r" ( bottom ) );
#endif

	return static_cast < int64_t > ( top - bottom );

}

int64_t os::thread_stack_left ( ) {

	uint64_t bottom = 0;

#if defined ( __aarch64__ )
	__asm__ ( "ldr %0, [x18, #0x1478]" : "=r" ( bottom ) );
#else
	__asm__ ( "movq %%gs:0x1478, %0" : "=r" ( bottom ) );
#endif

	return static_cast < int64_t > ( reinterpret_cast < uint64_t > ( __builtin_frame_address ( 0 ) ) - bottom );

}

uint32_t os::thread_wait_span ( int64_t nanoseconds ) {

	if ( nanoseconds < 0 )
		return WIN32_INFINITE;

	if ( nanoseconds >= 0xFFFFFFF0ll * 1000000 )
		return 0xFFFFFFF0u;

	return static_cast < uint32_t > ( ( nanoseconds + 999999 ) / 1000000 );

}

#elif defined ( __linux__ )

constinit os::linux_thread_list os::linux_threads_now;

constinit thread_local os::linux_thread_facts os::linux_thread_here;

__attribute__ ( ( naked ) ) int64_t linux_thread_clone ( uint64_t flags, void* stack_top, int32_t* parent_id, int32_t* child_id, void* thread_pointer, void* given ) {

#if defined ( __aarch64__ )

	__asm__ (
		"and x1, x1, #-16\n"
		"sub x1, x1, #16\n"
		"str x5, [x1]\n"
		"mov x9, x3\n"
		"mov x3, x4\n"
		"mov x4, x9\n"
		"mov x8, #220\n"
		"svc #0\n"
		"cbnz x0, 1f\n"
		"mov x29, xzr\n"
		"ldr x0, [sp]\n"
		"bl linux_thread_main\n"
		"brk #1\n"
		"1:\n"
		"ret\n"
	);

#else

	__asm__ (
		"and $-16, %rsi\n"
		"sub $16, %rsi\n"
		"mov %r9, (%rsi)\n"
		"mov %rcx, %r10\n"
		"mov $56, %eax\n"
		"syscall\n"
		"test %rax, %rax\n"
		"jnz 1f\n"
		"xor %ebp, %ebp\n"
		"mov (%rsp), %rdi\n"
		"call linux_thread_main\n"
		"ud2\n"
		"1:\n"
		"ret\n"
	);

#endif

}

void linux_thread_main ( void* given ) {

	os::linux_thread* record = static_cast < os::linux_thread* > ( given );

	os::linux_thread_here.stack_bottom = record->stack_bottom;
	os::linux_thread_here.stack_size = record->stack_size;
	os::thread_begin ( record->launch );
	os::thread_storage_ended ( );

	for ( ;; )
		os::linux_call ( LINUX_CALL_EXIT, 0 );

}

bool os::linux_lender_find ( linux_lender& out ) {

	const char* names [ 2 ] = { "libc.so.6", "libpthread.so.0" };

	for ( const char* name : names ) {

		void* from = library_open ( name );

		out.create = reinterpret_cast < decltype ( out.create ) > ( library_find ( from, "pthread_create" ) );
		out.join = reinterpret_cast < decltype ( out.join ) > ( library_find ( from, "pthread_join" ) );
		out.attributes_begin = reinterpret_cast < decltype ( out.attributes_begin ) > ( library_find ( from, "pthread_attr_init" ) );
		out.attributes_stack = reinterpret_cast < decltype ( out.attributes_stack ) > ( library_find ( from, "pthread_attr_setstack" ) );
		out.attributes_end = reinterpret_cast < decltype ( out.attributes_end ) > ( library_find ( from, "pthread_attr_destroy" ) );

		if ( out.create && out.join && out.attributes_begin && out.attributes_stack && out.attributes_end )
			return true;

	}

	return false;

}

bool os::linux_thread_lend ( linux_thread& record ) {

	linux_lender lender;
	uint64_t attributes [ LINUX_THREAD_ATTRIBUTES ] = { };

	if ( !linux_lender_find ( lender ) || lender.attributes_begin ( attributes ) != 0 )
		return false;

	record.id = -1;

	bool made = lender.attributes_stack ( attributes, record.stack_bottom, static_cast < uint64_t > ( record.stack_size ) ) == 0 && lender.create ( &record.lent, attributes, linux_thread_lent, &record ) == 0;

	lender.attributes_end ( attributes );

	while ( made && __atomic_load_n ( &record.number, __ATOMIC_ACQUIRE ) == 0 )
		linux_futex_wait_shared ( &record.number, 0, -1 );

	return made;

}

void* os::linux_thread_lent ( void* given ) {

	linux_thread* record = static_cast < linux_thread* > ( given );

	linux_thread_here.stack_bottom = record->stack_bottom;
	linux_thread_here.stack_size = record->stack_size;
	__atomic_store_n ( &record->number, static_cast < int32_t > ( linux_call ( LINUX_CALL_GETTID ) ), __ATOMIC_RELEASE );
	linux_call ( LINUX_CALL_FUTEX, &record->number, LINUX_FUTEX_WAKE_SHARED, 1, nullptr, nullptr, 0 );
	thread_begin ( record->launch );
	thread_storage_ended ( );
	__atomic_store_n ( &record->id, 0, __ATOMIC_RELEASE );
	linux_call ( LINUX_CALL_FUTEX, &record->id, LINUX_FUTEX_WAKE_SHARED, LINUX_FUTEX_EVERYONE, nullptr, nullptr, 0 );

	return nullptr;

}

void os::linux_thread_free ( linux_thread& record ) {

	linux_lender lender;

	if ( record.lent && linux_lender_find ( lender ) )
		lender.join ( record.lent, nullptr );

	linux_call ( LINUX_CALL_MUNMAP, record.region, record.region_size );

}

bool os::thread::start ( thread_entry entry, void* given, const thread_settings& how ) {

	if ( handle || !entry )
		return false;

	linux_threads_sweep ( );

	void* room = stock::allocate ( sizeof ( thread_launch ), stock::memory_tag::GENERAL );

	if ( !room )
		return false;

	thread_launch* launch = stock::construct < thread_launch > ( room );
	int32_t size = stock::min ( stock::length ( how.name ), THREADS_NAME_ROOM - 1 );

	launch->entry = entry;
	launch->given = given;
	launch->priority = how.priority;
	launch->core = how.core;

	for ( int32_t i = 0; i < size; i++ )
		launch->name [ i ] = how.name [ i ];

	int64_t page = linux_process_now.page_size;
	int64_t stack = how.stack_size > 0 ? ( how.stack_size + page - 1 ) & ~( page - 1 ) : LINUX_THREAD_STACK;
	int64_t extra = ( linux_tls_room ( ) + static_cast < int64_t > ( sizeof ( linux_thread ) ) + LINUX_THREAD_BLOCK * 2 + page - 1 ) & ~( page - 1 );
	int64_t total = page + stack + extra;
	uint8_t* region = static_cast < uint8_t* > ( linux_map ( nullptr, total, LINUX_PROT_READ | LINUX_PROT_WRITE, LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS | LINUX_MAP_NORESERVE | LINUX_MAP_STACK, -1, 0 ) );

	if ( !region ) {

		stock::release ( launch );

		return false;

	}

	linux_call ( LINUX_CALL_MPROTECT, region, page, LINUX_PROT_NONE );

	uint8_t* above = region + page + stack;
	uint8_t* pointer = linux_tls_place ( above );
	uintptr_t record_at = ( reinterpret_cast < uintptr_t > ( pointer ) + static_cast < uintptr_t > ( linux_tls_above ( ) ) + LINUX_THREAD_BLOCK * 2 - 1 ) & ~static_cast < uintptr_t > ( LINUX_THREAD_BLOCK - 1 );
	linux_thread* record = stock::construct < linux_thread > ( reinterpret_cast < void* > ( record_at ) );
	uint64_t flags = LINUX_CLONE_VM | LINUX_CLONE_FS | LINUX_CLONE_FILES | LINUX_CLONE_SIGHAND | LINUX_CLONE_THREAD | LINUX_CLONE_SYSVSEM | LINUX_CLONE_SETTLS | LINUX_CLONE_PARENT_SETTID | LINUX_CLONE_CHILD_CLEARTID;

	record->region = region;
	record->region_size = total;
	record->stack_bottom = region + page;
	record->stack_size = stack;
	record->launch = launch;

	int64_t made = how.driver && linux_thread_lend ( *record ) ? record->number : linux_thread_clone ( flags, above, &record->id, &record->id, pointer, record );

	if ( made <= 0 ) {

		linux_call ( LINUX_CALL_MUNMAP, region, total );
		stock::release ( launch );

		return false;

	}

	handle = record;
	id = static_cast < uint32_t > ( made );

	return true;

}

bool os::thread::join ( int64_t nanoseconds ) {

	if ( !handle )
		return true;

	linux_thread* record = static_cast < linux_thread* > ( handle );
	int64_t deadline = nanoseconds < 0 ? -1 : clock_now ( ) + nanoseconds;

	for ( ;; ) {

		int32_t alive = __atomic_load_n ( &record->id, __ATOMIC_ACQUIRE );

		if ( alive == 0 )
			break;

		int64_t left = deadline < 0 ? -1 : deadline - clock_now ( );

		if ( deadline >= 0 && left <= 0 )
			return false;

		linux_futex_wait_shared ( &record->id, alive, left );

	}

	linux_thread_free ( *record );
	handle = nullptr;

	return true;

}

void os::thread::forget ( ) {

	if ( handle ) {

		linux_thread* record = static_cast < linux_thread* > ( handle );
		stock::spin_hold hold ( linux_threads_now.lock );

		record->next_forgotten = linux_threads_now.forgotten;
		linux_threads_now.forgotten = record;

	}

	handle = nullptr;

}

void os::linux_threads_sweep ( ) {

	stock::spin_hold hold ( linux_threads_now.lock );
	linux_thread** link = &linux_threads_now.forgotten;

	while ( *link ) {

		linux_thread* record = *link;

		if ( __atomic_load_n ( &record->id, __ATOMIC_ACQUIRE ) != 0 ) {

			link = &record->next_forgotten;

			continue;

		}

		*link = record->next_forgotten;
		linux_thread_free ( *record );

	}

}

uint32_t os::thread_begin ( void* given ) {

	thread_launch* launch = static_cast < thread_launch* > ( given );
	thread_entry entry = launch->entry;
	void* passed = launch->given;

	thread_block_now ( ).id = static_cast < uint32_t > ( linux_call ( LINUX_CALL_GETTID ) );
	thread_name_set ( launch->name );

	if ( launch->priority != thread_priority::NORMAL )
		thread_priority_set ( launch->priority );

	if ( launch->core >= 0 )
		thread_pin ( launch->core );

	stock::release ( launch );
	entry ( passed );

	return 0;

}

uint32_t os::thread_id ( ) {

	thread_block& block = thread_block_now ( );

	if ( block.id == 0 )
		block.id = static_cast < uint32_t > ( linux_call ( LINUX_CALL_GETTID ) );

	return block.id;

}

void os::thread_yield ( ) {

	linux_call ( LINUX_CALL_SCHED_YIELD );

}

bool os::thread_priority_set ( thread_priority priority ) {

	int32_t nice = ( static_cast < int32_t > ( thread_priority::NORMAL ) - static_cast < int32_t > ( priority ) ) * LINUX_NICE_STEP;

	return !linux_failed ( linux_call ( LINUX_CALL_SETPRIORITY, LINUX_PRIO_PROCESS, 0, nice ) );

}

os::thread_priority os::thread_priority_now ( ) {

	int64_t got = linux_call ( LINUX_CALL_GETPRIORITY, LINUX_PRIO_PROCESS, 0 );

	if ( linux_failed ( got ) )
		return thread_priority::NORMAL;

	int32_t nice = 20 - static_cast < int32_t > ( got );
	int32_t level = static_cast < int32_t > ( thread_priority::NORMAL ) - ( nice >= 0 ? ( nice + LINUX_NICE_STEP / 2 ) / LINUX_NICE_STEP : -( ( -nice + LINUX_NICE_STEP / 2 ) / LINUX_NICE_STEP ) );

	return static_cast < thread_priority > ( stock::clamp ( level, static_cast < int32_t > ( thread_priority::LOWEST ), static_cast < int32_t > ( thread_priority::HIGHEST ) ) );

}

bool os::thread_pin ( int32_t core ) {

	if ( core < 0 || core >= 64 )
		return false;

	uint64_t mask = static_cast < uint64_t > ( 1 ) << core;

	return !linux_failed ( linux_call ( LINUX_CALL_SCHED_SETAFFINITY, 0, sizeof ( mask ), &mask ) );

}

int32_t os::thread_core ( ) {

	uint32_t core = 0;

	if ( linux_process_now.core_read && linux_process_now.core_read ( &core, nullptr, nullptr ) == 0 )
		return static_cast < int32_t > ( core );

	if ( linux_failed ( linux_call ( LINUX_CALL_GETCPU, &core, nullptr, nullptr ) ) )
		return 0;

	return static_cast < int32_t > ( core );

}

void os::thread_name_set ( const char* name ) {

	int32_t size = stock::min ( stock::length ( name ), THREADS_NAME_ROOM - 1 );
	char short_name [ LINUX_THREAD_NAME_KERNEL + 1 ] = { };
	int32_t cut = stock::min ( size, LINUX_THREAD_NAME_KERNEL );

	if ( size == 0 )
		return;

	for ( int32_t i = 0; i < size; i++ )
		linux_thread_here.name [ i ] = name [ i ];

	linux_thread_here.name [ size ] = 0;
	linux_thread_here.named = true;

	while ( cut > 0 && cut < size && ( static_cast < uint8_t > ( name [ cut ] ) & 0xC0u ) == 0x80u )
		cut--;

	for ( int32_t i = 0; i < cut; i++ )
		short_name [ i ] = name [ i ];

	linux_call ( LINUX_CALL_PRCTL, LINUX_PR_SET_NAME, short_name, 0, 0, 0 );

}

stock::text os::thread_name ( ) {

	if ( linux_thread_here.named )
		return stock::text ( linux_thread_here.name );

	char kernel_name [ LINUX_THREAD_NAME_KERNEL + 1 ] = { };

	if ( linux_failed ( linux_call ( LINUX_CALL_PRCTL, LINUX_PR_GET_NAME, kernel_name, 0, 0, 0 ) ) )
		return stock::text ( );

	return stock::text ( kernel_name );

}

int64_t os::thread_stack_size ( ) {

	return linux_thread_here.stack_size > 0 ? linux_thread_here.stack_size : linux_process_now.stack_size;

}

int64_t os::thread_stack_left ( ) {

	uint8_t* bottom = linux_thread_here.stack_bottom ? linux_thread_here.stack_bottom : linux_process_now.stack_top - linux_process_now.stack_size;

	return static_cast < int64_t > ( reinterpret_cast < uintptr_t > ( __builtin_frame_address ( 0 ) ) - reinterpret_cast < uintptr_t > ( bottom ) );

}

uint32_t os::thread_wait_span ( int64_t nanoseconds ) {

	if ( nanoseconds < 0 )
		return 0xFFFFFFFFu;

	if ( nanoseconds >= 0xFFFFFFF0ll * 1000000 )
		return 0xFFFFFFF0u;

	return static_cast < uint32_t > ( ( nanoseconds + 999999 ) / 1000000 );

}

#endif