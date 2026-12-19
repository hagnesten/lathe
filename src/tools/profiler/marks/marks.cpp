#include "tools/profiler/marks/marks.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "os/time/clock/clock.h"
#include "os/threading/threads/threads.h"
#include "os/threading/thread_storage/thread_storage.h"

constinit tools::marks_state tools::marks_now;

bool tools::marks_start ( ) {

	stock::spin_hold hold ( marks_now.lanes_lock );

	if ( marks_now.started )
		return false;

	marks_now.names = stock::create < mark_names > ( stock::memory_tag::PROFILER );
	marks_now.lane_count.store ( 0 );
	marks_now.lost.store ( 0 );
	marks_now.generation.add ( 1 );
	marks_now.started = true;

	return true;

}

void tools::marks_stop ( ) {

	marks_now.recording.store ( 0 );

	stock::spin_hold hold ( marks_now.lanes_lock );

	if ( !marks_now.started )
		return;

	marks_now.generation.add ( 1 );
	marks_now.started = false;

	int32_t count = marks_now.lane_count.load ( );

	for ( int32_t i = 0; i < count; i++ ) {

		mark_lane* lane = marks_now.lanes [ i ];

		if ( !lane )
			continue;

		stock::release ( lane->events );
		stock::destroy ( lane );
		marks_now.lanes [ i ] = nullptr;

	}

	marks_now.lane_count.store ( 0 );
	stock::spin_hold names ( marks_now.names_lock );
	stock::destroy ( marks_now.names );
	marks_now.names = nullptr;

}

void tools::marks_record ( bool on ) {

	marks_now.recording.store ( on && marks_now.started ? 1 : 0 );

}

bool tools::marks_started ( ) {

	return marks_now.started;

}

uint32_t tools::marks_generation ( ) {

	return marks_now.generation.load_relaxed ( );

}

tools::mark_lane* tools::marks_lane ( ) {

	os::thread_block& block = os::thread_block_now ( );
	uint32_t now = marks_now.generation.load_relaxed ( );

	if ( block.marks_generation == now )
		return static_cast < mark_lane* > ( block.marks );

	mark_lane* made = marks_lane_make ( now );

	block.marks = made;
	block.marks_generation = now;

	return made;

}

tools::mark_lane* tools::marks_lane_make ( uint32_t generation ) {

	stock::text named = os::thread_name ( );
	stock::spin_hold hold ( marks_now.lanes_lock );

	if ( !marks_now.started || marks_now.generation.load ( ) != generation )
		return nullptr;

	int32_t count = marks_now.lane_count.load ( );

	if ( count >= MARKS_LANES_MOST ) {

		marks_now.lost.add ( 1 );

		return nullptr;

	}

	mark_lane* lane = stock::create < mark_lane > ( stock::memory_tag::PROFILER );

	lane->events = static_cast < mark_event* > ( stock::allocate ( static_cast < int64_t > ( MARKS_LANE_ROOM ) * static_cast < int64_t > ( sizeof ( mark_event ) ), stock::memory_tag::PROFILER ) );

	if ( !lane->events ) {

		stock::destroy ( lane );

		return nullptr;

	}

	lane->thread = os::thread_id ( );
	lane->index = count;

	int32_t length = stock::min ( named.size ( ), MARKS_NAME_ROOM - 1 );

	stock::bytes_copy ( lane->name, named.get ( ), length );
	lane->name [ length ] = 0;
	marks_now.lanes [ count ] = lane;
	marks_now.lane_count.store ( count + 1 );

	return lane;

}

bool tools::marks_room ( const mark_lane& lane, int32_t wanted ) {

	int64_t used = lane.head.load_relaxed ( ) - lane.tail.load_acquire ( );

	return MARKS_LANE_ROOM - used >= wanted;

}

void tools::marks_put ( mark_lane& lane, int64_t at, const char* name, uint8_t kind, uint8_t group, uint32_t value ) {

	int64_t head = lane.head.load_relaxed ( );
	mark_event& slot = lane.events [ head & ( MARKS_LANE_ROOM - 1 ) ];

	slot.at = at;
	slot.name = name;
	slot.value = value;
	slot.kind = kind;
	slot.group = group;
	lane.head.store_release ( head + 1 );

}

void tools::marks_begin ( const char* name, mark_group group, uint32_t value ) {

	mark_lane* lane = marks_lane ( );

	if ( !lane )
		return;

	int32_t depth = lane->depth++;

	if ( lane->dropping >= 0 ) {

		lane->dropped.add ( 1 );

		return;

	}

	if ( !marks_room ( *lane, depth + 2 ) ) {

		lane->dropping = depth;
		lane->dropped.add ( 1 );

		return;

	}

	marks_put ( *lane, os::clock_now ( ), name ? name : "", MARKS_BEGIN, static_cast < uint8_t > ( group ), value );

}

void tools::marks_end ( ) {

	mark_lane* lane = marks_lane ( );

	if ( !lane || lane->depth <= 0 )
		return;

	int32_t depth = --lane->depth;

	if ( lane->dropping >= 0 ) {

		if ( depth == lane->dropping )
			lane->dropping = -1;

		return;

	}

	marks_put ( *lane, os::clock_now ( ), nullptr, MARKS_END, 0, 0 );

}

const char* tools::marks_name ( const char* text, int32_t size ) {

	if ( !text || size <= 0 )
		return "";

	size = stock::min ( size, MARKS_NAME_MOST );

	stock::spin_hold hold ( marks_now.names_lock );

	if ( !marks_now.names )
		return "";

	stock::text key ( text, size );
	stock::table < stock::text, int32_t >& known = marks_now.names->known;
	int32_t at = known.index_of ( key );

	if ( at < 0 )
		at = known.add_new ( key, 0 );

	return known.keys [ at ].get ( );

}

const char* tools::marks_name_cached ( const stock::text& text, const char*& cached, uint32_t& generation ) {

	uint32_t now = marks_now.generation.load_relaxed ( );

	if ( cached && generation == now )
		return cached;

	cached = marks_name ( text.get ( ), text.size ( ) );
	generation = now;

	return cached;

}

const char* tools::marks_text ( const stock::text& text ) {

	return marks_on ( ) ? marks_name ( text.get ( ), text.size ( ) ) : "";

}

int32_t tools::marks_lanes ( ) {

	return marks_now.lane_count.load_acquire ( );

}

const tools::mark_lane* tools::marks_lane_at ( int32_t index ) {

	if ( index < 0 || index >= marks_lanes ( ) )
		return nullptr;

	return marks_now.lanes [ index ];

}

int32_t tools::marks_take ( int32_t index, int64_t before, stock::list < mark_event >& out ) {

	if ( index < 0 || index >= marks_lanes ( ) || !marks_now.lanes [ index ] )
		return 0;

	mark_lane& lane = *marks_now.lanes [ index ];
	int64_t head = lane.head.load_acquire ( );
	int64_t tail = lane.tail.load_relaxed ( );
	int32_t taken = 0;

	while ( tail < head ) {

		const mark_event& one = lane.events [ tail & ( MARKS_LANE_ROOM - 1 ) ];

		if ( one.at >= before )
			break;

		out.push ( one );
		tail++;
		taken++;

	}

	lane.tail.store_release ( tail );

	return taken;

}

void tools::marks_skip ( ) {

	int32_t count = marks_lanes ( );

	for ( int32_t i = 0; i < count; i++ ) {

		mark_lane* lane = marks_now.lanes [ i ];

		if ( lane )
			lane->tail.store_release ( lane->head.load_acquire ( ) );

	}

}

int64_t tools::marks_dropped ( ) {

	int64_t total = marks_now.lost.load_relaxed ( );
	int32_t count = marks_lanes ( );

	for ( int32_t i = 0; i < count; i++ )
		if ( marks_now.lanes [ i ] )
			total += marks_now.lanes [ i ]->dropped.load_relaxed ( );

	return total;

}

const char* tools::marks_group_name ( mark_group group ) {

	const char* names [ static_cast < int32_t > ( mark_group::COUNT ) ] = { "code", "editor", "tick", "phase", "system", "pass", "load", "wait" };
	int32_t at = static_cast < int32_t > ( group );

	return at >= 0 && at < static_cast < int32_t > ( mark_group::COUNT ) ? names [ at ] : "code";

}