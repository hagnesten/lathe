#include "workshop/views/profiler/profiler.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "gui/paint/paint.h"
#include "gui/widgets/viewport/viewport.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/selectable/selectable.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "fonts/text/layout/layout.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const float workshop::profiler_colors [ static_cast < int32_t > ( tools::mark_group::COUNT ) + 1 ] [ 4 ] = {

	{ 0.55f, 0.62f, 0.74f, 1.0f },
	{ 0.36f, 0.70f, 0.70f, 1.0f },
	{ 0.42f, 0.62f, 0.94f, 1.0f },
	{ 0.56f, 0.66f, 0.90f, 1.0f },
	{ 0.40f, 0.76f, 0.50f, 1.0f },
	{ 0.92f, 0.64f, 0.32f, 1.0f },
	{ 0.88f, 0.50f, 0.54f, 1.0f },
	{ 0.66f, 0.66f, 0.66f, 1.0f },
	{ 0.88f, 0.76f, 0.34f, 1.0f }

};

void workshop::views_profiler ( shell& made ) {

	gui::context& ui = made.ui;
	const tools::profile_frame* frame = profiling_picked ( made.profiling );
	int32_t box = gui::panel ( ui, "profiler", gui::tone::PANEL, made.look.space_small, made.look.space_small );

	gui::grow ( ui, box, 1.0f );
	views_profiler_bar ( made, frame );

	int32_t chart = gui::viewport ( ui, "profiler chart", views_profiler_chart_draw, &made );

	ui.nodes [ chart ].grow = 0.0f;
	ui.nodes [ chart ].want_height = PROFILER_CHART;

	uint64_t chart_id = ui.nodes [ chart ].id;
	int32_t timeline = gui::viewport ( ui, "profiler timeline", views_profiler_timeline_draw, &made );
	uint64_t timeline_id = ui.nodes [ timeline ].id;

	gui::grow ( ui, timeline, 1.0f );
	views_profiler_table ( made, frame );
	gui::end ( ui );

	const gui::node* chart_before = gui::nodes_before ( ui, chart_id );
	const gui::node* line_before = gui::nodes_before ( ui, timeline_id );

	if ( chart_before ) {

		gui::node area = *chart_before;

		views_profiler_chart_input ( made, area.x, area.y, area.width, area.height );

	}

	if ( line_before ) {

		gui::node area = *line_before;

		views_profiler_timeline_input ( made, area.x, area.y, area.width, area.height );

	}

}

void workshop::views_profiler_bar ( shell& made, const tools::profile_frame* frame ) {

	gui::context& ui = made.ui;
	profiling_state& state = made.profiling;
	const tools::profile_capture& capture = state.capture;
	int32_t bar = gui::row ( ui, "profiler bar", made.look.space_small );
	int32_t record = ui.nodes.count ( );
	stock::list < stock::text > rings;
	const int32_t sizes [ PROFILER_RINGS ] = { 120, 300, 600, 1200, 4000 };
	int32_t picked = -1;
	int32_t shown = 1;

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( views_space_tool_button ( made, capture.recording ? "Pause" : "Record", capture.recording ? "profiler_pause" : "profiler_record", capture.recording ? gui::glyph::PAUSE : gui::glyph::RECORD, capture.recording ) )
		shell_act ( made, capture.recording ? "profiler_pause" : "profiler_record" );

	if ( capture.recording )
		ui.nodes [ record ].icon_ink = gui::tone::DANGER;

	if ( views_space_tool_button ( made, "Clear", "profiler_clear", gui::glyph::REMOVE, false ) )
		shell_act ( made, "profiler_clear" );

	if ( views_space_tool_button ( made, "Open capture", "profiler_open", gui::glyph::FOLDER, false ) )
		state.browsing = true;

	if ( views_space_tool_button ( made, "Save capture", "profiler_save", gui::glyph::SAVE, false ) ) {

		made.console_wants = stock::text ( "profiler_save file=" );
		shell_show ( made, dock_view::CONSOLE );

	}

	for ( int32_t i = 0; i < PROFILER_RINGS; i++ ) {

		rings.push ( stock::text ( stock::writer ( ).number ( sizes [ i ] ).add ( " frames" ).get ( ) ) );

		if ( sizes [ i ] == capture.room )
			shown = i;

	}

	int32_t chosen = ui.nodes.count ( );

	if ( gui::choice ( ui, "profiler frames", rings [ shown ].get ( ), rings, picked ) && picked >= 0 && picked < PROFILER_RINGS )
		shell_act ( made, action_line ( "profiler_record" ).number ( "frames", sizes [ picked ] ) );

	gui::tip ( ui, chosen, "How many recent frames the profiler keeps; picking a size starts a fresh recording" );

	if ( views_space_tool_button ( made, "Slowest frame", "profiler_pick", gui::glyph::CHART, false ) )
		shell_act ( made, "profiler_pick frame=slowest" );

	stock::writer said;

	views_profiler_details ( made, frame, said );

	int32_t words = gui::label ( ui, said.get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, words, 1.0f );
	ui.nodes [ words ].cut_end = true;
	ui.nodes [ words ].tip = said.take ( );
	gui::end ( ui );

}

void workshop::views_profiler_details ( const shell& made, const tools::profile_frame* frame, stock::writer& out ) {

	const profiling_state& state = made.profiling;
	const tools::profile_capture& capture = state.capture;

	if ( !frame ) {

		out.add ( capture.recording ? "Recording; frames appear here as they finish" : "Record to see where each frame's time goes" );

		return;

	}

	if ( state.picked_mark >= 0 && state.picked_mark < frame->marks.count ( ) ) {

		const tools::profile_mark& mark = frame->marks [ state.picked_mark ];

		out.add ( tools::capture_name_text ( capture, mark.name ) ).add ( ": " );
		profiling_time ( out, mark.length );
		out.add ( ", self " );
		profiling_time ( out, mark.self );
		out.add ( ", at " );
		profiling_time ( out, mark.start );
		out.add ( " on " ).add ( tools::capture_lane_name ( capture, mark.lane ) ).add ( ", " ).add ( tools::marks_group_name ( static_cast < tools::mark_group > ( mark.group ) ) );

		return;

	}

	if ( state.picked_pass >= 0 && state.picked_pass < frame->passes.count ( ) ) {

		const tools::profile_pass& pass = frame->passes [ state.picked_pass ];

		out.add ( tools::capture_name_text ( capture, pass.name ) ).add ( " on the graphics card: " );
		profiling_time ( out, pass.length );
		out.add ( ", at " );
		profiling_time ( out, pass.start );

		return;

	}

	out.add ( "Frame " ).natural ( frame->number ).add ( ": " );
	profiling_time ( out, frame->length );

	if ( frame->gpu_done ) {

		out.add ( ", graphics card " );
		profiling_time ( out, frame->gpu_length );

	}

	out.add ( ", " ).number ( frame->counts.ticks ).add ( frame->counts.ticks == 1 ? " tick, " : " ticks, " ).number ( frame->counts.draws ).add ( frame->counts.draws == 1 ? " draw" : " draws" );

	if ( capture.opened_file )
		out.add ( ", from " ).add ( state.file );
	else if ( !capture.recording )
		out.add ( ", paused" );

}

void workshop::views_profiler_head ( shell& made, const char* words, int32_t column, float width ) {

	gui::context& ui = made.ui;
	profiling_state& state = made.profiling;
	stock::writer named;
	bool sorted = column == state.sort_column;

	named.add ( words );

	if ( sorted )
		named.add ( state.sort_down ? " \xE2\x86\x93" : " \xE2\x86\x91" );

	int32_t at = ui.nodes.count ( );

	if ( gui::selectable ( ui, named.get ( ), false ) ) {

		bool down = sorted ? !state.sort_down : column != SUMMARY_NAME;

		shell_act ( made, action_line ( "profiler_sort" ).text ( "column", tools::summary_column_name ( column ) ).text ( "order", down ? "down" : "up" ) );

	}

	ui.nodes [ at ].flat = true;
	ui.nodes [ at ].padding = 0.0f;
	ui.nodes [ at ].ink = sorted ? gui::tone::TEXT : gui::tone::TEXT_DIM;
	ui.nodes [ at ].want_height = made.look.control_height;
	ui.nodes [ at ].cut_end = true;
	gui::tip ( ui, at, "Sort the markers by this column; click again to turn the order around" );

	if ( width > 0.0f )
		gui::size ( ui, at, width, made.look.control_height );
	else
		gui::grow ( ui, at, 1.0f );

}

void workshop::views_profiler_table ( shell& made, const tools::profile_frame* frame ) {

	gui::context& ui = made.ui;
	profiling_state& state = made.profiling;
	const tools::profile_capture& capture = state.capture;
	int32_t table = gui::column ( ui, "profiler table", 0.0f );
	stock::list < tools::summary_row > rows;

	gui::grow ( ui, table, PROFILER_TABLE_SHARE );

	int32_t head = gui::row ( ui, "profiler head", made.look.space, made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	ui.nodes [ head ].fill = gui::tone::RAISED;
	ui.nodes [ head ].ruled = true;
	gui::size ( ui, gui::row ( ui, "swatch room" ), PROFILER_SWATCH, 0.0f );
	gui::end ( ui );
	views_profiler_head ( made, "Marker", SUMMARY_NAME, 0.0f );

	int32_t kind = gui::label ( ui, "Kind", gui::tone::TEXT_DIM );

	gui::size ( ui, kind, PROFILER_KIND_WIDTH, 0.0f );
	views_profiler_head ( made, "Calls", SUMMARY_CALLS, PROFILER_CALLS_WIDTH );
	views_profiler_head ( made, "Self", SUMMARY_SELF, PROFILER_TIME_WIDTH );

	int32_t summed = ui.nodes.count ( );

	views_profiler_head ( made, "Total", SUMMARY_TOTAL, PROFILER_TIME_WIDTH );
	gui::end ( ui );

	int32_t list = gui::scroller ( ui, "profiler rows", 0.0f );
	bool started = ui.pointer.down && !ui.was_down;

	gui::grow ( ui, list, 1.0f );
	gui::scroller_heading ( ui, list, summed );

	if ( frame ) {

		tools::summary_rows ( *frame, SUMMARY_ALL_LANES, rows );
		tools::summary_sort ( capture, rows, state.sort_column, state.sort_down );

	}

	for ( int32_t i = 0; i < rows.count ( ); i++ ) {

		const tools::summary_row& one = rows [ i ];
		stock::writer key;
		stock::writer calls;
		stock::writer self;
		stock::writer total;

		key.add ( "marker " ).number ( one.name ).letter ( ' ' ).number ( one.group );

		int32_t row = gui::row ( ui, key.get ( ), made.look.space, made.look.space_small );
		bool hovered = ui.nodes [ row ].hovered;
		bool lit = state.picked_name == one.name;

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].ruled = true;
		ui.nodes [ row ].fill = lit ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;
		gui::swatch ( ui, "group", views_profiler_color ( one.group ), PROFILER_SWATCH );

		int32_t named = gui::label ( ui, tools::capture_name_text ( capture, one.name ), gui::tone::TEXT );

		gui::grow ( ui, named, 1.0f );
		ui.nodes [ named ].cut_end = true;
		ui.nodes [ named ].tip = stock::text ( tools::capture_name_text ( capture, one.name ) );
		gui::size ( ui, gui::label ( ui, tools::marks_group_name ( static_cast < tools::mark_group > ( one.group ) ), gui::tone::TEXT_DIM ), PROFILER_KIND_WIDTH, 0.0f );
		calls.number ( one.calls );
		profiling_time ( self, one.self );
		profiling_time ( total, one.total );
		gui::size ( ui, gui::label ( ui, calls.get ( ), gui::tone::TEXT_DIM ), PROFILER_CALLS_WIDTH, 0.0f );
		gui::size ( ui, gui::label ( ui, self.get ( ), gui::tone::TEXT ), PROFILER_TIME_WIDTH, 0.0f );
		gui::size ( ui, gui::label ( ui, total.get ( ), gui::tone::TEXT ), PROFILER_TIME_WIDTH, 0.0f );
		gui::end ( ui );

		if ( started && hovered && !gui::nodes_over_block ( ui ) ) {

			state.picked_name = lit ? -1 : one.name;
			state.picked_mark = -1;
			state.picked_pass = -1;

		}

	}

	if ( rows.empty ( ) ) {

		int32_t said = gui::label ( ui, frame ? "No markers in this frame" : capture.recording ? "Waiting for the first frame" : "Record to fill the marker table: Profile > Record, or the red button above", gui::tone::TEXT_DIM );

		ui.nodes [ said ].cut_end = true;

	}

	gui::end ( ui );
	gui::end ( ui );

}

float workshop::views_profiler_chart_scale ( const shell& made ) {

	const tools::profile_capture& capture = made.profiling.capture;
	double most = 0.0;

	for ( int32_t i = 0; i < tools::capture_count ( capture ); i++ )
		most = stock::max ( most, static_cast < double > ( tools::capture_at ( capture, i )->length ) / 1.0e6 );

	double scale = 1000.0 / 60.0 / 64.0;

	while ( scale < most * 1.05 && scale < 4000.0 )
		scale *= 2.0;

	return static_cast < float > ( scale );

}

void workshop::views_profiler_chart_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const profiling_state& state = made.profiling;
	const tools::profile_capture& capture = state.capture;
	int32_t count = tools::capture_count ( capture );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* border = gui::style_color ( made.look, gui::tone::BORDER );

	if ( count == 0 || capture.room <= 0 ) {

		views_profiler_words ( made, paint, capture.recording ? "Waiting for the first frame" : "Frame times show here while the profiler records", x + made.look.space, views_words_top ( made, y, height ), dim, width );

		return;

	}

	float scale = views_profiler_chart_scale ( made );
	float floor = y + height - 2.0f;
	float tall = height - 6.0f;
	float step = width / static_cast < float > ( capture.room );
	int32_t picked = profiling_index ( state );
	int32_t main = -1;
	int64_t memory_most = 1;

	for ( int32_t l = 0; l < capture.lanes.count ( ); l++ )
		if ( capture.lanes [ l ].name == "main" && main < 0 )
			main = l;

	for ( int32_t i = 0; i < count; i++ )
		memory_most = stock::max ( memory_most, tools::summary_memory ( capture, *tools::capture_at ( capture, i ) ) );

	const float marks [ 2 ] = { 1000.0f / 60.0f, 1000.0f / 30.0f };
	const char* names [ 2 ] = { "60 fps", "30 fps" };
	float room = made.look.text + 6.0f;
	float last_guide = floor;

	for ( int32_t g = 0; g < 2; g++ ) {

		float line_y = stock::round ( floor - marks [ g ] / scale * tall );

		if ( marks [ g ] > scale || line_y > floor - room || line_y < y + room * 2.0f || last_guide - line_y < room )
			continue;

		graphics::canvas_rectangle ( paint, x, line_y, width, 1.0f, border );
		views_profiler_words ( made, paint, names [ g ], x + made.look.space_small, line_y - made.look.text - 3.0f, dim, width );
		last_guide = line_y;

	}

	float last_x = 0.0f;
	float last_y = 0.0f;
	float memory_color [ 4 ] = { 0.95f, 0.78f, 0.36f, 0.9f };

	for ( int32_t i = 0; i < count; i++ ) {

		const tools::profile_frame& one = *tools::capture_at ( capture, i );
		float left = x + width - static_cast < float > ( count - i ) * step;
		float wide = stock::max ( 1.0f, step - ( step > 3.0f ? 1.0f : 0.0f ) );
		double groups [ static_cast < int32_t > ( tools::mark_group::COUNT ) ] = { };
		double used = 0.0;

		if ( i == picked )
			graphics::canvas_rectangle ( paint, left, y, stock::max ( wide, 2.0f ), height, gui::style_color ( made.look, gui::tone::ACCENT_SOFT ) );

		for ( const tools::profile_mark& mark : one.marks ) {

			if ( mark.depth != 0 || ( main >= 0 && mark.lane != main ) || mark.group >= static_cast < uint8_t > ( tools::mark_group::COUNT ) )
				continue;

			groups [ mark.group ] += static_cast < double > ( mark.length ) / 1.0e6;
			used += static_cast < double > ( mark.length ) / 1.0e6;

		}

		float bottom = floor;

		for ( int32_t g = 0; g < static_cast < int32_t > ( tools::mark_group::COUNT ); g++ ) {

			if ( groups [ g ] <= 0.0 )
				continue;

			float part = static_cast < float > ( groups [ g ] ) / scale * tall;

			graphics::canvas_rectangle ( paint, left, bottom - part, wide, part, profiler_colors [ g ] );
			bottom -= part;

		}

		double rest = static_cast < double > ( one.length ) / 1.0e6 - used;

		if ( rest > 0.0 ) {

			float part = static_cast < float > ( rest ) / scale * tall;

			graphics::canvas_rectangle ( paint, left, bottom - part, wide, part, dim );

		}

		float memory_y = floor - static_cast < float > ( static_cast < double > ( tools::summary_memory ( capture, one ) ) / static_cast < double > ( memory_most ) ) * tall;
		float memory_x = left + wide * 0.5f;

		if ( i > 0 )
			graphics::canvas_line ( paint, last_x, last_y, memory_x, memory_y, 1.0f, memory_color );

		last_x = memory_x;
		last_y = memory_y;

	}

	if ( picked >= 0 ) {

		float left = x + width - static_cast < float > ( count - picked ) * step;

		graphics::canvas_frame ( paint, left - 1.0f, y + 1.0f, stock::max ( step, 2.0f ) + 1.0f, height - 2.0f, 0.0f, 1.0f, gui::style_color ( made.look, gui::tone::ACCENT ) );

	}

	stock::writer top;

	profiling_time ( top, static_cast < int64_t > ( static_cast < double > ( scale ) * 1.0e6 ) );

	float label = views_profiler_measure ( made, top.get ( ) );

	graphics::canvas_rectangle ( paint, x + made.look.space_small - 2.0f, y + 2.0f, label + 4.0f, made.look.text + 4.0f, gui::style_color ( made.look, gui::tone::BACKGROUND ) );
	views_profiler_words ( made, paint, top.get ( ), x + made.look.space_small, y + 2.0f, dim, label + 1.0f );

}

void workshop::views_profiler_chart_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	profiling_state& state = made.profiling;
	const tools::profile_capture& capture = state.capture;
	int32_t count = tools::capture_count ( capture );
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	bool started = ui.pointer.down && !ui.was_down;

	if ( !ui.pointer.down )
		state.picking = false;

	if ( started && over )
		state.picking = true;

	if ( !state.picking || count == 0 || capture.room <= 0 )
		return;

	float step = width / static_cast < float > ( capture.room );
	int32_t from_right = static_cast < int32_t > ( ( x + width - ui.pointer.x ) / step );
	int32_t index = stock::clamp ( count - 1 - from_right, 0, count - 1 );
	uint64_t number = tools::capture_at ( capture, index )->number;

	if ( number != state.picked )
		shell_act ( made, action_line ( "profiler_pick" ).natural ( "frame", number ) );

}

float workshop::views_profiler_x ( const profiler_box& box, double nanoseconds ) {

	return box.left + static_cast < float > ( ( nanoseconds - box.from ) / box.span * static_cast < double > ( box.right - box.left ) );

}

double workshop::views_profiler_time ( const profiler_box& box, float px ) {

	return box.from + static_cast < double > ( px - box.left ) / static_cast < double > ( stock::max ( 1.0f, box.right - box.left ) ) * box.span;

}

void workshop::views_profiler_layout ( const shell& made, const tools::profile_frame& frame, float x, float y, float width, float height, profiler_box& out ) {

	const profiling_state& state = made.profiling;
	const tools::profile_capture& capture = state.capture;
	int32_t lanes = capture.lanes.count ( );
	stock::list < int32_t > deepest;
	int32_t main = -1;

	out.x = x;
	out.y = y;
	out.width = width;
	out.height = height;
	out.left = x + PROFILER_GUTTER;
	out.right = stock::max ( out.left + 1.0f, x + width - made.look.space );
	out.lanes_top = y + PROFILER_RULER;
	out.span = state.view_span > 0.0 ? state.view_span : stock::max ( 1000.0, static_cast < double > ( frame.length ) );
	out.from = state.view_span > 0.0 ? state.view_from : 0.0;
	out.lanes.clear ( );
	deepest.fill ( lanes, -1 );

	for ( const tools::profile_mark& mark : frame.marks )
		if ( mark.lane >= 0 && mark.lane < lanes && mark.group != static_cast < uint8_t > ( tools::mark_group::LOAD ) )
			deepest [ mark.lane ] = stock::max ( deepest [ mark.lane ], static_cast < int32_t > ( mark.depth ) );

	for ( int32_t l = 0; l < lanes; l++ )
		if ( capture.lanes [ l ].name == "main" && main < 0 )
			main = l;

	float top = out.lanes_top - state.lanes_scroll;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t l = 0; l < lanes; l++ ) {

			bool first = l == main;

			if ( ( pass == 0 ) != first || ( !first && deepest [ l ] < 0 ) )
				continue;

			profiler_lane_box lane;

			lane.kind = PROFILER_LANE_THREAD;
			lane.lane = l;
			lane.rows = stock::clamp ( deepest [ l ] + 1, 1, PROFILER_ROWS_MOST );
			lane.top = top;
			lane.height = static_cast < float > ( lane.rows ) * PROFILER_ROW + PROFILER_LANE_PAD * 2.0f;
			out.lanes.push ( lane );
			top += lane.height;

		}

	}

	int32_t gpu_rows = 1;

	for ( const tools::profile_pass& pass : frame.passes )
		gpu_rows = stock::max ( gpu_rows, pass.depth + 1 );

	const int32_t kinds [ PROFILER_LANE_SHARED ] = { PROFILER_LANE_GPU, PROFILER_LANE_LOADING, PROFILER_LANE_MEMORY, PROFILER_LANE_SOUND, PROFILER_LANE_NETWORK, PROFILER_LANE_PRESS };
	const int32_t rows [ PROFILER_LANE_SHARED ] = { stock::min ( gpu_rows, PROFILER_ROWS_MOST ), 1, 1, frame.counts.levels.count ( ) + 1, 1, 2 };

	for ( int32_t k = 0; k < PROFILER_LANE_SHARED; k++ ) {

		profiler_lane_box lane;

		lane.kind = kinds [ k ];
		lane.lane = -1;
		lane.rows = rows [ k ];
		lane.top = top;
		lane.height = static_cast < float > ( lane.rows ) * PROFILER_ROW + PROFILER_LANE_PAD * 2.0f;
		out.lanes.push ( lane );
		top += lane.height;

	}

	out.content = top + state.lanes_scroll - out.lanes_top;

}

double workshop::views_profiler_step ( double span, float width ) {

	double wanted = span / static_cast < double > ( stock::max ( 1.0f, width / PROFILER_TICK_SPACING ) );
	double step = 100.0;

	while ( step < wanted ) {

		if ( step * 2.0 >= wanted )
			return step * 2.0;

		if ( step * 5.0 >= wanted )
			return step * 5.0;

		step *= 10.0;

	}

	return step;

}

stock::text workshop::views_profiler_tick ( double nanoseconds, double step ) {

	stock::writer out;

	if ( step >= 1.0e6 )
		out.fixed ( nanoseconds / 1.0e6, step >= 1.0e7 ? 0 : 1 ).add ( " ms" );
	else if ( step >= 1.0e5 )
		out.fixed ( nanoseconds / 1.0e6, 2 ).add ( " ms" );
	else if ( step >= 1.0e3 )
		out.fixed ( nanoseconds / 1.0e3, 0 ).add ( " us" );
	else
		out.fixed ( nanoseconds / 1.0e3, 1 ).add ( " us" );

	return out.take ( );

}

void workshop::views_profiler_ruler ( const shell& made, const profiler_box& box, graphics::canvas& paint ) {

	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* border = gui::style_color ( made.look, gui::tone::BORDER );
	double step = views_profiler_step ( box.span, box.right - box.left );
	double first = stock::ceil ( box.from / step ) * step;

	graphics::canvas_rectangle ( paint, box.x, box.y, box.width, PROFILER_RULER, gui::style_color ( made.look, gui::tone::RAISED ) );
	graphics::canvas_rectangle ( paint, box.x, box.y + PROFILER_RULER - 1.0f, box.width, 1.0f, border );

	for ( double at = first; at <= box.from + box.span; at += step ) {

		float tick = stock::round ( views_profiler_x ( box, at ) );

		if ( tick < box.left || tick > box.right )
			continue;

		graphics::canvas_rectangle ( paint, tick, box.y + PROFILER_RULER - 6.0f, 1.0f, 5.0f, dim );
		graphics::canvas_rectangle ( paint, tick, box.lanes_top, 1.0f, box.y + box.height - box.lanes_top, border );

		stock::text label = views_profiler_tick ( at, step );
		float wide = views_profiler_measure ( made, label.get ( ) );

		if ( tick + 3.0f + wide <= box.right )
			views_profiler_words ( made, paint, label.get ( ), tick + 3.0f, views_words_top ( made, box.y, PROFILER_RULER ), dim, wide + 1.0f );

	}

}

void workshop::views_profiler_timeline_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const profiling_state& state = made.profiling;
	const tools::profile_capture& capture = state.capture;
	const tools::profile_frame* frame = profiling_picked ( state );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* border = gui::style_color ( made.look, gui::tone::BORDER );

	if ( !frame ) {

		views_profiler_words ( made, paint, "Pick a frame in the chart above to see its timeline: threads, graphics card, loading, memory, sound and network", x + made.look.space, y + made.look.space, dim, width - made.look.space * 2.0f );

		return;

	}

	profiler_box box;

	views_profiler_layout ( made, *frame, x, y, width, height, box );
	graphics::canvas_rectangle ( paint, x, box.lanes_top, PROFILER_GUTTER, y + height - box.lanes_top, gui::style_color ( made.look, gui::tone::RAISED ) );
	views_profiler_ruler ( made, box, paint );
	graphics::canvas_clip_push ( paint, x, box.lanes_top, width, y + height - box.lanes_top );

	for ( const profiler_lane_box& lane : box.lanes ) {

		if ( lane.top > y + height || lane.top + lane.height < box.lanes_top )
			continue;

		stock::writer named;

		if ( lane.kind == PROFILER_LANE_THREAD )
			named.add ( tools::capture_lane_name ( capture, lane.lane ) );
		else if ( lane.kind == PROFILER_LANE_GPU )
			named.add ( "graphics card" );
		else if ( lane.kind == PROFILER_LANE_LOADING )
			named.add ( "loading" );
		else if ( lane.kind == PROFILER_LANE_MEMORY )
			named.add ( "memory" );
		else if ( lane.kind == PROFILER_LANE_SOUND )
			named.add ( "sound" );
		else if ( lane.kind == PROFILER_LANE_NETWORK )
			named.add ( "network" );
		else
			named.add ( "last press" );

		graphics::canvas_rectangle ( paint, x, lane.top + lane.height - 1.0f, width, 1.0f, border );
		views_profiler_words ( made, paint, named.get ( ), x + made.look.space, views_words_top ( made, lane.top + PROFILER_LANE_PAD, PROFILER_ROW - 1.0f ), lane.kind == PROFILER_LANE_THREAD ? text : dim, PROFILER_GUTTER - made.look.space * 2.0f );
		graphics::canvas_clip_push ( paint, box.left, lane.top, box.right - box.left, lane.height );
		views_profiler_lane ( made, *frame, box, lane, paint );
		graphics::canvas_clip_pop ( paint );

	}

	graphics::canvas_clip_pop ( paint );
	graphics::canvas_rectangle ( paint, x + PROFILER_GUTTER - 1.0f, box.lanes_top, 1.0f, y + height - box.lanes_top, border );

	float seen = y + height - box.lanes_top;
	float hidden = box.content - seen;

	if ( hidden <= 0.5f || seen <= 0.0f )
		return;

	float length = 0.0f;
	float start = gui::paint_bar_place ( seen, box.content, hidden, state.lanes_scroll, length );

	graphics::canvas_rounded ( paint, x + width - SCROLLER_BAR - 1.0f, box.lanes_top + start, SCROLLER_BAR, length, SCROLLER_BAR * 0.5f, border );

}

void workshop::views_profiler_lane ( const shell& made, const tools::profile_frame& frame, const profiler_box& box, const profiler_lane_box& lane, graphics::canvas& paint ) {

	const profiling_state& state = made.profiling;
	const tools::profile_capture& capture = state.capture;
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	float words_y = views_words_top ( made, lane.top + PROFILER_LANE_PAD, PROFILER_ROW - 1.0f );

	if ( lane.kind == PROFILER_LANE_THREAD || lane.kind == PROFILER_LANE_LOADING ) {

		bool any = false;

		for ( int32_t i = 0; i < frame.marks.count ( ); i++ ) {

			const tools::profile_mark& mark = frame.marks [ i ];
			bool loading = mark.group == static_cast < uint8_t > ( tools::mark_group::LOAD );

			if ( lane.kind == PROFILER_LANE_LOADING ? !loading : ( loading || mark.lane != lane.lane ) )
				continue;

			float row = lane.kind == PROFILER_LANE_LOADING ? 0.0f : static_cast < float > ( stock::min ( static_cast < int32_t > ( mark.depth ), PROFILER_ROWS_MOST - 1 ) );

			views_profiler_bar_shape ( made, paint, box, lane.top + PROFILER_LANE_PAD + row * PROFILER_ROW, static_cast < double > ( mark.start ), static_cast < double > ( mark.length ), tools::capture_name_text ( capture, mark.name ), views_profiler_color ( mark.group ), state.picked_mark == i, state.picked_name == mark.name );
			any = true;

		}

		if ( !any && lane.kind == PROFILER_LANE_LOADING )
			views_profiler_words ( made, paint, "No files were loaded in this frame", box.left + made.look.space, words_y, dim, box.right - box.left );

		return;

	}

	if ( lane.kind == PROFILER_LANE_GPU ) {

		if ( !frame.gpu_done ) {

			views_profiler_words ( made, paint, capture.gpu_note.get ( ), box.left + made.look.space, words_y, dim, box.right - box.left - made.look.space );

			return;

		}

		for ( int32_t i = 0; i < frame.passes.count ( ); i++ ) {

			const tools::profile_pass& pass = frame.passes [ i ];
			float row = static_cast < float > ( stock::min ( pass.depth, PROFILER_ROWS_MOST - 1 ) );

			views_profiler_bar_shape ( made, paint, box, lane.top + PROFILER_LANE_PAD + row * PROFILER_ROW, static_cast < double > ( pass.start ), static_cast < double > ( pass.length ), tools::capture_name_text ( capture, pass.name ), profiler_colors [ static_cast < int32_t > ( tools::mark_group::COUNT ) ], state.picked_pass == i, state.picked_name == pass.name );

		}

		if ( frame.passes.empty ( ) )
			views_profiler_words ( made, paint, "No passes were timed in this frame", box.left + made.look.space, words_y, dim, box.right - box.left );

		return;

	}

	if ( lane.kind == PROFILER_LANE_MEMORY ) {

		views_profiler_memory ( made, frame, box, lane, paint );

		return;

	}

	if ( lane.kind == PROFILER_LANE_SOUND ) {

		views_profiler_sound ( made, frame, box, lane, paint );

		return;

	}

	if ( lane.kind == PROFILER_LANE_PRESS ) {

		views_profiler_press ( made, frame, box, lane, paint );

		return;

	}

	if ( frame.counts.links <= 0 ) {

		views_profiler_words ( made, paint, capture.network_note.get ( ), box.left + made.look.space, words_y, dim, box.right - box.left - made.look.space );

		return;

	}

	views_profiler_words ( made, paint, views_profiler_network ( frame.counts ).get ( ), box.left + made.look.space, words_y, dim, box.right - box.left - made.look.space );

}

void workshop::views_profiler_sound ( const shell& made, const tools::profile_frame& frame, const profiler_box& box, const profiler_lane_box& lane, graphics::canvas& paint ) {

	const tools::profile_capture& capture = made.profiling.capture;
	const tools::profile_counts& counts = frame.counts;
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	float left = box.left + made.look.space;
	float room = box.right - left;
	float text_y = views_words_top ( made, lane.top + PROFILER_LANE_PAD, PROFILER_ROW - 1.0f );
	stock::writer said;

	if ( counts.levels.empty ( ) ) {

		views_profiler_words ( made, paint, "No game was playing in this frame", left, text_y, dim, room );

		return;

	}

	said.number ( counts.voices ).add ( counts.voices == 1 ? " voice heard, " : " voices heard, " ).number ( counts.silent_voices ).add ( " silent" );
	views_profiler_words ( made, paint, said.get ( ), left, text_y, dim, room );

	for ( int32_t l = 0; l < counts.levels.count ( ); l++ ) {

		const tools::profile_level& level = counts.levels [ l ];
		float down = static_cast < float > ( l + 1 ) * PROFILER_ROW;
		float share = stock::clamp ( 1.0f - level.decibels / PROFILER_SOUND_FLOOR, 0.0f, 1.0f );
		float wide = stock::round ( share * stock::max ( 0.0f, room - PROFILER_SOUND_WORDS ) );

		said.clear ( );
		said.add ( tools::capture_name_text ( capture, level.name ) ).letter ( ' ' );

		if ( level.decibels <= PROFILER_SOUND_FLOOR )
			said.add ( "quiet" );
		else
			said.fixed ( static_cast < double > ( level.decibels ), 1 ).add ( " dB" );

		views_profiler_words ( made, paint, said.get ( ), left, text_y + down, dim, PROFILER_SOUND_WORDS - made.look.space );
		graphics::canvas_rectangle ( paint, left + PROFILER_SOUND_WORDS, lane.top + PROFILER_LANE_PAD + down + 1.0f, wide, PROFILER_ROW - 3.0f, gui::style_color ( made.look, level.decibels > 0.0f ? gui::tone::DANGER : gui::tone::ACCENT ) );

	}

}

stock::text workshop::views_profiler_network ( const tools::profile_counts& counts ) {

	stock::writer said;

	said.number ( counts.links ).add ( counts.links == 1 ? " client, round trip " : " clients, round trip " ).fixed ( static_cast < double > ( counts.rtt ) / 1000.0, 1 ).add ( " ms, loss " ).fixed ( static_cast < double > ( counts.loss ) / 100.0, 1 ).add ( "%, out " ).bytes ( counts.sent ).add ( ", in " ).bytes ( counts.received ).add ( ", snapshot " ).bytes ( counts.snapshot ).add ( ", " ).number ( counts.corrections ).add ( counts.corrections == 1 ? " correction" : " corrections" );

	return said.take ( );

}

void workshop::views_profiler_press ( const shell& made, const tools::profile_frame& frame, const profiler_box& box, const profiler_lane_box& lane, graphics::canvas& paint ) {

	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float shades [ 2 ] [ 4 ] = { { 0.66f, 0.66f, 0.66f, 1.0f }, { 0.54f, 0.54f, 0.54f, 1.0f } };
	const float ink [ 4 ] = { 0.07f, 0.08f, 0.1f, 1.0f };
	float words_y = views_words_top ( made, lane.top + PROFILER_LANE_PAD, PROFILER_ROW - 1.0f );
	int64_t stages [ DELAYS_STAGES ] = { };

	for ( int32_t i = 0; i < DELAYS_STAGES; i++ )
		stages [ i ] = static_cast < int64_t > ( frame.counts.press [ i ] ) * 1000;

	const int64_t sums [ 2 ] = { play::delays_sum ( stages, true ), play::delays_sum ( stages, false ) };

	if ( sums [ 0 ] + sums [ 1 ] == 0 ) {

		views_profiler_words ( made, paint, "Press a key or mouse button in the running game to see how long it takes to show and to be answered", box.left + made.look.space, words_y, dim, box.right - box.left - made.look.space );

		return;

	}

	float left = box.left + PROFILER_PRESS_WORDS;
	double scale = static_cast < double > ( box.right - left ) / static_cast < double > ( stock::max ( sums [ 0 ], sums [ 1 ] ) );

	for ( int32_t row = 0; row < 2; row++ ) {

		float down = static_cast < float > ( row ) * PROFILER_ROW;
		int64_t from = 0;
		stock::writer sum;

		sum.add ( row == 0 ? "picture " : "answer " );
		profiling_time ( sum, sums [ row ] );
		views_profiler_words ( made, paint, sum.get ( ), box.left + made.look.space, words_y + down, dim, PROFILER_PRESS_WORDS - made.look.space );

		for ( int32_t i = row == 0 ? 0 : DELAYS_PICTURE_STAGES; i < ( row == 0 ? DELAYS_PICTURE_STAGES : DELAYS_STAGES ); i++ ) {

			float x0 = left + stock::round ( static_cast < float > ( static_cast < double > ( from ) * scale ) );

			from += stages [ i ];

			float part = left + stock::round ( static_cast < float > ( static_cast < double > ( from ) * scale ) ) - x0;

			if ( part < 1.0f )
				continue;

			stock::writer said;

			said.add ( play::delays_names [ i ] ).letter ( ' ' );
			profiling_time ( said, stages [ i ] );
			graphics::canvas_rectangle ( paint, x0, lane.top + PROFILER_LANE_PAD + down, stock::max ( 1.0f, part - 1.0f ), PROFILER_ROW - 1.0f, shades [ i % 2 ] );

			if ( views_profiler_measure ( made, said.get ( ) ) + 8.0f <= part )
				views_profiler_words ( made, paint, said.get ( ), x0 + 4.0f, words_y + down, ink, part - 8.0f );

		}

	}

}

void workshop::views_profiler_memory ( const shell& made, const tools::profile_frame& frame, const profiler_box& box, const profiler_lane_box& lane, graphics::canvas& paint ) {

	const tools::profile_capture& capture = made.profiling.capture;
	int64_t total = tools::summary_memory ( capture, frame );
	float left = box.left;
	float wide = box.right - box.left;
	float top = lane.top + PROFILER_LANE_PAD;
	bool taken [ FRAMES_TAGS ] = { };
	const float ink [ 4 ] = { 0.07f, 0.08f, 0.1f, 1.0f };
	const float shades [ 4 ] [ 4 ] = { { 0.95f, 0.78f, 0.36f, 1.0f }, { 0.86f, 0.70f, 0.32f, 1.0f }, { 0.78f, 0.64f, 0.30f, 1.0f }, { 0.70f, 0.58f, 0.28f, 1.0f } };
	const float full [ 4 ] = { 0.94f, 0.45f, 0.42f, 1.0f };

	if ( total <= 0 )
		return;

	for ( int32_t round = 0; round < capture.tags && round < FRAMES_TAGS; round++ ) {

		int32_t best = -1;

		for ( int32_t t = 0; t < capture.tags && t < FRAMES_TAGS; t++ )
			if ( !taken [ t ] && frame.memory [ t ] > 0 && ( best < 0 || frame.memory [ t ] > frame.memory [ best ] ) )
				best = t;

		if ( best < 0 )
			break;

		taken [ best ] = true;

		float part = static_cast < float > ( static_cast < double > ( frame.memory [ best ] ) / static_cast < double > ( total ) ) * wide;

		if ( part < 1.0f )
			continue;

		const project* game = made.at ? made.at->game : nullptr;
		int32_t kind = game && best < capture.tag_names.count ( ) ? tools::budgets_tag ( capture.tag_names [ best ] ) : -1;
		bool over = kind >= 0 && tools::budgets_over ( game->budgets, kind, frame.memory [ best ] );

		graphics::canvas_rectangle ( paint, stock::round ( left ), top, stock::max ( 1.0f, stock::round ( part ) - 1.0f ), PROFILER_ROW - 1.0f, over ? full : shades [ round % 4 ] );

		stock::writer said;

		said.add ( best < capture.tag_names.count ( ) ? capture.tag_names [ best ].get ( ) : "" ).letter ( ' ' );
		profiling_bytes ( said, frame.memory [ best ] );

		if ( views_profiler_measure ( made, said.get ( ) ) + 8.0f <= part )
			views_profiler_words ( made, paint, said.get ( ), stock::round ( left ) + 4.0f, views_words_top ( made, top, PROFILER_ROW - 1.0f ), ink, part - 8.0f );

		left += part;

	}

}

void workshop::views_profiler_bar_shape ( const shell& made, graphics::canvas& paint, const profiler_box& box, float top, double start, double length, const char* name, const float* fill, bool picked, bool lit ) {

	float x0 = views_profiler_x ( box, start );
	float x1 = views_profiler_x ( box, start + length );

	if ( x1 < box.left || x0 > box.right )
		return;

	x0 = stock::max ( x0, box.left - 2.0f );
	x1 = stock::min ( x1, box.right + 2.0f );

	float wide = stock::max ( 1.0f, x1 - x0 - 1.0f );
	float shade [ 4 ] = { fill [ 0 ], fill [ 1 ], fill [ 2 ], fill [ 3 ] };
	const float ink [ 4 ] = { 0.07f, 0.08f, 0.1f, 1.0f };

	if ( lit )
		for ( int32_t c = 0; c < 3; c++ )
			shade [ c ] = stock::min ( 1.0f, shade [ c ] * 1.18f + 0.06f );

	graphics::canvas_rectangle ( paint, x0, top, wide, PROFILER_ROW - 1.0f, shade );

	if ( picked || lit )
		graphics::canvas_frame ( paint, x0, top, wide, PROFILER_ROW - 1.0f, 0.0f, picked ? 2.0f : 1.0f, gui::style_color ( made.look, picked ? gui::tone::TEXT : gui::tone::ACCENT ) );

	if ( wide < 24.0f || !name || !name [ 0 ] )
		return;

	stock::writer said;

	said.add ( name ).letter ( ' ' );
	profiling_time ( said, static_cast < int64_t > ( length ) );

	float room = wide - 8.0f;
	float visible_left = stock::max ( x0, box.left );
	float text_y = views_words_top ( made, top, PROFILER_ROW - 1.0f );

	if ( views_profiler_measure ( made, said.get ( ) ) <= room )
		views_profiler_words ( made, paint, said.get ( ), stock::round ( visible_left + 4.0f ), text_y, ink, room );
	else if ( views_profiler_measure ( made, name ) <= room )
		views_profiler_words ( made, paint, name, stock::round ( visible_left + 4.0f ), text_y, ink, room );

}

const float* workshop::views_profiler_color ( uint8_t group ) {

	int32_t at = group < static_cast < uint8_t > ( tools::mark_group::COUNT ) ? group : 0;

	return profiler_colors [ at ];

}

float workshop::views_profiler_measure ( const shell& made, const char* words ) {

	if ( !made.font || !words || !words [ 0 ] )
		return 0.0f;

	fonts::text_layout laid;
	fonts::text_style style;

	style.size = made.look.text;
	fonts::layout_text ( *made.font, words, stock::length ( words ), style, laid );

	return laid.width;

}

float workshop::views_profiler_words ( const shell& made, graphics::canvas& paint, const char* words, float x, float y, const float* color, float room ) {

	if ( !made.font || !words || !words [ 0 ] )
		return 0.0f;

	fonts::text_layout laid;
	fonts::text_style style;

	style.size = made.look.text;
	fonts::layout_text ( *made.font, words, stock::length ( words ), style, laid );

	if ( laid.width > room + 0.5f ) {

		stock::text shorter = gui::paint_fit ( made.ui, stock::text ( words ), style.size, room, false, false, made.font );

		fonts::layout_text ( *made.font, shorter.get ( ), shorter.size ( ), style, laid );
		graphics::canvas_clip_push ( paint, x, y - 2.0f, stock::max ( 0.0f, room ), laid.line_height + 4.0f );
		graphics::canvas_text ( paint, *made.font, made.ui.face, style.size, laid, x, y, color );
		graphics::canvas_clip_pop ( paint );

		return room;

	}

	graphics::canvas_text ( paint, *made.font, made.ui.face, style.size, laid, x, y, color );

	return laid.width;

}

bool workshop::views_profiler_hit ( const shell& made, const tools::profile_frame& frame, const profiler_box& box, float px, float py, int32_t& mark, int32_t& pass ) {

	mark = -1;
	pass = -1;

	if ( px < box.left || px > box.right || py < box.lanes_top )
		return false;

	for ( const profiler_lane_box& lane : box.lanes ) {

		if ( py < lane.top + PROFILER_LANE_PAD || py >= lane.top + lane.height - PROFILER_LANE_PAD )
			continue;

		int32_t row = static_cast < int32_t > ( ( py - lane.top - PROFILER_LANE_PAD ) / PROFILER_ROW );

		if ( lane.kind == PROFILER_LANE_GPU ) {

			for ( int32_t i = frame.passes.count ( ) - 1; i >= 0; i-- ) {

				const tools::profile_pass& one = frame.passes [ i ];
				float x0 = views_profiler_x ( box, static_cast < double > ( one.start ) );
				float x1 = stock::max ( x0 + 2.0f, views_profiler_x ( box, static_cast < double > ( one.start + one.length ) ) );

				if ( stock::min ( one.depth, PROFILER_ROWS_MOST - 1 ) == row && px >= x0 && px <= x1 ) {

					pass = i;

					return true;

				}

			}

			return false;

		}

		if ( lane.kind != PROFILER_LANE_THREAD && lane.kind != PROFILER_LANE_LOADING )
			return false;

		for ( int32_t i = frame.marks.count ( ) - 1; i >= 0; i-- ) {

			const tools::profile_mark& one = frame.marks [ i ];
			bool loading = one.group == static_cast < uint8_t > ( tools::mark_group::LOAD );

			if ( lane.kind == PROFILER_LANE_LOADING ? !loading : ( loading || one.lane != lane.lane || stock::min ( static_cast < int32_t > ( one.depth ), PROFILER_ROWS_MOST - 1 ) != row ) )
				continue;

			float x0 = views_profiler_x ( box, static_cast < double > ( one.start ) );
			float x1 = stock::max ( x0 + 2.0f, views_profiler_x ( box, static_cast < double > ( one.start + one.length ) ) );

			if ( px >= x0 && px <= x1 ) {

				mark = i;

				return true;

			}

		}

		return false;

	}

	return false;

}

void workshop::views_profiler_timeline_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	profiling_state& state = made.profiling;
	const tools::profile_frame* frame = profiling_picked ( state );

	if ( !frame ) {

		state.pressing = false;
		state.panning = false;

		return;

	}

	profiler_box box;
	bool over = gui::input_hits ( ui.pointer, x, y, width, height ) && !gui::nodes_over_block ( ui );
	bool started = ui.pointer.down && !ui.was_down;
	float px = ui.pointer.x;
	float py = ui.pointer.y;

	views_profiler_layout ( made, *frame, x, y, width, height, box );
	state.lanes_scroll = stock::clamp ( state.lanes_scroll, 0.0f, stock::max ( 0.0f, box.content - ( height - PROFILER_RULER ) ) );

	if ( over && ui.pointer.wheel != 0.0f && !ui.wheel_used ) {

		ui.wheel_used = true;

		if ( ui.pointer.shift || px < box.left ) {

			state.lanes_scroll = stock::clamp ( state.lanes_scroll - ui.pointer.wheel * PROFILER_ROW * 2.0f, 0.0f, stock::max ( 0.0f, box.content - ( height - PROFILER_RULER ) ) );

		} else {

			double at = views_profiler_time ( box, px );
			double span = box.span * ( ui.pointer.wheel > 0.0f ? PROFILER_ZOOM : 1.0 / PROFILER_ZOOM );

			span = stock::clamp ( span, PROFILING_SPAN_LEAST, PROFILING_SPAN_MOST );

			double from = stock::max ( 0.0, at - static_cast < double > ( px - box.left ) / static_cast < double > ( stock::max ( 1.0f, box.right - box.left ) ) * span );

			shell_act ( made, action_line ( "profiler_view" ).real ( "from", from / 1.0e6 ).real ( "span", span / 1.0e6 ) );

		}

	}

	if ( started && over && px >= box.left ) {

		state.pressing = true;
		state.panning = false;
		state.pan_x = px;
		state.pan_y = py;
		state.pan_from = box.from;
		state.pan_span = box.span;

		if ( ui.pointer.twice ) {

			state.pressing = false;
			shell_act ( made, "profiler_view span=0" );

		}

		return;

	}

	if ( !state.pressing )
		return;

	if ( ui.pointer.down ) {

		if ( !state.panning && stock::abs ( px - state.pan_x ) > PROFILER_DRAG )
			state.panning = true;

		if ( state.panning ) {

			state.view_span = state.pan_span;
			state.view_from = stock::max ( 0.0, state.pan_from - static_cast < double > ( px - state.pan_x ) / static_cast < double > ( stock::max ( 1.0f, box.right - box.left ) ) * state.pan_span );

		}

		return;

	}

	state.pressing = false;

	if ( state.panning ) {

		state.panning = false;
		shell_act ( made, action_line ( "profiler_view" ).real ( "from", state.view_from / 1.0e6 ).real ( "span", state.view_span / 1.0e6 ) );

		return;

	}

	int32_t mark = -1;
	int32_t pass = -1;

	views_profiler_hit ( made, *frame, box, state.pan_x, state.pan_y, mark, pass );
	state.picked_mark = mark;
	state.picked_pass = pass;
	state.picked_name = mark >= 0 ? frame->marks [ mark ].name : pass >= 0 ? frame->passes [ pass ].name : -1;

}