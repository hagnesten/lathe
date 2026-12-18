#include "os/threading/threads/threads.h"
#include "os/threading/thread_storage/thread_storage.h"
#include "os/windows/threads/threads.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/utf/utf.h"
#include "stock/essentials/basics/basics.h"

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

bool os::thread::started ( ) const {

	return handle != nullptr;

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

	__asm__ ( "movq %%gs:0x8, %0" : "=r" ( top ) );
	__asm__ ( "movq %%gs:0x1478, %0" : "=r" ( bottom ) );

	return static_cast < int64_t > ( top - bottom );

}

int64_t os::thread_stack_left ( ) {

	uint64_t bottom = 0;

	__asm__ ( "movq %%gs:0x1478, %0" : "=r" ( bottom ) );

	return static_cast < int64_t > ( reinterpret_cast < uint64_t > ( __builtin_frame_address ( 0 ) ) - bottom );

}

uint32_t os::thread_wait_span ( int64_t nanoseconds ) {

	if ( nanoseconds < 0 )
		return WIN32_INFINITE;

	if ( nanoseconds >= 0xFFFFFFF0ll * 1000000 )
		return 0xFFFFFFF0u;

	return static_cast < uint32_t > ( ( nanoseconds + 999999 ) / 1000000 );

}