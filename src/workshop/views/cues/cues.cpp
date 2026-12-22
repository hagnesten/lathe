#include "workshop/views/cues/cues.h"
#include "workshop/views/animation/animation.h"
#include "workshop/views/space/space.h"
#include "workshop/views/spread/spread.h"
#include "workshop/figures/figures.h"
#include "gui/input/input.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/label/label.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

workshop::cue_sheet workshop::views_cues_sheet ( const shell& made, world::entity one, const animation::shelf_model& model ) {

	cue_sheet sheet;
	int32_t clip = views_motion_clip ( made, one, model );
	const char* path = figures_machine ( *made.doc->in, one );
	const animation::shelf_machine* kept = clip >= 0 ? animation::shelf_machine_find ( path ) : nullptr;

	if ( !kept || kept->failed )
		return sheet;

	sheet.made = &kept->made;
	sheet.path = path;
	sheet.clip = model.clips [ clip ].name;
	sheet.length = model.clips [ clip ].length;

	return sheet;

}

int32_t workshop::views_cues_rows ( const cue_sheet& sheet ) {

	return sheet.made ? CUES_ROWS : 0;

}

const stock::list < animation::machine_event >& workshop::views_cues_list ( const cue_sheet& sheet, int32_t row ) {

	return row == CUES_MARKS ? sheet.made->marks : sheet.made->events;

}

const animation::machine_event* workshop::views_cues_picked ( const shell& made, const cue_sheet& sheet ) {

	const cue_pick& pick = made.animation.figure_cue;

	if ( !sheet.made || pick.index < 0 || pick.index >= views_cues_list ( sheet, pick.row ).count ( ) )
		return nullptr;

	const animation::machine_event& one = views_cues_list ( sheet, pick.row ) [ pick.index ];

	return one.clip == sheet.clip ? &one : nullptr;

}

const char* workshop::views_cues_kind ( int32_t row ) {

	return row == CUES_MARKS ? "mark" : "event";

}

const char* workshop::views_cues_name ( const cue_sheet& sheet, int32_t row ) {

	int32_t beside = 0;

	if ( row == CUES_EVENTS )
		return "event";

	for ( const animation::machine_event& one : sheet.made->marks )
		beside += one.clip == sheet.clip ? 1 : 0;

	return beside % 2 == 0 ? "left" : "right";

}

float workshop::views_cues_snap ( const cue_sheet& sheet, float time ) {

	return stock::clamp ( stock::round ( time / CUES_GRID ) * CUES_GRID, 0.0f, sheet.length );

}

stock::text workshop::views_cues_line ( const cue_sheet& sheet, const char* action, int32_t row ) {

	return stock::writer ( ).add ( action ).add ( " path=" ).add ( actions_quoted ( stock::text ( sheet.path ) ) ).add ( " kind=" ).add ( views_cues_kind ( row ) ).take ( );

}

void workshop::views_cues_draw ( const shell& made, const cue_sheet& sheet, const motion_box& box, graphics::canvas& paint ) {

	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const animation::machine_event* picked = views_cues_picked ( made, sheet );

	for ( int32_t r = 0; r < views_cues_rows ( sheet ); r++ ) {

		const stock::list < animation::machine_event >& events = views_cues_list ( sheet, r );
		float middle = box.cues_top + ( static_cast < float > ( r ) + 0.5f ) * MOTION_ROW;
		bool empty = true;

		views_motion_words ( made, paint, r == CUES_MARKS ? "Marks" : "Events", box.x + made.look.space, middle, text );

		for ( const animation::machine_event& one : events ) {

			if ( !( one.clip == sheet.clip ) )
				continue;

			bool mine = &one == picked;
			float x = views_motion_x ( box, mine && made.animation.figure_cue.dragging ? made.animation.figure_cue.time : one.time );
			float room = box.x + box.width - x;

			for ( const animation::machine_event& other : events )
				if ( other.clip == sheet.clip && other.time > one.time )
					room = stock::min ( room, views_motion_x ( box, other.time ) - x );

			empty = false;

			if ( !views_motion_inside ( box, x ) )
				continue;

			views_animation_key ( paint, x, middle, r == CUES_MARKS ? CLIPS_LINEAR : CLIPS_STEP, gui::style_color ( made.look, mine ? gui::tone::ACCENT : gui::tone::TEXT ) );

			if ( views_spread_width ( made, one.name.get ( ) ) + ANIMATION_KEY * 2.0f <= room )
				views_motion_words ( made, paint, one.name.get ( ), x + ANIMATION_KEY, middle, dim );

		}

		if ( empty )
			views_motion_words ( made, paint, r == CUES_MARKS ? "Double-click to add a mark" : "Double-click to add an event", box.time_left + ANIMATION_KEY, middle, dim );

	}

	if ( sheet.made )
		graphics::canvas_rectangle ( paint, box.x, box.rows_top - 1.0f, box.width, 1.0f, gui::style_color ( made.look, gui::tone::BORDER ) );

}

bool workshop::views_cues_input ( shell& made, const cue_sheet& sheet, const motion_box& box, bool over ) {

	const gui::pointer_state& pointer = made.ui.pointer;
	cue_pick& pick = made.animation.figure_cue;
	bool started = pointer.down && !made.ui.was_down;
	const animation::machine_event* picked = views_cues_picked ( made, sheet );

	if ( !picked )
		pick = cue_pick ( );

	if ( pick.dragging ) {

		if ( pointer.down ) {

			if ( stock::abs ( pointer.x - pick.from ) > 2.0f || pick.time != picked->time )
				pick.time = views_cues_snap ( sheet, views_motion_time ( box, pointer.x ) );

			return true;

		}

		pick.dragging = false;

		if ( pick.time != picked->time )
			shell_act ( made, stock::writer ( ).add ( views_cues_line ( sheet, "machine_event_set", pick.row ) ).add ( " index=" ).number ( pick.index ).add ( " time=" ).real ( pick.time ).get ( ) );

		return true;

	}

	if ( !sheet.made || !over || !started || pointer.x < box.time_left - MOTION_KEY )
		return false;

	if ( pointer.y < box.cues_top || pointer.y >= box.rows_top ) {

		pick = cue_pick ( );

		return false;

	}

	int32_t row = stock::clamp ( static_cast < int32_t > ( ( pointer.y - box.cues_top ) / MOTION_ROW ), 0, CUES_ROWS - 1 );
	const stock::list < animation::machine_event >& events = views_cues_list ( sheet, row );
	float nearest = CUES_REACH;

	pick = cue_pick ( );
	pick.row = row;

	for ( int32_t i = 0; i < events.count ( ); i++ ) {

		float gap = stock::abs ( views_motion_x ( box, events [ i ].time ) - pointer.x );

		if ( !( events [ i ].clip == sheet.clip ) || gap > nearest )
			continue;

		nearest = gap;
		pick.index = i;
		pick.time = events [ i ].time;

	}

	pick.from = pointer.x;
	pick.dragging = pick.index >= 0;

	if ( pick.dragging || !pointer.twice )
		return true;

	pick.index = row == CUES_MARKS ? sheet.made->own_marks : sheet.made->own_events;
	shell_act ( made, stock::writer ( ).add ( views_cues_line ( sheet, "machine_event_add", row ) ).add ( " clip=" ).add ( actions_quoted ( sheet.clip ) ).add ( " time=" ).real ( views_cues_snap ( sheet, views_motion_time ( box, pointer.x ) ) ).add ( " name=" ).add ( views_cues_name ( sheet, row ) ).get ( ) );

	return true;

}

void workshop::views_cues_field ( shell& made, const cue_sheet& sheet, const char* argument, const stock::text& shown, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const cue_pick& pick = made.animation.figure_cue;
	int32_t field = ui.nodes.count ( );
	stock::text typed;

	if ( gui::field_kept ( gui::text_field ( ui, argument, shown.get ( ), typed, pick.row * MACHINES_EVENTS_MOST + pick.index ) ) && !typed.empty ( ) && !( typed == shown ) )
		wanted = stock::writer ( ).add ( views_cues_line ( sheet, "machine_event_set", pick.row ) ).add ( " index=" ).number ( pick.index ).letter ( ' ' ).add ( argument ).letter ( '=' ).add ( actions_quoted ( typed ) ).take ( );

	gui::size ( ui, field, width, 0.0f );

}

void workshop::views_cues_bar ( shell& made, const cue_sheet& sheet, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const cue_pick& pick = made.animation.figure_cue;
	const animation::machine_event* picked = views_cues_picked ( made, sheet );

	if ( !picked )
		return;

	gui::label ( ui, pick.row == CUES_MARKS ? "Mark" : "Event", gui::tone::TEXT_DIM, 2 );
	views_cues_field ( made, sheet, "name", picked->name, CUES_FIELD, wanted );
	views_cues_field ( made, sheet, "time", stock::writer ( ).real ( picked->time ).take ( ), CUES_TIME_FIELD, wanted );

	if ( views_space_tool_button ( made, pick.row == CUES_MARKS ? "Remove mark" : "Remove event", "machine_event_remove", gui::glyph::REMOVE, false ) )
		wanted = stock::writer ( ).add ( views_cues_line ( sheet, "machine_event_remove", pick.row ) ).add ( " index=" ).number ( pick.index ).take ( );

}