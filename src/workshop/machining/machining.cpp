#include "workshop/machining/machining.h"
#include "workshop/journal/journal.h"
#include "workshop/rigging/rigging.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/variants/variants.h"
#include "animation/skeletal/composing/composing.h"
#include "animation/skeletal/gestures/gestures.h"
#include "play/characters/characters.h"
#include "world/lines/lines.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"

void workshop::machining_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row path = { .name = "path", .tip = "The state machine file in the game's folder, such as hero.machine", .required = true };
	const argument_row layer = { .name = "layer", .tip = "The layer, by name; the first when left out" };
	const argument_row state = { .name = "state", .tip = "The state, by name", .required = true };
	const argument_row point = { .name = "index", .kind = argument_kind::WHOLE, .tip = "Which point, counted from 0", .required = true, .least = 0.0 };
	const argument_row transition = { .name = "index", .kind = argument_kind::WHOLE, .tip = "Which transition, counted from 0 in the layer's list", .required = true, .least = 0.0 };
	const argument_row kind = { .name = "kind", .kind = argument_kind::CHOICE, .tip = "event is sent to game systems; mark keeps clips in step", .fallback = "event", .choices = "event mark" };
	const argument_row event = { .name = "index", .kind = argument_kind::WHOLE, .tip = "Which one, counted from 0 in the machine's list of that kind", .required = true, .least = 0.0 };
	const action_row rows [ ] = {
		{
			.name = "machine_state_add",
			.title = "Add state",
			.description = "Adds a state playing one clip to a layer of a state machine. It is one step.",
			.keywords = "state machine add state clip graph animator",
			.needs = editing,
			.run = machining_state_add,
			.arguments = {
				path,
				layer,
				{ .name = "name", .tip = "The new state's name", .required = true },
				{ .name = "clip", .tip = "The clip it plays; its name when left out" },
				{ .name = "empty", .kind = argument_kind::TRUTH, .tip = "Whether it plays nothing, so that a layer over others lets them show while it is in it", .fallback = "false" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across the graph its box sits; the next free spot in rows of four when left out" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where down the graph its box sits; the next free spot in rows of four when left out" }
			}
		},
		{
			.name = "machine_state_set",
			.title = "Change state",
			.description = "Renames, moves, retimes or changes what a state of a state machine plays, or the parameters its spread reads. It is one step.",
			.keywords = "state machine state rename move speed loop spread parameter",
			.needs = editing,
			.run = machining_state_set,
			.arguments = {
				path,
				layer,
				state,
				{ .name = "name", .tip = "A new name; kept when left out" },
				{ .name = "clip", .tip = "A clip it plays alone from now on, dropping its blend points; kept when left out" },
				{ .name = "empty", .kind = argument_kind::TRUTH, .tip = "Drops its clips, so that a layer over others lets them show while it is in it; give it a clip to undo that" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across the graph its box sits; kept when left out" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where down the graph its box sits; kept when left out" },
				{ .name = "speed", .kind = argument_kind::NUMBER, .tip = "How fast it plays, 1 as the clips were made; kept when left out" },
				{ .name = "speed_parameter", .tip = "A parameter its speed is multiplied by, or none; kept when left out" },
				{ .name = "loop", .kind = argument_kind::TRUTH, .tip = "Whether it starts over at its end; kept when left out" },
				{ .name = "blend_x", .tip = "The parameter its blend points spread across, or none; kept when left out" },
				{ .name = "blend_y", .tip = "The parameter its blend points spread down for a 2D spread, or none; kept when left out" }
			}
		},
		{
			.name = "machine_state_remove",
			.title = "Remove state",
			.description = "Removes a state and every transition to or from it; a layer keeps at least one. It is one step.",
			.keywords = "state machine remove delete state",
			.needs = editing,
			.run = machining_state_remove,
			.arguments = { path, layer, state }
		},
		{
			.name = "machine_start",
			.title = "Start in state",
			.description = "Makes a layer of a state machine start in a state. It is one step.",
			.keywords = "state machine start entry default state",
			.needs = editing,
			.run = machining_start,
			.arguments = { path, layer, state }
		},
		{
			.name = "machine_point_add",
			.title = "Add blend point",
			.description = "Adds a clip at a point of a state's spread, so the state blends its clips by its parameters. It is one step.",
			.keywords = "state machine spread point clip 1d 2d",
			.needs = editing,
			.run = machining_point_add,
			.arguments = {
				path,
				layer,
				state,
				{ .name = "clip", .tip = "The clip at the point", .required = true },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where the point sits across the spread", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where the point sits down a 2D spread", .fallback = "0" },
				{ .name = "speed", .kind = argument_kind::NUMBER, .tip = "How fast the clip plays at the point", .fallback = "1" },
				{ .name = "mirror", .kind = argument_kind::TRUTH, .tip = "Whether it plays with left and right swapped", .fallback = "false" }
			}
		},
		{
			.name = "machine_point_set",
			.title = "Change blend point",
			.description = "Moves a point of a state's spread, or changes its clip or speed. The points of a line are kept in order, so its index can change; the new one is returned. It is one step.",
			.keywords = "state machine spread point move clip speed 1d 2d",
			.needs = editing,
			.run = machining_point_set,
			.arguments = {
				path,
				layer,
				state,
				point,
				{ .name = "clip", .tip = "The clip at the point; kept when left out" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where the point sits across the spread; kept when left out" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where the point sits down a 2D spread; kept when left out" },
				{ .name = "speed", .kind = argument_kind::NUMBER, .tip = "How fast the clip plays at the point; kept when left out" },
				{ .name = "mirror", .kind = argument_kind::TRUTH, .tip = "Whether it plays with left and right swapped; kept when left out" }
			}
		},
		{
			.name = "machine_point_remove",
			.title = "Remove blend point",
			.description = "Removes a point from a state's spread; a state keeps at least one. It is one step.",
			.keywords = "state machine spread point remove delete",
			.needs = editing,
			.run = machining_point_remove,
			.arguments = { path, layer, state, point }
		},
		{
			.name = "machine_transition_add",
			.title = "Add transition",
			.description = "Adds a transition between two states of a layer, taken when its conditions hold. It is one step.",
			.keywords = "state machine transition arrow condition blend exit sync",
			.needs = editing,
			.run = machining_transition_add,
			.arguments = {
				path,
				layer,
				{ .name = "from", .tip = "The state it leaves, or any for every state", .required = true },
				{ .name = "to", .tip = "The state it goes to", .required = true },
				{ .name = "when", .tip = "Its conditions, all of which must hold, as parameter test value separated by commas, such as speed above 2, jump set; the tests are above, below, at_least, at_most, equal, not_equal, set and unset" },
				{ .name = "blend", .kind = argument_kind::NUMBER, .tip = "Seconds the two states blend over", .fallback = "0.2" },
				{ .name = "exit", .kind = argument_kind::NUMBER, .tip = "The share of the state, 0 to 1, it waits for before leaving; below 0 leaves at once", .fallback = "-1" },
				{ .name = "sync", .kind = argument_kind::TRUTH, .tip = "Whether the next state starts at the same share of its cycle, keeping feet in step", .fallback = "false" }
			}
		},
		{
			.name = "machine_transition_set",
			.title = "Change transition",
			.description = "Changes when a transition is taken and how it blends. It is one step.",
			.keywords = "state machine transition condition blend exit sync change",
			.needs = editing,
			.run = machining_transition_set,
			.arguments = {
				path,
				layer,
				transition,
				{ .name = "when", .tip = "Its conditions as parameter test value separated by commas, or none to always go; kept when left out" },
				{ .name = "blend", .kind = argument_kind::NUMBER, .tip = "Seconds the two states blend over; kept when left out" },
				{ .name = "exit", .kind = argument_kind::NUMBER, .tip = "The share of the state it waits for; kept when left out" },
				{ .name = "sync", .kind = argument_kind::TRUTH, .tip = "Whether the next state starts in step; kept when left out" }
			}
		},
		{
			.name = "machine_transition_remove",
			.title = "Remove transition",
			.description = "Removes a transition from a layer. It is one step.",
			.keywords = "state machine transition remove delete arrow",
			.needs = editing,
			.run = machining_transition_remove,
			.arguments = { path, layer, transition }
		},
		{
			.name = "machine_parameter_add",
			.title = "Add parameter",
			.description = "Adds a number or a trigger that scripts set and transitions and spreads read, up to 16. It is one step.",
			.keywords = "state machine parameter add number trigger variable",
			.needs = editing,
			.run = machining_parameter_add,
			.arguments = {
				path,
				{ .name = "name", .tip = "The parameter's name, which scripts set it by", .required = true },
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "number keeps a value; trigger is set by a script and cleared by the transition it fires", .fallback = "number", .choices = "number trigger" },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "The value it starts at", .fallback = "0" }
			}
		},
		{
			.name = "machine_parameter_set",
			.title = "Change parameter",
			.description = "Renames a parameter or changes the value it starts at. It is one step.",
			.keywords = "state machine parameter rename value default",
			.needs = editing,
			.run = machining_parameter_set,
			.arguments = {
				path,
				{ .name = "name", .tip = "The parameter", .required = true },
				{ .name = "rename", .tip = "A new name; kept when left out" },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "The value it starts at; kept when left out" }
			}
		},
		{
			.name = "machine_parameter_remove",
			.title = "Remove parameter",
			.description = "Removes a parameter nothing reads any more. It is one step.",
			.keywords = "state machine parameter remove delete",
			.needs = editing,
			.run = machining_parameter_remove,
			.arguments = { path, { .name = "name", .tip = "The parameter", .required = true } }
		},
		{
			.name = "machine_layer_add",
			.title = "Add layer",
			.description = "Adds a layer over the others, with one state or with those of another machine, masked to some joints or adding to the pose, up to 8. It is one step.",
			.keywords = "state machine layer add mask additive upper body weight shared from",
			.needs = editing,
			.run = machining_layer_add,
			.arguments = {
				path,
				{ .name = "name", .tip = "The new layer's name", .required = true },
				{ .name = "clip", .tip = "The clip its first state plays; needed without from" },
				{ .name = "from", .tip = "Another state machine file whose first layer's states and transitions it plays, kept up to date with that file" },
				{ .name = "mask", .tip = "Joints it moves with everything under them, separated by spaces; every joint when left out" },
				{ .name = "additive", .kind = argument_kind::TRUTH, .tip = "Whether it adds its change from the rest pose instead of replacing", .fallback = "false" },
				{ .name = "weight", .kind = argument_kind::NUMBER, .tip = "How much of it shows, 0 to 1", .fallback = "1" },
				{ .name = "weight_parameter", .tip = "A parameter its weight is multiplied by, or none" }
			}
		},
		{
			.name = "machine_layer_set",
			.title = "Change layer",
			.description = "Renames a layer or changes its mask, weight or whether it adds. It is one step.",
			.keywords = "state machine layer mask additive weight rename",
			.needs = editing,
			.run = machining_layer_set,
			.arguments = {
				path,
				{ .name = "layer", .tip = "The layer, by name", .required = true },
				{ .name = "name", .tip = "A new name; kept when left out" },
				{ .name = "mask", .tip = "Joints it moves separated by spaces, or all; kept when left out" },
				{ .name = "additive", .kind = argument_kind::TRUTH, .tip = "Whether it adds to the pose; kept when left out" },
				{ .name = "weight", .kind = argument_kind::NUMBER, .tip = "How much of it shows; kept when left out" },
				{ .name = "weight_parameter", .tip = "A parameter its weight is multiplied by, or none; kept when left out" }
			}
		},
		{
			.name = "machine_layer_remove",
			.title = "Remove layer",
			.description = "Removes a layer with its states; a machine keeps at least one. It is one step.",
			.keywords = "state machine layer remove delete",
			.needs = editing,
			.run = machining_layer_remove,
			.arguments = { path, { .name = "layer", .tip = "The layer, by name", .required = true } }
		},
		{
			.name = "machine_event_add",
			.title = "Add event or mark",
			.description = "Puts an event, which game systems hear, or a mark, which keeps the clips of a spread in step, on a clip of a state machine. Its index is returned. It is one step.",
			.keywords = "state machine animation event mark footstep sync step add clip",
			.needs = editing,
			.run = machining_event_add,
			.arguments = {
				path,
				kind,
				{ .name = "clip", .tip = "The clip, by name", .required = true },
				{ .name = "time", .kind = argument_kind::NUMBER, .tip = "Seconds into the clip", .fallback = "0", .least = 0.0 },
				{ .name = "name", .tip = "The name scripts hear it by, or which marks of other clips meet it; marks named with left and right swap in a mirrored clip", .required = true }
			}
		},
		{
			.name = "machine_event_set",
			.title = "Change event or mark",
			.description = "Moves or renames an event or a mark of a clip. It is one step.",
			.keywords = "state machine animation event mark move rename time",
			.needs = editing,
			.run = machining_event_set,
			.arguments = {
				path,
				kind,
				event,
				{ .name = "time", .kind = argument_kind::NUMBER, .tip = "Seconds into the clip; kept when left out", .least = 0.0 },
				{ .name = "name", .tip = "A new name; kept when left out" }
			}
		},
		{
			.name = "machine_event_remove",
			.title = "Remove event or mark",
			.description = "Removes an event or a mark from a clip. It is one step.",
			.keywords = "state machine animation event mark remove delete",
			.needs = editing,
			.run = machining_event_remove,
			.arguments = { path, kind, event }
		},
		{
			.name = "machine_clip_swap",
			.title = "Swap clip",
			.description = "In a state machine made from another, plays a different clip wherever the other plays this one, with its events and marks carried over to start from; without to, plays the other's again. It is one step.",
			.keywords = "state machine clip override swap replace variant shared graph",
			.needs = editing,
			.run = machining_clip_swap,
			.arguments = {
				path,
				{ .name = "clip", .tip = "The clip as the machine it is made from names it", .required = true },
				{ .name = "to", .tip = "The clip to play instead; the other machine's own again when left out" },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "A character with both clips, whose lengths place the events and marks carried over, as @id", .fallback = "none" }
			}
		},
		{
			.name = "machine_value",
			.title = "Set running value",
			.description = "Sets a parameter of a character's state machine while the game plays, as a script would; the file keeps its starting value.",
			.keywords = "state machine parameter trigger play live value try",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = machining_value,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The playing character, as @id", .required = true },
				{ .name = "name", .tip = "The parameter", .required = true },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "Its new value; anything but 0 sets a trigger", .required = true }
			}
		},
		{
			.name = "machine_edit",
			.title = "Edit state machine",
			.description = "Shows a state machine in the State machine view, one layer at a time, as its graph or as one state's spread.",
			.keywords = "state machine edit open graph view spread",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = machining_edit,
			.arguments = {
				path,
				layer,
				{ .name = "state", .tip = "A state to select; the selection is kept when left out" },
				{ .name = "choice", .kind = argument_kind::WHOLE, .tip = "One of the state's clip choices to select, counted from 0", .least = 0.0 },
				{ .name = "spread", .kind = argument_kind::TRUTH, .tip = "true shows the state's spread, false the graph; kept when left out" },
				{ .name = "gestures", .kind = argument_kind::TRUTH, .tip = "true shows the machine's gestures, false its states; kept when left out" },
				{ .name = "gesture", .tip = "A gesture to show and select" },
				{ .name = "section", .tip = "One of its sections to select" },
				{ .name = "poses", .kind = argument_kind::TRUTH, .tip = "true shows the machine's graph of poses, false its states; kept when left out" },
				{ .name = "pose", .tip = "A pose of that graph to show and select" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::machining_write ( const stock::text& path, const stock::text& text, stock::text& why ) {

	stock::text full = animation::shelf_full ( path.get ( ) );

	os::folder_ready ( stock::path_parent ( full ) );

	if ( os::file_replace ( full, text.get ( ), text.size ( ) ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( full ).get ( ) );

		return false;

	}

	animation::shelf_forget ( path.get ( ) );

	return true;

}

bool workshop::machining_load ( const char* path, machine_edit& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	out = machine_edit ( );

	if ( !path [ 0 ] ) {

		why = stock::text ( "the machine needs a path" );

		return false;

	}

	out.path = stock::text ( path );

	if ( !os::file_exists ( animation::shelf_full ( path ) ) ) {

		why = stock::text ( stock::writer ( ).add ( "there is no state machine at " ).add ( path ).add ( "; machine_create makes one" ).get ( ) );

		return false;

	}

	if ( !content::mounting_fetch ( animation::shelf_full ( path ), "a state machine", MACHINES_FILE_MOST, bytes, why ) )
		return false;

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return animation::machines_read ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::machining_open ( const action_values& given, machine_edit& out, action_result& result ) {

	if ( !machining_load ( given.get ( "path" ), out, result.message ) )
		return false;

	if ( !out.made.from.empty ( ) ) {

		result.message = stock::writer ( ).add ( out.path ).add ( " takes its states from " ).add ( out.made.from ).add ( "; change them there, or swap its clips here with machine_clip_swap" ).take ( );

		return false;

	}

	return machining_layer_pick ( given, out, result );

}

bool workshop::machining_whole ( const char* path, machine_edit& out, stock::text& why ) {

	if ( !machining_load ( path, out, why ) )
		return false;

	const animation::shelf_machine* kept = animation::shelf_machine_find ( path );

	if ( !kept || kept->failed ) {

		why = kept ? kept->problem : stock::text ( "too many state machines are open" );

		return false;

	}

	out.made = kept->made;

	return true;

}

bool workshop::machining_layer_pick ( const action_values& given, machine_edit& edit, action_result& out ) {

	const char* layer = given.get ( "layer" );

	edit.layer = layer [ 0 ] ? animation::machines_layer_find ( edit.made, layer ) : 0;

	if ( edit.layer >= 0 && edit.layer < edit.made.layers.count ( ) )
		return true;

	if ( edit.made.layers.empty ( ) )
		out.message = stock::text ( "the machine has no layers" );
	else
		out.message = stock::writer ( ).add ( "the machine has no layer named " ).add ( layer ).take ( );

	return false;

}

bool workshop::machining_store ( action_context& at, machine_edit& edit, const char* title, action_result& out ) {

	stock::text after;

	if ( !animation::machines_check ( edit.made, out.message ) )
		return false;

	animation::machines_write ( edit.made, after );

	if ( after == edit.before )
		return true;

	if ( !journal_file ( *at.doc, edit.path.get ( ), edit.before, after, machining_write, title ) ) {

		out.message = at.doc->problem;

		return false;

	}

	edit.before = after;

	return true;

}

bool workshop::machining_given ( const action_values& given, const char* name ) {

	const char* value = given.get ( name );

	return value && value [ 0 ];

}

int32_t workshop::machining_state ( const machine_edit& edit, const char* name, action_result& out ) {

	const animation::machine_layer& layer = edit.made.layers [ edit.layer ];
	int32_t found = animation::machines_state_find ( layer, name );

	if ( found < 0 )
		out.message = stock::writer ( ).add ( "layer " ).add ( layer.name ).add ( " has no state named " ).add ( name ).take ( );

	return found;

}

bool workshop::machining_parameter ( const animation::machine& made, const char* name, int32_t& found, action_result& out ) {

	if ( !name [ 0 ] || stock::equal ( name, "none" ) ) {

		found = MACHINES_NONE;

		return true;

	}

	found = animation::machines_parameter_find ( made, name );

	if ( found < 0 )
		out.message = stock::text ( stock::writer ( ).add ( "the machine has no parameter named " ).add ( name ).get ( ) );

	return found >= 0;

}

bool workshop::machining_conditions ( const animation::machine& made, const char* when, stock::list < animation::machine_condition >& out, stock::text& why ) {

	stock::text all ( when );
	int32_t start = 0;

	out.clear ( );

	if ( all == "none" )
		return true;

	for ( int32_t i = 0; i <= all.size ( ); i++ ) {

		if ( i < all.size ( ) && all [ i ] != ',' )
			continue;

		stock::list < stock::text > words;
		stock::text clause = all.part ( start, i - start );
		int32_t at = start;

		while ( at < i ) {

			while ( at < i && all [ at ] == ' ' )
				at++;

			int32_t end = at;

			while ( end < i && all [ end ] != ' ' )
				end++;

			if ( end > at )
				words.push ( all.part ( at, end - at ) );

			at = end;

		}

		start = i + 1;

		if ( words.empty ( ) )
			continue;

		animation::machine_condition made_one;
		const char* test = words.count ( ) > 1 ? words [ 1 ].get ( ) : "set";

		made_one.parameter = animation::machines_parameter_find ( made, words [ 0 ].get ( ) );

		if ( made_one.parameter < 0 || words.count ( ) > 3 || !animation::machines_test_find ( test, made_one.test ) || ( words.count ( ) == 3 && !stock::scan_real ( words [ 2 ].get ( ), words [ 2 ].size ( ), made_one.value ).fine ) || out.count ( ) >= MACHINES_CONDITIONS_MOST ) {

			stock::writer said;

			said.add ( "the condition \"" ).add ( clause ).add ( "\" " );

			if ( made_one.parameter < 0 )
				said.add ( "names " ).add ( words [ 0 ] ).add ( ", which is not a parameter" );
			else if ( out.count ( ) >= MACHINES_CONDITIONS_MOST )
				said.add ( "is past the " ).number ( MACHINES_CONDITIONS_MOST ).add ( " that one place takes" );
			else
				said.add ( "is not parameter test value, with a test of above, below, at_least, at_most, equal, not_equal, set or unset" );

			why = stock::text ( said.get ( ) );

			return false;

		}

		out.push ( made_one );

	}

	return true;

}

void workshop::machining_conditions_write ( const animation::machine& made, const stock::list < animation::machine_condition >& from, stock::writer& out ) {

	for ( int32_t c = 0; c < from.count ( ); c++ ) {

		if ( c > 0 )
			out.add ( ", " );

		machining_condition_write ( made, from [ c ], out );

	}

}

void workshop::machining_condition_write ( const animation::machine& made, const animation::machine_condition& from, stock::writer& out ) {

	out.add ( from.parameter >= 0 && from.parameter < made.parameters.count ( ) ? made.parameters [ from.parameter ].name.get ( ) : "?" ).letter ( ' ' ).add ( animation::machines_test_name ( from.test ) );

	if ( from.test != animation::machine_test::SET && from.test != animation::machine_test::UNSET )
		out.letter ( ' ' ).real ( from.value );

}

bool workshop::machining_name_free ( const stock::text& holder, const char* kind, const char* name, bool taken, action_result& out ) {

	if ( !name [ 0 ] )
		out.message = stock::writer ( ).add ( "the new " ).add ( kind ).add ( " needs a name" ).take ( );
	else if ( taken )
		out.message = stock::writer ( ).add ( holder ).add ( " already has a " ).add ( kind ).add ( " named " ).add ( name ).take ( );

	return name [ 0 ] && !taken;

}

bool workshop::machining_uses ( const animation::machine& made, int32_t parameter ) {

	for ( const animation::machine_layer& layer : made.layers ) {

		if ( layer.weight_parameter == parameter )
			return true;

		for ( const animation::machine_state& state : layer.states ) {

			if ( state.x == parameter || state.y == parameter || state.speed_parameter == parameter )
				return true;

			for ( const animation::machine_point& point : state.points )
				if ( machining_reads ( point.conditions, parameter ) )
					return true;

		}

		for ( const animation::machine_transition& one : layer.transitions )
			if ( machining_reads ( one.conditions, parameter ) )
				return true;

	}

	for ( const animation::pose_node& node : made.nodes )
		if ( node.parameter == parameter )
			return true;

	return false;

}

bool workshop::machining_reads ( const stock::list < animation::machine_condition >& conditions, int32_t parameter ) {

	for ( const animation::machine_condition& condition : conditions )
		if ( condition.parameter == parameter )
			return true;

	return false;

}

void workshop::machining_shift ( int32_t& reference, int32_t removed ) {

	if ( reference > removed )
		reference--;

}

bool workshop::machining_state_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	const char* name = given.get ( "name" );
	const char* clip = given.get ( "clip" );

	if ( !machining_open ( given, edit, out ) )
		return false;

	animation::machine_layer& layer = edit.made.layers [ edit.layer ];
	animation::machine_state state;
	animation::machine_point point;

	if ( layer.states.count ( ) >= MACHINES_STATES_MOST ) {

		out.message = stock::writer ( ).add ( "a layer takes at most " ).number ( MACHINES_STATES_MOST ).add ( " states" ).take ( );

		return false;

	}

	if ( !machining_name_free ( layer.name, "state", name, animation::machines_state_find ( layer, name ) >= 0, out ) )
		return false;

	state.name = stock::text ( name );
	point.clip = stock::text ( clip [ 0 ] ? clip : name );

	if ( !stock::equal ( given.get ( "empty" ), "true" ) )
		state.points.push ( point );

	animation::machines_place ( state, layer.states.count ( ) );
	state.place [ 0 ] = static_cast < float > ( rigging_number ( given, "x", static_cast < double > ( state.place [ 0 ] ) ) );
	state.place [ 1 ] = static_cast < float > ( rigging_number ( given, "y", static_cast < double > ( state.place [ 1 ] ) ) );
	layer.states.push ( stock::move ( state ) );
	out.value = stock::text ( name );
	out.message = stock::text ( stock::writer ( ).add ( "added state " ).add ( name ).add ( " to layer " ).add ( layer.name ).get ( ) );

	return machining_store ( at, edit, "Add state", out );

}

bool workshop::machining_state_set ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !machining_open ( given, edit, out ) )
		return false;

	int32_t found = machining_state ( edit, given.get ( "state" ), out );

	if ( found < 0 )
		return false;

	animation::machine_layer& layer = edit.made.layers [ edit.layer ];
	animation::machine_state& state = layer.states [ found ];
	const char* name = given.get ( "name" );

	if ( machining_given ( given, "name" ) ) {

		int32_t other = animation::machines_state_find ( layer, name );

		if ( !machining_name_free ( layer.name, "state", name, other >= 0 && other != found, out ) )
			return false;

		state.name = stock::text ( name );

	}

	if ( machining_given ( given, "clip" ) ) {

		animation::machine_point point;

		point.clip = stock::text ( given.get ( "clip" ) );
		state.picks = false;
		state.points.clear ( );
		state.points.push ( point );

	}

	if ( stock::equal ( given.get ( "empty" ), "true" ) ) {

		state.picks = false;
		state.points.clear ( );
		state.x = MACHINES_NONE;
		state.y = MACHINES_NONE;

	}

	if ( machining_given ( given, "x" ) )
		state.place [ 0 ] = static_cast < float > ( rigging_number ( given, "x", 0.0 ) );

	if ( machining_given ( given, "y" ) )
		state.place [ 1 ] = static_cast < float > ( rigging_number ( given, "y", 0.0 ) );

	if ( machining_given ( given, "speed" ) )
		state.speed = static_cast < float > ( rigging_number ( given, "speed", 1.0 ) );

	if ( machining_given ( given, "loop" ) )
		state.loop = stock::equal ( given.get ( "loop" ), "true" );

	if ( ( machining_given ( given, "speed_parameter" ) && !machining_parameter ( edit.made, given.get ( "speed_parameter" ), state.speed_parameter, out ) ) || ( machining_given ( given, "blend_x" ) && !machining_parameter ( edit.made, given.get ( "blend_x" ), state.x, out ) ) || ( machining_given ( given, "blend_y" ) && !machining_parameter ( edit.made, given.get ( "blend_y" ), state.y, out ) ) )
		return false;

	out.value = state.name;
	out.message = stock::text ( stock::writer ( ).add ( "changed state " ).add ( state.name ).get ( ) );

	return machining_store ( at, edit, "Change state", out );

}

bool workshop::machining_state_remove ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !machining_open ( given, edit, out ) )
		return false;

	int32_t found = machining_state ( edit, given.get ( "state" ), out );
	animation::machine_layer& layer = edit.made.layers [ edit.layer ];

	if ( found < 0 )
		return false;

	if ( layer.states.count ( ) <= 1 ) {

		out.message = stock::text ( "a layer keeps at least one state" );

		return false;

	}

	stock::list < animation::machine_transition > kept;

	for ( animation::machine_transition& one : layer.transitions ) {

		if ( one.from == found || one.to == found )
			continue;

		if ( one.from != MACHINES_ANY )
			machining_shift ( one.from, found );

		machining_shift ( one.to, found );
		kept.push ( stock::move ( one ) );

	}

	out.message = stock::text ( stock::writer ( ).add ( "removed state " ).add ( layer.states [ found ].name ).get ( ) );
	layer.transitions = stock::move ( kept );
	layer.start = layer.start == found ? 0 : layer.start > found ? layer.start - 1 : layer.start;
	layer.states.remove ( found );

	return machining_store ( at, edit, "Remove state", out );

}

bool workshop::machining_start ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !machining_open ( given, edit, out ) )
		return false;

	int32_t found = machining_state ( edit, given.get ( "state" ), out );

	if ( found < 0 )
		return false;

	edit.made.layers [ edit.layer ].start = found;
	out.message = stock::text ( stock::writer ( ).add ( "layer " ).add ( edit.made.layers [ edit.layer ].name ).add ( " starts in " ).add ( given.get ( "state" ) ).get ( ) );

	return machining_store ( at, edit, "Start in state", out );

}

bool workshop::machining_blends ( const animation::machine_state& state, action_result& out ) {

	if ( state.picks )
		out.message = stock::writer ( ).add ( state.name ).add ( " chooses one clip and blends none; change its choices with machine_choice_set" ).take ( );

	return !state.picks;

}

bool workshop::machining_point_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !machining_open ( given, edit, out ) )
		return false;

	int32_t found = machining_state ( edit, given.get ( "state" ), out );

	if ( found < 0 )
		return false;

	animation::machine_state& state = edit.made.layers [ edit.layer ].states [ found ];
	animation::machine_point point;

	if ( !machining_blends ( state, out ) )
		return false;

	if ( state.points.count ( ) >= MACHINES_POINTS_MOST ) {

		out.message = stock::writer ( ).add ( "a state takes at most " ).number ( MACHINES_POINTS_MOST ).add ( " blend points" ).take ( );

		return false;

	}

	point.clip = stock::text ( given.get ( "clip" ) );
	point.x = static_cast < float > ( rigging_number ( given, "x", 0.0 ) );
	point.y = static_cast < float > ( rigging_number ( given, "y", 0.0 ) );
	point.speed = static_cast < float > ( rigging_number ( given, "speed", 1.0 ) );
	point.mirror = stock::equal ( given.get ( "mirror" ), "true" );
	state.points.push ( point );
	out.message = stock::text ( stock::writer ( ).add ( state.name ).add ( " blends " ).number ( state.points.count ( ) ).add ( " clips" ).get ( ) );

	return machining_store ( at, edit, "Add blend point", out );

}

bool workshop::machining_point_set ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !machining_open ( given, edit, out ) )
		return false;

	int32_t found = machining_state ( edit, given.get ( "state" ), out );

	if ( found < 0 )
		return false;

	animation::machine_state& state = edit.made.layers [ edit.layer ].states [ found ];
	int32_t index = static_cast < int32_t > ( rigging_number ( given, "index", -1.0 ) );

	if ( !machining_blends ( state, out ) )
		return false;

	if ( index < 0 || index >= state.points.count ( ) ) {

		out.message = stock::text ( "the state has no point at that index" );

		return false;

	}

	animation::machine_point point = state.points [ index ];

	if ( machining_given ( given, "clip" ) )
		point.clip = stock::text ( given.get ( "clip" ) );

	if ( machining_given ( given, "x" ) )
		point.x = static_cast < float > ( rigging_number ( given, "x", 0.0 ) );

	if ( machining_given ( given, "y" ) )
		point.y = static_cast < float > ( rigging_number ( given, "y", 0.0 ) );

	if ( machining_given ( given, "speed" ) )
		point.speed = static_cast < float > ( rigging_number ( given, "speed", 1.0 ) );

	if ( machining_given ( given, "mirror" ) )
		point.mirror = stock::equal ( given.get ( "mirror" ), "true" );

	stock::writer said;

	index = animation::machines_point_move ( state, index, point );
	said.add ( point.clip ).add ( " sits at " ).real ( point.x );

	if ( state.y >= 0 )
		said.add ( ", " ).real ( point.y );

	out.value = stock::text ( stock::writer ( ).number ( index ).get ( ) );
	out.message = stock::text ( said.get ( ) );

	return machining_store ( at, edit, "Change blend point", out );

}

bool workshop::machining_point_remove ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !machining_open ( given, edit, out ) )
		return false;

	int32_t found = machining_state ( edit, given.get ( "state" ), out );

	if ( found < 0 )
		return false;

	animation::machine_state& state = edit.made.layers [ edit.layer ].states [ found ];
	int32_t index = static_cast < int32_t > ( rigging_number ( given, "index", -1.0 ) );

	if ( !machining_blends ( state, out ) )
		return false;

	if ( index < 0 || index >= state.points.count ( ) || state.points.count ( ) <= 1 ) {

		out.message = stock::text ( state.points.count ( ) <= 1 ? "a state keeps at least one clip" : "the state has no point at that index" );

		return false;

	}

	state.points.remove ( index );
	out.message = stock::text ( stock::writer ( ).add ( state.name ).add ( " blends " ).number ( state.points.count ( ) ).add ( state.points.count ( ) == 1 ? " clip" : " clips" ).get ( ) );

	return machining_store ( at, edit, "Remove blend point", out );

}

bool workshop::machining_transition_values ( const machine_edit& edit, const action_values& given, animation::machine_transition& into, action_result& out ) {

	if ( machining_given ( given, "when" ) && !machining_conditions ( edit.made, given.get ( "when" ), into.conditions, out.message ) )
		return false;

	if ( machining_given ( given, "blend" ) )
		into.blend = static_cast < float > ( rigging_number ( given, "blend", 0.2 ) );

	if ( machining_given ( given, "exit" ) )
		into.exit = static_cast < float > ( rigging_number ( given, "exit", -1.0 ) );

	if ( machining_given ( given, "sync" ) )
		into.sync = stock::equal ( given.get ( "sync" ), "true" );

	return true;

}

bool workshop::machining_transition_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	const char* from = given.get ( "from" );

	if ( !machining_open ( given, edit, out ) )
		return false;

	animation::machine_layer& layer = edit.made.layers [ edit.layer ];
	animation::machine_transition made;

	made.from = stock::equal ( from, "any" ) ? MACHINES_ANY : machining_state ( edit, from, out );
	made.to = machining_state ( edit, given.get ( "to" ), out );

	if ( made.from == MACHINES_NONE || made.to < 0 || !machining_transition_values ( edit, given, made, out ) )
		return false;

	if ( layer.transitions.count ( ) >= MACHINES_TRANSITIONS_MOST ) {

		out.message = stock::writer ( ).add ( "a layer takes at most " ).number ( MACHINES_TRANSITIONS_MOST ).add ( " transitions" ).take ( );

		return false;

	}

	layer.transitions.push ( stock::move ( made ) );
	out.value = stock::text ( stock::writer ( ).number ( layer.transitions.count ( ) - 1 ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( from ).add ( " goes to " ).add ( given.get ( "to" ) ).get ( ) );

	return machining_store ( at, edit, "Add transition", out );

}

bool workshop::machining_transition_set ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !machining_open ( given, edit, out ) )
		return false;

	animation::machine_layer& layer = edit.made.layers [ edit.layer ];
	int32_t index = static_cast < int32_t > ( rigging_number ( given, "index", -1.0 ) );

	if ( index < 0 || index >= layer.transitions.count ( ) ) {

		out.message = stock::text ( "the layer has no transition at that index" );

		return false;

	}

	if ( !machining_transition_values ( edit, given, layer.transitions [ index ], out ) )
		return false;

	out.message = stock::text ( "changed the transition" );

	return machining_store ( at, edit, "Change transition", out );

}

bool workshop::machining_transition_remove ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !machining_open ( given, edit, out ) )
		return false;

	animation::machine_layer& layer = edit.made.layers [ edit.layer ];
	int32_t index = static_cast < int32_t > ( rigging_number ( given, "index", -1.0 ) );

	if ( index < 0 || index >= layer.transitions.count ( ) ) {

		out.message = stock::text ( "the layer has no transition at that index" );

		return false;

	}

	layer.transitions.remove ( index );
	out.message = stock::text ( "removed the transition" );

	return machining_store ( at, edit, "Remove transition", out );

}

bool workshop::machining_parameter_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	const char* name = given.get ( "name" );

	if ( !machining_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	if ( edit.made.parameters.count ( ) >= MACHINES_PARAMETERS_MOST ) {

		out.message = stock::writer ( ).add ( "a machine takes at most " ).number ( MACHINES_PARAMETERS_MOST ).add ( " parameters" ).take ( );

		return false;

	}

	if ( !machining_name_free ( edit.path, "parameter", name, animation::machines_parameter_find ( edit.made, name ) >= 0, out ) )
		return false;

	animation::machine_parameter made;

	made.name = stock::text ( name );
	made.key = animation::machines_key ( name );
	made.kind = stock::equal ( given.get ( "kind" ), "trigger" ) ? animation::machine_value::TRIGGER : animation::machine_value::NUMBER;
	made.value = made.kind == animation::machine_value::TRIGGER ? 0.0f : static_cast < float > ( rigging_number ( given, "value", 0.0 ) );
	edit.made.parameters.push ( stock::move ( made ) );
	out.value = stock::text ( name );
	out.message = stock::text ( stock::writer ( ).add ( "added parameter " ).add ( name ).get ( ) );

	return machining_store ( at, edit, "Add parameter", out );

}

bool workshop::machining_parameter_set ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	const char* name = given.get ( "name" );
	const char* rename = given.get ( "rename" );

	if ( !machining_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = animation::machines_parameter_find ( edit.made, name );

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( "the machine has no parameter named " ).add ( name ).take ( );

		return false;

	}

	animation::machine_parameter& one = edit.made.parameters [ found ];

	if ( rename [ 0 ] ) {

		int32_t other = animation::machines_parameter_find ( edit.made, rename );

		if ( !machining_name_free ( edit.path, "parameter", rename, other >= 0 && other != found, out ) )
			return false;

		one.name = stock::text ( rename );
		one.key = animation::machines_key ( rename );

	}

	if ( machining_given ( given, "value" ) && one.kind == animation::machine_value::NUMBER )
		one.value = static_cast < float > ( rigging_number ( given, "value", 0.0 ) );

	out.value = one.name;
	out.message = stock::text ( stock::writer ( ).add ( "changed parameter " ).add ( one.name ).get ( ) );

	return machining_store ( at, edit, "Change parameter", out );

}

bool workshop::machining_parameter_remove ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	const char* name = given.get ( "name" );

	if ( !machining_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = animation::machines_parameter_find ( edit.made, name );

	if ( found < 0 || machining_uses ( edit.made, found ) ) {

		out.message = stock::text ( stock::writer ( ).add ( found < 0 ? "the machine has no parameter named " : "something still reads " ).add ( name ).add ( found < 0 ? "" : "; change the states, transitions, layers and poses that use it first" ).get ( ) );

		return false;

	}

	for ( animation::machine_layer& layer : edit.made.layers ) {

		machining_shift ( layer.weight_parameter, found );

		for ( animation::machine_state& state : layer.states ) {

			machining_shift ( state.x, found );
			machining_shift ( state.y, found );
			machining_shift ( state.speed_parameter, found );

			for ( animation::machine_point& point : state.points )
				for ( animation::machine_condition& condition : point.conditions )
					machining_shift ( condition.parameter, found );

		}

		for ( animation::machine_transition& one : layer.transitions )
			for ( animation::machine_condition& condition : one.conditions )
				machining_shift ( condition.parameter, found );

	}

	for ( animation::pose_node& node : edit.made.nodes )
		machining_shift ( node.parameter, found );

	edit.made.parameters.remove ( found );
	out.message = stock::text ( stock::writer ( ).add ( "removed parameter " ).add ( name ).get ( ) );

	return machining_store ( at, edit, "Remove parameter", out );

}

void workshop::machining_mask ( const action_values& given, stock::list < stock::text >& into ) {

	stock::text all ( given.get ( "mask" ) );
	int32_t at = 0;

	if ( all.empty ( ) )
		return;

	into.clear ( );

	while ( !( all == "all" ) && at < all.size ( ) ) {

		while ( at < all.size ( ) && all [ at ] == ' ' )
			at++;

		int32_t end = at;

		while ( end < all.size ( ) && all [ end ] != ' ' )
			end++;

		if ( end > at )
			into.push ( all.part ( at, end - at ) );

		at = end;

	}

}

bool workshop::machining_layer_values ( const machine_edit& edit, const action_values& given, animation::machine_layer& into, action_result& out ) {

	machining_mask ( given, into.mask );

	if ( machining_given ( given, "additive" ) )
		into.additive = stock::equal ( given.get ( "additive" ), "true" );

	if ( machining_given ( given, "weight" ) )
		into.weight = stock::clamp ( static_cast < float > ( rigging_number ( given, "weight", 1.0 ) ), 0.0f, 1.0f );

	return !machining_given ( given, "weight_parameter" ) || machining_parameter ( edit.made, given.get ( "weight_parameter" ), into.weight_parameter, out );

}

bool workshop::machining_layer_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	const char* name = given.get ( "name" );
	const char* clip = given.get ( "clip" );
	const char* from = given.get ( "from" );

	if ( !machining_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	if ( edit.made.layers.count ( ) >= MACHINES_LAYERS_MOST ) {

		out.message = stock::writer ( ).add ( "a machine takes at most " ).number ( MACHINES_LAYERS_MOST ).add ( " layers" ).take ( );

		return false;

	}

	if ( !machining_name_free ( edit.path, "layer", name, animation::machines_layer_find ( edit.made, name ) >= 0, out ) )
		return false;

	animation::machine_layer layer;
	animation::machine_state state;
	animation::machine_point point;

	if ( !clip [ 0 ] == !from [ 0 ] ) {

		out.message = stock::text ( "a new layer needs a clip to play or, with from, another machine to take its states from" );

		return false;

	}

	layer.name = stock::text ( name );
	layer.from = stock::text ( from );

	if ( clip [ 0 ] ) {

		point.clip = stock::text ( clip );
		state.name = stock::text ( clip );
		state.points.push ( point );
		layer.states.push ( stock::move ( state ) );

	} else if ( machine_edit other; stock::equal ( from, edit.path.get ( ) ) || !machining_whole ( from, other, out.message ) ) {

		if ( out.message.empty ( ) )
			out.message = stock::text ( "a layer cannot take its states from its own machine" );

		return false;

	}

	if ( !machining_layer_values ( edit, given, layer, out ) )
		return false;

	edit.made.layers.push ( stock::move ( layer ) );
	out.value = stock::text ( name );
	out.message = stock::text ( stock::writer ( ).add ( "added layer " ).add ( name ).get ( ) );

	return machining_store ( at, edit, "Add layer", out );

}

bool workshop::machining_layer_set ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	const char* name = given.get ( "name" );

	if ( !machining_open ( given, edit, out ) )
		return false;

	animation::machine_layer& layer = edit.made.layers [ edit.layer ];

	if ( name [ 0 ] ) {

		int32_t other = animation::machines_layer_find ( edit.made, name );

		if ( !machining_name_free ( edit.path, "layer", name, other >= 0 && other != edit.layer, out ) )
			return false;

		layer.name = stock::text ( name );

	}

	if ( !machining_layer_values ( edit, given, layer, out ) )
		return false;

	out.value = layer.name;
	out.message = stock::text ( stock::writer ( ).add ( "changed layer " ).add ( layer.name ).get ( ) );

	return machining_store ( at, edit, "Change layer", out );

}

bool workshop::machining_layer_remove ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !machining_open ( given, edit, out ) )
		return false;

	if ( edit.made.layers.count ( ) <= 1 ) {

		out.message = stock::text ( "a machine keeps at least one layer" );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "removed layer " ).add ( edit.made.layers [ edit.layer ].name ).get ( ) );
	edit.made.layers.remove ( edit.layer );
	animation::composing_drop_layer ( edit.made, edit.layer );

	return machining_store ( at, edit, "Remove layer", out );

}

stock::list < animation::machine_event >& workshop::machining_events ( machine_edit& edit, const action_values& given ) {

	return stock::equal ( given.get ( "kind" ), "mark" ) ? edit.made.marks : edit.made.events;

}

bool workshop::machining_event_find ( const action_values& given, machine_edit& edit, int32_t& index, action_result& out ) {

	if ( !machining_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	index = static_cast < int32_t > ( rigging_number ( given, "index", -1.0 ) );

	if ( index >= 0 && index < machining_events ( edit, given ).count ( ) )
		return true;

	machine_edit whole;
	bool shared = index >= 0 && machining_whole ( given.get ( "path" ), whole, out.message ) && index < machining_events ( whole, given ).count ( );

	out.message = stock::writer ( ).add ( shared ? "that " : "the machine has no " ).add ( given.get ( "kind" ) ).add ( shared ? " belongs to the machine this one takes its states from; change it there" : " at that index" ).take ( );

	return false;

}

bool workshop::machining_event_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !machining_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	stock::list < animation::machine_event >& events = machining_events ( edit, given );
	animation::machine_event made;

	if ( events.count ( ) >= MACHINES_EVENTS_MOST ) {

		out.message = stock::writer ( ).add ( "a machine takes at most " ).number ( MACHINES_EVENTS_MOST ).letter ( ' ' ).add ( given.get ( "kind" ) ).letter ( 's' ).take ( );

		return false;

	}

	made.clip = stock::text ( given.get ( "clip" ) );
	made.time = static_cast < float > ( rigging_number ( given, "time", 0.0 ) );
	animation::machines_event_name ( made, given.get ( "name" ) );
	out.value = stock::writer ( ).number ( events.count ( ) ).take ( );
	out.message = stock::writer ( ).add ( made.name ).add ( " is at " ).real ( made.time ).add ( " s of " ).add ( made.clip ).take ( );
	events.push ( stock::move ( made ) );

	return machining_store ( at, edit, "Add event or mark", out );

}

bool workshop::machining_event_set ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	int32_t index = -1;

	if ( !machining_event_find ( given, edit, index, out ) )
		return false;

	animation::machine_event& one = machining_events ( edit, given ) [ index ];

	if ( machining_given ( given, "time" ) )
		one.time = static_cast < float > ( rigging_number ( given, "time", 0.0 ) );

	if ( machining_given ( given, "name" ) )
		animation::machines_event_name ( one, given.get ( "name" ) );

	out.message = stock::writer ( ).add ( one.name ).add ( " is at " ).real ( one.time ).add ( " s of " ).add ( one.clip ).take ( );

	return machining_store ( at, edit, "Change event or mark", out );

}

bool workshop::machining_event_remove ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	int32_t index = -1;

	if ( !machining_event_find ( given, edit, index, out ) )
		return false;

	stock::list < animation::machine_event >& events = machining_events ( edit, given );

	out.message = stock::writer ( ).add ( "removed " ).add ( events [ index ].name ).add ( " from " ).add ( events [ index ].clip ).take ( );
	events.remove ( index );

	return machining_store ( at, edit, "Remove event or mark", out );

}

bool workshop::machining_clip_swap ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	machine_edit base;
	const char* clip = given.get ( "clip" );
	const char* to = given.get ( "to" );
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );

	if ( !machining_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	if ( edit.made.from.empty ( ) ) {

		out.message = stock::writer ( ).add ( edit.path ).add ( " has its own states; machine_create from=" ).add ( edit.path ).add ( " makes one whose clips can be swapped" ).take ( );

		return false;

	}

	if ( !machining_whole ( edit.made.from.get ( ), base, out.message ) )
		return false;

	stock::list < stock::text > clips;
	stock::text name ( clip );

	animation::variants_clips ( base.made, clips );

	if ( clips.find ( name ) < 0 ) {

		out.message = stock::writer ( ).add ( edit.made.from ).add ( " plays no clip named " ).add ( clip ).take ( );

		return false;

	}

	for ( int32_t i = edit.made.swaps.count ( ) - 1; i >= 0; i-- ) {

		if ( !( edit.made.swaps [ i ].clip == name ) )
			continue;

		stock::text was = edit.made.swaps [ i ].to;
		bool used = false;

		edit.made.swaps.remove ( i );

		for ( const stock::text& each : clips )
			used = used || animation::variants_clip ( edit.made.swaps, each ) == was;

		if ( used )
			continue;

		machining_drop ( edit.made.events, was );
		machining_drop ( edit.made.marks, was );

	}

	if ( to [ 0 ] && !( name == to ) ) {

		const animation::shelf_model* model = one.valid ( ) ? play::characters_model ( *at.doc->in, one ) : nullptr;
		int32_t old = model ? animation::shelf_clip_find ( *model, clip ) : -1;
		int32_t now = model ? animation::shelf_clip_find ( *model, to ) : -1;
		float stretch = old >= 0 && now >= 0 && model->clips [ old ].length > 0.0f ? model->clips [ now ].length / model->clips [ old ].length : 1.0f;
		animation::machine_swap made;

		if ( model && now < 0 ) {

			out.message = stock::writer ( ).add ( "the character has no clip named " ).add ( to ).take ( );

			return false;

		}

		made.clip = name;
		made.to = stock::text ( to );
		edit.made.swaps.push ( stock::move ( made ) );
		machining_carry ( base.made.events, clip, to, stretch, edit.made.events );
		machining_carry ( base.made.marks, clip, to, stretch, edit.made.marks );

	}

	out.message = stock::writer ( ).add ( clip ).add ( to [ 0 ] && !( name == to ) ? " plays " : " plays as it does in " ).add ( to [ 0 ] && !( name == to ) ? to : edit.made.from.get ( ) ).take ( );

	return machining_store ( at, edit, "Swap clip", out );

}

void workshop::machining_drop ( stock::list < animation::machine_event >& from, const stock::text& clip ) {

	for ( int32_t i = from.count ( ) - 1; i >= 0; i-- )
		if ( from [ i ].clip == clip )
			from.remove ( i );

}

void workshop::machining_carry ( const stock::list < animation::machine_event >& from, const char* clip, const char* to, float stretch, stock::list < animation::machine_event >& into ) {

	for ( const animation::machine_event& one : into )
		if ( one.clip == to )
			return;

	for ( const animation::machine_event& one : from )
		if ( one.clip == to )
			return;

	for ( const animation::machine_event& one : from ) {

		if ( !( one.clip == clip ) )
			continue;

		animation::machine_event made = one;

		made.clip = stock::text ( to );
		made.time = one.time * stretch;
		into.push ( stock::move ( made ) );

	}

}

bool workshop::machining_value ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.play->in;
	play::character_work one;

	if ( !play::characters_work_read ( in, world::scenes_find ( in, actions_id ( given.get ( "id" ) ) ), one ) || !one.made ) {

		out.message = stock::text ( "no playing character with a state machine has that id" );

		return false;

	}

	int32_t found = animation::machines_parameter_find ( *one.made, given.get ( "name" ) );

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( "the machine has no parameter named " ).add ( given.get ( "name" ) ).take ( );

		return false;

	}

	float value = static_cast < float > ( rigging_number ( given, "value", 0.0 ) );

	animation::animators_value_set ( one.input, one.made->parameters [ found ].key, value );
	play::characters_input_write ( in, one.one, one.input );
	out.message = stock::writer ( ).add ( given.get ( "name" ) ).add ( " is now " ).real ( value ).take ( );

	return true;

}

bool workshop::machining_edit ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !at.machine ) {

		out.message = stock::text ( "there is no State machine view here" );

		return false;

	}

	if ( !machining_whole ( given.get ( "path" ), edit, out.message ) || !machining_layer_pick ( given, edit, out ) )
		return false;

	if ( !( at.machine->path == edit.path ) || at.machine->layer != edit.layer ) {

		at.machine->state = -1;
		at.machine->transition = -1;
		at.machine->point = -1;
		at.machine->spread = false;
		at.machine->gestures = false;
		at.machine->gesture = -1;
		at.machine->section = -1;
		at.machine->poses = false;
		at.machine->pose = stock::text ( );
		at.machine->probed = false;
		at.machine->drag = MACHINING_DRAG_NONE;

	}

	if ( machining_given ( given, "state" ) ) {

		int32_t found = machining_state ( edit, given.get ( "state" ), out );

		if ( found < 0 )
			return false;

		if ( at.machine->state != found ) {

			at.machine->point = -1;
			at.machine->probed = false;

		}

		at.machine->state = found;
		at.machine->transition = -1;

	}

	if ( machining_given ( given, "choice" ) )
		at.machine->point = static_cast < int32_t > ( rigging_number ( given, "choice", -1.0 ) );

	if ( machining_given ( given, "spread" ) )
		at.machine->spread = stock::equal ( given.get ( "spread" ), "true" );

	if ( machining_given ( given, "gestures" ) ) {

		at.machine->gestures = stock::equal ( given.get ( "gestures" ), "true" );
		at.machine->pan [ 0 ] = 0.0f;
		at.machine->pan [ 1 ] = 0.0f;

	}

	if ( machining_given ( given, "gesture" ) ) {

		int32_t found = animation::gestures_find ( edit.made, animation::machines_key ( given.get ( "gesture" ) ) );

		if ( found < 0 ) {

			out.message = stock::writer ( ).add ( edit.path ).add ( " has no gesture named " ).add ( given.get ( "gesture" ) ).take ( );

			return false;

		}

		at.machine->gestures = true;
		at.machine->gesture = found;
		at.machine->section = animation::gestures_section_find ( edit.made.gestures [ found ], animation::machines_key ( given.get ( "section" ) ) );

	}

	if ( machining_given ( given, "poses" ) ) {

		at.machine->poses = stock::equal ( given.get ( "poses" ), "true" );
		at.machine->pan [ 0 ] = 0.0f;
		at.machine->pan [ 1 ] = 0.0f;

	}

	if ( machining_given ( given, "pose" ) ) {

		if ( animation::composing_find ( edit.made, given.get ( "pose" ) ) < 0 ) {

			out.message = stock::writer ( ).add ( edit.path ).add ( " has no pose named " ).add ( given.get ( "pose" ) ).take ( );

			return false;

		}

		at.machine->poses = true;
		at.machine->pose = stock::text ( given.get ( "pose" ) );

	}

	if ( at.machine->poses && ( machining_given ( given, "poses" ) || machining_given ( given, "pose" ) ) )
		at.machine->gestures = false;
	else if ( at.machine->gestures )
		at.machine->poses = false;

	at.machine->path = edit.path;
	at.machine->layer = edit.layer;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::MACHINE ) );

	out.message = stock::text ( stock::writer ( ).add ( "editing " ).add ( edit.path ).add ( ", layer " ).add ( edit.made.layers [ edit.layer ].name ).get ( ) );

	return true;

}