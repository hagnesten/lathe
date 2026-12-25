#include "workshop/bindings/bindings.h"
#include "workshop/configuring/configuring.h"
#include "workshop/machining/machining.h"
#include "workshop/rigging/rigging.h"
#include "play/session/session.h"
#include "os/files/files/files.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::bindings_register ( action_registry& registry ) {

	const uint32_t edits = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED;
	const char* words = "What presses it, in the action file's words: key \"Space\", mouse left, pad south, axis right_trigger threshold 0.3, pair \"A\" \"D\", keys \"A\" \"D\" \"W\" \"S\", stick left_x left_y dead 0.2 flip_y, buttons dpad_left dpad_right dpad_up dpad_down, or motion scale 0.002; any of them with chord key \"Left Shift\"";
	const argument_row action = { .name = "action", .tip = "The action, by name", .required = true };
	const argument_row context = { .name = "context", .tip = "The context, by name", .required = true };
	const action_row rows [ ] = {
		{
			.name = "input_create",
			.title = "Create action file",
			.description = "Gives the open project an empty action file, or uses the file at that path if there is one.",
			.keywords = "input controls keys bindings new",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = bindings_create,
			.arguments = { { .name = "path", .tip = "Where the action file goes in the project's folder", .fallback = BINDINGS_FILE } }
		},
		{
			.name = "input_players",
			.title = "Set players",
			.description = "Sets how many players can share this computer. With more than one, the keyboard with the mouse and each pad belong to the player who joined with them. It is one step.",
			.keywords = "input local couch split screen party join seats",
			.needs = edits,
			.run = bindings_players,
			.arguments = {
				{ .name = "count", .kind = argument_kind::WHOLE, .tip = "How many players", .required = true, .least = 1.0, .most = LATHE_LOCAL_PLAYERS }
			}
		},
		{
			.name = "input_context_add",
			.title = "Add context",
			.description = "Adds a context, a group of actions the game turns on and off together, after the ones there are. It is one step.",
			.keywords = "input controls group mode vehicle menu",
			.needs = edits,
			.run = bindings_context_add,
			.arguments = {
				{ .name = "name", .tip = "The new context's name", .required = true },
				{ .name = "above", .kind = argument_kind::TRUTH, .tip = "Whether it takes the controls it uses away from the contexts before it while it is on", .fallback = "false" }
			}
		},
		{
			.name = "input_context_set",
			.title = "Change context",
			.description = "Renames a context, changes its place among the contexts, or changes whether it takes the controls it uses away from the ones before it. It is one step.",
			.keywords = "input controls rename priority order above",
			.needs = edits,
			.run = bindings_context_set,
			.arguments = {
				context,
				{ .name = "name", .tip = "A new name; kept when left out" },
				{ .name = "above", .kind = argument_kind::TRUTH, .tip = "Whether it takes the controls it uses away from the contexts before it while it is on; kept when left out" },
				{ .name = "place", .kind = argument_kind::WHOLE, .tip = "Its place among the contexts, counted from 1, after game, which is always first; kept when left out", .least = 1.0 }
			}
		},
		{
			.name = "input_context_remove",
			.title = "Remove context",
			.description = "Removes a context; its actions go to the context game, which is always on until the game turns it off. It is one step.",
			.keywords = "input controls delete",
			.needs = edits,
			.run = bindings_context_remove,
			.arguments = { context }
		},
		{
			.name = "input_action_add",
			.title = "Add input action",
			.description = "Adds an action with nothing bound to it; input_bind gives it keys and pad controls. It is one step.",
			.keywords = "input controls new button axis stick",
			.needs = edits,
			.run = bindings_action_add,
			.arguments = {
				{ .name = "name", .tip = "The new action's name", .required = true },
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "Whether it is on or off, one number, or two", .fallback = "button", .choices = "button axis stick" },
				{ .name = "use", .tip = "What the game reads it as: a button's or an axis's number in lathe::input, 0 to 31 or 0 to 3, a stick's move or look, or none for by name only; the first free number, or none for a stick, when left out" },
				{ .name = "context", .tip = "The context it is in", .fallback = "game" }
			}
		},
		{
			.name = "input_action_set",
			.title = "Change input action",
			.description = "Changes an action's name, what the game reads it as, its context, how long it has to be held, or which of its presses count. It is one step.",
			.keywords = "input controls rename hold tap whole alone wait way toggle",
			.needs = edits,
			.run = bindings_action_set,
			.arguments = {
				action,
				{ .name = "name", .tip = "A new name; kept when left out" },
				{ .name = "use", .tip = "What the game reads it as: a button's or an axis's number in lathe::input, 0 to 31 or 0 to 3, a stick's move or look, or none for by name only; kept when left out" },
				{ .name = "context", .tip = "The context it is in; kept when left out" },
				{ .name = "hold", .kind = argument_kind::WHOLE, .tip = "Milliseconds it is held before it counts, 0 for at once; takes the place of tap; kept when left out", .least = 0.0, .most = ACTIONS_LONGEST },
				{ .name = "tap", .kind = argument_kind::WHOLE, .tip = "The longest press in milliseconds that counts, when it is let go, 0 for any; takes the place of hold; kept when left out", .least = 0.0, .most = ACTIONS_LONGEST },
				{ .name = "wait", .kind = argument_kind::WHOLE, .tip = "The shortest time between two presses in milliseconds, 0 to take them all; kept when left out", .least = 0.0, .most = PRESSING_WAIT_MOST },
				{ .name = "whole", .kind = argument_kind::TRUTH, .tip = "Whether its presses act at the start of a tick instead of inside it; kept when left out" },
				{ .name = "alone", .kind = argument_kind::TRUTH, .tip = "Whether a press counts only when no other action marked so is pressed in the same instant; kept when left out" },
				{ .name = "way", .kind = argument_kind::CHOICE, .tip = "Whether players may choose between holding it down and pressing it once to turn it on and again to turn it off, and what it starts as; held only when fixed; kept when left out", .choices = "fixed hold press" }
			}
		},
		{
			.name = "input_action_remove",
			.title = "Remove input action",
			.description = "Removes an action with everything bound to it. It is one step.",
			.keywords = "input controls delete",
			.needs = edits,
			.run = bindings_action_remove,
			.arguments = { action }
		},
		{
			.name = "input_bind",
			.title = "Bind control",
			.description = "Binds a key, a mouse button or a pad control to an action, or changes the binding at a place. It is one step.",
			.keywords = "input controls key pad button rebind chord dead zone",
			.needs = edits,
			.run = bindings_bind,
			.arguments = {
				action,
				{ .name = "to", .tip = words, .required = true },
				{ .name = "place", .kind = argument_kind::WHOLE, .tip = "Which of its bindings to change, counted from 0; a new one when left out", .least = 0.0 }
			}
		},
		{
			.name = "input_unbind",
			.title = "Remove binding",
			.description = "Takes one binding off an action. It is one step.",
			.keywords = "input controls delete key clear",
			.needs = edits,
			.run = bindings_unbind,
			.arguments = { action, { .name = "place", .kind = argument_kind::WHOLE, .tip = "Which of its bindings, counted from 0", .required = true, .least = 0.0 } }
		}
	};

	actions_rows ( registry, rows );

}

void workshop::bindings_look ( bindings_sheet& sheet, const project* game ) {

	stock::text path = game && !game->actions.empty ( ) ? project_path ( *game, game->actions ) : stock::text ( );
	os::file_facts facts;
	bool found = !path.empty ( ) && os::file_look ( path, facts ) == os::file_error::NONE;
	int64_t stamp = found ? facts.modified : -1;
	int64_t size = found ? facts.size : -1;

	if ( path == sheet.path && stamp == sheet.stamp && size == sheet.size )
		return;

	stock::list < uint8_t > bytes;

	sheet.path = path;
	sheet.stamp = stamp;
	sheet.size = size;
	sheet.problem = stock::text ( );
	sheet.ready = found && os::file_load ( path, bytes ) == os::file_error::NONE && input::maps_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), sheet.file, sheet.problem );

}

bool workshop::bindings_play ( const project* game, play::play_state& play, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( !game || game->actions.empty ( ) )
		return true;

	stock::text path = project_path ( *game, game->actions );
	bool read = os::file_load ( path, bytes ) == os::file_error::NONE;

	if ( read && play::play_controls ( play, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), why ) )
		return true;

	why = stock::writer ( ).add ( read ? "" : "cannot read " ).add ( path ).add ( read ? ", " : "" ).add ( why ).take ( );

	return false;

}

bool workshop::bindings_write ( const stock::text& path, const stock::text& text, stock::text& why ) {

	if ( os::file_replace ( path, text.get ( ), text.size ( ) ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

	return false;

}

bool workshop::bindings_open ( const action_context& at, bindings_edit& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( at.game->actions.empty ( ) ) {

		why = stock::text ( "the project has no action file; input_create makes one" );

		return false;

	}

	out.path = project_path ( *at.game, at.game->actions );

	if ( os::file_load ( out.path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( out.path ).add ( "; input_create makes it" ).take ( );

		return false;

	}

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return input::maps_read ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::bindings_store ( action_context& at, const bindings_edit& edit, const char* title, action_result& out ) {

	stock::lines_writer written;

	input::maps_write ( edit.made, written );

	stock::text after ( written.out.get ( ), written.out.size ( ) );

	if ( after == edit.before || journal_file ( *at.doc, edit.path.get ( ), edit.before, after, bindings_write, title ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

bool workshop::bindings_named ( const char* name, const char* what, stock::text& why ) {

	bool fine = name [ 0 ] != 0;

	for ( int32_t i = 0; name [ i ] && fine; i++ )
		fine = stock::lines_word_letter ( name [ i ], i == 0 );

	if ( !fine )
		why = stock::writer ( ).add ( what ).add ( "'s name is letters, digits and _ . - / :, starting with a letter or _" ).take ( );

	return fine;

}

int32_t workshop::bindings_action ( const bindings_edit& edit, const char* name, stock::text& why ) {

	int32_t found = input::actions_find ( edit.made, name );

	if ( found == ACTIONS_NONE )
		why = stock::writer ( ).add ( "there is no action named " ).add ( name ).take ( );

	return found;

}

int32_t workshop::bindings_context ( const bindings_edit& edit, const char* name, stock::text& why ) {

	int32_t found = input::actions_context_find ( edit.made, name );

	if ( found == ACTIONS_NONE )
		why = stock::writer ( ).add ( "there is no context named " ).add ( name ).take ( );

	return found;

}

bool workshop::bindings_use ( const input::action_map& map, const char* use, input::action& one, stock::text& why ) {

	bool stick = one.kind == input::action_kind::STICK;
	bool button = one.kind == input::action_kind::BUTTON;
	int32_t most = button ? ACTIONS_BITS : stick ? 0 : LATHE_INPUT_AXES;
	input::action_target numbered = button ? input::action_target::BUTTON : input::action_target::AXIS;
	double number = 0.0;

	one.target = input::action_target::NONE;
	one.bit = 0;

	if ( stock::equal ( use, "none" ) )
		return true;

	if ( !use [ 0 ] ) {

		uint32_t taken = 0;

		for ( const input::action& each : map.actions )
			if ( each.target == numbered )
				taken |= 1u << each.bit;

		int32_t free = 0;

		while ( free < most && ( taken >> free & 1u ) != 0 )
			free++;

		one.target = free < most ? numbered : input::action_target::NONE;
		one.bit = free < most ? free : 0;

		return true;

	}

	if ( stick && ( stock::equal ( use, "move" ) || stock::equal ( use, "look" ) ) ) {

		one.target = stock::equal ( use, "move" ) ? input::action_target::MOVE : input::action_target::LOOK;

		return true;

	}

	if ( stock::scan_real ( use, stock::length ( use ), number ).fine && number >= 0.0 && number < most && number == stock::floor ( number ) ) {

		one.target = numbered;
		one.bit = static_cast < int32_t > ( number );

		return true;

	}

	why = stock::text ( button ? "a button is read as 0 to 31 or none" : stick ? "a stick is read as move, look or none" : "an axis is read as 0 to 3 or none" );

	return false;

}

bool workshop::bindings_words ( const input::action& one, const char* words, input::binding& out, stock::text& why ) {

	input::action_map read;
	stock::text all ( words );
	stock::writer text;

	text.add ( "lathe actions 1\naction it " ).add ( input::maps_kind_name ( one.kind ) ).add ( one.target == input::action_target::LOOK ? " look" : "" ).add ( "\nbind it " ).add ( words ).letter ( '\n' );

	if ( all.find ( "\n" ) >= 0 || all.find ( "\r" ) >= 0 ) {

		why = stock::text ( "a binding is one line" );

		return false;

	}

	if ( !input::maps_read ( text.get ( ), text.size ( ), read, why ) ) {

		int32_t said = why.find ( ": " );

		if ( said >= 0 )
			why = why.part ( said + 2, why.size ( ) - said - 2 );

		return false;

	}

	out = read.actions [ 0 ].bindings [ 0 ];

	return true;

}

stock::text workshop::bindings_said ( const input::action& one, const input::binding& bound ) {

	stock::lines_writer written;

	input::maps_write_binding ( one, bound, written );

	int32_t from = stock::length ( "bind " ) + one.name.size ( ) + 1;

	return stock::text ( written.out.get ( ) + from, stock::max ( 0, written.out.size ( ) - from - 1 ) );

}

bool workshop::bindings_create ( action_context& at, const action_values& given, action_result& out ) {

	bool named = !at.game->actions.empty ( );
	stock::text file = named ? at.game->actions : stock::text ( given.get ( "path" ) );
	stock::text full = project_path ( *at.game, file );
	bool there = os::file_exists ( full );
	stock::lines_writer empty;

	if ( named && there ) {

		out.message = stock::writer ( ).add ( "the project already has an action file, " ).add ( file ).take ( );

		return false;

	}

	input::maps_write ( input::action_map ( ), empty );

	if ( !there && !bindings_write ( full, stock::text ( empty.out.get ( ), empty.out.size ( ) ), out.message ) )
		return false;

	if ( !named ) {

		action_values setting;

		setting.names.push ( stock::text ( "field" ) );
		setting.values.push ( stock::text ( "actions" ) );
		setting.names.push ( stock::text ( "value" ) );
		setting.values.push ( file );

		if ( !configuring_project ( at, setting, out ) )
			return false;

	}

	out.message = stock::writer ( ).add ( there ? "the project uses the action file " : "made the action file " ).add ( file ).take ( );
	out.value = file;

	return true;

}

bool workshop::bindings_players ( action_context& at, const action_values& given, action_result& out ) {

	bindings_edit edit;

	if ( !bindings_open ( at, edit, out.message ) )
		return false;

	edit.made.players = given.get ( "count" ) [ 0 ] - '0';
	out.message = stock::writer ( ).number ( edit.made.players ).add ( edit.made.players == 1 ? " player" : " players" ).add ( " on one computer" ).take ( );

	return bindings_store ( at, edit, "Set players", out );

}

bool workshop::bindings_context_add ( action_context& at, const action_values& given, action_result& out ) {

	bindings_edit edit;
	const char* name = given.get ( "name" );

	if ( !bindings_open ( at, edit, out.message ) || !bindings_named ( name, "a context", out.message ) )
		return false;

	if ( input::actions_context_find ( edit.made, name ) != ACTIONS_NONE || edit.made.contexts.count ( ) >= BINDINGS_CONTEXTS_MOST ) {

		out.message = edit.made.contexts.count ( ) >= BINDINGS_CONTEXTS_MOST ? stock::text ( "an action file has at most 64 contexts" ) : stock::writer ( ).add ( "there is already a context named " ).add ( name ).take ( );

		return false;

	}

	edit.made.contexts.push ( stock::text ( name ) );
	edit.made.above.push ( stock::equal ( given.get ( "above" ), "true" ) );
	out.value = stock::text ( name );
	out.message = stock::writer ( ).add ( "added the context " ).add ( name ).take ( );

	return bindings_store ( at, edit, "Add context", out );

}

bool workshop::bindings_context_set ( action_context& at, const action_values& given, action_result& out ) {

	bindings_edit edit;
	const char* name = given.get ( "name" );

	if ( !bindings_open ( at, edit, out.message ) )
		return false;

	int32_t found = bindings_context ( edit, given.get ( "context" ), out.message );

	if ( found == ACTIONS_NONE )
		return false;

	if ( found == 0 ) {

		out.message = stock::text ( "the context game is always there, first and under the others" );

		return false;

	}

	if ( machining_given ( given, "name" ) ) {

		int32_t taken = input::actions_context_find ( edit.made, name );

		if ( !bindings_named ( name, "a context", out.message ) )
			return false;

		if ( taken != ACTIONS_NONE && taken != found ) {

			out.message = stock::writer ( ).add ( "there is already a context named " ).add ( name ).take ( );

			return false;

		}

		edit.made.contexts [ found ] = stock::text ( name );

	}

	if ( machining_given ( given, "above" ) )
		edit.made.above [ found ] = stock::equal ( given.get ( "above" ), "true" );

	out.value = edit.made.contexts [ found ];
	out.message = stock::writer ( ).add ( "changed the context " ).add ( out.value ).take ( );

	if ( machining_given ( given, "place" ) )
		bindings_context_move ( edit.made, found, static_cast < int32_t > ( stock::clamp ( rigging_number ( given, "place", 1.0 ), 1.0, static_cast < double > ( edit.made.contexts.count ( ) - 1 ) ) ) );

	return bindings_store ( at, edit, "Change context", out );

}

void workshop::bindings_context_move ( input::action_map& map, int32_t from, int32_t to ) {

	int32_t step = to > from ? 1 : -1;

	for ( int32_t c = from; c != to; c += step ) {

		stock::text name = map.contexts [ c ];
		bool above = map.above [ c ];

		map.contexts [ c ] = map.contexts [ c + step ];
		map.above [ c ] = map.above [ c + step ];
		map.contexts [ c + step ] = name;
		map.above [ c + step ] = above;

		for ( input::action& one : map.actions )
			one.context = one.context == c ? c + step : one.context == c + step ? c : one.context;

	}

}

bool workshop::bindings_context_remove ( action_context& at, const action_values& given, action_result& out ) {

	bindings_edit edit;

	if ( !bindings_open ( at, edit, out.message ) )
		return false;

	int32_t found = bindings_context ( edit, given.get ( "context" ), out.message );

	if ( found == ACTIONS_NONE )
		return false;

	if ( found == 0 ) {

		out.message = stock::text ( "the context game is always there, first and under the others" );

		return false;

	}

	for ( input::action& one : edit.made.actions )
		one.context = one.context == found ? 0 : one.context > found ? one.context - 1 : one.context;

	out.message = stock::writer ( ).add ( "removed the context " ).add ( edit.made.contexts [ found ] ).take ( );
	edit.made.contexts.remove ( found );
	edit.made.above.remove ( found );

	return bindings_store ( at, edit, "Remove context", out );

}

bool workshop::bindings_action_add ( action_context& at, const action_values& given, action_result& out ) {

	bindings_edit edit;
	input::action made;
	const char* name = given.get ( "name" );
	const char* kind = given.get ( "kind" );

	if ( !bindings_open ( at, edit, out.message ) || !bindings_named ( name, "an action", out.message ) )
		return false;

	if ( input::actions_find ( edit.made, name ) != ACTIONS_NONE || edit.made.actions.count ( ) >= BINDINGS_ACTIONS_MOST ) {

		out.message = edit.made.actions.count ( ) >= BINDINGS_ACTIONS_MOST ? stock::text ( "an action file has at most 1024 actions" ) : stock::writer ( ).add ( "there is already an action named " ).add ( name ).take ( );

		return false;

	}

	made.name = stock::text ( name );
	made.kind = stock::equal ( kind, "stick" ) ? input::action_kind::STICK : stock::equal ( kind, "axis" ) ? input::action_kind::AXIS : input::action_kind::BUTTON;
	made.context = bindings_context ( edit, given.get ( "context" ), out.message );

	if ( made.context == ACTIONS_NONE || !bindings_use ( edit.made, given.get ( "use" ), made, out.message ) )
		return false;

	out.value = made.name;
	out.message = stock::writer ( ).add ( "added the " ).add ( input::maps_kind_name ( made.kind ) ).letter ( ' ' ).add ( made.name ).take ( );
	edit.made.actions.push ( stock::move ( made ) );

	return bindings_store ( at, edit, "Add input action", out );

}

bool workshop::bindings_action_set ( action_context& at, const action_values& given, action_result& out ) {

	bindings_edit edit;
	const char* name = given.get ( "name" );

	if ( !bindings_open ( at, edit, out.message ) )
		return false;

	int32_t found = bindings_action ( edit, given.get ( "action" ), out.message );

	if ( found == ACTIONS_NONE )
		return false;

	input::action& one = edit.made.actions [ found ];
	bool held = machining_given ( given, "hold" );
	bool tapped = machining_given ( given, "tap" );

	if ( machining_given ( given, "name" ) ) {

		int32_t taken = input::actions_find ( edit.made, name );

		if ( !bindings_named ( name, "an action", out.message ) )
			return false;

		if ( taken != ACTIONS_NONE && taken != found ) {

			out.message = stock::writer ( ).add ( "there is already an action named " ).add ( name ).take ( );

			return false;

		}

		one.name = stock::text ( name );

	}

	if ( machining_given ( given, "use" ) && !bindings_use ( edit.made, given.get ( "use" ), one, out.message ) )
		return false;

	if ( machining_given ( given, "context" ) ) {

		one.context = bindings_context ( edit, given.get ( "context" ), out.message );

		if ( one.context == ACTIONS_NONE )
			return false;

	}

	if ( ( held || tapped ) && one.kind != input::action_kind::BUTTON ) {

		out.message = stock::text ( "only a button takes hold or tap" );

		return false;

	}

	if ( held && tapped ) {

		out.message = stock::text ( "an action takes hold or tap, not both" );

		return false;

	}

	if ( held || tapped ) {

		int32_t milliseconds = static_cast < int32_t > ( rigging_number ( given, held ? "hold" : "tap", 0.0 ) );

		one.hold = held ? milliseconds : milliseconds > 0 ? 0 : one.hold;
		one.tap = tapped ? milliseconds : milliseconds > 0 ? 0 : one.tap;

	}

	if ( machining_given ( given, "wait" ) )
		one.wait = static_cast < int32_t > ( rigging_number ( given, "wait", 0.0 ) );

	if ( machining_given ( given, "whole" ) )
		one.whole = stock::equal ( given.get ( "whole" ), "true" );

	if ( machining_given ( given, "alone" ) )
		one.alone = stock::equal ( given.get ( "alone" ), "true" );

	if ( machining_given ( given, "way" ) ) {

		one.way = input::action_way::FIXED;

		if ( stock::equal ( given.get ( "way" ), "hold" ) )
			one.way = input::action_way::HOLD;
		else if ( stock::equal ( given.get ( "way" ), "press" ) )
			one.way = input::action_way::PRESS;

	}

	if ( one.way != input::action_way::FIXED && ( one.kind != input::action_kind::BUTTON || one.hold > 0 || one.tap > 0 ) ) {

		out.message = stock::text ( "only a button without hold or tap can let the player choose its way" );

		return false;

	}

	out.value = one.name;
	out.message = stock::writer ( ).add ( "changed the action " ).add ( one.name ).take ( );

	return bindings_store ( at, edit, "Change input action", out );

}

bool workshop::bindings_action_remove ( action_context& at, const action_values& given, action_result& out ) {

	bindings_edit edit;

	if ( !bindings_open ( at, edit, out.message ) )
		return false;

	int32_t found = bindings_action ( edit, given.get ( "action" ), out.message );

	if ( found == ACTIONS_NONE )
		return false;

	out.message = stock::writer ( ).add ( "removed the action " ).add ( edit.made.actions [ found ].name ).take ( );
	edit.made.actions.remove ( found );

	return bindings_store ( at, edit, "Remove input action", out );

}

bool workshop::bindings_bind ( action_context& at, const action_values& given, action_result& out ) {

	bindings_edit edit;
	input::binding made;

	if ( !bindings_open ( at, edit, out.message ) )
		return false;

	int32_t found = bindings_action ( edit, given.get ( "action" ), out.message );

	if ( found == ACTIONS_NONE )
		return false;

	input::action& one = edit.made.actions [ found ];
	bool placed = machining_given ( given, "place" );
	int32_t place = placed ? static_cast < int32_t > ( rigging_number ( given, "place", 0.0 ) ) : one.bindings.count ( );

	if ( !bindings_words ( one, given.get ( "to" ), made, out.message ) )
		return false;

	if ( placed ? place >= one.bindings.count ( ) : place >= ACTIONS_BINDINGS ) {

		out.message = placed ? stock::writer ( ).add ( one.name ).add ( " has " ).number ( one.bindings.count ( ) ).add ( " bindings, counted from 0" ).take ( ) : stock::text ( "an action takes at most 32 bindings" );

		return false;

	}

	if ( placed )
		one.bindings [ place ] = made;
	else
		one.bindings.push ( made );

	out.value = stock::writer ( ).number ( place ).take ( );
	out.message = stock::writer ( ).add ( one.name ).add ( " is bound to " ).add ( bindings_said ( one, made ) ).take ( );

	return bindings_store ( at, edit, "Bind control", out );

}

bool workshop::bindings_unbind ( action_context& at, const action_values& given, action_result& out ) {

	bindings_edit edit;

	if ( !bindings_open ( at, edit, out.message ) )
		return false;

	int32_t found = bindings_action ( edit, given.get ( "action" ), out.message );

	if ( found == ACTIONS_NONE )
		return false;

	input::action& one = edit.made.actions [ found ];
	int32_t place = static_cast < int32_t > ( rigging_number ( given, "place", 0.0 ) );

	if ( place >= one.bindings.count ( ) ) {

		out.message = stock::writer ( ).add ( one.name ).add ( " has " ).number ( one.bindings.count ( ) ).add ( " bindings, counted from 0" ).take ( );

		return false;

	}

	out.message = stock::writer ( ).add ( "took " ).add ( bindings_said ( one, one.bindings [ place ] ) ).add ( " off " ).add ( one.name ).take ( );
	one.bindings.remove ( place );

	return bindings_store ( at, edit, "Remove binding", out );

}