#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"
#include "os/windows/threads/threads.h"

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