#include "tests/profiler_tests/profiler_tests.h"
#include "tools/profiler/marks/marks.h"
#include "tools/profiler/summary/summary.h"
#include "jobs/pool/pool.h"
#include "os/threading/threads/threads.h"
#include "os/time/clock/clock.h"
#include "stock/strings/writer/writer.h"

void tests::profiler_wait ( int64_t nanoseconds ) {

	int64_t until = os::clock_now ( ) + nanoseconds;

	while ( os::clock_now ( ) < until )
		stock::cpu_rest ( );

}

void tests::profiler_worker ( void* given ) {

	profiler_crew& crew = *static_cast < profiler_crew* > ( given );

	while ( crew.go.load ( ) == 0 )
		os::thread_yield ( );

	{

		tools::mark_scope working ( "worker", tools::mark_group::CODE );
		tools::mark_scope step ( "step", tools::mark_group::CODE );

		profiler_wait ( 300000 );

	}

	crew.done.add ( 1 );

}

void tests::profiler_system ( world::system_context& context ) {

	profiler_spin& spin = *static_cast < profiler_spin* > ( context.record->given );

	profiler_wait ( spin.nanoseconds );

}

const tools::profile_mark* tests::profiler_find ( const tools::profile_capture& capture, const tools::profile_frame& frame, const char* name, int32_t skip ) {

	for ( const tools::profile_mark& mark : frame.marks )
		if ( stock::equal ( tools::capture_name_text ( capture, mark.name ), name ) && skip-- == 0 )
			return &mark;

	return nullptr;

}

int32_t tests::profiler_find_index ( const tools::profile_capture& capture, const tools::profile_frame& frame, const char* name ) {

	for ( int32_t i = 0; i < frame.marks.count ( ); i++ )
		if ( stock::equal ( tools::capture_name_text ( capture, frame.marks [ i ].name ), name ) )
			return i;

	return -1;

}

int32_t tests::profiler_count ( const tools::profile_capture& capture, const tools::profile_frame& frame, const char* name ) {

	int32_t count = 0;

	for ( const tools::profile_mark& mark : frame.marks )
		count += stock::equal ( tools::capture_name_text ( capture, mark.name ), name ) ? 1 : 0;

	return count;

}

void tests::profiler_marks_nest_and_time_across_threads ( check& report ) {

	tools::profile_capture capture;

	{

		tools::mark_scope idle ( "idle", tools::mark_group::CODE );

		report.expect ( !idle.live && !tools::marks_on ( ) && tools::marks_lanes ( ) == 0, "a marker while nothing records does nothing and makes no lane" );

	}

	if ( !report.expect ( tools::capture_start ( capture, 16 ) && tools::marks_on ( ), "a capture starts the markers" ) )
		return;

	profiler_crew crew;
	os::thread threads [ PROFILER_TESTS_THREADS ];
	const char* names [ PROFILER_TESTS_THREADS ] = { "profile worker 0", "profile worker 1", "profile worker 2" };
	bool started = true;

	for ( int32_t i = 0; i < PROFILER_TESTS_THREADS; i++ ) {

		os::thread_settings how;

		how.name = names [ i ];
		started = threads [ i ].start ( profiler_worker, &crew, how ) && started;

	}

	{

		tools::mark_scope outer ( "outer", tools::mark_group::CODE );

		profiler_wait ( 1000000 );

		{

			tools::mark_scope inner ( "inner", tools::mark_group::CODE );

			profiler_wait ( 2000000 );

		}

		crew.go.store ( 1 );

		while ( started && crew.done.load ( ) < PROFILER_TESTS_THREADS )
			os::thread_yield ( );

	}

	for ( int32_t i = 0; i < PROFILER_TESTS_THREADS; i++ )
		threads [ i ].join ( );

	tools::profile_counts counts;

	report.expect ( started && tools::capture_frame ( capture, counts ) && tools::capture_count ( capture ) == 1, "three workers ran and the frame closed" );

	const tools::profile_frame* frame = tools::capture_at ( capture, 0 );

	if ( !report.expect ( frame != nullptr, "the frame is kept" ) ) {

		tools::capture_stop ( capture );

		return;

	}

	const tools::profile_mark* outer = profiler_find ( capture, *frame, "outer", 0 );
	const tools::profile_mark* inner = profiler_find ( capture, *frame, "inner", 0 );

	if ( report.expect ( outer && inner, "the main thread's markers are in the frame" ) ) {

		report.expect ( outer->lane == inner->lane && stock::equal ( tools::capture_lane_name ( capture, outer->lane ), "main" ), "on the main thread's lane" );
		report.expect ( outer->depth == 0 && inner->depth == 1 && inner->start >= outer->start && inner->start + inner->length <= outer->start + outer->length, "the inner marker nests inside the outer one" );
		report.expect ( inner->length >= 2000000 && outer->length >= 3000000 && outer->length < frame->length + 1, "and they time what ran inside them" );
		report.expect ( outer->self == outer->length - inner->length && inner->self == inner->length, "self time is the time not spent in markers inside" );

	}

	int32_t workers = 0;
	bool apart = true;
	bool named = true;
	bool nested = true;

	for ( int32_t i = 0; i < profiler_count ( capture, *frame, "worker" ); i++ ) {

		const tools::profile_mark* one = profiler_find ( capture, *frame, "worker", i );
		const tools::profile_mark* step = profiler_find ( capture, *frame, "step", i );

		workers++;
		apart = apart && outer && one->lane != outer->lane;

		for ( int32_t j = 0; j < i; j++ )
			apart = apart && profiler_find ( capture, *frame, "worker", j )->lane != one->lane;

		named = named && stock::text ( tools::capture_lane_name ( capture, one->lane ) ).starts ( "profile worker" );
		nested = nested && step && step->depth == 1 && one->depth == 0 && step->length >= 300000;

	}

	report.expect ( workers == PROFILER_TESTS_THREADS && apart && named, "each worker thread records on a lane of its own, named after the thread" );
	report.expect ( nested, "with its markers nesting on that lane" );
	report.expect ( frame->memory [ static_cast < int32_t > ( stock::memory_tag::PROFILER ) ] > 0, "the frame samples memory by tag, the profiler's own lanes among it" );

	{

		tools::mark_scope spanning ( "spanning", tools::mark_group::CODE );

		profiler_wait ( 500000 );
		tools::capture_frame ( capture, counts );
		profiler_wait ( 500000 );

	}

	tools::capture_frame ( capture, counts );

	const tools::profile_mark* before = profiler_find ( capture, *tools::capture_at ( capture, 1 ), "spanning", 0 );
	const tools::profile_mark* after = profiler_find ( capture, *tools::capture_at ( capture, 2 ), "spanning", 0 );
	stock::list < tools::summary_row > rows;

	int32_t spanning_calls = -1;

	tools::summary_rows ( *tools::capture_at ( capture, 2 ), SUMMARY_ALL_LANES, rows );

	for ( const tools::summary_row& row : rows )
		if ( stock::equal ( tools::capture_name_text ( capture, row.name ), "spanning" ) )
			spanning_calls = row.calls;

	report.expect ( before && after && ( before->flags & FRAMES_ENDS_AFTER ) && ( after->flags & FRAMES_BEGAN_BEFORE ) && before->start + before->length == tools::capture_at ( capture, 1 )->length && after->start == 0, "a marker open across a frame's end is cut at the edge in both frames" );
	report.expect ( spanning_calls == 0, "and the call is counted in the frame it began in" );

	tools::capture_stop ( capture );
	report.expect ( !tools::marks_on ( ) && !tools::marks_started ( ) && tools::marks_lanes ( ) == 0, "stopping the capture stops the markers and frees their lanes" );

}

void tests::profiler_records_systems_each_tick ( check& report ) {

	world::world game;
	world::schedule plan;
	tools::profile_capture capture;
	profiler_spin spins [ 3 ];
	const char* names [ 3 ] = { "lathe_move", "lathe_turn", "lathe_hit" };
	jobs::pool workers;

	world::world_start ( game );

	for ( int32_t i = 0; i < 3; i++ ) {

		world::system_record record;

		spins [ i ].nanoseconds = 50000 * ( i + 1 );
		record.name = stock::text ( names [ i ] );
		record.when = world::phase::TICK;
		record.run = profiler_system;
		record.given = &spins [ i ];
		world::schedule_add ( plan, record );

	}

	if ( !report.expect ( tools::capture_start ( capture, 8 ), "a capture starts" ) )
		return;

	bool ticked = world::schedule_tick ( plan, game, nullptr ) && world::schedule_tick ( plan, game, nullptr );
	tools::profile_counts counts;

	tools::capture_frame ( capture, counts );

	const tools::profile_frame* frame = tools::capture_at ( capture, 0 );
	bool counted = frame != nullptr;
	bool inside = frame != nullptr;

	for ( int32_t i = 0; frame && i < 3; i++ ) {

		counted = counted && profiler_count ( capture, *frame, names [ i ] ) == 2;

		for ( int32_t k = 0; k < 2; k++ ) {

			const tools::profile_mark* one = profiler_find ( capture, *frame, names [ i ], k );

			inside = inside && one && one->group == static_cast < uint8_t > ( tools::mark_group::SYSTEM ) && one->depth == 1 && one->length >= spins [ i ].nanoseconds;

		}

	}

	report.expect ( ticked && counted, "every system is marked once a tick, by its name" );
	report.expect ( inside && frame && profiler_count ( capture, *frame, "tick" ) == 2 && profiler_find ( capture, *frame, "tick", 0 )->group == static_cast < uint8_t > ( tools::mark_group::PHASE ), "inside a marker for the phase it runs in" );

	stock::list < tools::summary_row > rows;

	if ( frame ) {

		tools::summary_rows ( *frame, SUMMARY_ALL_LANES, rows );

		for ( int32_t i = rows.count ( ) - 1; i >= 0; i-- )
			if ( rows [ i ].group != static_cast < uint8_t > ( tools::mark_group::SYSTEM ) )
				rows.remove ( i );

		tools::summary_sort ( capture, rows, SUMMARY_TOTAL, true );

	}

	int32_t summed = 0;
	bool falling = true;

	for ( int32_t i = 0; i < rows.count ( ); i++ ) {

		falling = falling && ( i == 0 || rows [ i - 1 ].total >= rows [ i ].total );

		for ( int32_t k = 0; k < 3; k++ )
			if ( stock::equal ( tools::capture_name_text ( capture, rows [ i ].name ), names [ k ] ) && rows [ i ].calls == 2 && rows [ i ].total >= 2 * spins [ k ].nanoseconds && rows [ i ].self == rows [ i ].total )
				summed++;

	}

	report.expect ( rows.count ( ) == 3 && summed == 3, "the table sums every system's calls, self and total time" );
	report.expect ( falling, "costliest first" );

	tools::summary_sort ( capture, rows, SUMMARY_NAME, false );
	report.expect ( rows.count ( ) == 3 && stock::equal ( tools::capture_name_text ( capture, rows [ 0 ].name ), "lathe_hit" ) && stock::equal ( tools::capture_name_text ( capture, rows [ 2 ].name ), "lathe_turn" ), "and sorts by name too" );

	report.expect ( workers.start ( 4 ), "a pool of four starts" );
	ticked = world::schedule_tick ( plan, game, &workers ) && world::schedule_tick ( plan, game, &workers );
	workers.stop ( );
	tools::capture_frame ( capture, counts );
	frame = tools::capture_at ( capture, 1 );
	counted = frame != nullptr;

	for ( int32_t i = 0; frame && i < 3; i++ )
		counted = counted && profiler_count ( capture, *frame, names [ i ] ) == 2;

	report.expect ( ticked && counted, "systems run as jobs on the pool are marked on whichever thread ran them" );

	tools::capture_stop ( capture );

}

void tests::profiler_ring_wraps_pauses_and_resumes ( check& report ) {

	tools::profile_capture capture;
	tools::profile_counts counts;

	if ( !report.expect ( tools::capture_start ( capture, 5 ), "a capture of five frames starts" ) )
		return;

	for ( int32_t i = 0; i < 12; i++ ) {

		{

			tools::mark_scope work ( "frame work", tools::mark_group::CODE );

		}

		tools::capture_frame ( capture, counts );

	}

	report.expect ( tools::capture_count ( capture ) == 5 && tools::capture_at ( capture, 0 )->number == 8 && tools::capture_at ( capture, 4 )->number == 12, "after twelve frames the ring keeps the newest five" );
	report.expect ( tools::capture_find ( capture, 8 ) == 0 && tools::capture_find ( capture, 7 ) < 0 && profiler_count ( capture, *tools::capture_at ( capture, 4 ), "frame work" ) == 1, "older ones are gone and each kept frame keeps its own markers" );

	tools::capture_pause ( capture );

	{

		tools::mark_scope ignored ( "while paused", tools::mark_group::CODE );

		report.expect ( !ignored.live && !tools::marks_on ( ) && !tools::capture_frame ( capture, counts ) && tools::capture_count ( capture ) == 5, "paused, nothing is recorded and the frames stay" );

	}

	report.expect ( tools::capture_resume ( capture ) && tools::marks_on ( ), "resuming records again" );

	{

		tools::mark_scope again ( "after resuming", tools::mark_group::CODE );

	}

	tools::capture_frame ( capture, counts );
	report.expect ( tools::capture_at ( capture, 4 )->number == 13 && tools::capture_at ( capture, 0 )->number == 9 && profiler_count ( capture, *tools::capture_at ( capture, 4 ), "while paused" ) == 0 && profiler_count ( capture, *tools::capture_at ( capture, 4 ), "after resuming" ) == 1, "the numbers go on where they stopped" );

	tools::capture_clear ( capture );
	report.expect ( tools::capture_count ( capture ) == 0 && capture.recording, "clearing drops the frames and keeps recording" );

	tools::capture_stop ( capture );

}

void tests::profiler_tests ( suite& into ) {

	into.add ( "profiler_marks_nest_and_time_across_threads", profiler_marks_nest_and_time_across_threads );
	into.add ( "profiler_records_systems_each_tick", profiler_records_systems_each_tick );
	into.add ( "profiler_ring_wraps_pauses_and_resumes", profiler_ring_wraps_pauses_and_resumes );

}