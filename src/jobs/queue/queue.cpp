#include "jobs/queue/queue.h"
#include "stock/memory/allocator/allocator.h"

bool jobs::queue::make ( int32_t room ) {

	int64_t size = 2;

	while ( size < room )
		size *= 2;

	slots = static_cast < queue_slot* > ( stock::allocate_zeroed ( size * static_cast < int64_t > ( sizeof ( queue_slot ) ), stock::memory_tag::JOBS ) );
	mask = size - 1;
	top.store ( 0 );
	bottom.store ( 0 );

	return slots != nullptr;

}

void jobs::queue::drop ( ) {

	stock::release ( slots );
	slots = nullptr;
	mask = 0;
	top.store ( 0 );
	bottom.store ( 0 );

}

bool jobs::queue::push ( const job& work ) {

	int64_t end = bottom.load_relaxed ( );

	if ( end - top.load ( ) > mask )
		return false;

	queue_slot& slot = slots [ end & mask ];

	slot.entry.store_relaxed ( work.entry );
	slot.given.store_relaxed ( work.given );
	slot.done.store_relaxed ( work.done );
	bottom.store ( end + 1 );

	return true;

}

bool jobs::queue::pop ( job& work ) {

	int64_t end = bottom.load_relaxed ( ) - 1;

	if ( top.load ( ) > end )
		return false;

	bottom.store ( end );

	int64_t start = top.load ( );

	if ( start > end ) {

		bottom.store ( end + 1 );

		return false;

	}

	queue_slot& slot = slots [ end & mask ];

	work.entry = slot.entry.load_relaxed ( );
	work.given = slot.given.load_relaxed ( );
	work.done = slot.done.load_relaxed ( );

	if ( start < end )
		return true;

	bool won = top.swap_if ( start, start + 1 );

	bottom.store ( end + 1 );

	return won;

}

bool jobs::queue::steal ( job& work ) {

	int64_t start = top.load ( );

	if ( start >= bottom.load ( ) )
		return false;

	queue_slot& slot = slots [ start & mask ];

	work.entry = slot.entry.load_relaxed ( );
	work.given = slot.given.load_relaxed ( );
	work.done = slot.done.load_relaxed ( );

	return top.swap_if ( start, start + 1 );

}

int64_t jobs::queue::waiting ( ) const {

	int64_t held = bottom.load ( ) - top.load ( );

	return held > 0 ? held : 0;

}