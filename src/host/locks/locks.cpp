#include "host/locks/locks.h"
#include "host/threads/threads.h"
#include "host/win32_threads/win32_threads.h"

void host::lock::take ( ) {

	AcquireSRWLockExclusive ( reinterpret_cast < win32_lock* > ( &state ) );

}

bool host::lock::try_take ( ) {

	return TryAcquireSRWLockExclusive ( reinterpret_cast < win32_lock* > ( &state ) ) != 0;

}

void host::lock::give ( ) {

	ReleaseSRWLockExclusive ( reinterpret_cast < win32_lock* > ( &state ) );

}

void host::shared_lock::take ( ) {

	AcquireSRWLockExclusive ( reinterpret_cast < win32_lock* > ( &state ) );

}

bool host::shared_lock::try_take ( ) {

	return TryAcquireSRWLockExclusive ( reinterpret_cast < win32_lock* > ( &state ) ) != 0;

}

void host::shared_lock::give ( ) {

	ReleaseSRWLockExclusive ( reinterpret_cast < win32_lock* > ( &state ) );

}

void host::shared_lock::take_shared ( ) {

	AcquireSRWLockShared ( reinterpret_cast < win32_lock* > ( &state ) );

}

bool host::shared_lock::try_take_shared ( ) {

	return TryAcquireSRWLockShared ( reinterpret_cast < win32_lock* > ( &state ) ) != 0;

}

void host::shared_lock::give_shared ( ) {

	ReleaseSRWLockShared ( reinterpret_cast < win32_lock* > ( &state ) );

}

bool host::signal::wait ( lock& held, int64_t nanoseconds ) {

	return SleepConditionVariableSRW ( reinterpret_cast < win32_signal* > ( &state ), reinterpret_cast < win32_lock* > ( &held.state ), thread_wait_span ( nanoseconds ), 0 ) != 0;

}

void host::signal::wake_one ( ) {

	WakeConditionVariable ( reinterpret_cast < win32_signal* > ( &state ) );

}

void host::signal::wake_all ( ) {

	WakeAllConditionVariable ( reinterpret_cast < win32_signal* > ( &state ) );

}