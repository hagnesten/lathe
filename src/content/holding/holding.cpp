#include "content/holding/holding.h"
#include "content/packs/mounting/mounting.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "tools/profiler/marks/marks.h"

constinit content::held_door content::holding_now;

content::held_file* content::holding_find ( const stock::text& path ) {

	held_file* const* found = holding_now.list ? holding_now.list->places.find ( path ) : nullptr;

	return found ? *found : nullptr;

}

void content::holding_add ( const stock::text& key, const held_kind& kind, const void* owner ) {

	held_file* found = holding_find ( key );

	if ( !found ) {

		found = stock::create < held_file > ( stock::memory_tag::ASSETS );
		found->path = key;
		found->kind = &kind;
		holding_now.list->files.push ( found );
		holding_now.list->places.set ( key, found );
		holding_now.list->waiting.push ( found );

	}

	if ( !found->owners.has ( owner ) )
		found->owners.push ( owner );

}

void content::holding_lines ( stock::list < held_line >& out ) {

	os::lock_hold hold ( holding_now.lock );

	out.clear ( );

	if ( !holding_now.list )
		return;

	for ( const held_file* one : holding_now.list->files ) {

		held_line made;

		made.path = one->path;
		made.state = holding_whole ( *one, 0 );
		made.wanted = one->owners.count ( );
		made.why = one->made.why;
		made.kind = one->kind;
		made.bytes = one->bytes;
		made.began = one->began;
		made.took = one->took;
		made.let_go = one->owners.empty ( ) ? one->let_go : 0;

		for ( const held_file* other : holding_now.list->files )
			if ( one->owners.has ( other ) )
				made.by.push ( other->path );

		out.push ( made );

	}

}

content::held_state content::holding_ask ( const stock::text& path, const held_kind& kind, const void* owner ) {

	stock::text key = stock::path_normalize ( path );
	os::lock_hold hold ( holding_now.lock );

	if ( !holding_now.list )
		holding_now.list = stock::create < held_files > ( stock::memory_tag::ASSETS );

	held_files& all = *holding_now.list;

	holding_add ( key, kind, owner );

	if ( !all.waiting.empty ( ) && all.started < HOLDING_WORKERS_MOST ) {

		os::thread_settings how;

		how.name = "lathe loading";

		if ( all.workers [ all.started ].start ( holding_run, &holding_now, how ) )
			all.started++;

	}

	holding_now.more.wake_one ( );

	return holding_whole ( *holding_find ( key ), 0 );

}

void content::holding_run ( void* given ) {

	held_door& door = *static_cast < held_door* > ( given );

	door.lock.take ( );

	while ( !door.leaving ) {

		if ( door.list->waiting.empty ( ) ) {

			door.more.wait ( door.lock );

			continue;

		}

		held_file& one = *door.list->waiting [ 0 ];
		held_made made;
		int64_t began = os::clock_now ( );
		int64_t bytes = 0;
		bool fine = false;

		door.list->waiting.remove ( 0 );
		one.working = true;
		one.stale = false;
		door.lock.give ( );

		{

			tools::mark_scope loading ( tools::marks_text ( one.path ), tools::mark_group::LOAD );

			fine = one.kind->make ( one.path, made );

			if ( mounting_size ( one.path, bytes ) != os::file_error::NONE )
				bytes = 0;

		}

		door.lock.take ( );
		one.working = false;
		one.bytes = bytes;
		one.began = began;
		one.took = os::clock_now ( ) - began;

		if ( one.made.data )
			one.kind->drop ( one.made.data );

		one.made = stock::move ( made );
		one.state = fine ? held_state::READY : held_state::FAILED;

		for ( const held_need& need : one.made.needs )
			if ( !( stock::path_normalize ( need.path ) == one.path ) )
				holding_add ( stock::path_normalize ( need.path ), *need.kind, &one );

		if ( one.stale ) {

			one.state = held_state::WAITING;
			door.list->waiting.push ( &one );

		}

		door.changes.add ( 1 );
		door.done.wake_all ( );

		if ( !door.list->waiting.empty ( ) )
			door.more.wake_all ( );

	}

	door.lock.give ( );

}

content::held_state content::holding_whole ( const held_file& one, int32_t depth ) {

	held_state worst = one.state;

	if ( worst != held_state::READY || depth > 8 )
		return worst;

	for ( const held_need& need : one.made.needs ) {

		const held_file* found = holding_find ( stock::path_normalize ( need.path ) );

		if ( found && found != &one && holding_whole ( *found, depth + 1 ) == held_state::WAITING )
			return held_state::WAITING;

	}

	return worst;

}

content::held_state content::holding_state ( const stock::text& path ) {

	os::lock_hold hold ( holding_now.lock );
	const held_file* found = holding_now.list ? holding_find ( stock::path_normalize ( path ) ) : nullptr;

	return found ? holding_whole ( *found, 0 ) : held_state::ABSENT;

}

int32_t content::holding_left ( const void* owner ) {

	os::lock_hold hold ( holding_now.lock );
	int32_t left = 0;

	for ( int32_t i = 0; holding_now.list && i < holding_now.list->files.count ( ); i++ )
		if ( holding_now.list->files [ i ]->owners.has ( owner ) && holding_whole ( *holding_now.list->files [ i ], 0 ) == held_state::WAITING )
			left++;

	return left;

}

content::held_state content::holding_take ( const stock::text& path, void*& data, bool wait ) {

	data = nullptr;

	if ( !holding_now.list )
		return held_state::ABSENT;

	stock::text key = stock::path_normalize ( path );
	os::lock_hold hold ( holding_now.lock );
	held_file* found = holding_find ( key );

	while ( wait && found && found->state == held_state::WAITING ) {

		holding_now.done.wait ( holding_now.lock );
		found = holding_find ( key );

	}

	if ( !found )
		return held_state::ABSENT;

	if ( found->state != held_state::READY || !found->made.data )
		return found->state;

	found->made.takes--;

	if ( found->made.takes > 0 && found->kind->twin ) {

		data = found->kind->twin ( found->made.data );

	} else {

		data = found->made.data;
		found->made.data = nullptr;

	}

	return held_state::READY;

}

void content::holding_settle ( const stock::text& path ) {

	void* data = nullptr;
	const held_kind* kind = nullptr;

	{

		os::lock_hold hold ( holding_now.lock );
		const held_file* found = holding_now.list ? holding_find ( stock::path_normalize ( path ) ) : nullptr;

		kind = found ? found->kind : nullptr;

	}

	if ( kind && holding_take ( path, data ) == held_state::READY && data )
		kind->drop ( data );

}

void content::holding_again ( const stock::text& path ) {

	os::lock_hold hold ( holding_now.lock );
	held_file* found = holding_now.list ? holding_find ( stock::path_normalize ( path ) ) : nullptr;

	if ( !found )
		return;

	if ( found->working ) {

		found->stale = true;

	} else if ( found->state != held_state::WAITING && ( found->made.data || found->state == held_state::FAILED ) ) {

		found->state = held_state::WAITING;
		holding_now.list->waiting.push ( found );
		holding_now.more.wake_one ( );

	}

}

int64_t content::holding_changes ( ) {

	return holding_now.changes.load ( );

}

void content::holding_grace ( int64_t nanoseconds ) {

	os::lock_hold hold ( holding_now.lock );

	holding_now.grace = stock::max ( nanoseconds, static_cast < int64_t > ( 0 ) );

}

void content::holding_part ( held_file& one, const void* owner, int64_t now ) {

	for ( int32_t i = one.owners.count ( ) - 1; i >= 0; i-- )
		if ( one.owners [ i ] == owner )
			one.owners.remove_fast ( i );

	if ( one.owners.empty ( ) && one.let_go == 0 )
		one.let_go = stock::max ( now, static_cast < int64_t > ( 1 ) );

}

void content::holding_let_go ( const stock::text& path, const void* owner, int64_t now ) {

	os::lock_hold hold ( holding_now.lock );
	held_file* found = holding_now.list ? holding_find ( stock::path_normalize ( path ) ) : nullptr;

	if ( found && found->owners.has ( owner ) )
		holding_part ( *found, owner, now );

}

void content::holding_leave ( const void* owner, int64_t now ) {

	os::lock_hold hold ( holding_now.lock );

	for ( int32_t i = 0; holding_now.list && i < holding_now.list->files.count ( ); i++ )
		if ( holding_now.list->files [ i ]->owners.has ( owner ) )
			holding_part ( *holding_now.list->files [ i ], owner, now );

}

void content::holding_tick ( int64_t now ) {

	if ( !holding_now.list )
		return;

	os::lock_hold hold ( holding_now.lock );
	held_files& all = *holding_now.list;

	for ( int32_t i = all.files.count ( ) - 1; i >= 0; i-- ) {

		held_file* one = all.files [ i ];

		if ( !one->owners.empty ( ) ) {

			one->let_go = 0;

			continue;

		}

		if ( one->working || now - one->let_go < holding_now.grace )
			continue;

		for ( int32_t w = all.waiting.count ( ) - 1; w >= 0; w-- )
			if ( all.waiting [ w ] == one )
				all.waiting.remove ( w );

		for ( held_file* other : all.files )
			if ( other->owners.has ( one ) )
				holding_part ( *other, one, now );

		if ( one->made.data )
			one->kind->drop ( one->made.data );

		all.places.remove ( one->path );
		all.files.remove ( i );
		stock::destroy ( one );
		holding_now.changes.add ( 1 );

	}

}

void content::holding_stop ( ) {

	held_files* all = nullptr;

	{

		os::lock_hold hold ( holding_now.lock );

		all = holding_now.list;
		holding_now.leaving = true;
		holding_now.more.wake_all ( );

	}

	if ( all ) {

		for ( int32_t i = 0; i < all->started; i++ )
			all->workers [ i ].join ( );

		for ( held_file* one : all->files ) {

			if ( one->made.data )
				one->kind->drop ( one->made.data );

			stock::destroy ( one );

		}

		stock::destroy ( all );

	}

	os::lock_hold hold ( holding_now.lock );

	holding_now.list = nullptr;
	holding_now.leaving = false;
	holding_now.changes.add ( 1 );

}