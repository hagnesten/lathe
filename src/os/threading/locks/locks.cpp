#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"
#include "os/windows/threads/threads.h"
#include "os/linux/threads/threads.h"

#if defined ( _WIN32 )

void os::lock::take ( ) {

	AcquireSRWLockExclusive ( reinterpret_cast < win32_lock* > ( &state ) );

}

bool os::lock::try_take ( ) {

	return TryAcquireSRWLockExclusive ( reinterpret_cast < win32_lock* > ( &state ) ) != 0;

}

void os::lock::give ( ) {

	ReleaseSRWLockExclusive ( reinterpret_cast < win32_lock* > ( &state ) );

}

void os::shared_lock::take ( ) {

	AcquireSRWLockExclusive ( reinterpret_cast < win32_lock* > ( &state ) );

}

bool os::shared_lock::try_take ( ) {

	return TryAcquireSRWLockExclusive ( reinterpret_cast < win32_lock* > ( &state ) ) != 0;

}

void os::shared_lock::give ( ) {

	ReleaseSRWLockExclusive ( reinterpret_cast < win32_lock* > ( &state ) );

}

void os::shared_lock::take_shared ( ) {

	AcquireSRWLockShared ( reinterpret_cast < win32_lock* > ( &state ) );

}

bool os::shared_lock::try_take_shared ( ) {

	return TryAcquireSRWLockShared ( reinterpret_cast < win32_lock* > ( &state ) ) != 0;

}

void os::shared_lock::give_shared ( ) {

	ReleaseSRWLockShared ( reinterpret_cast < win32_lock* > ( &state ) );

}

bool os::signal::wait ( lock& held, int64_t nanoseconds ) {

	return SleepConditionVariableSRW ( reinterpret_cast < win32_signal* > ( &state ), reinterpret_cast < win32_lock* > ( &held.state ), thread_wait_span ( nanoseconds ), 0 ) != 0;

}

void os::signal::wake_one ( ) {

	WakeConditionVariable ( reinterpret_cast < win32_signal* > ( &state ) );

}

void os::signal::wake_all ( ) {

	WakeAllConditionVariable ( reinterpret_cast < win32_signal* > ( &state ) );

}

#elif defined ( __linux__ )

void os::lock::take ( ) {

	stock::atomic < uint32_t >* word = reinterpret_cast < stock::atomic < uint32_t >* > ( &state );
	uint32_t seen = 0;

	if ( word->swap_if ( seen, 1 ) )
		return;

	if ( seen != 2 )
		seen = word->exchange ( 2 );

	while ( seen != 0 ) {

		linux_futex_wait ( &word->held, 2, -1 );
		seen = word->exchange ( 2 );

	}

}

bool os::lock::try_take ( ) {

	stock::atomic < uint32_t >* word = reinterpret_cast < stock::atomic < uint32_t >* > ( &state );
	uint32_t open = 0;

	return word->swap_if ( open, 1 );

}

void os::lock::give ( ) {

	stock::atomic < uint32_t >* word = reinterpret_cast < stock::atomic < uint32_t >* > ( &state );

	if ( word->exchange ( 0 ) == 2 )
		linux_futex_wake ( &word->held, 1 );

}

void os::shared_lock::take ( ) {

	stock::atomic < uint32_t >* words = reinterpret_cast < stock::atomic < uint32_t >* > ( &state );

	for ( ;; ) {

		uint32_t open = 0;

		if ( words [ 0 ].swap_if ( open, LINUX_LOCK_WRITER ) )
			return;

		words [ 1 ].add ( 1 );
		linux_futex_wait ( &words [ 0 ].held, open, -1 );
		words [ 1 ].subtract ( 1 );

	}

}

bool os::shared_lock::try_take ( ) {

	stock::atomic < uint32_t >* words = reinterpret_cast < stock::atomic < uint32_t >* > ( &state );
	uint32_t open = 0;

	return words [ 0 ].swap_if ( open, LINUX_LOCK_WRITER );

}

void os::shared_lock::give ( ) {

	stock::atomic < uint32_t >* words = reinterpret_cast < stock::atomic < uint32_t >* > ( &state );

	words [ 0 ].store ( 0 );

	if ( words [ 1 ].load ( ) > 0 )
		linux_futex_wake ( &words [ 0 ].held, LINUX_FUTEX_EVERYONE );

}

void os::shared_lock::take_shared ( ) {

	stock::atomic < uint32_t >* words = reinterpret_cast < stock::atomic < uint32_t >* > ( &state );

	for ( ;; ) {

		uint32_t seen = words [ 0 ].load ( );

		while ( seen != LINUX_LOCK_WRITER )
			if ( words [ 0 ].swap_if ( seen, seen + 1 ) )
				return;

		words [ 1 ].add ( 1 );
		linux_futex_wait ( &words [ 0 ].held, LINUX_LOCK_WRITER, -1 );
		words [ 1 ].subtract ( 1 );

	}

}

bool os::shared_lock::try_take_shared ( ) {

	stock::atomic < uint32_t >* words = reinterpret_cast < stock::atomic < uint32_t >* > ( &state );
	uint32_t seen = words [ 0 ].load ( );

	while ( seen != LINUX_LOCK_WRITER )
		if ( words [ 0 ].swap_if ( seen, seen + 1 ) )
			return true;

	return false;

}

void os::shared_lock::give_shared ( ) {

	stock::atomic < uint32_t >* words = reinterpret_cast < stock::atomic < uint32_t >* > ( &state );

	if ( words [ 0 ].subtract ( 1 ) == 0 && words [ 1 ].load ( ) > 0 )
		linux_futex_wake ( &words [ 0 ].held, LINUX_FUTEX_EVERYONE );

}

bool os::signal::wait ( lock& held, int64_t nanoseconds ) {

	stock::atomic < uint32_t >* word = reinterpret_cast < stock::atomic < uint32_t >* > ( &state );
	uint32_t seen = word->load ( );

	held.give ( );

	bool woke = linux_futex_wait ( &word->held, seen, nanoseconds );

	held.take ( );

	return woke;

}

void os::signal::wake_one ( ) {

	stock::atomic < uint32_t >* word = reinterpret_cast < stock::atomic < uint32_t >* > ( &state );

	word->add ( 1 );
	linux_futex_wake ( &word->held, 1 );

}

void os::signal::wake_all ( ) {

	stock::atomic < uint32_t >* word = reinterpret_cast < stock::atomic < uint32_t >* > ( &state );

	word->add ( 1 );
	linux_futex_wake ( &word->held, LINUX_FUTEX_EVERYONE );

}

#endif