#include "workshop/profiling/profiling.h"
#include "tools/profiler/saving/saving.h"
#include "gpu/timing/timing.h"
#include "graphics/compiled/compiled.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/math/scalar/scalar.h"

workshop::profiling_state::~profiling_state ( ) {

	tools::capture_stop ( capture );

}

void workshop::profiling_register ( action_registry& registry ) {

	const stock::text columns = actions_choices ( SUMMARY_COLUMNS, tools::summary_column_name );
	const argument_row file = { .name = "file", .tip = "the capture file; a relative path is inside the project, and .profile is added when the name has no extension", .required = true };
	const action_row rows [ ] = {
		{
			.name = "profiler_record",
			.title = "Record profile",
			.shape = gui::glyph::RECORD,
			.description = "Records the processor, graphics card, memory and loading of each frame into a ring of recent frames, or resumes a paused recording.",
			.menu = "Profile/Record",
			.keywords = "profiler profile record capture performance timing frame cpu gpu",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = profiling_record,
			.arguments = { { .name = "frames", .kind = argument_kind::WHOLE, .tip = "how many recent frames to keep, 2 to 4000; 300 when left out", .least = 2.0, .most = FRAMES_RING_MOST } }
		},
		{
			.name = "profiler_pause",
			.title = "Pause profile",
			.shape = gui::glyph::PAUSE,
			.description = "Stops recording and keeps the frames, so one can be picked and looked at.",
			.menu = "Profile/Pause",
			.keywords = "profiler profile pause stop freeze capture",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = profiling_pause
		},
		{
			.name = "profiler_clear",
			.title = "Clear profile",
			.shape = gui::glyph::REMOVE,
			.description = "Drops every recorded frame; recording goes on if it was on.",
			.menu = "Profile/Clear",
			.keywords = "profiler profile clear empty reset frames",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = profiling_clear
		},
		{
			.name = "profiler_save",
			.title = "Save profile",
			.shape = gui::glyph::SAVE,
			.description = "Writes the recorded frames to a capture file in Lathe's own profile format.",
			.menu = "Profile/Save capture",
			.keywords = "profiler profile save write capture file export",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = profiling_save,
			.arguments = { file }
		},
		{
			.name = "profiler_open",
			.title = "Open profile",
			.shape = gui::glyph::FOLDER,
			.description = "Reads a capture file into the Profiler, stopping any recording; a damaged file is refused with the reason.",
			.menu = "Profile/Open capture",
			.keywords = "profiler profile open load read capture file import",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = profiling_open,
			.arguments = { file }
		},
		{
			.name = "profiler_pick",
			.title = "Pick profiled frame",
			.shape = gui::glyph::CHART,
			.description = "Picks the frame the timeline and the marker table show: by number, the newest, the oldest or the slowest.",
			.menu = "Profile/Pick frame",
			.keywords = "profiler profile pick frame select slowest newest spike",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = profiling_pick,
			.arguments = { { .name = "frame", .tip = "a frame number, or newest, oldest or slowest", .required = true } }
		},
		{
			.name = "profiler_view",
			.title = "Zoom profile timeline",
			.shape = gui::glyph::ZOOM,
			.description = "Sets the part of the picked frame the timeline shows, in milliseconds; a span of 0 fits the whole frame.",
			.menu = "Profile/Zoom timeline",
			.keywords = "profiler profile zoom pan timeline fit milliseconds",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = profiling_view,
			.arguments = {
				{ .name = "from", .kind = argument_kind::NUMBER, .tip = "where the timeline starts, in milliseconds after the frame starts", .least = 0.0 },
				{ .name = "span", .kind = argument_kind::NUMBER, .tip = "how many milliseconds the timeline shows; 0 fits the whole frame", .least = 0.0 }
			}
		},
		{
			.name = "profiler_sort",
			.title = "Sort profile markers",
			.description = "Sorts the marker table by name, calls, self time or total time.",
			.menu = "Profile/Sort markers",
			.keywords = "profiler profile sort table markers self total calls",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = profiling_sort,
			.arguments = {
				{ .name = "column", .kind = argument_kind::CHOICE, .tip = "the column to sort the markers by", .required = true, .choices = columns.get ( ) },
				{ .name = "order", .kind = argument_kind::CHOICE, .tip = "down puts the largest first; names sort up by default", .choices = "down up" }
			}
		},
		{
			.name = "profiler_report",
			.title = "Report profiled frame",
			.shape = gui::glyph::TEXT_FILE,
			.description = "Reports a frame's time, its graphics card passes, memory and costliest markers as text, for agents and logs.",
			.menu = "Profile/Report frame",
			.keywords = "profiler profile report frame times summary text mcp",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = profiling_report,
			.arguments = { { .name = "frame", .tip = "a frame number, or newest, oldest or slowest; the picked frame when left out" } }
		},
		{
			.name = "scene_stats",
			.title = "Show scene stats",
			.shape = gui::glyph::LIST,
			.description = "Shows the profiler's frame time, tick time, draw calls, triangles and costliest systems over the Scene view.",
			.menu = "Profile/Scene view stats",
			.keywords = "stats statistics overlay scene view frame time draw calls triangles systems",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = profiling_scene_stats,
			.arguments = { { .name = "shown", .kind = argument_kind::CHOICE, .tip = "on or off; switches them over when left out", .choices = "on off" } }
		}
	};

	actions_rows ( registry, rows );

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
		file = stock::text ( stock::writer ( ).add ( file ).add ( PROFILE_EXTENSION ).get ( ) );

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

void workshop::profiling_left ( const tools::profile_counts& counts, stock::writer& out ) {

	const int64_t* left = counts.left;
	int64_t weighed = left [ static_cast < int32_t > ( tools::profile_left::WEIGHED ) ];

	if ( weighed > 0 )
		out.add ( "left out of " ).number ( weighed ).add ( " things: " ).number ( left [ static_cast < int32_t > ( tools::profile_left::VIEW ) ] ).add ( " out of view, " ).number ( left [ static_cast < int32_t > ( tools::profile_left::SMALL ) ] ).add ( " too small, " ).number ( left [ static_cast < int32_t > ( tools::profile_left::BEHIND ) ] ).add ( " behind others, sparing " ).number ( left [ static_cast < int32_t > ( tools::profile_left::SPARED ) ] ).add ( " triangles\n" );

	if ( left [ static_cast < int32_t > ( tools::profile_left::CASTERS ) ] > 0 )
		out.add ( "left out " ).number ( left [ static_cast < int32_t > ( tools::profile_left::CASTERS_LEFT ) ] ).add ( " of " ).number ( left [ static_cast < int32_t > ( tools::profile_left::CASTERS ) ] ).add ( " shadow casters\n" );

	if ( left [ static_cast < int32_t > ( tools::profile_left::LAMPS ) ] > 0 )
		out.add ( "left out " ).number ( left [ static_cast < int32_t > ( tools::profile_left::LAMPS_LEFT ) ] ).add ( " of " ).number ( left [ static_cast < int32_t > ( tools::profile_left::LAMPS ) ] ).add ( " lamps\n" );

	if ( left [ static_cast < int32_t > ( tools::profile_left::SHADOWS ) ] > 0 )
		out.add ( "drew " ).number ( left [ static_cast < int32_t > ( tools::profile_left::SHADOWS ) ] ).add ( " shadow pictures, " ).number ( left [ static_cast < int32_t > ( tools::profile_left::SHADOWS_KEPT ) ] ).add ( " only where things move\n" );

	if ( left [ static_cast < int32_t > ( tools::profile_left::CROWDED ) ] > 0 )
		out.number ( left [ static_cast < int32_t > ( tools::profile_left::CROWDED ) ] ).add ( " lamps share three rays a pixel\n" );

	if ( left [ static_cast < int32_t > ( tools::profile_left::FLAKES ) ] > 0 )
		out.add ( "left out " ).number ( left [ static_cast < int32_t > ( tools::profile_left::FLAKES_LEFT ) ] ).add ( " of " ).number ( left [ static_cast < int32_t > ( tools::profile_left::FLAKES ) ] ).add ( " flakes\n" );

	if ( left [ static_cast < int32_t > ( tools::profile_left::FAR ) ] > 0 )
		out.add ( "drew " ).number ( left [ static_cast < int32_t > ( tools::profile_left::FAR ) ] ).add ( " far pictures in place of " ).number ( left [ static_cast < int32_t > ( tools::profile_left::FAR_SPARED ) ] ).add ( " triangles\n" );

	if ( left [ static_cast < int32_t > ( tools::profile_left::ROWS ) ] > 0 )
		out.add ( "sent " ).number ( left [ static_cast < int32_t > ( tools::profile_left::ROWS_SENT ) ] ).add ( " bytes for " ).number ( left [ static_cast < int32_t > ( tools::profile_left::ROWS ) ] ).add ( " rows of models\n" );

	if ( left [ static_cast < int32_t > ( tools::profile_left::TILES ) ] > 0 )
		out.add ( "lit by triangle in " ).number ( left [ static_cast < int32_t > ( tools::profile_left::TILES ) ] ).add ( " tiles\n" );

	if ( left [ static_cast < int32_t > ( tools::profile_left::PICTURES ) ] > 0 )
		out.add ( "left out " ).number ( left [ static_cast < int32_t > ( tools::profile_left::PICTURES_LEFT ) ] ).add ( " of " ).number ( left [ static_cast < int32_t > ( tools::profile_left::PICTURES ) ] ).add ( " bytes of pictures\n" );

	if ( left [ static_cast < int32_t > ( tools::profile_left::MODELS ) ] > 0 )
		out.add ( "left out " ).number ( left [ static_cast < int32_t > ( tools::profile_left::MODELS_LEFT ) ] ).add ( " of " ).number ( left [ static_cast < int32_t > ( tools::profile_left::MODELS ) ] ).add ( " bytes of models\n" );

}

void workshop::profiling_describe ( const profiling_state& state, const tools::profile_frame& frame, stock::writer& out ) {

	const tools::profile_capture& capture = state.capture;
	stock::list < tools::summary_row > rows;

	out.add ( "frame " ).natural ( frame.number ).add ( ": " );
	profiling_time ( out, frame.length );
	out.add ( ", " ).number ( frame.counts.ticks ).add ( frame.counts.ticks == 1 ? " tick, " : " ticks, " ).number ( frame.counts.draws ).add ( " draws, " ).number ( frame.counts.triangles ).add ( " triangles, " ).number ( frame.counts.entities ).add ( " entities\n" );
	profiling_left ( frame.counts, out );

	int32_t found = 0;
	int32_t made = 0;

	graphics::compiled_told ( found, made );

	if ( found + made > 0 )
		out.add ( "shaders since the start: " ).number ( made ).add ( " compiled, " ).number ( found ).add ( " kept from before\n" );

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