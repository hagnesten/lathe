#include "workshop/machining/machining.h"
#include "workshop/journal/journal.h"
#include "workshop/rigging/rigging.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/files/files.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"

void workshop::machining_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;
	action_argument path = actions_argument ( "path", argument_kind::TEXT, "The state machine file in the game's folder, such as hero.machine", true, nullptr );
	action_argument layer = actions_argument ( "layer", argument_kind::TEXT, "The layer, by name; the first when left out", false, "" );
	action_argument state = actions_argument ( "state", argument_kind::TEXT, "The state, by name", true, nullptr );
	action_argument index = actions_argument ( "index", argument_kind::WHOLE, "Which transition, counted from 0 in the layer's list", true, nullptr );
	action_argument kind = actions_argument ( "kind", argument_kind::CHOICE, "number keeps a value; trigger is set by a script and cleared by the transition it fires", false, "number" );
	action_argument point = actions_argument ( "index", argument_kind::WHOLE, "Which point, counted from 0", true, nullptr );

	index.least = 0.0;
	point.least = 0.0;
	kind.choices.push ( stock::text ( "number" ) );
	kind.choices.push ( stock::text ( "trigger" ) );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.journaled = true;

	made.arguments.push ( path );
	made.arguments.push ( layer );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The new state's name", true, nullptr ) );
	made.arguments.push ( actions_argument ( "clip", argument_kind::TEXT, "The clip it plays; its name when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "x", argument_kind::NUMBER, "Where across the graph its box sits", false, "0" ) );
	made.arguments.push ( actions_argument ( "y", argument_kind::NUMBER, "Where down the graph its box sits", false, "0" ) );
	made.name = stock::text ( "machine_state_add" );
	made.title = stock::text ( "Add state" );
	made.description = stock::text ( "Adds a state playing one clip to a layer of a state machine. It is one step." );
	made.menu = stock::text ( "" );
	made.keywords = stock::text ( "state machine add state clip graph animator" );
	made.run = machining_state_add;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( layer );
	made.arguments.push ( state );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "A new name; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "clip", argument_kind::TEXT, "A clip it plays alone from now on, dropping its blend points; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "x", argument_kind::NUMBER, "Where across the graph its box sits; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "y", argument_kind::NUMBER, "Where down the graph its box sits; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "speed", argument_kind::NUMBER, "How fast it plays, 1 as the clips were made; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "speed_parameter", argument_kind::TEXT, "A parameter its speed is multiplied by, or none; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "loop", argument_kind::TRUTH, "Whether it starts over at its end; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "blend_x", argument_kind::TEXT, "The parameter its blend points spread across, or none; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "blend_y", argument_kind::TEXT, "The parameter its blend points spread down for a 2D spread, or none; kept when left out", false, "" ) );
	made.name = stock::text ( "machine_state_set" );
	made.title = stock::text ( "Change state" );
	made.description = stock::text ( "Renames, moves, retimes or changes what a state of a state machine plays, or the parameters its spread reads. It is one step." );
	made.keywords = stock::text ( "state machine state rename move speed loop spread parameter" );
	made.run = machining_state_set;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( layer );
	made.arguments.push ( state );
	made.name = stock::text ( "machine_state_remove" );
	made.title = stock::text ( "Remove state" );
	made.description = stock::text ( "Removes a state and every transition to or from it; a layer keeps at least one. It is one step." );
	made.keywords = stock::text ( "state machine remove delete state" );
	made.run = machining_state_remove;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( layer );
	made.arguments.push ( state );
	made.name = stock::text ( "machine_start" );
	made.title = stock::text ( "Start in state" );
	made.description = stock::text ( "Makes a layer of a state machine start in a state. It is one step." );
	made.keywords = stock::text ( "state machine start entry default state" );
	made.run = machining_start;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( layer );
	made.arguments.push ( state );
	made.arguments.push ( actions_argument ( "clip", argument_kind::TEXT, "The clip at the point", true, nullptr ) );
	made.arguments.push ( actions_argument ( "x", argument_kind::NUMBER, "Where the point sits across the spread", false, "0" ) );
	made.arguments.push ( actions_argument ( "y", argument_kind::NUMBER, "Where the point sits down a 2D spread", false, "0" ) );
	made.arguments.push ( actions_argument ( "speed", argument_kind::NUMBER, "How fast the clip plays at the point", false, "1" ) );
	made.name = stock::text ( "machine_point_add" );
	made.title = stock::text ( "Add blend point" );
	made.description = stock::text ( "Adds a clip at a point of a state's spread, so the state blends its clips by its parameters. It is one step." );
	made.keywords = stock::text ( "state machine spread point clip 1d 2d" );
	made.run = machining_point_add;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( layer );
	made.arguments.push ( state );
	made.arguments.push ( point );
	made.arguments.push ( actions_argument ( "clip", argument_kind::TEXT, "The clip at the point; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "x", argument_kind::NUMBER, "Where the point sits across the spread; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "y", argument_kind::NUMBER, "Where the point sits down a 2D spread; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "speed", argument_kind::NUMBER, "How fast the clip plays at the point; kept when left out", false, "" ) );
	made.name = stock::text ( "machine_point_set" );
	made.title = stock::text ( "Change blend point" );
	made.description = stock::text ( "Moves a point of a state's spread, or changes its clip or speed. The points of a line are kept in order, so its index can change; the new one is returned. It is one step." );
	made.keywords = stock::text ( "state machine spread point move clip speed 1d 2d" );
	made.run = machining_point_set;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( layer );
	made.arguments.push ( state );
	made.arguments.push ( point );
	made.name = stock::text ( "machine_point_remove" );
	made.title = stock::text ( "Remove blend point" );
	made.description = stock::text ( "Removes a point from a state's spread; a state keeps at least one. It is one step." );
	made.keywords = stock::text ( "state machine spread point remove delete" );
	made.run = machining_point_remove;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( layer );
	made.arguments.push ( actions_argument ( "from", argument_kind::TEXT, "The state it leaves, or any for every state", true, nullptr ) );
	made.arguments.push ( actions_argument ( "to", argument_kind::TEXT, "The state it goes to", true, nullptr ) );
	made.arguments.push ( actions_argument ( "when", argument_kind::TEXT, "Its conditions, all of which must hold, as parameter test value separated by commas, such as speed above 2, jump set; the tests are above, below, at_least, at_most, equal, not_equal, set and unset", false, "" ) );
	made.arguments.push ( actions_argument ( "blend", argument_kind::NUMBER, "Seconds the two states blend over", false, "0.2" ) );
	made.arguments.push ( actions_argument ( "exit", argument_kind::NUMBER, "The share of the state, 0 to 1, it waits for before leaving; below 0 leaves at once", false, "-1" ) );
	made.arguments.push ( actions_argument ( "sync", argument_kind::TRUTH, "Whether the next state starts at the same share of its cycle, keeping feet in step", false, "false" ) );
	made.name = stock::text ( "machine_transition_add" );
	made.title = stock::text ( "Add transition" );
	made.description = stock::text ( "Adds a transition between two states of a layer, taken when its conditions hold. It is one step." );
	made.keywords = stock::text ( "state machine transition arrow condition blend exit sync" );
	made.run = machining_transition_add;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( layer );
	made.arguments.push ( index );
	made.arguments.push ( actions_argument ( "when", argument_kind::TEXT, "Its conditions as parameter test value separated by commas, or none to always go; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "blend", argument_kind::NUMBER, "Seconds the two states blend over; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "exit", argument_kind::NUMBER, "The share of the state it waits for; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "sync", argument_kind::TRUTH, "Whether the next state starts in step; kept when left out", false, "" ) );
	made.name = stock::text ( "machine_transition_set" );
	made.title = stock::text ( "Change transition" );
	made.description = stock::text ( "Changes when a transition is taken and how it blends. It is one step." );
	made.keywords = stock::text ( "state machine transition condition blend exit sync change" );
	made.run = machining_transition_set;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( layer );
	made.arguments.push ( index );
	made.name = stock::text ( "machine_transition_remove" );
	made.title = stock::text ( "Remove transition" );
	made.description = stock::text ( "Removes a transition from a layer. It is one step." );
	made.keywords = stock::text ( "state machine transition remove delete arrow" );
	made.run = machining_transition_remove;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The parameter's name, which scripts set it by", true, nullptr ) );
	made.arguments.push ( kind );
	made.arguments.push ( actions_argument ( "value", argument_kind::NUMBER, "The value it starts at", false, "0" ) );
	made.name = stock::text ( "machine_parameter_add" );
	made.title = stock::text ( "Add parameter" );
	made.description = stock::text ( "Adds a number or a trigger that scripts set and transitions and spreads read, up to 16. It is one step." );
	made.keywords = stock::text ( "state machine parameter add number trigger variable" );
	made.run = machining_parameter_add;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The parameter", true, nullptr ) );
	made.arguments.push ( actions_argument ( "rename", argument_kind::TEXT, "A new name; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "value", argument_kind::NUMBER, "The value it starts at; kept when left out", false, "" ) );
	made.name = stock::text ( "machine_parameter_set" );
	made.title = stock::text ( "Change parameter" );
	made.description = stock::text ( "Renames a parameter or changes the value it starts at. It is one step." );
	made.keywords = stock::text ( "state machine parameter rename value default" );
	made.run = machining_parameter_set;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The parameter", true, nullptr ) );
	made.name = stock::text ( "machine_parameter_remove" );
	made.title = stock::text ( "Remove parameter" );
	made.description = stock::text ( "Removes a parameter nothing reads any more. It is one step." );
	made.keywords = stock::text ( "state machine parameter remove delete" );
	made.run = machining_parameter_remove;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The new layer's name", true, nullptr ) );
	made.arguments.push ( actions_argument ( "clip", argument_kind::TEXT, "The clip its first state plays", true, nullptr ) );
	made.arguments.push ( actions_argument ( "mask", argument_kind::TEXT, "Joints it moves with everything under them, separated by spaces; every joint when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "additive", argument_kind::TRUTH, "Whether it adds its change from the rest pose instead of replacing", false, "false" ) );
	made.arguments.push ( actions_argument ( "weight", argument_kind::NUMBER, "How much of it shows, 0 to 1", false, "1" ) );
	made.arguments.push ( actions_argument ( "weight_parameter", argument_kind::TEXT, "A parameter its weight is multiplied by, or none", false, "" ) );
	made.name = stock::text ( "machine_layer_add" );
	made.title = stock::text ( "Add layer" );
	made.description = stock::text ( "Adds a layer over the others with one state, masked to some joints or adding to the pose, up to 8. It is one step." );
	made.keywords = stock::text ( "state machine layer add mask additive upper body weight" );
	made.run = machining_layer_add;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( actions_argument ( "layer", argument_kind::TEXT, "The layer, by name", true, nullptr ) );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "A new name; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "mask", argument_kind::TEXT, "Joints it moves separated by spaces, or all; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "additive", argument_kind::TRUTH, "Whether it adds to the pose; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "weight", argument_kind::NUMBER, "How much of it shows; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "weight_parameter", argument_kind::TEXT, "A parameter its weight is multiplied by, or none; kept when left out", false, "" ) );
	made.name = stock::text ( "machine_layer_set" );
	made.title = stock::text ( "Change layer" );
	made.description = stock::text ( "Renames a layer or changes its mask, weight or whether it adds. It is one step." );
	made.keywords = stock::text ( "state machine layer mask additive weight rename" );
	made.run = machining_layer_set;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( actions_argument ( "layer", argument_kind::TEXT, "The layer, by name", true, nullptr ) );
	made.name = stock::text ( "machine_layer_remove" );
	made.title = stock::text ( "Remove layer" );
	made.description = stock::text ( "Removes a layer with its states; a machine keeps at least one. It is one step." );
	made.keywords = stock::text ( "state machine layer remove delete" );
	made.run = machining_layer_remove;
	actions_register ( registry, made, why );

	made.needs = ACTION_NEEDS_WINDOW;
	made.journaled = false;
	made.arguments.clear ( );
	made.arguments.push ( path );
	made.arguments.push ( layer );
	made.arguments.push ( actions_argument ( "state", argument_kind::TEXT, "A state to select; the selection is kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "spread", argument_kind::TRUTH, "true shows the state's spread, false the graph; kept when left out", false, "" ) );
	made.name = stock::text ( "machine_edit" );
	made.title = stock::text ( "Edit state machine" );
	made.description = stock::text ( "Shows a state machine in the State machine view, one layer at a time, as its graph or as one state's spread." );
	made.keywords = stock::text ( "state machine edit open graph view spread" );
	made.run = machining_edit;
	actions_register ( registry, made, why );

}

bool workshop::machining_write ( const stock::text& path, const stock::text& text, stock::text& why ) {

	stock::text full = animation::shelf_full ( path.get ( ) );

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

	if ( !path || !path [ 0 ] ) {

		why = stock::text ( "the machine needs a path" );

		return false;

	}

	out.path = stock::text ( path );

	if ( os::file_load ( animation::shelf_full ( path ), bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "there is no state machine at " ).add ( path ).add ( "; machine_create makes one" ).get ( ) );

		return false;

	}

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return animation::machines_read ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::machining_open ( const action_values& given, machine_edit& out, action_result& result ) {

	const char* layer = given.get ( "layer" );

	if ( !machining_load ( given.get ( "path" ), out, result.message ) )
		return false;

	out.layer = layer && layer [ 0 ] ? animation::machines_layer_find ( out.made, layer ) : 0;

	if ( out.layer < 0 || out.layer >= out.made.layers.count ( ) ) {

		result.message = stock::text ( stock::writer ( ).add ( "the machine has no layer named " ).add ( layer ? layer : "" ).get ( ) );

		return false;

	}

	return true;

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
	int32_t found = animation::machines_state_find ( layer, name ? name : "" );

	if ( found < 0 )
		out.message = stock::text ( stock::writer ( ).add ( "layer " ).add ( layer.name ).add ( " has no state named " ).add ( name ? name : "" ).get ( ) );

	return found;

}

bool workshop::machining_parameter ( const animation::machine& made, const char* name, int32_t& found, action_result& out ) {

	if ( !name || !name [ 0 ] || stock::equal ( name, "none" ) ) {

		found = MACHINES_NONE;

		return true;

	}

	found = animation::machines_parameter_find ( made, name );

	if ( found < 0 )
		out.message = stock::text ( stock::writer ( ).add ( "the machine has no parameter named " ).add ( name ).get ( ) );

	return found >= 0;

}

bool workshop::machining_conditions ( const animation::machine& made, const char* when, stock::list < animation::machine_condition >& out, stock::text& why ) {

	stock::text all ( when ? when : "" );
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
				said.add ( "is past the 8 a transition takes" );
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

		const animation::machine_condition& one = from [ c ];

		if ( c > 0 )
			out.add ( ", " );

		out.add ( one.parameter >= 0 && one.parameter < made.parameters.count ( ) ? made.parameters [ one.parameter ].name.get ( ) : "?" ).letter ( ' ' ).add ( animation::machines_test_name ( one.test ) );

		if ( one.test != animation::machine_test::SET && one.test != animation::machine_test::UNSET )
			out.letter ( ' ' ).real ( one.value );

	}

}

bool workshop::machining_uses ( const animation::machine& made, int32_t parameter ) {

	for ( const animation::machine_layer& layer : made.layers ) {

		if ( layer.weight_parameter == parameter )
			return true;

		for ( const animation::machine_state& state : layer.states )
			if ( state.x == parameter || state.y == parameter || state.speed_parameter == parameter )
				return true;

		for ( const animation::machine_transition& one : layer.transitions )
			for ( const animation::machine_condition& condition : one.conditions )
				if ( condition.parameter == parameter )
					return true;

	}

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

	if ( !name || !name [ 0 ] || animation::machines_state_find ( layer, name ) >= 0 || layer.states.count ( ) >= MACHINES_STATES_MOST ) {

		out.message = stock::text ( layer.states.count ( ) >= MACHINES_STATES_MOST ? "a layer takes at most 64 states" : stock::writer ( ).add ( "layer " ).add ( layer.name ).add ( " already has a state named " ).add ( name ? name : "" ).get ( ) );

		return false;

	}

	state.name = stock::text ( name );
	point.clip = stock::text ( clip && clip [ 0 ] ? clip : name );
	state.points.push ( point );
	state.place [ 0 ] = static_cast < float > ( rigging_number ( given, "x", 0.0 ) );
	state.place [ 1 ] = static_cast < float > ( rigging_number ( given, "y", 0.0 ) );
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
	const char* loop = given.get ( "loop" );

	if ( machining_given ( given, "name" ) ) {

		int32_t other = animation::machines_state_find ( layer, name );

		if ( other >= 0 && other != found ) {

			out.message = stock::text ( stock::writer ( ).add ( "layer " ).add ( layer.name ).add ( " already has a state named " ).add ( name ).get ( ) );

			return false;

		}

		state.name = stock::text ( name );

	}

	if ( machining_given ( given, "clip" ) ) {

		animation::machine_point point;

		point.clip = stock::text ( given.get ( "clip" ) );
		state.points.clear ( );
		state.points.push ( point );

	}

	if ( machining_given ( given, "x" ) )
		state.place [ 0 ] = static_cast < float > ( rigging_number ( given, "x", 0.0 ) );

	if ( machining_given ( given, "y" ) )
		state.place [ 1 ] = static_cast < float > ( rigging_number ( given, "y", 0.0 ) );

	if ( machining_given ( given, "speed" ) )
		state.speed = static_cast < float > ( rigging_number ( given, "speed", 1.0 ) );

	if ( loop && loop [ 0 ] )
		state.loop = stock::equal ( loop, "true" );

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

bool workshop::machining_point_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !machining_open ( given, edit, out ) )
		return false;

	int32_t found = machining_state ( edit, given.get ( "state" ), out );

	if ( found < 0 )
		return false;

	animation::machine_state& state = edit.made.layers [ edit.layer ].states [ found ];
	animation::machine_point point;

	if ( state.points.count ( ) >= MACHINES_POINTS_MOST ) {

		out.message = stock::text ( "a state takes at most 16 blend points" );

		return false;

	}

	point.clip = stock::text ( given.get ( "clip" ) );
	point.x = static_cast < float > ( rigging_number ( given, "x", 0.0 ) );
	point.y = static_cast < float > ( rigging_number ( given, "y", 0.0 ) );
	point.speed = static_cast < float > ( rigging_number ( given, "speed", 1.0 ) );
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

	if ( index < 0 || index >= state.points.count ( ) || state.points.count ( ) <= 1 ) {

		out.message = stock::text ( state.points.count ( ) <= 1 ? "a state keeps at least one clip" : "the state has no point at that index" );

		return false;

	}

	state.points.remove ( index );
	out.message = stock::text ( stock::writer ( ).add ( state.name ).add ( " blends " ).number ( state.points.count ( ) ).add ( state.points.count ( ) == 1 ? " clip" : " clips" ).get ( ) );

	return machining_store ( at, edit, "Remove blend point", out );

}

bool workshop::machining_transition_values ( const machine_edit& edit, const action_values& given, animation::machine_transition& into, action_result& out ) {

	const char* sync = given.get ( "sync" );

	if ( machining_given ( given, "when" ) && !machining_conditions ( edit.made, given.get ( "when" ), into.conditions, out.message ) )
		return false;

	if ( machining_given ( given, "blend" ) )
		into.blend = static_cast < float > ( rigging_number ( given, "blend", 0.2 ) );

	if ( machining_given ( given, "exit" ) )
		into.exit = static_cast < float > ( rigging_number ( given, "exit", -1.0 ) );

	if ( sync && sync [ 0 ] )
		into.sync = stock::equal ( sync, "true" );

	return true;

}

bool workshop::machining_transition_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	const char* from = given.get ( "from" );

	if ( !machining_open ( given, edit, out ) )
		return false;

	animation::machine_layer& layer = edit.made.layers [ edit.layer ];
	animation::machine_transition made;

	made.from = from && stock::equal ( from, "any" ) ? MACHINES_ANY : machining_state ( edit, from, out );
	made.to = machining_state ( edit, given.get ( "to" ), out );

	if ( made.from == MACHINES_NONE || made.to < 0 || !machining_transition_values ( edit, given, made, out ) )
		return false;

	if ( layer.transitions.count ( ) >= MACHINES_TRANSITIONS_MOST ) {

		out.message = stock::text ( "a layer takes at most 256 transitions" );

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
	const char* kind = given.get ( "kind" );

	if ( !machining_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	if ( !name || !name [ 0 ] || animation::machines_parameter_find ( edit.made, name ) >= 0 || edit.made.parameters.count ( ) >= MACHINES_PARAMETERS_MOST ) {

		out.message = stock::text ( edit.made.parameters.count ( ) >= MACHINES_PARAMETERS_MOST ? "a machine takes at most 16 parameters" : stock::writer ( ).add ( "the machine already has a parameter named " ).add ( name ? name : "" ).get ( ) );

		return false;

	}

	animation::machine_parameter made;

	made.name = stock::text ( name );
	made.key = animation::machines_key ( name );
	made.kind = kind && stock::equal ( kind, "trigger" ) ? animation::machine_value::TRIGGER : animation::machine_value::NUMBER;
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

	int32_t found = animation::machines_parameter_find ( edit.made, name ? name : "" );

	if ( found < 0 ) {

		out.message = stock::text ( stock::writer ( ).add ( "the machine has no parameter named " ).add ( name ? name : "" ).get ( ) );

		return false;

	}

	animation::machine_parameter& one = edit.made.parameters [ found ];

	if ( rename && rename [ 0 ] ) {

		int32_t other = animation::machines_parameter_find ( edit.made, rename );

		if ( other >= 0 && other != found ) {

			out.message = stock::text ( stock::writer ( ).add ( "the machine already has a parameter named " ).add ( rename ).get ( ) );

			return false;

		}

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

	int32_t found = animation::machines_parameter_find ( edit.made, name ? name : "" );

	if ( found < 0 || machining_uses ( edit.made, found ) ) {

		out.message = stock::text ( stock::writer ( ).add ( found < 0 ? "the machine has no parameter named " : "something still reads " ).add ( name ? name : "" ).add ( found < 0 ? "" : "; change the states, transitions and layers that use it first" ).get ( ) );

		return false;

	}

	for ( animation::machine_layer& layer : edit.made.layers ) {

		machining_shift ( layer.weight_parameter, found );

		for ( animation::machine_state& state : layer.states ) {

			machining_shift ( state.x, found );
			machining_shift ( state.y, found );
			machining_shift ( state.speed_parameter, found );

		}

		for ( animation::machine_transition& one : layer.transitions )
			for ( animation::machine_condition& condition : one.conditions )
				machining_shift ( condition.parameter, found );

	}

	edit.made.parameters.remove ( found );
	out.message = stock::text ( stock::writer ( ).add ( "removed parameter " ).add ( name ).get ( ) );

	return machining_store ( at, edit, "Remove parameter", out );

}

bool workshop::machining_layer_values ( const machine_edit& edit, const action_values& given, animation::machine_layer& into, action_result& out ) {

	const char* mask = given.get ( "mask" );
	const char* additive = given.get ( "additive" );

	if ( machining_given ( given, "mask" ) ) {

		stock::text all ( mask );
		int32_t at = 0;

		into.mask.clear ( );

		while ( !( all == "all" ) && at < all.size ( ) ) {

			while ( at < all.size ( ) && all [ at ] == ' ' )
				at++;

			int32_t end = at;

			while ( end < all.size ( ) && all [ end ] != ' ' )
				end++;

			if ( end > at )
				into.mask.push ( all.part ( at, end - at ) );

			at = end;

		}

	}

	if ( additive && additive [ 0 ] )
		into.additive = stock::equal ( additive, "true" );

	if ( machining_given ( given, "weight" ) )
		into.weight = stock::clamp ( static_cast < float > ( rigging_number ( given, "weight", 1.0 ) ), 0.0f, 1.0f );

	return !machining_given ( given, "weight_parameter" ) || machining_parameter ( edit.made, given.get ( "weight_parameter" ), into.weight_parameter, out );

}

bool workshop::machining_layer_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	const char* name = given.get ( "name" );
	const char* clip = given.get ( "clip" );

	if ( !machining_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	if ( !name || !name [ 0 ] || animation::machines_layer_find ( edit.made, name ) >= 0 || edit.made.layers.count ( ) >= MACHINES_LAYERS_MOST ) {

		out.message = stock::text ( edit.made.layers.count ( ) >= MACHINES_LAYERS_MOST ? "a machine takes at most 8 layers" : stock::writer ( ).add ( "the machine already has a layer named " ).add ( name ? name : "" ).get ( ) );

		return false;

	}

	animation::machine_layer layer;
	animation::machine_state state;
	animation::machine_point point;

	layer.name = stock::text ( name );
	point.clip = stock::text ( clip );
	state.name = stock::text ( clip );
	state.points.push ( point );
	layer.states.push ( stock::move ( state ) );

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

	if ( name && name [ 0 ] ) {

		int32_t other = animation::machines_layer_find ( edit.made, name );

		if ( other >= 0 && other != edit.layer ) {

			out.message = stock::text ( stock::writer ( ).add ( "the machine already has a layer named " ).add ( name ).get ( ) );

			return false;

		}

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

	return machining_store ( at, edit, "Remove layer", out );

}

bool workshop::machining_edit ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !at.machine ) {

		out.message = stock::text ( "there is no State machine view here" );

		return false;

	}

	if ( !machining_open ( given, edit, out ) )
		return false;

	if ( !( at.machine->path == edit.path ) || at.machine->layer != edit.layer ) {

		at.machine->state = -1;
		at.machine->transition = -1;
		at.machine->point = -1;
		at.machine->spread = false;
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

	if ( machining_given ( given, "spread" ) )
		at.machine->spread = stock::equal ( given.get ( "spread" ), "true" );

	at.machine->path = edit.path;
	at.machine->layer = edit.layer;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::MACHINE ) );

	out.message = stock::text ( stock::writer ( ).add ( "editing " ).add ( edit.path ).add ( ", layer " ).add ( edit.made.layers [ edit.layer ].name ).get ( ) );

	return true;

}