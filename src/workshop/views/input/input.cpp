#include "workshop/views/input/input.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/views/devices/devices.h"
#include "workshop/views/mixer/mixer.h"
#include "workshop/views/space/space.h"
#include "workshop/naming/naming.h"
#include "input/remapping/remapping.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/keys/keys.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::input_source workshop::input_sources [ INPUT_SOURCES ] = {
	{ input::bind_source::KEY, "Key", true, true, false },
	{ input::bind_source::MOUSE, "Mouse button", true, true, false },
	{ input::bind_source::PAD_BUTTON, "Pad button", true, true, false },
	{ input::bind_source::PAD_AXIS, "Pad axis", true, true, false },
	{ input::bind_source::KEY_PAIR, "Two keys", false, true, false },
	{ input::bind_source::KEY_SQUARE, "Four keys", false, false, true },
	{ input::bind_source::PAD_STICK, "Pad stick", false, false, true },
	{ input::bind_source::PAD_SQUARE, "Four pad buttons", false, false, true },
	{ input::bind_source::MOTION, "Mouse movement", false, false, true },
	{ input::bind_source::PAD_GYRO, "Pad tilt", false, false, true },
	{ input::bind_source::DRAG, "Finger drag", false, false, true },
	{ input::bind_source::GESTURE, "Finger gesture", true, false, false },
	{ input::bind_source::FINGERS, "Two fingers", false, true, false }
};

void workshop::views_input ( shell& made ) {

	gui::context& ui = made.ui;
	bindings_sheet& sheet = made.bindings;
	int32_t box = gui::panel ( ui, "input", gui::tone::PANEL, made.look.space, made.look.space );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );
	bindings_look ( sheet, made.at ? made.at->game : nullptr );

	if ( !sheet.ready ) {

		views_input_missing ( made, wanted );
		gui::end ( ui );

	} else {

		int32_t action = input::actions_find ( sheet.file, sheet.action.get ( ) );
		int32_t context = input::actions_context_find ( sheet.file, sheet.context.get ( ) );

		views_input_bar ( made, wanted );

		const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
		float width = before ? before->width : INPUT_BESIDE;
		bool stacked = width < INPUT_BESIDE;
		int32_t body = stacked ? gui::column ( ui, "input body", made.look.space ) : gui::row ( ui, "input body", made.look.space );

		gui::grow ( ui, body, 1.0f );
		views_input_list ( made, stacked ? 0.0f : stock::clamp ( stock::floor ( width * INPUT_LIST_SHARE ), INPUT_LIST_LEAST, INPUT_LIST_MOST ), wanted );

		int32_t side = gui::scroller ( ui, stock::writer ( ).add ( sheet.devices ? "input devices" : "input one " ).add ( sheet.action ).letter ( ' ' ).add ( sheet.context ).take ( ).get ( ), made.look.space_small, made.look.space );

		ui.nodes [ side ].outlined = true;
		ui.nodes [ side ].radius = made.look.radius;
		gui::grow ( ui, side, stacked ? INPUT_STACK_SHARE : 1.0f );

		if ( sheet.devices )
			views_devices ( made );
		else if ( action != ACTIONS_NONE )
			views_input_action ( made, action, wanted );
		else if ( context > 0 )
			views_input_context ( made, context, wanted );
		else
			gui::paragraph ( ui, sheet.file.actions.empty ( ) ? "Add an action, such as jump or move, then bind keys and pad controls to it." : "Pick an action to see what is bound to it.", gui::tone::TEXT_DIM );

		gui::end ( ui );
		gui::end ( ui );
		gui::end ( ui );

	}

	if ( wanted.empty ( ) )
		return;

	shell_act ( made, wanted.get ( ) );

	if ( made.status_wrong )
		sheet.path = stock::text ( );

}

void workshop::views_input_missing ( shell& made, stock::text& wanted ) {

	const bindings_sheet& sheet = made.bindings;
	bool open = made.at && made.at->game;

	if ( !sheet.problem.empty ( ) ) {

		gui::keep_start ( made.ui, gui::label ( made.ui, stock::writer ( ).add ( stock::path_name ( sheet.path ) ).add ( ", " ).add ( sheet.problem ).take ( ).get ( ), gui::tone::DANGER ) );

		return;

	}

	gui::paragraph ( made.ui, open ? "This project has no action file yet. It names what a player does and the keys and pad controls that do it." : "Open a project to change its controls.", gui::tone::TEXT_DIM );

	if ( !open )
		return;

	gui::row ( made.ui, "input create" );

	if ( shell_button ( made, "Create action file", "input_create" ) )
		wanted = stock::text ( "input_create" );

	gui::end ( made.ui );

}

void workshop::views_input_bar ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	bindings_sheet& sheet = made.bindings;
	const char* kinds [ 3 ] = { "button", "axis", "stick" };
	stock::list < stock::text > choices;
	int32_t picked = -1;
	int32_t context = input::actions_context_find ( sheet.file, sheet.context.get ( ) );

	gui::align ( ui, gui::row ( ui, "input bar", made.look.space_small ), gui::node_align::CENTER );
	choices.push ( stock::text ( "Button, on or off" ) );
	choices.push ( stock::text ( "Axis, one number" ) );
	choices.push ( stock::text ( "Stick, two numbers" ) );

	int32_t add = ui.nodes.count ( );

	if ( gui::choice ( ui, "input add", "Add action", choices, picked ) ) {

		sheet.action = views_input_free ( made, kinds [ picked ] );
		wanted = action_line ( "input_action_add" ).text ( "name", sheet.action ).text ( "kind", kinds [ picked ] ).text ( "context", sheet.file.contexts [ stock::max ( context, 0 ) ] ).take ( );
		sheet.context = stock::text ( );
		sheet.devices = false;

	}

	gui::tip ( ui, add, shell_tip ( made, "input_action_add" ).get ( ) );

	if ( shell_button ( made, "Add context", "input_context_add" ) ) {

		sheet.context = views_input_free ( made, "context" );
		sheet.action = stock::text ( );
		sheet.devices = false;
		wanted = action_line ( "input_context_add" ).text ( "name", sheet.context ).take ( );

	}

	stock::list < stock::text > players;
	int32_t count = -1;

	for ( int32_t i = 1; i <= LATHE_LOCAL_PLAYERS; i++ )
		players.push ( stock::writer ( ).number ( i ).add ( i == 1 ? " player" : " players" ).take ( ) );

	int32_t shared = ui.nodes.count ( );

	if ( gui::choice ( ui, "input players", players [ sheet.file.players - 1 ].get ( ), players, count ) )
		wanted = action_line ( "input_players" ).number ( "count", count + 1 ).take ( );

	gui::tip ( ui, shared, shell_tip ( made, "input_players" ).get ( ) );

	int32_t words = gui::label ( ui, stock::path_name ( sheet.path ).get ( ), gui::tone::TEXT_DIM );

	views_mixer_fill ( ui, words );
	ui.nodes [ words ].cut_end = true;
	ui.nodes [ words ].inset = made.look.space;
	gui::end ( ui );

}

void workshop::views_input_list ( shell& made, float width, stock::text& wanted ) {

	gui::context& ui = made.ui;
	bindings_sheet& sheet = made.bindings;
	int32_t list = gui::scroller ( ui, "input list", 2.0f, made.look.space_small );

	ui.nodes [ list ].outlined = true;
	ui.nodes [ list ].radius = made.look.radius;
	gui::size ( ui, list, width, 0.0f );
	gui::grow ( ui, list, width > 0.0f ? 0.0f : 1.0f );

	int32_t devices = ui.nodes.count ( );

	if ( gui::selectable ( ui, "Devices", sheet.devices ) )
		sheet.devices = true;

	gui::with_icon ( ui, devices, gui::glyph::KEYS );
	gui::size ( ui, devices, 0.0f, made.look.control_height );
	gui::tip ( ui, devices, "What each keyboard, mouse and pad holds right now, and their latest changes" );

	for ( int32_t c = 0; c < sheet.file.contexts.count ( ); c++ ) {

		const stock::text& name = sheet.file.contexts [ c ];
		int32_t bar = gui::row ( ui, "context", made.look.space_small, 0.0f, c );

		gui::align ( ui, bar, gui::node_align::CENTER );
		ui.nodes [ bar ].fill = gui::tone::RAISED;
		ui.nodes [ bar ].radius = made.look.radius;

		int32_t at = ui.nodes.count ( );

		if ( c == 0 ) {

			gui::label_name ( ui, name.get ( ), gui::tone::TEXT_DIM );
			ui.nodes [ at ].inset = made.look.space_small;

		} else if ( gui::selectable ( ui, name.get ( ), sheet.context == name ) ) {

			sheet.context = name;
			sheet.action = stock::text ( );
			sheet.devices = false;

		}

		views_mixer_fill ( ui, at );
		gui::size ( ui, at, 1.0f, made.look.control_height );
		ui.nodes [ at ].cut_end = true;
		ui.nodes [ at ].ink = gui::tone::TEXT;

		if ( sheet.file.above [ c ] )
			gui::label ( ui, "above", gui::tone::TEXT_DIM );

		if ( c > 0 && views_space_tool_button ( made, "Remove context", "input_context_remove", gui::glyph::REMOVE, false ) )
			wanted = action_line ( "input_context_remove" ).text ( "context", name ).take ( );

		gui::end ( ui );

		for ( int32_t a = 0; a < sheet.file.actions.count ( ); a++ )
			if ( sheet.file.actions [ a ].context == c )
				views_input_row ( made, a );

	}

	gui::end ( ui );

}

void workshop::views_input_row ( shell& made, int32_t action ) {

	gui::context& ui = made.ui;
	bindings_sheet& sheet = made.bindings;
	const input::action& one = sheet.file.actions [ action ];
	bool held = false;
	stock::text reading = views_input_reading ( made, action, held );
	int32_t row = gui::row ( ui, "action", made.look.space_small, 0.0f, action );

	gui::align ( ui, row, gui::node_align::CENTER );

	int32_t name = ui.nodes.count ( );

	if ( gui::selectable ( ui, one.name.get ( ), sheet.action == one.name ) ) {

		sheet.action = one.name;
		sheet.context = stock::text ( );
		sheet.devices = false;

	}

	gui::grow ( ui, name, 1.0f );
	ui.nodes [ name ].want_width = 1.0f;
	ui.nodes [ name ].cut_end = true;
	ui.nodes [ name ].inset = made.look.space * 2.0f;

	int32_t words = gui::label ( ui, reading.get ( ), held ? gui::tone::ACCENT : gui::tone::TEXT_DIM );

	gui::grow ( ui, words, INPUT_CONTROL_SHARE );
	ui.nodes [ words ].want_width = 1.0f;
	ui.nodes [ words ].cut_end = true;
	gui::end ( ui );

}

stock::text workshop::views_input_reading ( shell& made, int32_t action, bool& held ) {

	const input::action& one = made.bindings.file.actions [ action ];
	stock::writer said;

	if ( made.play.playing ) {

		const play::play_state& play = shell_steered ( made );
		const input::action_value* value = input::actions_value ( play.controls, play.player, one.name.get ( ) );

		if ( !value )
			return stock::text ( );

		held = value->held;

		if ( one.kind == input::action_kind::BUTTON )
			said.add ( held ? "held" : "" );
		else if ( one.kind == input::action_kind::AXIS )
			said.fixed ( static_cast < double > ( value->x ), 2 );
		else
			said.fixed ( static_cast < double > ( value->x ), 2 ).add ( ", " ).fixed ( static_cast < double > ( value->y ), 2 );

		return said.take ( );

	}

	for ( const input::binding& bound : one.bindings )
		said.add ( said.size ( ) > 0 ? ", " : "" ).add ( input::remapping_words ( bound, os::pad_family::GENERIC ) );

	return said.take ( );

}

void workshop::views_input_context ( shell& made, int32_t context, stock::text& wanted ) {

	gui::context& ui = made.ui;
	bindings_sheet& sheet = made.bindings;
	const stock::text& name = sheet.file.contexts [ context ];
	stock::text typed;

	views_mixer_named ( made, "Name" );

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "context name", name.get ( ), typed ) ) && !( typed == name ) )
		wanted = action_line ( "input_context_set" ).text ( "context", name ).text ( "name", typed ).take ( );

	views_mixer_fill ( ui, field );
	gui::end ( ui );

	if ( views_input_check ( made, "Above", "While it is on, the controls its actions use do nothing for the contexts listed before it", sheet.file.above [ context ] ) )
		wanted = action_line ( "input_context_set" ).text ( "context", name ).truth ( "above", !sheet.file.above [ context ] ).take ( );

	gui::row ( ui, "context order", made.look.space_small );

	if ( context > 1 && shell_button ( made, "Move up", "input_context_set" ) )
		wanted = action_line ( "input_context_set" ).text ( "context", name ).number ( "place", context - 1 ).take ( );

	if ( context < sheet.file.contexts.count ( ) - 1 && shell_button ( made, "Move down", "input_context_set" ) )
		wanted = action_line ( "input_context_set" ).text ( "context", name ).number ( "place", context + 1 ).take ( );

	gui::end ( ui );
	gui::paragraph ( ui, "The game turns contexts on and off with controls.context_on. A context comes after, and so above, the ones listed before it.", gui::tone::TEXT_DIM );

	if ( !typed.empty ( ) && !wanted.empty ( ) )
		sheet.context = typed;

}

void workshop::views_input_action ( shell& made, int32_t action, stock::text& wanted ) {

	gui::context& ui = made.ui;
	bindings_sheet& sheet = made.bindings;
	input::action& one = sheet.file.actions [ action ];
	stock::list < stock::text > choices;
	stock::text typed;
	int32_t picked = -1;

	views_mixer_named ( made, "Name" );

	int32_t name = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "action name", one.name.get ( ), typed ) ) && !( typed == one.name ) ) {

		wanted = action_line ( "input_action_set" ).text ( "action", one.name ).text ( "name", typed ).take ( );
		sheet.action = typed;

	}

	views_mixer_fill ( ui, name );

	if ( views_space_tool_button ( made, "Remove action", "input_action_remove", gui::glyph::REMOVE, false ) )
		wanted = action_line ( "input_action_remove" ).text ( "action", one.name ).take ( );

	gui::end ( ui );

	bool stick = one.kind == input::action_kind::STICK;
	bool button = one.kind == input::action_kind::BUTTON;

	choices.push ( stock::text ( "By name only" ) );

	if ( stick ) {

		choices.push ( stock::text ( "move" ) );
		choices.push ( stock::text ( "look" ) );

	}

	for ( int32_t i = 0; !stick && i < ( button ? ACTIONS_BITS : LATHE_INPUT_AXES ); i++ )
		choices.push ( stock::writer ( ).add ( button ? "Button " : "Axis " ).number ( i ).take ( ) );

	if ( views_input_choice ( made, "Read as", views_input_use ( one ).get ( ), choices, picked ) )
		wanted = action_line ( "input_action_set" ).text ( "action", one.name ).text ( "use", picked == 0 ? stock::text ( "none" ) : stick ? choices [ picked ] : stock::writer ( ).number ( picked - 1 ).take ( ) ).take ( );

	if ( sheet.file.contexts.count ( ) > 1 && views_input_choice ( made, "Context", sheet.file.contexts [ one.context ].get ( ), sheet.file.contexts, picked ) )
		wanted = action_line ( "input_action_set" ).text ( "action", one.name ).text ( "context", sheet.file.contexts [ picked ] ).take ( );

	if ( one.kind == input::action_kind::BUTTON )
		views_input_timing ( made, one, wanted );

	for ( int32_t i = 0; i < one.bindings.count ( ); i++ )
		views_input_binding ( made, one, i, wanted );

	gui::row ( ui, "bind more" );

	if ( shell_button ( made, "Add binding", "input_bind" ) ) {

		input::bind_source source = one.kind == input::action_kind::BUTTON ? input::bind_source::KEY : one.kind == input::action_kind::AXIS ? input::bind_source::KEY_PAIR : input::bind_source::KEY_SQUARE;

		wanted = action_line ( "input_bind" ).text ( "action", one.name ).text ( "to", bindings_said ( one, views_input_fresh ( source ) ) ).take ( );

	}

	gui::end ( ui );

}

void workshop::views_input_timing ( shell& made, input::action& one, stock::text& wanted ) {

	const char* names [ 3 ] = { "Hold, ms", "Tap, ms", "Wait, ms" };
	const char* fields [ 3 ] = { "hold", "tap", "wait" };
	const char* tips [ 3 ] = { "How long it is held before it counts; 0 counts at once", "The longest press that counts, when it is let go; 0 counts any press as it goes down", "The shortest time between two presses; one that comes sooner is left out, and 0 takes them all" };
	int32_t* values [ 3 ] = { &one.hold, &one.tap, &one.wait };

	for ( int32_t i = 0; i < 3; i++ ) {

		float value = static_cast < float > ( *values [ i ] );
		bool done = views_input_value ( made, names [ i ], tips [ i ], value, { 0.0f, static_cast < float > ( i < 2 ? ACTIONS_LONGEST : PRESSING_WAIT_MOST ), 1.0 } );

		*values [ i ] = static_cast < int32_t > ( value );

		if ( done )
			wanted = action_line ( "input_action_set" ).text ( "action", one.name ).number ( fields [ i ], *values [ i ] ).take ( );

	}

	if ( one.hold == 0 && one.tap == 0 ) {

		stock::list < stock::text > ways;
		const char* words [ 3 ] = { "fixed", "hold", "press" };
		int32_t picked = -1;

		ways.push ( stock::text ( "Always held" ) );
		ways.push ( stock::text ( "Player's choice, held at first" ) );
		ways.push ( stock::text ( "Player's choice, pressed at first" ) );

		if ( views_input_choice ( made, "Works by", ways [ static_cast < int32_t > ( one.way ) ].get ( ), ways, picked ) )
			wanted = action_line ( "input_action_set" ).text ( "action", one.name ).text ( "way", stock::text ( words [ picked ] ) ).take ( );

	}

	if ( views_input_check ( made, "Whole ticks", "Its presses act at the start of a tick instead of at their moment inside it", one.whole ) )
		wanted = action_line ( "input_action_set" ).text ( "action", one.name ).truth ( "whole", !one.whole ).take ( );

	if ( views_input_check ( made, "Alone", "Pressed in the same instant as another action marked so, as one key bound to both does, neither counts", one.alone ) )
		wanted = action_line ( "input_action_set" ).text ( "action", one.name ).truth ( "alone", !one.alone ).take ( );

}

void workshop::views_input_binding ( shell& made, input::action& one, int32_t place, stock::text& wanted ) {

	gui::context& ui = made.ui;
	input::binding& bound = one.bindings [ place ];
	stock::list < stock::text > choices;
	stock::list < input::bind_source > sources;
	const char* shown = "";
	int32_t picked = -1;
	int32_t box = gui::panel ( ui, "binding", gui::tone::NONE, made.look.space_small, made.look.space_small, place );

	ui.nodes [ box ].outlined = true;
	ui.nodes [ box ].radius = made.look.radius;

	for ( const input_source& each : input_sources ) {

		if ( each.source == bound.source )
			shown = each.name;

		if ( !views_input_offered ( each, one ) )
			continue;

		choices.push ( stock::text ( each.name ) );
		sources.push ( each.source );

	}

	gui::align ( ui, gui::row ( ui, "binding head", made.look.space_small ), gui::node_align::CENTER );

	int32_t source = ui.nodes.count ( );
	bool changed = gui::choice ( ui, "binding source", shown, choices, picked );

	views_mixer_fill ( ui, source );

	if ( changed )
		bound = views_input_fresh ( sources [ picked ] );

	if ( views_space_tool_button ( made, "Remove binding", "input_unbind", gui::glyph::REMOVE, false ) )
		wanted = action_line ( "input_unbind" ).text ( "action", one.name ).number ( "place", place ).take ( );

	gui::end ( ui );
	changed = views_input_controls ( made, bound ) || changed;
	changed = views_input_shaping ( made, one, bound ) || changed;
	changed = views_input_chord ( made, bound ) || changed;
	gui::end ( ui );

	if ( changed )
		wanted = action_line ( "input_bind" ).text ( "action", one.name ).text ( "to", bindings_said ( one, bound ) ).number ( "place", place ).take ( );

}

bool workshop::views_input_controls ( shell& made, input::binding& bound ) {

	const char* ways [ 4 ] = { "Left", "Right", "Up", "Down" };
	stock::list < stock::text > named;
	bool changed = false;

	switch ( bound.source ) {

		case input::bind_source::KEY:
			return views_input_key ( made, "Key", bound.codes [ 0 ], 0 );

		case input::bind_source::MOUSE:
			return views_input_mouse ( made, "Button", bound.codes [ 0 ], 0 );

		case input::bind_source::PAD_BUTTON:
			return views_input_pad ( made, "Button", bound.codes [ 0 ], 0 );

		case input::bind_source::PAD_AXIS:
			return views_input_stick ( made, "Axis", bound.codes [ 0 ], 0 );

		case input::bind_source::KEY_PAIR:

			changed = views_input_key ( made, "Less", bound.codes [ 0 ], 0 );

			return views_input_key ( made, "More", bound.codes [ 1 ], 1 ) || changed;

		case input::bind_source::PAD_STICK:

			changed = views_input_stick ( made, "Across", bound.codes [ 0 ], 0 );

			return views_input_stick ( made, "Along", bound.codes [ 1 ], 1 ) || changed;

		case input::bind_source::KEY_SQUARE:

			for ( int32_t i = 0; i < 4; i++ )
				changed = views_input_key ( made, ways [ i ], bound.codes [ i ], i ) || changed;

			return changed;

		case input::bind_source::PAD_SQUARE:

			for ( int32_t i = 0; i < 4; i++ )
				changed = views_input_pad ( made, ways [ i ], bound.codes [ i ], i ) || changed;

			return changed;

		case input::bind_source::MOTION:
		case input::bind_source::PAD_GYRO:
		case input::bind_source::DRAG:
			return false;

		case input::bind_source::GESTURE:

			for ( int32_t i = 0; i < DEVICES_GESTURES; i++ )
				named.push ( naming_label ( input::devices_gesture_name ( i ) ) );

			return views_input_choice ( made, "Gesture", named [ stock::clamp ( bound.codes [ 0 ], 0, DEVICES_GESTURES - 1 ) ].get ( ), named, bound.codes [ 0 ] );

		case input::bind_source::FINGERS:

			for ( int32_t i = 0; i < DEVICES_SPANS; i++ )
				named.push ( naming_label ( input::devices_span_name ( i ) ) );

			return views_input_choice ( made, "Movement", named [ stock::clamp ( bound.codes [ 0 ], 0, DEVICES_SPANS - 1 ) ].get ( ), named, bound.codes [ 0 ] );
	}

	return false;

}

bool workshop::views_input_shaping ( shell& made, const input::action& one, input::binding& bound ) {

	bool analog = bound.source == input::bind_source::PAD_AXIS || bound.source == input::bind_source::PAD_STICK;
	bool pad = analog || bound.source == input::bind_source::PAD_BUTTON || bound.source == input::bind_source::PAD_SQUARE || bound.source == input::bind_source::PAD_GYRO;
	bool changed = false;

	if ( analog ) {

		changed = views_input_value ( made, "Dead zone", "How far it moves before it counts, as a share of its whole way", bound.dead, { 0.0f, 0.99f, 0.01 } );
		changed = views_input_value ( made, "Curve", "1 is even; above 1 is finer near the middle", bound.curve, { 0.1f, 16.0f, 0.01 } ) || changed;

	}

	if ( analog && one.kind == input::action_kind::BUTTON )
		changed = views_input_value ( made, "Pressed at", "How far it moves to count as pressed", bound.threshold, { -1.0f, 1.0f, 0.01 } ) || changed;

	bool fine = bound.source == input::bind_source::MOTION || bound.source == input::bind_source::DRAG;
	const char* scaled = bound.source == input::bind_source::MOTION ? "Radians the aim turns for each count the mouse moves" : fine ? "Radians the aim turns for each 1/96 of an inch a finger moves" : "What its reading is multiplied by";

	if ( one.kind != input::action_kind::BUTTON )
		changed = views_input_value ( made, "Scale", scaled, bound.scale, { -1000.0f, 1000.0f, fine ? 0.0001 : 0.01 } ) || changed;

	if ( one.kind == input::action_kind::STICK && views_input_check ( made, "Flip up", "Up and down change places", bound.flip_y ) ) {

		bound.flip_y = !bound.flip_y;
		changed = true;

	}

	if ( !pad )
		return changed;

	stock::list < stock::text > choices;
	int32_t picked = -1;

	choices.push ( stock::text ( "Any pad" ) );

	for ( int32_t i = 0; i < DEVICES_PADS; i++ )
		choices.push ( stock::writer ( ).add ( "Pad " ).number ( i + 1 ).take ( ) );

	if ( !views_input_choice ( made, "From", choices [ stock::clamp ( bound.pad + 1, 0, DEVICES_PADS ) ].get ( ), choices, picked ) )
		return changed;

	bound.pad = picked == 0 ? ACTIONS_ANY_PAD : picked - 1;

	return true;

}

bool workshop::views_input_chord ( shell& made, input::binding& bound ) {

	const char* names [ 4 ] = { "Nothing", "A key", "A mouse button", "A pad button" };
	const input::bind_source kinds [ 4 ] = { input::bind_source::KEY, input::bind_source::KEY, input::bind_source::MOUSE, input::bind_source::PAD_BUTTON };
	stock::list < stock::text > choices;
	int32_t shown = 0;
	int32_t picked = -1;

	for ( int32_t i = 0; i < 4; i++ ) {

		choices.push ( stock::text ( names [ i ] ) );

		if ( i > 0 && bound.chorded && bound.chord_source == kinds [ i ] )
			shown = i;

	}

	bool changed = views_input_choice ( made, "Together with", names [ shown ], choices, picked );

	if ( changed ) {

		bound.chorded = picked > 0;
		bound.chord_source = kinds [ picked ];
		bound.chord = views_input_fresh ( kinds [ picked ] ).codes [ 0 ];
		shown = picked;

	}

	if ( shown == 1 )
		return views_input_key ( made, "Held key", bound.chord, 4 ) || changed;

	if ( shown == 2 )
		return views_input_mouse ( made, "Held button", bound.chord, 4 ) || changed;

	if ( shown == 3 )
		return views_input_pad ( made, "Held button", bound.chord, 4 ) || changed;

	return changed;

}

bool workshop::views_input_key ( shell& made, const char* name, int32_t& code, int32_t index ) {

	gui::context& ui = made.ui;
	stock::text pressed;

	views_mixer_named ( made, name );

	int32_t at = ui.nodes.count ( );
	bool changed = gui::key_field ( ui, "key", code == static_cast < int32_t > ( os::key::NONE ) ? "" : os::key_name ( static_cast < os::key > ( code ) ), pressed, index );

	gui::field_hint ( ui, at, "Click and press a key" );
	gui::tip ( ui, at, "Click it, then press the key; click somewhere else to keep the one it has" );
	views_mixer_fill ( ui, at );
	gui::end ( ui );

	if ( !changed )
		return false;

	int32_t found = static_cast < int32_t > ( input::devices_key_named ( pressed.get ( ) ) );

	changed = found != code && found != static_cast < int32_t > ( os::key::NONE );
	code = changed ? found : code;

	return changed;

}

bool workshop::views_input_mouse ( shell& made, const char* name, int32_t& code, int32_t index ) {

	stock::list < stock::text > choices;

	for ( int32_t i = 0; i < DEVICES_MOUSE; i++ )
		choices.push ( naming_label ( input::devices_mouse_name ( static_cast < os::mouse_button > ( i ) ) ) );

	return views_input_choice ( made, name, choices [ stock::clamp ( code, 0, DEVICES_MOUSE - 1 ) ].get ( ), choices, code, index );

}

bool workshop::views_input_pad ( shell& made, const char* name, int32_t& code, int32_t index ) {

	stock::list < stock::text > choices;

	for ( int32_t i = 0; i < INPUT_NAMED_BUTTONS; i++ )
		choices.push ( naming_label ( os::pad_button_name ( static_cast < os::pad_button > ( i ) ) ) );

	stock::text shown = code < 0 ? stock::text ( "Pick a button" ) : naming_label ( os::pad_button_name ( static_cast < os::pad_button > ( code ) ) );

	return views_input_choice ( made, name, shown.get ( ), choices, code, index );

}

bool workshop::views_input_stick ( shell& made, const char* name, int32_t& code, int32_t index ) {

	stock::list < stock::text > choices;

	for ( int32_t i = 0; i < static_cast < int32_t > ( os::pad_axis::COUNT ); i++ )
		choices.push ( naming_label ( os::pad_axis_name ( static_cast < os::pad_axis > ( i ) ) ) );

	return views_input_choice ( made, name, choices [ stock::clamp ( code, 0, choices.count ( ) - 1 ) ].get ( ), choices, code, index );

}

bool workshop::views_input_choice ( shell& made, const char* name, const char* shown, const stock::list < stock::text >& choices, int32_t& picked, int32_t index ) {

	int32_t chosen = -1;

	views_mixer_named ( made, name );

	int32_t at = made.ui.nodes.count ( );
	bool changed = gui::choice ( made.ui, "choice", shown, choices, chosen, index );

	views_mixer_fill ( made.ui, at );
	gui::end ( made.ui );

	if ( changed )
		picked = chosen;

	return changed;

}

bool workshop::views_input_value ( shell& made, const char* name, const char* tip, float& value, const input_number& how ) {

	gui::context& ui = made.ui;
	double out = 0.0;

	views_mixer_named ( made, name );

	int32_t at = ui.nodes.count ( );
	int32_t result = gui::number ( ui, "number", stock::writer ( ).real ( value ).take ( ).get ( ), static_cast < double > ( value ), how.step, out );

	views_mixer_fill ( ui, at );
	gui::tip ( ui, at, tip );

	if ( ui.nodes [ at ].hovered && !ui.nodes [ at ].focused )
		made.cursor = SHELL_CURSOR_ACROSS;

	gui::end ( ui );

	if ( result != NUMBER_DRAGGING && result != NUMBER_DONE )
		return false;

	value = stock::clamp ( static_cast < float > ( stock::round ( out / how.step ) * how.step ), how.least, how.most );

	return result == NUMBER_DONE;

}

bool workshop::views_input_check ( shell& made, const char* name, const char* tip, bool value ) {

	views_mixer_named ( made, name );

	int32_t at = made.ui.nodes.count ( );
	bool clicked = gui::check ( made.ui, "check", value );

	gui::tip ( made.ui, at, tip );
	gui::end ( made.ui );

	return clicked;

}

input::binding workshop::views_input_fresh ( input::bind_source source ) {

	input::binding made;
	bool buttons = source == input::bind_source::PAD_BUTTON || source == input::bind_source::PAD_SQUARE;

	made.source = source;

	for ( int32_t& code : made.codes )
		code = buttons ? static_cast < int32_t > ( os::pad_button::NONE ) : 0;

	if ( source == input::bind_source::PAD_STICK ) {

		made.codes [ 1 ] = static_cast < int32_t > ( os::pad_axis::LEFT_Y );
		made.dead = INPUT_STICK_DEAD;

	}

	if ( source == input::bind_source::MOTION )
		made.scale = INPUT_MOUSE_SCALE;

	if ( source == input::bind_source::DRAG )
		made.scale = INPUT_DRAG_SCALE;

	return made;

}

bool workshop::views_input_offered ( const input_source& one, const input::action& of ) {

	if ( input::maps_turns ( one.source ) && of.target != input::action_target::LOOK )
		return false;

	return of.kind == input::action_kind::BUTTON ? one.button : of.kind == input::action_kind::AXIS ? one.axis : one.stick;

}

stock::text workshop::views_input_use ( const input::action& one ) {

	if ( one.target == input::action_target::BUTTON || one.target == input::action_target::AXIS )
		return stock::writer ( ).add ( one.target == input::action_target::BUTTON ? "Button " : "Axis " ).number ( one.bit ).take ( );

	return stock::text ( one.target == input::action_target::MOVE ? "move" : one.target == input::action_target::LOOK ? "look" : "By name only" );

}

stock::text workshop::views_input_free ( const shell& made, const char* stem ) {

	const input::action_map& in = made.bindings.file;

	for ( int32_t number = 1; ; number++ ) {

		stock::text name = stock::writer ( ).add ( stem ).number ( number ).take ( );

		if ( input::actions_find ( in, name.get ( ) ) == ACTIONS_NONE && input::actions_context_find ( in, name.get ( ) ) == ACTIONS_NONE )
			return name;

	}

}