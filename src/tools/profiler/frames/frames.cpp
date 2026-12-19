#include "tools/profiler/frames/frames.h"
#include "stock/strings/writer/writer.h"
#include "stock/essentials/basics/basics.h"
#include "os/time/clock/clock.h"
#include "os/threading/threads/threads.h"

bool tools::capture_start ( profile_capture& into, int32_t room ) {

	capture_reset ( into, room );

	if ( !marks_started ( ) ) {

		if ( !marks_start ( ) )
			return false;

		into.owns_marks = true;

	}

	marks_skip ( );
	into.main_thread = os::thread_id ( );
	into.frame_start = os::clock_now ( );
	into.recording = true;
	marks_record ( true );

	return true;

}

void tools::capture_stop ( profile_capture& into ) {

	if ( into.recording || into.owns_marks )
		marks_record ( false );

	into.recording = false;
	into.frame_start = -1;

	for ( capture_lane& lane : into.lanes )
		lane.open.clear ( );

	into.pointers.clear ( );

	if ( into.owns_marks ) {

		marks_stop ( );
		into.owns_marks = false;

	}

}

void tools::capture_pause ( profile_capture& into ) {

	if ( !into.recording )
		return;

	marks_record ( false );
	into.recording = false;
	into.frame_start = -1;

}

bool tools::capture_resume ( profile_capture& into ) {

	if ( into.recording )
		return true;

	if ( into.opened_file || into.room <= 0 || into.frames.count ( ) != into.room )
		return capture_start ( into, into.room > 0 ? into.room : FRAMES_RING );

	if ( !marks_started ( ) ) {

		if ( !marks_start ( ) )
			return false;

		into.owns_marks = true;
		into.pointers.clear ( );

	}

	marks_skip ( );

	for ( capture_lane& lane : into.lanes )
		lane.open.clear ( );

	into.main_thread = os::thread_id ( );
	into.frame_start = os::clock_now ( );
	into.recording = true;
	marks_record ( true );

	return true;

}

void tools::capture_clear ( profile_capture& into ) {

	bool was = into.recording;

	capture_reset ( into, into.room );

	if ( !was )
		return;

	marks_skip ( );
	into.main_thread = os::thread_id ( );
	into.frame_start = os::clock_now ( );
	into.recording = true;

}

void tools::capture_reset ( profile_capture& into, int32_t room ) {

	room = stock::clamp ( room, 2, FRAMES_RING_MOST );
	into.frames.clear ( );
	into.frames.resize ( room );
	into.room = room;
	into.first = 0;
	into.used = 0;
	into.numbered = 0;
	into.names.clear ( );
	into.named.clear ( );
	into.pointers.clear ( );
	into.pointers_generation = 0;
	into.lanes.clear ( );
	into.tags = stock::min ( static_cast < int32_t > ( stock::memory_tag::COUNT ), FRAMES_TAGS );
	into.tag_names.clear ( );

	for ( int32_t t = 0; t < into.tags; t++ )
		into.tag_names.push ( stock::text ( stock::memory_tag_name ( static_cast < stock::memory_tag > ( t ) ) ) );

	into.frame_start = -1;
	into.opened_file = false;
	into.dropped = 0;
	into.gpu_note = stock::text ( "No graphics card timings yet: they arrive a frame or two after the frame is drawn" );
	into.network_note = stock::text ( "No networked game played in this frame; Play over the network (play_network) to see its traffic" );

}

int32_t tools::capture_name ( profile_capture& into, const char* text ) {

	stock::text key ( text ? text : "" );
	int32_t at = into.named.index_of ( key );

	if ( at >= 0 )
		return into.named.values [ at ];

	int32_t made = into.names.count ( );

	into.names.push ( key );
	into.named.add_new ( key, made );

	return made;

}

int32_t tools::capture_name_of ( profile_capture& into, const char* pointer ) {

	uint32_t now = marks_generation ( );

	if ( into.pointers_generation != now ) {

		into.pointers.clear ( );
		into.pointers_generation = now;

	}

	uint64_t key = reinterpret_cast < uint64_t > ( pointer );
	int32_t* known = into.pointers.find ( key );

	if ( known )
		return *known;

	int32_t made = capture_name ( into, pointer );

	into.pointers.set ( key, made );

	return made;

}

int32_t tools::capture_lane_of ( profile_capture& into, int32_t source ) {

	for ( int32_t i = 0; i < into.lanes.count ( ); i++ )
		if ( into.lanes [ i ].source == source )
			return i;

	const mark_lane* from = marks_lane_at ( source );
	capture_lane made;
	stock::writer named;

	made.source = source;
	made.thread = from ? from->thread : 0;

	if ( from && from->thread == into.main_thread )
		named.add ( "main" );
	else if ( from && from->name [ 0 ] )
		named.add ( from->name );
	else
		named.add ( "thread " ).natural ( made.thread );

	made.name = named.take ( );
	into.lanes.push ( made );

	return into.lanes.count ( ) - 1;

}

tools::profile_frame& tools::capture_push ( profile_capture& into ) {

	int32_t at = 0;

	if ( into.used < into.room ) {

		at = ( into.first + into.used ) % into.room;
		into.used++;

	} else {

		at = into.first;
		into.first = ( into.first + 1 ) % into.room;

	}

	profile_frame& made = into.frames [ at ];

	made.number = 0;
	made.start = 0;
	made.length = 0;
	made.counts = profile_counts ( );
	made.gpu_done = false;
	made.gpu_length = 0;
	made.marks.clear ( );
	made.passes.clear ( );

	for ( int32_t t = 0; t < FRAMES_TAGS; t++ ) {

		made.memory [ t ] = 0;
		made.blocks [ t ] = 0;

	}

	return made;

}

bool tools::capture_frame ( profile_capture& into, const profile_counts& counts ) {

	if ( !into.recording || into.frame_start < 0 || into.frames.count ( ) != into.room )
		return false;

	int64_t end = os::clock_now ( );

	while ( os::clock_now ( ) <= end )
		stock::cpu_rest ( );

	mark_scope collecting ( "profiler collecting", mark_group::EDITOR );
	int64_t start = into.frame_start;
	profile_frame& frame = capture_push ( into );

	frame.number = ++into.numbered;
	frame.start = start;
	frame.length = end - start;
	frame.counts = counts;

	int32_t sources = marks_lanes ( );

	for ( int32_t s = 0; s < sources; s++ )
		capture_lane_take ( into, capture_lane_of ( into, s ), frame, start, end );

	frame.counts.ticks = 0;

	for ( const profile_mark& mark : frame.marks )
		if ( mark.group == static_cast < uint8_t > ( mark_group::TICK ) && ( mark.flags & FRAMES_BEGAN_BEFORE ) == 0 )
			frame.counts.ticks++;

	capture_memory ( into, frame );
	into.dropped = marks_dropped ( );
	into.frame_start = end;

	return true;

}

void tools::capture_lane_take ( profile_capture& into, int32_t lane, profile_frame& frame, int64_t start, int64_t end ) {

	capture_lane& mine = into.lanes [ lane ];

	into.taken.clear ( );
	marks_take ( mine.source, end + 1, into.taken );

	for ( const mark_event& one : into.taken ) {

		if ( one.kind == MARKS_BEGIN ) {

			capture_open opened;

			opened.start = one.at;
			opened.name = capture_name_of ( into, one.name );
			opened.value = one.value;
			opened.group = one.group;
			mine.open.push ( opened );

			continue;

		}

		if ( mine.open.empty ( ) )
			continue;

		capture_open closed = mine.open.back ( );

		mine.open.pop ( );

		uint32_t flags = closed.start < start ? FRAMES_BEGAN_BEFORE : 0u;

		capture_close_mark ( into, frame, lane, closed, mine.open.count ( ), stock::max ( closed.start, start ), stock::max ( one.at, start ), flags );

	}

	for ( int32_t i = 0; i < mine.open.count ( ); i++ ) {

		capture_open& still = mine.open [ i ];
		int64_t from = stock::max ( still.start, start );
		int64_t inner = i + 1 < mine.open.count ( ) ? end - stock::max ( mine.open [ i + 1 ].start, start ) : 0;
		profile_mark made;

		made.start = from - start;
		made.length = end - from;
		made.self = stock::max < int64_t > ( 0, made.length - still.children - inner );
		made.name = still.name;
		made.lane = static_cast < int16_t > ( lane );
		made.depth = static_cast < uint8_t > ( stock::min ( i, 255 ) );
		made.group = still.group;
		made.value = still.value;
		made.flags = FRAMES_ENDS_AFTER | ( still.start < start ? FRAMES_BEGAN_BEFORE : 0u );
		frame.marks.push ( made );
		still.children = 0;

	}

}

void tools::capture_close_mark ( profile_capture& into, profile_frame& frame, int32_t lane, const capture_open& open, int32_t depth, int64_t start, int64_t end, uint32_t flags ) {

	capture_lane& mine = into.lanes [ lane ];
	profile_mark made;

	made.start = start - frame.start;
	made.length = stock::max < int64_t > ( 0, end - start );
	made.self = stock::max < int64_t > ( 0, made.length - open.children );
	made.name = open.name;
	made.lane = static_cast < int16_t > ( lane );
	made.depth = static_cast < uint8_t > ( stock::min ( depth, 255 ) );
	made.group = open.group;
	made.value = open.value;
	made.flags = flags;
	frame.marks.push ( made );

	if ( !mine.open.empty ( ) )
		mine.open.back ( ).children += made.length;

}

bool tools::capture_gpu ( profile_capture& into, uint64_t gpu_frame, const gpu_pass_in* passes, int32_t count ) {

	if ( gpu_frame == 0 )
		return false;

	for ( int32_t i = into.used - 1; i >= 0; i-- ) {

		profile_frame& frame = *capture_at ( into, i );

		if ( frame.counts.gpu_frame != gpu_frame )
			continue;

		frame.passes.clear ( );
		frame.gpu_length = 0;

		for ( int32_t p = 0; p < count; p++ ) {

			profile_pass made;

			made.start = stock::max < int64_t > ( 0, passes [ p ].start );
			made.length = stock::max < int64_t > ( 0, passes [ p ].length );
			made.name = capture_name ( into, passes [ p ].name );
			made.depth = stock::max ( 0, passes [ p ].depth );
			frame.passes.push ( made );
			frame.gpu_length = stock::max ( frame.gpu_length, made.start + made.length );

		}

		frame.gpu_done = true;

		return true;

	}

	return false;

}

void tools::capture_memory ( profile_capture& into, profile_frame& frame ) {

	for ( int32_t t = 0; t < into.tags; t++ ) {

		stock::memory_use used = stock::memory_used ( static_cast < stock::memory_tag > ( t ) );

		frame.memory [ t ] = used.bytes;
		frame.blocks [ t ] = used.blocks;

	}

}

int32_t tools::capture_count ( const profile_capture& of ) {

	return of.used;

}

const tools::profile_frame* tools::capture_at ( const profile_capture& of, int32_t index ) {

	if ( index < 0 || index >= of.used || of.room <= 0 || of.frames.count ( ) != of.room )
		return nullptr;

	return &of.frames [ ( of.first + index ) % of.room ];

}

tools::profile_frame* tools::capture_at ( profile_capture& of, int32_t index ) {

	if ( index < 0 || index >= of.used || of.room <= 0 || of.frames.count ( ) != of.room )
		return nullptr;

	return &of.frames [ ( of.first + index ) % of.room ];

}

int32_t tools::capture_find ( const profile_capture& of, uint64_t number ) {

	for ( int32_t i = 0; i < of.used; i++ )
		if ( capture_at ( of, i )->number == number )
			return i;

	return -1;

}

const char* tools::capture_name_text ( const profile_capture& of, int32_t name ) {

	return name >= 0 && name < of.names.count ( ) ? of.names [ name ].get ( ) : "";

}

const char* tools::capture_lane_name ( const profile_capture& of, int32_t lane ) {

	if ( lane == FRAMES_GPU_LANE )
		return "graphics card";

	return lane >= 0 && lane < of.lanes.count ( ) ? of.lanes [ lane ].name.get ( ) : "";

}