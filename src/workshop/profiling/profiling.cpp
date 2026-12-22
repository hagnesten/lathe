#include "workshop/profiling/profiling.h"
#include "tools/profiler/saving/saving.h"
#include "gpu/timing/timing.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/math/scalar/scalar.h"

workshop::profiling_state::~profiling_state ( ) {

	tools::capture_stop ( capture );

}

void workshop::profiling_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;
	action_argument frames = actions_argument ( "frames", argument_kind::WHOLE, "how many recent frames to keep, 2 to 4000; 300 when left out", false, nullptr );
	action_argument file = actions_argument ( "file", argument_kind::TEXT, "the capture file; a relative path is inside the project, and .profile is added when the name has no extension", true, nullptr );
	action_argument frame = actions_argument ( "frame", argument_kind::TEXT, "a frame number, or newest, oldest or slowest", true, nullptr );
	action_argument from = actions_argument ( "from", argument_kind::NUMBER, "where the timeline starts, in milliseconds after the frame starts", false, nullptr );
	action_argument span = actions_argument ( "span", argument_kind::NUMBER, "how many milliseconds the timeline shows; 0 fits the whole frame", false, nullptr );
	action_argument column = actions_argument ( "column", argument_kind::CHOICE, "the column to sort the markers by", true, nullptr );
	action_argument order = actions_argument ( "order", argument_kind::CHOICE, "down puts the largest first; names sort up by default", false, nullptr );
	action_argument shown = actions_argument ( "shown", argument_kind::CHOICE, "on or off; switches them over when left out", false, "" );

	frames.least = 2.0;
	frames.most = FRAMES_RING_MOST;
	from.least = 0.0;
	span.least = 0.0;

	for ( int32_t i = 0; i < SUMMARY_COLUMNS; i++ )
		column.choices.push ( stock::text ( tools::summary_column_name ( i ) ) );

	order.choices.push ( stock::text ( "down" ) );
	order.choices.push ( stock::text ( "up" ) );
	shown.choices.push ( stock::text ( "on" ) );
	shown.choices.push ( stock::text ( "off" ) );
	made.journaled = false;
	made.needs = ACTION_NEEDS_WINDOW;

	made.arguments.push ( frames );
	made.name = stock::text ( "profiler_record" );
	made.title = stock::text ( "Record profile" );
	made.description = stock::text ( "Records the processor, graphics card, memory and loading of each frame into a ring of recent frames, or resumes a paused recording." );
	made.menu = stock::text ( "Profile/Record" );
	made.keywords = stock::text ( "profiler profile record capture performance timing frame cpu gpu" );
	made.run = profiling_record;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "profiler_pause" );
	made.title = stock::text ( "Pause profile" );
	made.description = stock::text ( "Stops recording and keeps the frames, so one can be picked and looked at." );
	made.menu = stock::text ( "Profile/Pause" );
	made.keywords = stock::text ( "profiler profile pause stop freeze capture" );
	made.run = profiling_pause;
	actions_register ( registry, made, why );

	made.name = stock::text ( "profiler_clear" );
	made.title = stock::text ( "Clear profile" );
	made.description = stock::text ( "Drops every recorded frame; recording goes on if it was on." );
	made.menu = stock::text ( "Profile/Clear" );
	made.keywords = stock::text ( "profiler profile clear empty reset frames" );
	made.run = profiling_clear;
	actions_register ( registry, made, why );

	made.arguments.push ( file );
	made.name = stock::text ( "profiler_save" );
	made.title = stock::text ( "Save profile" );
	made.description = stock::text ( "Writes the recorded frames to a capture file in Lathe's own profile format." );
	made.menu = stock::text ( "Profile/Save capture" );
	made.keywords = stock::text ( "profiler profile save write capture file export" );
	made.run = profiling_save;
	actions_register ( registry, made, why );

	made.name = stock::text ( "profiler_open" );
	made.title = stock::text ( "Open profile" );
	made.description = stock::text ( "Reads a capture file into the Profiler, stopping any recording; a damaged file is refused with the reason." );
	made.menu = stock::text ( "Profile/Open capture" );
	made.keywords = stock::text ( "profiler profile open load read capture file import" );
	made.run = profiling_open;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( frame );
	made.name = stock::text ( "profiler_pick" );
	made.title = stock::text ( "Pick profiled frame" );
	made.description = stock::text ( "Picks the frame the timeline and the marker table show: by number, the newest, the oldest or the slowest." );
	made.menu = stock::text ( "Profile/Pick frame" );
	made.keywords = stock::text ( "profiler profile pick frame select slowest newest spike" );
	made.run = profiling_pick;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( from );
	made.arguments.push ( span );
	made.name = stock::text ( "profiler_view" );
	made.title = stock::text ( "Zoom profile timeline" );
	made.description = stock::text ( "Sets the part of the picked frame the timeline shows, in milliseconds; a span of 0 fits the whole frame." );
	made.menu = stock::text ( "Profile/Zoom timeline" );
	made.keywords = stock::text ( "profiler profile zoom pan timeline fit milliseconds" );
	made.run = profiling_view;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( column );
	made.arguments.push ( order );
	made.name = stock::text ( "profiler_sort" );
	made.title = stock::text ( "Sort profile markers" );
	made.description = stock::text ( "Sorts the marker table by name, calls, self time or total time." );
	made.menu = stock::text ( "Profile/Sort markers" );
	made.keywords = stock::text ( "profiler profile sort table markers self total calls" );
	made.run = profiling_sort;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	frame.required = false;
	frame.tip = stock::text ( "a frame number, or newest, oldest or slowest; the picked frame when left out" );
	made.arguments.push ( frame );
	made.name = stock::text ( "profiler_report" );
	made.title = stock::text ( "Report profiled frame" );
	made.description = stock::text ( "Reports a frame's time, its graphics card passes, memory and costliest markers as text, for agents and logs." );
	made.menu = stock::text ( "Profile/Report frame" );
	made.keywords = stock::text ( "profiler profile report frame times summary text mcp" );
	made.run = profiling_report;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( shown );
	made.name = stock::text ( "scene_stats" );
	made.title = stock::text ( "Show scene stats" );
	made.description = stock::text ( "Shows the profiler's frame time, tick time, draw calls, triangles and costliest systems over the Scene view." );
	made.menu = stock::text ( "Profile/Scene view stats" );
	made.keywords = stock::text ( "stats statistics overlay scene view frame time draw calls triangles systems" );
	made.run = profiling_scene_stats;
	actions_register ( registry, made, why );

}

bool workshop::profiling_here ( action_context& at, action_result& out ) {

	if ( at.profiling )
		return true;

	out.message = stock::text ( "there is no Profiler here; it needs lathe --editor" );

	return false;

}

stock::text workshop::profiling_file ( const action_context& at, const char* given ) {

	stock::text file ( given ? given : "" );

	if ( file.empty ( ) )
		return file;

	if ( stock::path_extension ( file ).empty ( ) )
		file = stock::text ( stock::writer ( ).add ( file ).add ( SAVING_EXTENSION ).get ( ) );

	return at.game ? project_path ( *at.game, file ) : file;

}

bool workshop::profiling_start ( profiling_state& state, int32_t frames ) {

	tools::capture_stop ( state.capture );

	if ( !tools::capture_start ( state.capture, frames ) )
		return false;

	state.paused = false;
	state.picked = 0;
	state.picked_mark = -1;
	state.file = stock::text ( );

	return true;

}

bool workshop::profiling_record ( action_context& at, const action_values& given, action_result& out ) {

	if ( !profiling_here ( at, out ) )
		return false;

	profiling_state& state = *at.profiling;
	tools::profile_capture& capture = state.capture;
	const char* wanted = given.get ( "frames" );
	int64_t frames = capture.room > 0 ? capture.room : FRAMES_RING;

	if ( wanted && wanted [ 0 ] )
		stock::scan_number ( wanted, stock::length ( wanted ), frames );

	frames = stock::clamp < int64_t > ( frames, 2, FRAMES_RING_MOST );

	bool fresh = !capture.recording && ( capture.opened_file || capture.frames.count ( ) != capture.room || ( wanted && wanted [ 0 ] ) );

	if ( capture.recording && wanted && wanted [ 0 ] && frames != capture.room )
		fresh = true;

	if ( capture.recording && !fresh ) {

		out.message = stock::text ( stock::writer ( ).add ( "already recording the last " ).number ( capture.room ).add ( " frames" ).get ( ) );

		return true;

	}

	bool started = fresh || capture.frames.count ( ) != capture.room ? profiling_start ( state, static_cast < int32_t > ( frames ) ) : tools::capture_resume ( capture );

	if ( !started ) {

		out.message = stock::text ( "the profiler could not start" );

		return false;

	}

	state.paused = false;
	out.message = stock::text ( stock::writer ( ).add ( "recording the last " ).number ( capture.room ).add ( " frames" ).get ( ) );

	return true;

}

bool workshop::profiling_pause ( action_context& at, const action_values& given, action_result& out ) {

	( void ) given;

	if ( !profiling_here ( at, out ) )
		return false;

	profiling_state& state = *at.profiling;

	if ( !state.capture.recording ) {

		out.message = stock::text ( "the profiler is not recording" );

		return false;

	}

	tools::capture_pause ( state.capture );
	state.paused = true;

	if ( state.picked == 0 && tools::capture_count ( state.capture ) > 0 )
		state.picked = tools::capture_at ( state.capture, tools::capture_count ( state.capture ) - 1 )->number;

	out.message = stock::text ( stock::writer ( ).add ( "paused with " ).number ( tools::capture_count ( state.capture ) ).add ( " frames; pick one to look at it" ).get ( ) );

	return true;

}

bool workshop::profiling_clear ( action_context& at, const action_values& given, action_result& out ) {

	( void ) given;

	if ( !profiling_here ( at, out ) )
		return false;

	profiling_state& state = *at.profiling;

	if ( state.capture.opened_file ) {

		tools::capture_reset ( state.capture, state.capture.room );
		state.capture.opened_file = false;

	} else {

		tools::capture_clear ( state.capture );

	}

	state.picked = 0;
	state.picked_mark = -1;
	state.picked_name = -1;
	out.message = stock::text ( state.capture.recording ? "cleared; still recording" : "cleared" );

	return true;

}

bool workshop::profiling_save ( action_context& at, const action_values& given, action_result& out ) {

	if ( !profiling_here ( at, out ) )
		return false;

	profiling_state& state = *at.profiling;
	stock::text file = profiling_file ( at, given.get ( "file" ) );
	stock::text why;

	if ( tools::capture_count ( state.capture ) == 0 ) {

		out.message = stock::text ( "there are no frames to save; record some first" );

		return false;

	}

	if ( file.empty ( ) || !tools::saving_save ( state.capture, file, why ) ) {

		out.message = why.empty ( ) ? stock::text ( "name the file to save to" ) : why;

		return false;

	}

	state.file = file;
	out.message = stock::text ( stock::writer ( ).add ( "saved " ).number ( tools::capture_count ( state.capture ) ).add ( " frames to " ).add ( file ).get ( ) );
	out.value = file;

	return true;

}

bool workshop::profiling_open ( action_context& at, const action_values& given, action_result& out ) {

	if ( !profiling_here ( at, out ) )
		return false;

	profiling_state& state = *at.profiling;
	stock::text file = profiling_file ( at, given.get ( "file" ) );
	stock::text why;

	if ( file.empty ( ) || !tools::saving_open ( file, state.capture, why ) ) {

		out.message = why.empty ( ) ? stock::text ( "name the file to open" ) : stock::text ( stock::writer ( ).add ( "cannot open the profile: " ).add ( why ).get ( ) );

		return false;

	}

	state.file = file;
	state.paused = true;
	state.picked = tools::capture_count ( state.capture ) > 0 ? tools::capture_at ( state.capture, tools::capture_count ( state.capture ) - 1 )->number : 0;
	state.picked_mark = -1;
	state.picked_name = -1;
	state.view_from = 0.0;
	state.view_span = 0.0;
	out.message = stock::text ( stock::writer ( ).add ( "opened " ).number ( tools::capture_count ( state.capture ) ).add ( " frames from " ).add ( file ).get ( ) );

	return true;

}

bool workshop::profiling_find_frame ( const profiling_state& state, const char* wanted, uint64_t& number, stock::text& why ) {

	const tools::profile_capture& capture = state.capture;
	int32_t count = tools::capture_count ( capture );
	stock::text asked ( wanted ? wanted : "" );

	if ( count == 0 ) {

		why = stock::text ( "there are no frames yet; record some first" );

		return false;

	}

	if ( asked == "newest" ) {

		number = tools::capture_at ( capture, count - 1 )->number;

		return true;

	}

	if ( asked == "oldest" ) {

		number = tools::capture_at ( capture, 0 )->number;

		return true;

	}

	if ( asked == "slowest" ) {

		number = tools::capture_at ( capture, profiling_slowest ( capture ) )->number;

		return true;

	}

	int64_t value = 0;
	stock::scanned read = stock::scan_number ( asked.get ( ), asked.size ( ), value );

	if ( !asked.empty ( ) && read.fine && read.used == asked.size ( ) && value > 0 && tools::capture_find ( capture, static_cast < uint64_t > ( value ) ) >= 0 ) {

		number = static_cast < uint64_t > ( value );

		return true;

	}

	why = stock::text ( stock::writer ( ).add ( "frame " ).add ( asked ).add ( " is not kept; the frames run from " ).natural ( tools::capture_at ( capture, 0 )->number ).add ( " to " ).natural ( tools::capture_at ( capture, count - 1 )->number ).add ( ", or say newest, oldest or slowest" ).get ( ) );

	return false;

}

bool workshop::profiling_pick ( action_context& at, const action_values& given, action_result& out ) {

	if ( !profiling_here ( at, out ) )
		return false;

	profiling_state& state = *at.profiling;
	uint64_t number = 0;
	stock::text why;

	if ( !profiling_find_frame ( state, given.get ( "frame" ), number, why ) ) {

		out.message = why;

		return false;

	}

	state.picked = number;
	state.picked_mark = -1;
	state.view_from = 0.0;
	state.view_span = 0.0;

	const tools::profile_frame* frame = profiling_picked ( state );
	stock::writer said;

	said.add ( "picked frame " ).natural ( number );

	if ( frame ) {

		said.add ( ", " );
		profiling_time ( said, frame->length );

	}

	out.message = said.take ( );
	out.value = stock::text ( stock::writer ( ).natural ( number ).get ( ) );

	return true;

}

bool workshop::profiling_view ( action_context& at, const action_values& given, action_result& out ) {

	if ( !profiling_here ( at, out ) )
		return false;

	profiling_state& state = *at.profiling;
	const char* from = given.get ( "from" );
	const char* span = given.get ( "span" );
	double start = state.view_from / 1.0e6;
	double length = state.view_span / 1.0e6;

	if ( from && from [ 0 ] )
		stock::scan_real ( from, stock::length ( from ), start );

	if ( span && span [ 0 ] )
		stock::scan_real ( span, stock::length ( span ), length );

	state.view_from = stock::max ( 0.0, start * 1.0e6 );
	state.view_span = length <= 0.0 ? 0.0 : stock::clamp ( length * 1.0e6, PROFILING_SPAN_LEAST, PROFILING_SPAN_MOST );

	stock::writer said;

	if ( state.view_span <= 0.0 ) {

		state.view_from = 0.0;
		said.add ( "the timeline fits the whole frame" );

	} else {

		said.add ( "the timeline shows " ).fixed ( state.view_span / 1.0e6, 3 ).add ( " ms from " ).fixed ( state.view_from / 1.0e6, 3 ).add ( " ms" );

	}

	out.message = said.take ( );

	return true;

}

bool workshop::profiling_sort ( action_context& at, const action_values& given, action_result& out ) {

	if ( !profiling_here ( at, out ) )
		return false;

	profiling_state& state = *at.profiling;
	int32_t column = SUMMARY_TOTAL;
	const char* order = given.get ( "order" );

	if ( !tools::summary_column_find ( given.get ( "column" ), column ) ) {

		out.message = stock::text ( "the markers sort by name, calls, self or total" );

		return false;

	}

	state.sort_column = column;
	state.sort_down = order && order [ 0 ] ? stock::equal ( order, "down" ) : column != SUMMARY_NAME;
	out.message = stock::text ( stock::writer ( ).add ( "markers sorted by " ).add ( tools::summary_column_name ( column ) ).add ( state.sort_down ? ", largest first" : ", smallest first" ).get ( ) );

	return true;

}

bool workshop::profiling_report ( action_context& at, const action_values& given, action_result& out ) {

	if ( !profiling_here ( at, out ) )
		return false;

	profiling_state& state = *at.profiling;
	const char* wanted = given.get ( "frame" );
	const tools::profile_frame* frame = nullptr;

	if ( wanted && wanted [ 0 ] ) {

		uint64_t number = 0;
		stock::text why;

		if ( !profiling_find_frame ( state, wanted, number, why ) ) {

			out.message = why;

			return false;

		}

		frame = tools::capture_at ( state.capture, tools::capture_find ( state.capture, number ) );

	} else {

		frame = profiling_picked ( state );

	}

	if ( !frame ) {

		out.message = stock::text ( "there are no frames yet; record some first" );

		return false;

	}

	stock::writer said;

	profiling_describe ( state, *frame, said );
	out.value = said.take ( );
	out.message = stock::text ( stock::writer ( ).add ( "frame " ).natural ( frame->number ).add ( " reported" ).get ( ) );

	return true;

}

bool workshop::profiling_scene_stats ( action_context& at, const action_values& given, action_result& out ) {

	if ( !profiling_here ( at, out ) )
		return false;

	profiling_state& state = *at.profiling;
	const char* shown = given.get ( "shown" );

	if ( shown && shown [ 0 ] && !stock::equal ( shown, "on" ) && !stock::equal ( shown, "off" ) ) {

		out.message = stock::text ( "stats are on or off" );

		return false;

	}

	state.overlay_scene = shown && shown [ 0 ] ? stock::equal ( shown, "on" ) : !state.overlay_scene;
	out.message = stock::text ( state.overlay_scene ? "showing the profiler's stats over the Scene view" : "scene stats hidden" );

	return true;

}

bool workshop::profiling_wanted ( const profiling_state& state, bool overlays ) {

	return overlays && !state.capture.recording && !state.paused && !state.capture.opened_file;

}

void workshop::profiling_keep ( profiling_state& state, bool overlays ) {

	if ( profiling_wanted ( state, overlays ) )
		profiling_start ( state, state.capture.room > 0 ? state.capture.room : FRAMES_RING );

}

bool workshop::profiling_frame ( profiling_state& state, const tools::profile_counts& counts ) {

	return tools::capture_frame ( state.capture, counts );

}

void workshop::profiling_gpu ( profiling_state& state, gpu::device on ) {

	bool wanted = state.capture.recording;

	if ( wanted != state.gpu_on ) {

		stock::text why;

		if ( wanted )
			gpu::timing_want ( on, true, why );
		else
			gpu::timing_want ( on, false, why );

		state.gpu_note = wanted ? why : stock::text ( );
		state.gpu_on = wanted;

	}

	if ( !state.gpu_note.empty ( ) )
		state.capture.gpu_note = stock::text ( stock::writer ( ).add ( "No graphics card timings: " ).add ( state.gpu_note ).get ( ) );

	gpu::timing_frame timed;

	if ( !gpu::timing_take ( on, timed ) || !state.capture.recording )
		return;

	stock::list < tools::gpu_pass_in > passes;

	for ( const gpu::timing_pass& one : timed.passes ) {

		tools::gpu_pass_in made;

		made.name = one.name;
		made.start = one.start;
		made.length = one.length;
		made.depth = one.depth;
		passes.push ( made );

	}

	tools::capture_gpu ( state.capture, timed.frame, passes.data ( ), passes.count ( ) );

}

int32_t workshop::profiling_index ( const profiling_state& state ) {

	int32_t count = tools::capture_count ( state.capture );

	if ( count == 0 )
		return -1;

	if ( state.picked != 0 ) {

		int32_t found = tools::capture_find ( state.capture, state.picked );

		if ( found >= 0 )
			return found;

	}

	return count - 1;

}

const tools::profile_frame* workshop::profiling_picked ( const profiling_state& state ) {

	int32_t at = profiling_index ( state );

	return at >= 0 ? tools::capture_at ( state.capture, at ) : nullptr;

}

int32_t workshop::profiling_slowest ( const tools::profile_capture& of ) {

	int32_t best = 0;

	for ( int32_t i = 1; i < tools::capture_count ( of ); i++ )
		if ( tools::capture_at ( of, i )->length > tools::capture_at ( of, best )->length )
			best = i;

	return best;

}

void workshop::profiling_press ( const tools::profile_counts& counts, stock::writer& out ) {

	int64_t stages [ DELAYS_STAGES ] = { };

	for ( int32_t i = 0; i < DELAYS_STAGES; i++ )
		stages [ i ] = static_cast < int64_t > ( counts.press [ i ] ) * 1000;

	for ( int32_t row = 0; row < 2; row++ ) {

		bool picture = row == 0;
		int64_t sum = play::delays_sum ( stages, picture );

		if ( sum == 0 )
			continue;

		out.add ( picture ? "last press to picture: " : "last press to answer: " );
		profiling_time ( out, sum );

		for ( int32_t i = picture ? 0 : DELAYS_PICTURE_STAGES; i < ( picture ? DELAYS_PICTURE_STAGES : DELAYS_STAGES ); i++ ) {

			out.add ( ", " ).add ( play::delays_names [ i ] ).letter ( ' ' );
			profiling_time ( out, stages [ i ] );

		}

		out.letter ( '\n' );

	}

}

void workshop::profiling_time ( stock::writer& out, int64_t nanoseconds ) {

	double ms = static_cast < double > ( nanoseconds ) / 1.0e6;

	if ( ms >= 100.0 )
		out.fixed ( ms, 1 ).add ( " ms" );
	else if ( ms >= 1.0 )
		out.fixed ( ms, 2 ).add ( " ms" );
	else
		out.fixed ( ms * 1000.0, ms * 1000.0 >= 10.0 ? 0 : 1 ).add ( " us" );

}

void workshop::profiling_bytes ( stock::writer& out, int64_t bytes ) {

	double value = static_cast < double > ( bytes );

	if ( value >= 1073741824.0 )
		out.fixed ( value / 1073741824.0, 2 ).add ( " GB" );
	else if ( value >= 1048576.0 )
		out.fixed ( value / 1048576.0, 1 ).add ( " MB" );
	else if ( value >= 1024.0 )
		out.fixed ( value / 1024.0, 1 ).add ( " KB" );
	else
		out.number ( bytes ).add ( " B" );

}

void workshop::profiling_describe ( const profiling_state& state, const tools::profile_frame& frame, stock::writer& out ) {

	const tools::profile_capture& capture = state.capture;
	stock::list < tools::summary_row > rows;

	out.add ( "frame " ).natural ( frame.number ).add ( ": " );
	profiling_time ( out, frame.length );
	out.add ( ", " ).number ( frame.counts.ticks ).add ( frame.counts.ticks == 1 ? " tick, " : " ticks, " ).number ( frame.counts.draws ).add ( " draws, " ).number ( frame.counts.triangles ).add ( " triangles, " ).number ( frame.counts.entities ).add ( " entities\n" );

	if ( frame.gpu_done ) {

		out.add ( "graphics card: " );
		profiling_time ( out, frame.gpu_length );

		for ( const tools::profile_pass& pass : frame.passes ) {

			out.add ( pass.depth == 0 ? "; " : ", " ).add ( tools::capture_name_text ( capture, pass.name ) ).letter ( ' ' );
			profiling_time ( out, pass.length );

		}

		out.letter ( '\n' );

	} else {

		out.add ( capture.gpu_note ).letter ( '\n' );

	}

	out.add ( "memory: " );
	profiling_bytes ( out, tools::summary_memory ( capture, frame ) );
	out.letter ( '\n' );
	profiling_press ( frame.counts, out );
	tools::summary_rows ( frame, SUMMARY_ALL_LANES, rows );
	tools::summary_sort ( capture, rows, SUMMARY_TOTAL, true );
	out.add ( "markers by total time (name, kind, calls, self, total):\n" );

	for ( int32_t i = 0; i < rows.count ( ) && i < PROFILING_REPORT_ROWS; i++ ) {

		const tools::summary_row& row = rows [ i ];

		out.add ( "  " ).add ( tools::capture_name_text ( capture, row.name ) ).add ( ", " ).add ( tools::marks_group_name ( static_cast < tools::mark_group > ( row.group ) ) ).add ( ", " ).number ( row.calls ).add ( ", " );
		profiling_time ( out, row.self );
		out.add ( ", " );
		profiling_time ( out, row.total );
		out.letter ( '\n' );

	}

}