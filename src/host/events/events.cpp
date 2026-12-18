#include "host/events/events.h"
#include "host/address_wait/address_wait.h"
#include "host/clock/clock.h"

void host::semaphore::give ( int32_t amount ) {

	if ( amount <= 0 )
		return;

	count.add ( static_cast < uint32_t > ( amount ) );

	if ( sleepers.load ( ) <= 0 )
		return;

	if ( amount == 1 )
		address_wake_one ( count );
	else
		address_wake_all ( count );

}

bool host::semaphore::try_take ( ) {

	for ( uint32_t now = count.load ( ); now > 0; ) {

		if ( count.swap_if ( now, now - 1 ) )
			return true;

	}

	return false;

}

bool host::semaphore::take ( int64_t nanoseconds ) {

	int64_t deadline = wait_deadline ( nanoseconds );

	for ( ;; ) {

		if ( try_take ( ) )
			return true;

		int64_t left = 0;

		if ( !wait_left ( deadline, left ) )
			return false;

		sleepers.add ( 1 );
		address_wait ( count, 0, left );
		sleepers.subtract ( 1 );

	}

}

void host::once_event::set ( ) {

	raised.store ( 1 );

	if ( sleepers.load ( ) > 0 )
		address_wake_all ( raised );

}

void host::once_event::reset ( ) {

	raised.store ( 0 );

}

bool host::once_event::is_set ( ) const {

	return raised.load ( ) != 0;

}

bool host::once_event::wait ( int64_t nanoseconds ) {

	int64_t deadline = wait_deadline ( nanoseconds );

	for ( ;; ) {

		if ( raised.load ( ) != 0 )
			return true;

		int64_t left = 0;

		if ( !wait_left ( deadline, left ) )
			return false;

		sleepers.add ( 1 );
		address_wait ( raised, 0, left );
		sleepers.subtract ( 1 );

	}

}

void host::auto_event::set ( ) {

	if ( raised.exchange ( 1 ) == 0 && sleepers.load ( ) > 0 )
		address_wake_one ( raised );

}

bool host::auto_event::wait ( int64_t nanoseconds ) {

	int64_t deadline = wait_deadline ( nanoseconds );

	for ( ;; ) {

		uint32_t expected = 1;

		if ( raised.swap_if ( expected, 0 ) )
			return true;

		int64_t left = 0;

		if ( !wait_left ( deadline, left ) )
			return false;

		sleepers.add ( 1 );
		address_wait ( raised, 0, left );
		sleepers.subtract ( 1 );

	}

}

int64_t host::wait_deadline ( int64_t nanoseconds ) {

	return nanoseconds < 0 ? -1 : clock_now ( ) + nanoseconds;

}

bool host::wait_left ( int64_t deadline, int64_t& left ) {

	left = -1;

	if ( deadline < 0 )
		return true;

	left = deadline - clock_now ( );

	return left > 0;

}