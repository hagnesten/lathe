#include "gpu/timing/timing.h"
#include "gpu/device/device.h"
#include "gpu/frames/frames.h"
#include "gpu/pipelines/pipelines.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

static_assert ( GPU_TIMING_SLOTS == GPU_FRAMES_IN_FLIGHT );

bool gpu::timing_want ( device on, bool wanted, stock::text& why, timing_asker by ) {

	device_record* record = device_find ( on );

	if ( !record ) {

		why = stock::text ( "there is no graphics device" );

		return false;

	}

	timing_state& state = record->timing;

	if ( !wanted ) {

		state.askers &= ~static_cast < uint32_t > ( by );
		state.wanted = state.askers != 0;

		return true;

	}

	if ( !record->feature.timestamps ) {

		state.note = stock::text ( "this graphics card writes no timestamps, so passes cannot be timed on it" );

	} else if ( !record->calls->timestamps_ready || !record->calls->timestamps_ready ( record->native, why ) ) {

		state.note = why.empty ( ) ? stock::text ( "this graphics device cannot time passes" ) : why;

	} else {

		state.askers |= static_cast < uint32_t > ( by );
		state.wanted = true;
		state.usable = true;
		state.note = stock::text ( );

		return true;

	}

	state.askers = 0;
	state.wanted = false;
	state.usable = false;
	why = state.note;

	return false;

}

bool gpu::timing_wanted ( device on ) {

	device_record* record = device_find ( on );

	return record && record->timing.wanted;

}

void gpu::timing_begin ( commands list, const char* name ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );

	if ( !record || !found )
		return;

	int32_t depth = found->timing_depth++;

	if ( depth >= GPU_TIMING_DEPTH )
		return;

	found->timing_open [ depth ] = -1;

	if ( !record->timing.wanted )
		return;

	int32_t slot = frame_slot ( found->frame );
	timing_slot& into = record->timing.slots [ slot ];

	if ( into.entries.count ( ) >= GPU_TIMINGS_MOST )
		return;

	int32_t index = into.entries.count ( ) * 2;

	if ( !record->calls->timestamp_write ( record->native, found->native, slot, index ) )
		return;

	timing_entry made;
	const char* from = name && name [ 0 ] ? name : "pass";
	int32_t length = stock::min ( stock::length ( from ), GPU_TIMING_NAME - 1 );

	stock::bytes_copy ( made.name, from, length );
	made.name [ length ] = 0;
	made.begin = index;
	made.depth = depth;
	into.entries.push ( made );
	into.frame = found->frame;
	found->timing_open [ depth ] = into.entries.count ( ) - 1;

}

void gpu::timing_end ( commands list ) {

	device_record* record = device_only ( );
	commands_record* found = commands_find ( list );

	if ( !record || !found || found->timing_depth <= 0 )
		return;

	int32_t depth = --found->timing_depth;

	if ( depth >= GPU_TIMING_DEPTH || found->timing_open [ depth ] < 0 || !record->timing.wanted )
		return;

	int32_t slot = frame_slot ( found->frame );
	timing_slot& into = record->timing.slots [ slot ];
	int32_t chosen = found->timing_open [ depth ];

	if ( chosen >= into.entries.count ( ) )
		return;

	timing_entry& entry = into.entries [ chosen ];

	if ( record->calls->timestamp_write ( record->native, found->native, slot, entry.begin + 1 ) )
		entry.end = entry.begin + 1;

}

bool gpu::timing_take ( device on, timing_frame& out ) {

	device_record* record = device_find ( on );

	if ( !record || !record->timing.fresh )
		return false;

	out = record->timing.done;
	record->timing.fresh = false;

	return true;

}

const gpu::timing_frame* gpu::timing_last ( device on ) {

	device_record* record = device_find ( on );

	return record && record->timing.done.frame > 0 ? &record->timing.done : nullptr;

}

bool gpu::timing_flush ( device on, timing_frame& out ) {

	device_record* record = device_find ( on );

	if ( !record || record->in_frame )
		return false;

	record->calls->wait_idle ( record->native );

	int32_t order [ GPU_TIMING_SLOTS ] = { };

	for ( int32_t i = 0; i < GPU_TIMING_SLOTS; i++ )
		order [ i ] = i;

	if ( GPU_TIMING_SLOTS == 2 && record->timing.slots [ 0 ].frame > record->timing.slots [ 1 ].frame ) {

		order [ 0 ] = 1;
		order [ 1 ] = 0;

	}

	for ( int32_t i = 0; i < GPU_TIMING_SLOTS; i++ ) {

		timing_resolve ( *record, order [ i ] );
		record->timing.slots [ order [ i ] ].entries.clear ( );

	}

	return timing_take ( on, out );

}

void gpu::timing_settle ( device_record& record, int32_t slot ) {

	timing_resolve ( record, slot );
	record.timing.slots [ slot ].entries.clear ( );
	record.timing.slots [ slot ].frame = record.frame;

}

void gpu::timing_resolve ( device_record& record, int32_t slot ) {

	timing_state& state = record.timing;
	timing_slot& from = state.slots [ slot ];

	if ( from.entries.empty ( ) || from.frame == 0 || !record.calls->timestamps_read )
		return;

	int32_t count = from.entries.count ( ) * 2;

	state.stamps.fill ( count, 0 );

	if ( !record.calls->timestamps_read ( record.native, slot, count, state.stamps.data ( ) ) )
		return;

	double period = record.limit.timestamp_nanoseconds > 0.0 ? record.limit.timestamp_nanoseconds : 1.0;
	uint64_t first = ~0ull;

	for ( const timing_entry& entry : from.entries )
		if ( entry.begin >= 0 && entry.end >= 0 && state.stamps [ entry.begin ] < first )
			first = state.stamps [ entry.begin ];

	state.done.frame = from.frame;
	state.done.passes.clear ( );

	for ( const timing_entry& entry : from.entries ) {

		if ( entry.begin < 0 || entry.end < 0 )
			continue;

		uint64_t began = state.stamps [ entry.begin ];
		uint64_t ended = state.stamps [ entry.end ];
		timing_pass made;

		stock::bytes_copy ( made.name, entry.name, GPU_TIMING_NAME );
		made.start = began >= first ? static_cast < int64_t > ( static_cast < double > ( began - first ) * period ) : 0;
		made.length = ended >= began ? static_cast < int64_t > ( static_cast < double > ( ended - began ) * period ) : 0;
		made.depth = entry.depth;
		state.done.passes.push ( made );

	}

	state.fresh = true;

}

void gpu::timing_counted ( device_record& record ) {

	timing_state& state = record.timing;

	state.ended_draws = state.draws;
	state.ended_triangles = state.triangles;
	state.ended_frame = record.frame;
	state.draws = 0;
	state.triangles = 0;

}

void gpu::timing_draw ( device_record& record, const commands_record& found, int64_t vertices, int64_t instances ) {

	timing_state& state = record.timing;
	const pipeline_record* bound = record.pipelines.find ( found.bound.value );

	state.draws++;

	if ( !bound || vertices <= 0 || instances <= 0 )
		return;

	if ( bound->desc.shape == topology::TRIANGLES )
		state.triangles += vertices / 3 * instances;
	else if ( bound->desc.shape == topology::TRIANGLE_STRIP && vertices > 2 )
		state.triangles += ( vertices - 2 ) * instances;

}

bool gpu::frame_counts ( device on, uint64_t& frame, int64_t& draws, int64_t& triangles ) {

	device_record* record = device_find ( on );

	if ( !record )
		return false;

	frame = record->timing.ended_frame;
	draws = record->timing.ended_draws;
	triangles = record->timing.ended_triangles;

	return true;

}