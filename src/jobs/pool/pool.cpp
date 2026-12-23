#include "jobs/pool/pool.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"
#include "os/threading/thread_storage/thread_storage.h"
#include "os/threading/address_wait/address_wait.h"
#include "os/threading/events/events.h"
#include "os/process/control/control.h"

bool jobs::pool::start ( int32_t total ) {

	if ( started.load ( ) != 0 )
		return false;

	if ( total <= 0 )
		total = pool_default_size ( );

	total = stock::clamp ( total, 1, POOL_MOST );
	workers = static_cast < worker* > ( stock::allocate ( total * static_cast < int64_t > ( sizeof ( worker ) ), stock::memory_tag::JOBS ) );

	if ( !workers )
		return false;

	for ( int32_t i = 0; i < total; i++ ) {

		worker* each = stock::construct < worker > ( &workers [ i ] );

		each->owner = this;
		each->index = i;
		each->random = 0x9E3779B97F4A7C15ull * static_cast < uint64_t > ( i + 1 );

		if ( !each->work.make ( QUEUE_ROOM ) ) {

			count = i + 1;
			stop ( );

			return false;

		}

	}

	count = total;
	stopping.store ( 0 );
	pending.store ( 0 );
	started.store ( 1 );

	os::thread_block& block = os::thread_block_now ( );

	workers [ 0 ].before = block.worker;
	block.worker = &workers [ 0 ];

	for ( int32_t i = 1; i < total; i++ ) {

		char name [ 16 ] = { 'l', 'a', 't', 'h', 'e', ' ', 'j', 'o', 'b', ' ' };
		int32_t at = 10;

		if ( i >= 10 )
			name [ at++ ] = static_cast < char > ( '0' + i / 10 );

		name [ at ] = static_cast < char > ( '0' + i % 10 );

		os::thread_settings how;

		how.name = name;

		if ( !workers [ i ].thread.start ( worker_main, &workers [ i ], how ) ) {

			stop ( );

			return false;

		}

	}

	return true;

}

void jobs::pool::stop ( ) {

	if ( !workers )
		return;

	if ( started.load ( ) != 0 )
		wait_for ( pending, POOL_FOREVER );

	stopping.store ( 1 );
	epoch.add ( 1 );
	os::address_wake_all ( epoch );

	for ( int32_t i = 1; i < count; i++ )
		workers [ i ].thread.join ( );

	os::thread_block& block = os::thread_block_now ( );

	void** link = &block.worker;

	while ( *link && *link != &workers [ 0 ] )
		link = &static_cast < worker* > ( *link )->before;

	if ( *link )
		*link = workers [ 0 ].before;

	for ( int32_t i = 0; i < count; i++ ) {

		workers [ i ].work.drop ( );
		stock::destruct ( &workers [ i ] );

	}

	stock::release ( workers );
	workers = nullptr;
	count = 0;
	outside = stock::list < job > ( );
	outside_head = 0;
	outside_count.store ( 0 );
	started.store ( 0 );

}

bool jobs::pool::running ( ) const {

	return started.load ( ) != 0;

}

int32_t jobs::pool::size ( ) const {

	return count;

}

void jobs::pool::add ( job_entry entry, void* given, counter* done ) {

	job work;

	work.entry = entry;
	work.given = given;
	work.done = done;
	add ( work );

}

void jobs::pool::add ( const job& work ) {

	pending.add ( 1 );

	if ( work.done )
		work.done->left.add ( 1 );

	worker* mine = here ( );

	if ( !mine || !mine->work.push ( work ) )
		outside_add ( work );

	nudge ( );

}

bool jobs::pool::wait ( counter& until, int64_t nanoseconds ) {

	return wait_for ( until.left, nanoseconds );

}

bool jobs::pool::wait_for ( const stock::atomic < int64_t >& left, int64_t nanoseconds ) {

	int64_t deadline = os::wait_deadline ( nanoseconds );

	while ( left.load ( ) > 0 ) {

		if ( help ( ) )
			continue;

		bool helped = false;

		for ( int32_t i = 0; i < POOL_SPINS && !helped && left.load ( ) > 0; i++ ) {

			stock::cpu_rest ( );
			helped = help ( );

		}

		if ( helped || left.load ( ) == 0 )
			continue;

		int64_t rest = 0;

		if ( !os::wait_left ( deadline, rest ) )
			return left.load ( ) == 0;

		sleep ( &left, rest );

	}

	return true;

}

bool jobs::pool::help ( ) {

	job work;

	if ( !take ( here ( ), work ) )
		return false;

	run ( work );

	return true;

}

jobs::worker* jobs::pool::here ( ) const {

	worker* mine = static_cast < worker* > ( os::thread_block_now ( ).worker );

	return mine && mine->owner == this ? mine : nullptr;

}

void jobs::pool::run ( const job& work ) {

	work.entry ( work.given );

	bool ended = pending.subtract ( 1 ) == 0;

	if ( work.done && work.done->left.subtract ( 1 ) == 0 )
		ended = true;

	if ( ended )
		finished ( );

}

bool jobs::pool::take ( worker* mine, job& work ) {

	if ( mine && mine->work.pop ( work ) )
		return true;

	if ( outside_take ( work ) )
		return true;

	if ( count <= 0 )
		return false;

	uint64_t local = os::thread_id ( ) * 0x9E3779B97F4A7C15ull;
	uint64_t& state = mine ? mine->random : local;
	int32_t from = static_cast < int32_t > ( pool_random ( state ) % static_cast < uint64_t > ( count ) );

	for ( int32_t i = 0; i < count; i++ ) {

		worker& victim = workers [ ( from + i ) % count ];

		if ( &victim != mine && victim.work.steal ( work ) )
			return true;

	}

	return false;

}

bool jobs::pool::outside_take ( job& work ) {

	if ( outside_count.load ( ) == 0 )
		return false;

	stock::spin_hold hold ( outside_lock );

	if ( outside_head >= outside.count ( ) )
		return false;

	work = outside [ outside_head++ ];
	outside_count.subtract ( 1 );

	return true;

}

void jobs::pool::outside_add ( const job& work ) {

	{

		stock::spin_hold hold ( outside_lock );

		if ( outside_head > 0 && outside_head == outside.count ( ) ) {

			outside.clear ( );
			outside_head = 0;

		}

		outside.push ( work );

	}

	outside_count.add ( 1 );

}

bool jobs::pool::any_work ( ) const {

	if ( outside_count.load ( ) > 0 )
		return true;

	for ( int32_t i = 0; i < count; i++ )
		if ( workers [ i ].work.waiting ( ) > 0 )
			return true;

	return false;

}

void jobs::pool::nudge ( ) {

	if ( sleepers.load ( ) <= 0 )
		return;

	epoch.add ( 1 );
	os::address_wake_one ( epoch );

}

void jobs::pool::finished ( ) {

	if ( waiters.load ( ) <= 0 )
		return;

	epoch.add ( 1 );
	os::address_wake_all ( epoch );

}

void jobs::pool::sleep ( const stock::atomic < int64_t >* left, int64_t nanoseconds ) {

	sleepers.add ( 1 );

	if ( left )
		waiters.add ( 1 );

	uint32_t seen = epoch.load ( );
	bool rest = !any_work ( );

	if ( left )
		rest = rest && left->load ( ) > 0;
	else
		rest = rest && stopping.load ( ) == 0;

	if ( rest )
		os::address_wait ( epoch, seen, nanoseconds );

	if ( left )
		waiters.subtract ( 1 );

	sleepers.subtract ( 1 );

}

void jobs::worker_main ( void* given ) {

	worker* mine = static_cast < worker* > ( given );
	pool* owner = mine->owner;
	os::thread_block& block = os::thread_block_now ( );

	block.worker = mine;

	while ( owner->stopping.load ( ) == 0 ) {

		job work;

		if ( owner->take ( mine, work ) ) {

			owner->run ( work );

			continue;

		}

		bool found = false;

		for ( int32_t i = 0; i < POOL_SPINS && !found; i++ ) {

			stock::cpu_rest ( );
			found = owner->take ( mine, work );

		}

		if ( found ) {

			owner->run ( work );

			continue;

		}

		owner->sleep ( nullptr, POOL_FOREVER );

	}

	block.worker = nullptr;

}

jobs::pool* jobs::pool_here ( ) {

	worker* mine = static_cast < worker* > ( os::thread_block_now ( ).worker );

	return mine ? mine->owner : nullptr;

}

int32_t jobs::pool_default_size ( ) {

	return stock::clamp ( os::processor_count ( ), 1, POOL_MOST );

}

uint64_t jobs::pool_random ( uint64_t& state ) {

	state ^= state << 13;
	state ^= state >> 7;
	state ^= state << 17;

	return state;

}