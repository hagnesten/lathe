#include "workshop/views/gestures/gestures.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/machine/machine.h"
#include "workshop/views/scene/scene.h"
#include "workshop/views/space/space.h"
#include "workshop/views/spread/spread.h"
#include "animation/skeletal/gestures/gestures.h"
#include "workshop/naming/naming.h"
#include "gui/input/input.h"
#include "gui/paint/paint.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "play/characters/characters.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

const animation::shelf_model* workshop::views_gestures_model ( const shell& made ) {

	uint64_t character = views_machine_character ( made );
	const world::world* in = shell_world ( made );
	const animation::shelf_model* model = character && in ? play::characters_model ( *in, world::scenes_find ( *in, character ) ) : nullptr;

	return model && !model->failed ? model : nullptr;

}

float workshop::views_gestures_end ( const animation::shelf_model* model, const animation::machine_section& section ) {

	int32_t clip = model ? animation::shelf_clip_find ( *model, section.clip.get ( ) ) : -1;
	float length = clip >= 0 ? model->clips [ clip ].length : section.from + GESTURES_UNKNOWN;

	return section.to > 0.0f ? ( clip >= 0 ? stock::min ( section.to, length ) : section.to ) : length;

}

float workshop::views_gestures_scale ( const shell& made, const animation::machine& shown, float width ) {

	const animation::shelf_model* model = views_gestures_model ( made );
	float longest = GESTURES_LEAST;

	for ( const animation::machine_gesture& one : shown.gestures ) {

		float length = 0.0f;

		for ( const animation::machine_section& section : one.sections )
			length += stock::max ( views_gestures_end ( model, section ) - section.from, GESTURES_LEAST ) / section.speed;

		longest = stock::max ( longest, length );

	}

	return stock::max ( width - MACHINE_MARGIN * 2.0f, 1.0f ) / longest;

}

workshop::gesture_box workshop::views_gestures_box ( const shell& made, const animation::machine& shown, int32_t gesture, int32_t section, float x, float y, float width ) {

	const animation::shelf_model* model = views_gestures_model ( made );
	const machine_sheet& sheet = made.machine;
	const animation::machine_gesture& one = shown.gestures [ gesture ];
	gesture_box box;
	float at = 0.0f;
	float length = 0.0f;

	box.scale = views_gestures_scale ( made, shown, width );

	for ( int32_t s = 0; s <= section; s++ ) {

		float end = views_gestures_end ( model, one.sections [ s ] );

		if ( sheet.drag == MACHINING_DRAG_EDGE && sheet.gesture == gesture && sheet.section == s )
			end = stock::max ( sheet.edge, one.sections [ s ].from + GESTURES_LEAST );

		at += length;
		length = stock::max ( end - one.sections [ s ].from, GESTURES_LEAST ) / one.sections [ s ].speed;

	}

	box.left = stock::round ( x + MACHINE_MARGIN + at * box.scale );
	box.width = stock::round ( x + MACHINE_MARGIN + ( at + length ) * box.scale ) - box.left;
	box.top = stock::round ( y + made.look.space_large + sheet.pan [ 1 ] + static_cast < float > ( gesture ) * GESTURES_ROW + GESTURES_TITLE );

	return box;

}

bool workshop::views_gestures_hit ( const shell& made, const animation::machine& shown, float x, float y, float width, int32_t& gesture, int32_t& section, bool& edge ) {

	float px = made.ui.pointer.x;
	float py = made.ui.pointer.y;

	for ( int32_t g = 0; g < shown.gestures.count ( ); g++ ) {

		for ( int32_t s = shown.gestures [ g ].sections.count ( ) - 1; s >= 0; s-- ) {

			gesture_box box = views_gestures_box ( made, shown, g, s, x, y, width );

			if ( py < box.top - GESTURES_TITLE || py >= box.top + GESTURES_STRIP )
				continue;

			gesture = g;
			section = -1;
			edge = false;

			if ( py >= box.top && px >= box.left && px < box.left + box.width + GESTURES_EDGE ) {

				section = s;
				edge = stock::abs ( px - box.left - box.width ) <= GESTURES_EDGE;

				return true;

			}

			if ( s == 0 )
				return true;

		}

	}

	return false;

}

stock::text workshop::views_gestures_words ( const animation::machine_gesture& gesture, int32_t section ) {

	const animation::machine_section& one = gesture.sections [ section ];
	bool last = section == gesture.sections.count ( ) - 1;
	stock::writer out;

	out.add ( one.clip );

	if ( one.next == section )
		out.add ( ", repeats" );
	else if ( one.next < 0 && !last )
		out.add ( ", ends" );
	else if ( one.next >= 0 && one.next != section + 1 )
		out.add ( ", then " ).add ( gesture.sections [ one.next ].name );

	return out.take ( );

}

void workshop::views_gestures_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height ) {

	shell& made = *static_cast < shell* > ( given );
	const machine_sheet& sheet = made.machine;
	const animation::machine* shown = views_machine_load ( made );
	const float* text = gui::style_color ( made.look, gui::tone::TEXT );
	const float* dim = gui::style_color ( made.look, gui::tone::TEXT_DIM );
	const float* accent = gui::style_color ( made.look, gui::tone::MARK );
	const float* border = gui::style_color ( made.look, gui::tone::BORDER );
	const float* raised = gui::style_color ( made.look, gui::tone::RAISED );

	graphics::canvas_rectangle ( paint, x, y, width, height, gui::style_color ( made.look, gui::tone::BACKGROUND ) );

	if ( !shown )
		return;

	if ( shown->gestures.empty ( ) ) {

		views_scene_words ( made, paint, "No gestures yet. Add one for a move that plays once over the states, such as a reload or a wave", x + made.look.space_large, y + made.look.space_large, dim );

		return;

	}

	lathe::gesture_3d run;
	uint64_t character = made.play.playing && made.play.in ? views_machine_character ( made ) : 0;

	if ( character )
		world::cells_read ( *made.play.in, world::scenes_find ( *made.play.in, character ), made.play.in->types.gesture_3d, run );

	graphics::canvas_clip_push ( paint, x, y, width, height );

	for ( int32_t g = 0; g < shown->gestures.count ( ); g++ ) {

		const animation::machine_gesture& one = shown->gestures [ g ];
		bool mine = g == sheet.gesture;

		for ( int32_t s = 0; s < one.sections.count ( ); s++ ) {

			const animation::machine_section& section = one.sections [ s ];
			gesture_box box = views_gestures_box ( made, *shown, g, s, x, y, width );
			bool picked = mine && s == sheet.section;
			float line = stock::round ( box.top + ( GESTURES_STRIP - made.look.text * 2.0f ) * 0.5f ) - 2.0f;
			float wide = stock::max ( box.width - 1.0f, 1.0f );
			float room = stock::max ( wide - made.look.space * 2.0f, 0.0f );

			if ( s == 0 )
				views_scene_words ( made, paint, one.layer.name.get ( ), box.left, box.top - GESTURES_TITLE, mine ? text : dim );

			graphics::canvas_rounded ( paint, box.left, box.top, wide, GESTURES_STRIP, 4.0f, raised );
			graphics::canvas_frame ( paint, box.left, box.top, wide, GESTURES_STRIP, 4.0f, picked ? 2.0f : 1.0f, picked ? accent : border );
			views_scene_words ( made, paint, gui::paint_fit ( made.ui, section.name, made.look.text, room ).get ( ), box.left + made.look.space, line, text );
			views_scene_words ( made, paint, gui::paint_fit ( made.ui, views_gestures_words ( one, s ), made.look.text, room ).get ( ), box.left + made.look.space, line + made.look.text, dim );

			if ( section.arrive_to > section.arrive_from ) {

				float opens = stock::round ( ( section.arrive_from - section.from ) / section.speed * box.scale );
				float closes = stock::min ( stock::round ( ( section.arrive_to - section.from ) / section.speed * box.scale ), wide - 4.0f );

				graphics::canvas_rectangle ( paint, box.left + stock::max ( opens, 4.0f ), box.top + GESTURES_STRIP - 4.0f, stock::max ( closes - stock::max ( opens, 4.0f ), 1.0f ), 2.0f, accent );

			}

			if ( run.now_gesture == one.key && run.now_section == section.key )
				graphics::canvas_rectangle ( paint, stock::round ( box.left + ( run.time - section.from ) / section.speed * box.scale ), box.top - 2.0f, 2.0f, GESTURES_STRIP + 4.0f, accent );

		}

	}

	graphics::canvas_clip_pop ( paint );

}

void workshop::views_gestures_input ( shell& made, float x, float y, float width, float height ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	const animation::machine* shown = views_machine_load ( made );
	bool held = made.play.playing || ( shown && !shown->from.empty ( ) );

	if ( !shown || sheet.gesture >= shown->gestures.count ( ) ) {

		sheet.drag = MACHINING_DRAG_NONE;

		return;

	}

	if ( sheet.drag == MACHINING_DRAG_PAN ) {

		float most = stock::max ( static_cast < float > ( shown->gestures.count ( ) ) * GESTURES_ROW + made.look.space_large - height, 0.0f );

		sheet.pan [ 1 ] = stock::clamp ( sheet.pan [ 1 ] + ui.pointer.y - sheet.drag_y, -most, 0.0f );
		sheet.drag_y = ui.pointer.y;

		if ( !ui.pointer.down )
			sheet.drag = MACHINING_DRAG_NONE;

		return;

	}

	if ( sheet.drag == MACHINING_DRAG_EDGE ) {

		const animation::machine_gesture& gesture = shown->gestures [ sheet.gesture ];
		const animation::machine_section& section = gesture.sections [ sheet.section ];
		const animation::shelf_model* model = views_gestures_model ( made );
		int32_t clip = model ? animation::shelf_clip_find ( *model, section.clip.get ( ) ) : -1;
		float whole = clip >= 0 ? model->clips [ clip ].length : 1.0e6f;
		float scale = views_gestures_scale ( made, *shown, width );
		float was = views_gestures_end ( model, section );

		sheet.edge = stock::clamp ( stock::round ( ( was + ( ui.pointer.x - sheet.drag_x ) / scale * section.speed ) / GESTURES_SNAP ) * GESTURES_SNAP, section.from + GESTURES_LEAST, whole );

		if ( ui.pointer.down )
			return;

		sheet.drag = MACHINING_DRAG_NONE;

		if ( stock::abs ( sheet.edge - was ) >= GESTURES_SNAP * 0.5f )
			shell_act ( made, stock::writer ( ).add ( "machine_section_set path=" ).add ( actions_quoted ( sheet.path ) ).add ( " gesture=" ).add ( actions_quoted ( gesture.layer.name ) ).add ( " section=" ).add ( actions_quoted ( section.name ) ).add ( " to=" ).real ( sheet.edge >= whole ? 0.0f : sheet.edge ).get ( ) );

		return;

	}

	if ( !gui::input_hits ( ui.pointer, x, y, width, height ) || gui::nodes_over_block ( ui ) || !ui.pointer.down || ui.was_down )
		return;

	int32_t gesture = -1;
	int32_t section = -1;
	bool edge = false;

	sheet.drag_x = ui.pointer.x;
	sheet.drag_y = ui.pointer.y;

	if ( !views_gestures_hit ( made, *shown, x, y, width, gesture, section, edge ) ) {

		sheet.drag = MACHINING_DRAG_PAN;

		return;

	}

	sheet.gesture = gesture;
	sheet.section = section;

	if ( !edge || held )
		return;

	sheet.edge = views_gestures_end ( views_gestures_model ( made ), shown->gestures [ gesture ].sections [ section ] );
	sheet.drag = MACHINING_DRAG_EDGE;

}

void workshop::views_gestures_bar ( shell& made, const animation::machine& shown, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const machine_sheet& sheet = made.machine;
	stock::text path = actions_quoted ( sheet.path );
	stock::list < stock::text > clips;
	int32_t bar = gui::row ( ui, "gestures bar", made.look.space_small );
	bool own = shown.from.empty ( );

	gui::align ( ui, bar, gui::node_align::CENTER );
	views_spread_clips ( made, shown, clips );

	if ( views_space_tool_button ( made, "Back to the states", "machine_edit", gui::glyph::HIERARCHY, false ) )
		wanted = stock::writer ( ).add ( "machine_edit path=" ).add ( path ).add ( " gestures=false" ).take ( );

	gui::label ( ui, stock::writer ( ).add ( "Gestures of " ).add ( sheet.path ).get ( ), gui::tone::TEXT_DIM );

	if ( own && !clips.empty ( ) && views_space_tool_button ( made, "Add gesture", "machine_gesture_add", gui::glyph::ADD, false ) ) {

		stock::text name = views_machine_free_name ( "Gesture ", shown.gestures.count ( ) + 1, [ & ] ( const char* tried ) {

			return animation::gestures_find ( shown, animation::machines_key ( tried ) ) >= 0;

		} );

		wanted = stock::writer ( ).add ( "machine_gesture_add path=" ).add ( path ).add ( " name=" ).add ( actions_quoted ( name ) ).add ( " clip=" ).add ( actions_quoted ( clips [ 0 ] ) ).take ( );

	}

	gui::end ( ui );

}

bool workshop::views_gestures_field ( shell& made, const char* title, const char* value, bool held, int32_t index, stock::text& typed ) {

	gui::context& ui = made.ui;
	int32_t line = gui::row ( ui, "gesture field", made.look.space_small, 0.0f, index );

	gui::align ( ui, line, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, title, gui::tone::TEXT_DIM, GESTURES_LABELS + index ), SPREAD_LABEL_WIDTH, 0.0f );

	int32_t place = ui.nodes.count ( );
	bool changed = views_machine_typed ( made, "gesture value", value, held, GESTURES_LABELS + index, typed );

	gui::grow ( ui, place, 1.0f );
	gui::end ( ui );

	return changed;

}

void workshop::views_gestures_number ( shell& made, const char* title, const char* argument, float value, bool held, int32_t index, const stock::text& target, stock::text& wanted ) {

	stock::text typed;

	if ( views_gestures_field ( made, title, stock::writer ( ).real ( value ).get ( ), held, index, typed ) && !typed.empty ( ) )
		wanted = stock::writer ( ).add ( target ).letter ( ' ' ).add ( argument ).letter ( '=' ).add ( actions_quoted ( typed ) ).take ( );

}

void workshop::views_gestures_truth ( shell& made, const char* title, const char* argument, bool value, bool held, int32_t index, const stock::text& target, stock::text& wanted ) {

	gui::context& ui = made.ui;
	int32_t line = gui::row ( ui, "gesture truth", made.look.space_small, 0.0f, index );

	gui::align ( ui, line, gui::node_align::CENTER );

	if ( gui::check ( ui, "gesture check", value, index ) && !held )
		wanted = stock::writer ( ).add ( target ).letter ( ' ' ).add ( argument ).add ( value ? "=false" : "=true" ).take ( );

	gui::label ( ui, title, gui::tone::TEXT_DIM, GESTURES_LABELS + index );
	gui::end ( ui );

}

void workshop::views_gestures_side ( shell& made, const animation::machine& shown, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	int32_t side = gui::scroller ( ui, "gestures side", made.look.space_small, made.look.space_small );
	bool held = !shown.from.empty ( );

	gui::size ( ui, side, width, 0.0f );
	gui::grow ( ui, side, 0.0f );

	if ( sheet.gesture < 0 || sheet.gesture >= shown.gestures.count ( ) ) {

		gui::label ( ui, shown.gestures.empty ( ) ? "None yet" : "Pick a gesture", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	const animation::machine_gesture& one = shown.gestures [ sheet.gesture ];
	stock::text target = stock::writer ( ).add ( "machine_gesture_set path=" ).add ( actions_quoted ( sheet.path ) ).add ( " gesture=" ).add ( actions_quoted ( one.layer.name ) ).take ( );
	stock::text typed;
	stock::writer mask;

	for ( const stock::text& joint : one.layer.mask )
		mask.add ( mask.size ( ) > 0 ? " " : "" ).add ( joint );

	gui::label ( ui, "Gesture" );

	if ( views_gestures_field ( made, "Name", one.layer.name.get ( ), held, 0, typed ) && !typed.empty ( ) )
		wanted = stock::writer ( ).add ( target ).add ( " name=" ).add ( actions_quoted ( typed ) ).take ( );

	if ( views_gestures_field ( made, "Joints", one.layer.mask.empty ( ) ? "all" : mask.get ( ), held, 1, typed ) )
		wanted = stock::writer ( ).add ( target ).add ( " mask=" ).add ( typed.empty ( ) ? stock::text ( "all" ) : actions_quoted ( typed ) ).take ( );

	views_gestures_number ( made, "Blend in", "blend_in", one.in, held, 2, target, wanted );
	views_gestures_number ( made, "Out", "blend_out", one.out, held, 3, target, wanted );
	views_gestures_number ( made, "Between", "blend", one.between, held, 4, target, wanted );
	views_gestures_truth ( made, "Adds to the pose", "additive", one.layer.additive, held, 5, target, wanted );
	views_gestures_truth ( made, "Moves the character", "root_motion", one.root_motion, held, 6, target, wanted );

	uint64_t character = made.play.playing ? views_machine_character ( made ) : 0;

	gui::size ( ui, gui::space ( ui, "gesture buttons gap", 0.0f ), 0.0f, made.look.space_small );
	gui::row ( ui, "gesture buttons", made.look.space_small );

	if ( character && gui::button ( ui, "Play", GESTURES_LABELS ) ) {

		stock::writer line;

		line.add ( "gesture_play id=@" ).natural ( character ).add ( " gesture=" ).add ( actions_quoted ( one.layer.name ) );

		if ( sheet.section >= 0 && sheet.section < one.sections.count ( ) )
			line.add ( " section=" ).add ( actions_quoted ( one.sections [ sheet.section ].name ) );

		wanted = line.take ( );

	}

	if ( !held && !made.play.playing && gui::button ( ui, "Add section" ) ) {

		stock::text name = views_machine_free_name ( "Section ", one.sections.count ( ) + 1, [ & ] ( const char* tried ) {

			return animation::gestures_section_find ( one, animation::machines_key ( tried ) ) >= 0;

		} );

		wanted = stock::writer ( ).add ( "machine_section_add path=" ).add ( actions_quoted ( sheet.path ) ).add ( " gesture=" ).add ( actions_quoted ( one.layer.name ) ).add ( " name=" ).add ( actions_quoted ( name ) ).add ( " clip=" ).add ( actions_quoted ( one.sections.back ( ).clip ) ).take ( );

	}

	if ( !held && !made.play.playing && gui::button ( ui, "Remove", GESTURES_LABELS ) ) {

		wanted = stock::writer ( ).add ( "machine_gesture_remove path=" ).add ( actions_quoted ( sheet.path ) ).add ( " gesture=" ).add ( actions_quoted ( one.layer.name ) ).take ( );
		sheet.gesture = -1;
		sheet.section = -1;

	}

	gui::end ( ui );

	if ( sheet.section >= 0 && sheet.section < one.sections.count ( ) )
		views_gestures_section ( made, shown, one, wanted );

	gui::end ( ui );

}

bool workshop::views_gestures_key ( shell& made, const world::world& in, world::entity one, const world::field_record& field, stock::text& pending ) {

	gui::context& ui = made.ui;
	play::character_work read;
	lathe::gesture_3d run;
	bool whole = field.name == "gesture";

	if ( made.chosen.count ( ) > 1 || !( whole || field.name == "section" || field.name == "next" ) || !play::characters_work_read ( in, one, read ) || !read.made || !world::cells_read ( in, one, in.types.gesture_3d, run ) )
		return false;

	stock::list < stock::text > names;
	int32_t gesture = animation::gestures_find ( *read.made, run.gesture );
	uint32_t key = whole ? run.gesture : field.name == "section" ? run.section : run.next;
	int32_t picked = 0;

	names.push ( stock::text ( whole ? "None" : field.name == "section" ? "The first" : "As in the machine" ) );

	for ( int32_t i = 0; whole && i < read.made->gestures.count ( ); i++ )
		names.push ( read.made->gestures [ i ].layer.name );

	for ( int32_t i = 0; !whole && gesture >= 0 && i < read.made->gestures [ gesture ].sections.count ( ); i++ )
		names.push ( read.made->gestures [ gesture ].sections [ i ].name );

	for ( int32_t i = 1; i < names.count ( ); i++ )
		if ( animation::machines_key ( names [ i ].get ( ) ) == key )
			picked = i;

	int32_t was = picked;
	int32_t row = gui::row ( ui, field.name.get ( ), made.look.space );
	int32_t name = gui::label_name ( ui, naming_label ( field.name.get ( ) ).get ( ), gui::tone::TEXT_DIM );

	gui::align ( ui, row, gui::node_align::CENTER );
	gui::size ( ui, row, 0.0f, made.look.control_height );
	gui::size ( ui, name, INSPECTOR_NAME_WIDTH, 0.0f );
	gui::keep_start ( ui, name );
	ui.nodes [ name ].inset = PAINT_ARROW + made.look.space_small;
	gui::tip ( ui, name, field.tip.get ( ) );

	int32_t place = ui.nodes.count ( );

	if ( made.play.playing )
		gui::label ( ui, names [ picked ].get ( ), gui::tone::TEXT, 1 );
	else if ( gui::choice ( ui, field.name.get ( ), names [ picked ].get ( ), names, picked ) && picked != was && picked >= 0 && picked < names.count ( ) )
		pending = views_field_line ( made, stock::writer ( ).add ( "gesture_3d." ).add ( field.name ).get ( ), stock::writer ( ).natural ( picked > 0 ? animation::machines_key ( names [ picked ].get ( ) ) : 0 ).take ( ) );

	gui::grow ( ui, place, 1.0f );
	gui::end ( ui );

	return true;

}

void workshop::views_gestures_section ( shell& made, const animation::machine& shown, const animation::machine_gesture& gesture, stock::text& wanted ) {

	gui::context& ui = made.ui;
	machine_sheet& sheet = made.machine;
	const animation::machine_section& section = gesture.sections [ sheet.section ];
	bool held = !shown.from.empty ( );
	uint64_t character = views_machine_character ( made );
	stock::text named = stock::writer ( ).add ( " path=" ).add ( actions_quoted ( sheet.path ) ).add ( " gesture=" ).add ( actions_quoted ( gesture.layer.name ) ).add ( " section=" ).add ( actions_quoted ( section.name ) ).take ( );
	stock::text target = stock::writer ( ).add ( "machine_section_set" ).add ( named ).take ( );
	stock::text typed;
	stock::list < stock::text > clips;
	stock::list < stock::text > names;
	int32_t picked = 0;

	views_spread_clips ( made, shown, clips );
	names.push ( stock::text ( "the end" ) );

	for ( const animation::machine_section& one : gesture.sections )
		names.push ( one.name );

	gui::size ( ui, gui::space ( ui, "gesture section gap", 0.0f ), 0.0f, made.look.space_small );
	gui::label ( ui, "Section" );

	if ( views_gestures_field ( made, "Name", section.name.get ( ), held, 10, typed ) && !typed.empty ( ) )
		wanted = stock::writer ( ).add ( target ).add ( " name=" ).add ( actions_quoted ( typed ) ).take ( );

	int32_t line = gui::row ( ui, "gesture clip", made.look.space_small );

	gui::align ( ui, line, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Clip", gui::tone::TEXT_DIM, GESTURES_LABELS + 11 ), SPREAD_LABEL_WIDTH, 0.0f );
	picked = clips.find ( section.clip );

	int32_t place = ui.nodes.count ( );

	if ( held )
		gui::label ( ui, section.clip.get ( ) );
	else if ( gui::choice ( ui, "gesture section clip", section.clip.get ( ), clips, picked ) && picked >= 0 && picked < clips.count ( ) )
		wanted = stock::writer ( ).add ( target ).add ( " clip=" ).add ( actions_quoted ( clips [ picked ] ) ).add ( " from=0 to=0" ).take ( );

	gui::grow ( ui, place, 1.0f );
	gui::end ( ui );
	views_gestures_number ( made, "From", "from", section.from, held, 12, target, wanted );
	views_gestures_number ( made, "To", "to", views_gestures_end ( views_gestures_model ( made ), section ), held, 13, target, wanted );
	views_gestures_number ( made, "Speed", "speed", section.speed, held, 14, target, wanted );
	views_gestures_number ( made, "Steer at", "arrive_from", section.arrive_from, held, 16, target, wanted );
	views_gestures_number ( made, "Arrive at", "arrive_to", section.arrive_to, held, 17, target, wanted );
	line = gui::row ( ui, "gesture next", made.look.space_small );
	gui::align ( ui, line, gui::node_align::CENTER );
	gui::size ( ui, gui::label ( ui, "Then", gui::tone::TEXT_DIM, GESTURES_LABELS + 15 ), SPREAD_LABEL_WIDTH, 0.0f );
	picked = section.next + 1;
	place = ui.nodes.count ( );

	if ( held )
		gui::label ( ui, names [ picked ].get ( ), gui::tone::TEXT, 1 );
	else if ( gui::choice ( ui, "gesture section next", names [ picked ].get ( ), names, picked ) && picked >= 0 && picked < names.count ( ) )
		wanted = stock::writer ( ).add ( target ).add ( " next=" ).add ( picked == 0 ? stock::text ( "none" ) : actions_quoted ( names [ picked ] ) ).take ( );

	gui::grow ( ui, place, 1.0f );
	gui::end ( ui );
	gui::size ( ui, gui::space ( ui, "gesture section buttons gap", 0.0f ), 0.0f, made.look.space_small );
	gui::row ( ui, "gesture section buttons", made.look.space_small );

	if ( character && !made.play.playing && gui::button ( ui, "Preview", GESTURES_LABELS + 1 ) )
		wanted = stock::writer ( ).add ( "animation_preview_3d id=@" ).natural ( character ).add ( " clip=" ).add ( actions_quoted ( section.clip ) ).add ( " time=" ).real ( section.from ).take ( );

	if ( !held && !made.play.playing && gesture.sections.count ( ) > 1 && gui::button ( ui, "Remove", GESTURES_LABELS + 1 ) ) {

		wanted = stock::writer ( ).add ( "machine_section_remove" ).add ( named ).take ( );
		sheet.section = -1;

	}

	gui::end ( ui );

}