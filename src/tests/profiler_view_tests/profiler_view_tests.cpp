#include "tests/profiler_view_tests/profiler_view_tests.h"
#include "tests/profiler_tests/profiler_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tools/profiler/marks/marks.h"
#include "tools/profiler/summary/summary.h"
#include "workshop/profiling/profiling.h"
#include "workshop/views/profiler/profiler.h"
#include "workshop/views/scene/scene.h"
#include "program/editing/editing.h"
#include "graphics/offscreen/offscreen.h"
#include "fonts/builtin/pixel/pixel.h"
#include "os/time/clock/clock.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/console/console.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const gui::node* tests::profiler_viewport ( const workshop::shell& made, gui::viewport_draw draw ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.draw == draw )
			return &one;

	return nullptr;

}

const gui::node* tests::profiler_node ( const workshop::shell& made, gui::node_kind kind, const char* words, float top, float bottom ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == kind && one.words == words && one.y >= top && one.y + one.height <= bottom )
			return &one;

	return nullptr;

}

void tests::profiler_press ( workshop::shell& made, const gui::node* target ) {

	if ( !target )
		return;

	gui::node at = *target;

	shell_frame_at ( made, &at, false );
	shell_frame_at ( made, &at, true );
	shell_frame_at ( made, &at, false );

}

void tests::profiler_shell_start ( workshop::shell& made, workshop::action_registry& registry, workshop::action_context& at, fonts::face& font, stock::list < uint8_t >& bytes ) {

	workshop::actions_builtin ( registry );
	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, nullptr, registry, at, &font, true );

}

void tests::profiler_words_sit_in_the_middle_of_rows ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	const float rows [ ] = { 1.0f, 17.0f, 18.0f, 20.0f, 22.0f, 23.0f, 24.0f, 40.0f };

	profiler_shell_start ( made, registry, at, font, bytes );

	if ( font.cap_height <= 0 )
		font.cap_height = static_cast < decltype ( font.cap_height ) > ( font.ascender );

	float scale = made.look.text / static_cast < float > ( font.units_per_em );
	float rise = static_cast < float > ( font.ascender ) * scale;
	float cap = static_cast < float > ( font.cap_height ) * scale;

	for ( float height : rows ) {

		float middle = workshop::views_words_top ( made, 100.0f, height ) + rise - cap * 0.5f;

		report.expect ( stock::abs ( middle - 100.0f - height * 0.5f ) <= 0.51f, stock::writer ( ).add ( "capitals in a row of " ).fixed ( static_cast < double > ( height ), 0 ).add ( " are in its middle, off by " ).fixed ( static_cast < double > ( middle - 100.0f - height * 0.5f ), 2 ).take ( ).get ( ) );

	}

}

void tests::profiler_view_records_picks_zooms_and_sorts ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	profiler_shell_start ( made, registry, at, font, bytes );
	workshop::shell_act ( made, "workspace_use name=Profile" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.layout.name == "Profile" && workshop::dock_is_shown ( made.layout, static_cast < int32_t > ( workshop::dock_view::PROFILER ) ), "the Profile workspace shows the Profiler" );
	const gui::node* chart = profiler_viewport ( made, workshop::views_profiler_chart_draw );
	const gui::node* line = profiler_viewport ( made, workshop::views_profiler_timeline_draw );

	if ( !report.expect ( chart && line && shell_node ( made, gui::node_kind::TEXT, "Record to fill the marker table" ), "with a frame chart, a timeline and a marker table waiting for a recording" ) )
		return;

	gui::node area = *chart;
	gui::node span = *line;
	float bar_top = area.y - made.look.control_height * 2.0f;
	float table_top = span.y + span.height;

	profiler_press ( made, profiler_node ( made, gui::node_kind::SELECTABLE, "Record", bar_top, area.y ) );
	report.expect ( made.profiling.capture.recording && made.log.back ( ).starts ( "profiler_record" ), "the record button records through profiler_record" );

	for ( int32_t f = 0; f < 6; f++ ) {

		{

			tools::mark_scope work ( "busy work", tools::mark_group::CODE );
			tools::mark_scope deeper ( "deeper work", tools::mark_group::CODE );

			profiler_wait ( 200000 + f * 100000 );

		}

		shell_frame_point ( made, 0.0f, 0.0f, false );
		workshop::shell_profile_frame ( made, 10, 20, 0 );

	}

	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const tools::profile_capture& capture = made.profiling.capture;

	report.expect ( tools::capture_count ( capture ) == 6 && shell_node ( made, gui::node_kind::TEXT, "busy work" ) && shell_node ( made, gui::node_kind::TEXT, "deeper work" ) && shell_node ( made, gui::node_kind::TEXT, "shell" ), "each frame fills the table with its markers, the editor's own among them" );

	profiler_press ( made, profiler_node ( made, gui::node_kind::SELECTABLE, "Self", table_top, 720.0f ) );
	report.expect ( made.profiling.sort_column == SUMMARY_SELF && made.profiling.sort_down && made.log.back ( ).starts ( "profiler_sort column=\"self\" order=\"down\"" ), made.log.back ( ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	profiler_press ( made, profiler_node ( made, gui::node_kind::SELECTABLE, "Self \xE2\x86\x93", table_top, 720.0f ) );
	report.expect ( made.profiling.sort_column == SUMMARY_SELF && !made.profiling.sort_down, "a second click on a column turns its order around" );

	float step = area.width / static_cast < float > ( capture.room );
	int32_t count = tools::capture_count ( capture );
	float aim = area.x + area.width - static_cast < float > ( count - 2 ) * step + step * 0.5f;
	uint64_t second = tools::capture_at ( capture, 2 )->number;

	shell_frame_point ( made, aim, area.y + area.height * 0.5f, false );
	shell_frame_point ( made, aim, area.y + area.height * 0.5f, true );
	shell_frame_point ( made, aim, area.y + area.height * 0.5f, false );
	report.expect ( made.profiling.picked == second && made.log.back ( ).starts ( "profiler_pick frame=" ), "clicking a bar in the chart picks its frame through profiler_pick" );

	const tools::profile_frame* frame = workshop::profiling_picked ( made.profiling );

	if ( !report.expect ( frame != nullptr, "the picked frame has a timeline" ) )
		return;

	workshop::profiler_box box;
	int32_t busy = profiler_find_index ( capture, *frame, "busy work" );

	workshop::views_profiler_layout ( made, *frame, span.x, span.y, span.width, span.height, box );

	bool lanes [ PROFILER_LANE_SHARED + 1 ] = { };

	for ( const workshop::profiler_lane_box& lane : box.lanes )
		lanes [ lane.kind ] = true;

	report.expect ( lanes [ PROFILER_LANE_THREAD ] && lanes [ PROFILER_LANE_GPU ] && lanes [ PROFILER_LANE_LOADING ] && lanes [ PROFILER_LANE_MEMORY ] && lanes [ PROFILER_LANE_NETWORK ] && lanes [ PROFILER_LANE_SOUND ] && lanes [ PROFILER_LANE_PRESS ] && box.lanes [ 0 ].kind == PROFILER_LANE_THREAD && stock::equal ( tools::capture_lane_name ( capture, box.lanes [ 0 ].lane ), "main" ), "the timeline has the main thread first, then the graphics card, loading, memory, sound, network and press lanes" );

	if ( !report.expect ( busy >= 0, "the picked frame holds the busy marker" ) )
		return;

	const tools::profile_mark& mark = frame->marks [ busy ];
	float mark_x = ( workshop::views_profiler_x ( box, static_cast < double > ( mark.start ) ) + workshop::views_profiler_x ( box, static_cast < double > ( mark.start + mark.length ) ) ) * 0.5f;
	float mark_y = box.lanes [ 0 ].top + PROFILER_LANE_PAD + static_cast < float > ( mark.depth ) * PROFILER_ROW + PROFILER_ROW * 0.5f;

	shell_frame_point ( made, mark_x, mark_y, false );
	shell_frame_point ( made, mark_x, mark_y, true );
	shell_frame_point ( made, mark_x, mark_y, false );
	shell_frame_point ( made, mark_x, mark_y, false );
	report.expect ( made.profiling.picked_mark == busy && shell_node ( made, gui::node_kind::TEXT, "busy work: " ) != nullptr, stock::writer ( ).add ( "clicking a marker picks it and the bar says its times: picked " ).number ( made.profiling.picked_mark ).add ( " of " ).number ( frame->marks.count ( ) ).add ( ", wanted " ).number ( busy ).take ( ).get ( ) );

	shell_pointer ( made, mark_x, mark_y, false, false, 1.0f );
	report.expect ( made.profiling.view_span > 0.0 && made.profiling.view_span < static_cast < double > ( frame->length ) && made.log.back ( ).starts ( "profiler_view from=" ), "the wheel zooms the timeline through profiler_view" );

	double zoomed_from = made.profiling.view_from;

	shell_frame_point ( made, mark_x, mark_y, true );
	shell_frame_point ( made, mark_x + 60.0f, mark_y, true );
	shell_frame_point ( made, mark_x + 60.0f, mark_y, false );
	report.expect ( made.profiling.view_from < zoomed_from && made.log.back ( ).starts ( "profiler_view from=" ), stock::writer ( ).add ( "dragging pans it back toward the frame's start: from " ).fixed ( zoomed_from, 0 ).add ( " to " ).fixed ( made.profiling.view_from, 0 ).add ( " after " ).add ( made.log.back ( ) ).take ( ).get ( ) );

	gui::pointer_state twice;

	twice.x = mark_x;
	twice.y = mark_y;
	twice.inside = true;
	twice.down = true;
	twice.twice = true;
	workshop::shell_frame ( made, 1280.0f, 720.0f, twice );
	shell_frame_point ( made, mark_x, mark_y, false );
	report.expect ( made.profiling.view_span == 0.0 && made.log.back ( ).starts ( "profiler_view span=0" ), "a double click fits the whole frame again" );

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		program::editing_picture picture;
		stock::list < uint8_t > pixels;
		stock::text why;

		picture.made = &made;
		report.expect ( graphics::offscreen_draw ( on, 1280, 720, nullptr, program::editing_fill, &picture, pixels, why ), why.empty ( ) ? "the view paints its chart, lanes and table" : why.get ( ) );
		gpu::device_close ( on );

	}

	profiler_press ( made, profiler_node ( made, gui::node_kind::SELECTABLE, "Pause", bar_top, area.y ) );
	report.expect ( !made.profiling.capture.recording && made.profiling.paused && made.log.back ( ).starts ( "profiler_pause" ), "the same button pauses" );

	stock::text root;

	if ( report.expect ( os::folder_temp_make ( "lathe-profile-view", root ) == os::file_error::NONE, "a temporary folder is made" ) ) {

		stock::text path = stock::path_join ( root, stock::text ( "editor.profile" ) );

		workshop::shell_act ( made, stock::writer ( ).add ( "profiler_save file=" ).add ( workshop::actions_quoted ( path ) ).get ( ) );
		workshop::shell_act ( made, "profiler_clear" );
		report.expect ( tools::capture_count ( capture ) == 0, "clearing empties the profiler" );
		workshop::shell_act ( made, stock::writer ( ).add ( "profiler_open file=" ).add ( workshop::actions_quoted ( path ) ).get ( ) );
		report.expect ( tools::capture_count ( capture ) == 6 && capture.opened_file && made.status.find ( "opened 6 frames" ) >= 0, made.status.get ( ) );
		shell_frame_point ( made, 0.0f, 0.0f, false );
		report.expect ( shell_node ( made, gui::node_kind::TEXT, "busy work" ) != nullptr, "and the opened frames fill the view" );
		os::folder_remove_tree ( root );

	}

	workshop::action_result result = workshop::actions_command ( registry, at, "profiler_pick frame=99999" );

	report.expect ( !result.fine && result.message.find ( "is not kept" ) >= 0, result.message.get ( ) );
	result = workshop::actions_command ( registry, at, "profiler_report frame=slowest" );
	report.expect ( result.fine && result.value.find ( "markers by total time" ) >= 0 && result.value.find ( "busy work" ) >= 0, "profiler_report writes a frame's times as text for agents" );

}

void tests::profiler_actions_are_menus_finder_entries_and_tools ( check& report ) {

	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::json_writer tools_out;
	const char* names [ 10 ] = { "profiler_record", "profiler_pause", "profiler_clear", "profiler_save", "profiler_open", "profiler_pick", "profiler_view", "profiler_sort", "profiler_report", "scene_stats" };
	bool menus = true;

	profiler_shell_start ( made, registry, at, font, bytes );

	for ( const char* name : names ) {

		const workshop::action_definition* one = workshop::actions_find ( registry, name );

		menus = menus && one && one->menu.starts ( "Profile/" ) && !one->journaled && !one->description.empty ( );

	}

	report.expect ( menus, "every profiler action is in the Profile menu, out of the undo history" );

	stock::list < workshop::menu_entry > entries;

	workshop::shell_menu_entries ( made, stock::text ( "Profile" ), entries );
	report.expect ( entries.count ( ) >= 10 && entries [ 0 ].words == "Record profile" && entries [ 0 ].ready, "the Profile menu lists them" );

	stock::list < const workshop::action_definition* > found;

	report.expect ( workshop::actions_search ( registry, at, "profiler", true, found ) >= 9 && found [ 0 ]->name.starts ( "profiler_" ), "the finder finds them" );

	workshop::actions_tools ( registry, tools_out );

	stock::text listed ( tools_out.out.get ( ), tools_out.out.size ( ) );
	bool tools = true;

	for ( const char* name : names )
		tools = tools && listed.find ( stock::writer ( ).add ( ACTION_TOOL_PREFIX ).add ( name ).add ( "\"" ).get ( ) ) >= 0;

	report.expect ( tools, "and each is an MCP tool named lathe_ and the action" );

	workshop::action_context bare;

	report.expect ( !workshop::actions_command ( registry, bare, "profiler_record" ).fine, "outside the editor they are refused with the reason" );
	report.expect ( !workshop::actions_command ( registry, at, "profiler_pause" ).fine, "pausing a profiler that is not recording is refused" );
	report.expect ( !workshop::actions_command ( registry, at, "profiler_save file=nothing" ).fine, "and saving with no frames" );
	report.expect ( workshop::actions_command ( registry, at, "profiler_record frames=120" ).fine && made.profiling.capture.room == 120 && made.profiling.capture.recording, "profiler_record takes the ring's size" );
	report.expect ( workshop::actions_command ( registry, at, "profiler_view from=1.5 span=2" ).fine && made.profiling.view_from == 1500000.0 && made.profiling.view_span == 2000000.0, "profiler_view takes milliseconds" );
	report.expect ( workshop::actions_command ( registry, at, "profiler_sort column=name" ).fine && made.profiling.sort_column == SUMMARY_NAME && !made.profiling.sort_down, "names sort up unless told otherwise" );

}

void tests::profiler_recording_stays_within_budget ( check& report ) {

	world::world game;
	world::schedule plan;
	profiler_spin spins [ PROFILER_TESTS_SYSTEMS ];
	stock::list < stock::text > names;
	stock::list < int64_t > off;
	stock::list < int64_t > on;
	tools::profile_capture capture;
	tools::profile_counts counts;

	world::world_start ( game );

	for ( int32_t i = 0; i < PROFILER_TESTS_SYSTEMS; i++ ) {

		world::system_record record;

		spins [ i ].nanoseconds = 10000;
		record.name = stock::text ( stock::writer ( ).add ( "busy_" ).number ( i ).get ( ) );
		record.when = world::phase::TICK;
		record.run = profiler_system;
		record.given = &spins [ i ];
		world::schedule_add ( plan, record );

	}

	world::schedule_tick ( plan, game, nullptr );
	tools::capture_start ( capture, 64 );
	tools::capture_pause ( capture );

	for ( int32_t t = 0; t < PROFILER_TESTS_TICKS * 2; t++ ) {

		bool recording = t % 2 == 1;

		if ( recording )
			tools::capture_resume ( capture );

		int64_t began = os::clock_now ( );

		world::schedule_tick ( plan, game, nullptr );

		int64_t took = os::clock_now ( ) - began;

		if ( recording ) {

			tools::capture_frame ( capture, counts );
			tools::capture_pause ( capture );
			on.push ( took );

		} else {

			off.push ( took );

		}

	}

	stock::sort_stable ( off, profiler_earlier ( ) );
	stock::sort_stable ( on, profiler_earlier ( ) );

	double tick_off = static_cast < double > ( off [ off.count ( ) / 2 ] ) / 1.0e6;
	double tick_on = static_cast < double > ( on [ on.count ( ) / 2 ] ) / 1.0e6;
	double tick_share = ( tick_on - tick_off ) / stock::max ( tick_off, 1.0e-9 );

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );
	shell_bench_open ( bench );

	for ( int32_t i = 0; i < 40; i++ )
		workshop::journal_create ( bench.doc );

	off.clear ( );
	on.clear ( );

	for ( int32_t f = 0; f < PROFILER_TESTS_TICKS * 2; f++ ) {

		bool recording = f % 2 == 1;

		if ( recording )
			workshop::shell_act ( made, "profiler_record" );

		int64_t began = os::clock_now ( );

		shell_frame_point ( made, 0.0f, 0.0f, false );
		workshop::shell_profile_frame ( made, 0, 0, 0 );

		int64_t took = os::clock_now ( ) - began;

		if ( recording ) {

			workshop::shell_act ( made, "profiler_pause" );
			on.push ( took );

		} else {

			off.push ( took );

		}

	}

	stock::sort_stable ( off, profiler_earlier ( ) );
	stock::sort_stable ( on, profiler_earlier ( ) );

	double frame_off = static_cast < double > ( off [ off.count ( ) / 2 ] ) / 1.0e6;
	double frame_on = static_cast < double > ( on [ on.count ( ) / 2 ] ) / 1.0e6;
	double frame_cost = frame_on - frame_off;

#if defined ( LATHE_CHECKS )
	double tick_budget = 0.15;
	double frame_budget = 2.0;
#else
	double tick_budget = 0.05;
	double frame_budget = 0.5;
#endif

	stock::writer line;
	stock::writer note;

	line.add ( "recording adds under " ).fixed ( tick_budget * 100.0, 0 ).add ( "% to a tick of " ).number ( PROFILER_TESTS_SYSTEMS ).add ( " systems that each run 10 us and under " ).fixed ( frame_budget, 1 ).add ( " ms to an editor frame; the median tick took " ).fixed ( tick_off, 3 ).add ( " ms off and " ).fixed ( tick_on, 3 ).add ( " ms on, the median frame " ).fixed ( frame_off, 3 ).add ( " ms off and " ).fixed ( frame_on, 3 ).add ( " ms on" );
	note.add ( "  " ).add ( line.get ( ) ).letter ( '\n' );
	os::console_write ( note.get ( ), note.size ( ) );
	report.expect ( tick_share < tick_budget && frame_cost < frame_budget, line.get ( ) );

	tools::capture_stop ( capture );

}

void tests::profiler_view_tests ( suite& into ) {

	into.add ( "profiler_view_records_picks_zooms_and_sorts", profiler_view_records_picks_zooms_and_sorts );
	into.add ( "profiler_actions_are_menus_finder_entries_and_tools", profiler_actions_are_menus_finder_entries_and_tools );
	into.add ( "profiler_words_sit_in_the_middle_of_rows", profiler_words_sit_in_the_middle_of_rows );
	into.add ( "profiler_recording_stays_within_budget", profiler_recording_stays_within_budget );

}