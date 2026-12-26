#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/composing/composing.h"
#include "animation/skeletal/gestures/gestures.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

uint32_t animation::machines_key ( const char* name ) {

	uint32_t key = MACHINES_KEY_START;

	for ( int32_t i = 0; name && name [ i ]; i++ ) {

		key ^= static_cast < uint8_t > ( name [ i ] );
		key *= MACHINES_KEY_STEP;

	}

	return key;

}

const char* animation::machines_test_name ( machine_test test ) {

	const char* names [ 8 ] = { "above", "below", "at_least", "at_most", "equal", "not_equal", "set", "unset" };

	return names [ static_cast < int32_t > ( test ) ];

}

bool animation::machines_test_find ( const char* name, machine_test& out ) {

	for ( int32_t i = 0; name && i < 8; i++ ) {

		if ( stock::text ( machines_test_name ( static_cast < machine_test > ( i ) ) ) == name ) {

			out = static_cast < machine_test > ( i );

			return true;

		}

	}

	return false;

}

bool animation::machines_read ( const char* letters, int32_t size, machine& out, stock::text& why ) {

	stock::json_document json;

	out = machine ( );

	if ( size > MACHINES_FILE_MOST || !stock::json_read ( letters, size, json ) || stock::json_kind_of ( json, 0 ) != stock::json_kind::OBJECT ) {

		why = stock::text ( stock::writer ( ).add ( "the state machine cannot be read: " ).add ( size > MACHINES_FILE_MOST ? "it is larger than 4 MB" : json.problem.get ( ) ).get ( ) );

		return false;

	}

	int32_t parameters = stock::json_member ( json, 0, "parameters" );
	int32_t layers = stock::json_member ( json, 0, "layers" );
	const char* root = stock::json_text_of ( json, stock::json_member ( json, 0, "root" ) );

	out.root = stock::text ( root ? root : "" );
	out.stamp = machines_stamp ( letters, size );

	for ( int32_t p = 0; stock::json_item ( json, parameters, p ) >= 0; p++ ) {

		int32_t node = stock::json_item ( json, parameters, p );
		const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
		const char* kind = stock::json_text_of ( json, stock::json_member ( json, node, "kind" ) );
		machine_parameter made;

		if ( !name || !name [ 0 ] || out.parameters.count ( ) >= MACHINES_PARAMETERS_MOST || ( kind && !( stock::text ( kind ) == "number" ) && !( stock::text ( kind ) == "trigger" ) ) ) {

			why = stock::text ( stock::writer ( ).add ( "parameter " ).number ( p ).add ( !name || !name [ 0 ] ? " has no name" : out.parameters.count ( ) >= MACHINES_PARAMETERS_MOST ? " is past the 16 a machine takes" : " is neither a number nor a trigger" ).get ( ) );

			return false;

		}

		made.name = stock::text ( name );
		made.key = machines_key ( name );
		made.kind = kind && stock::text ( kind ) == "trigger" ? machine_value::TRIGGER : machine_value::NUMBER;
		made.value = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "value" ), 0.0 ) );
		out.parameters.push ( stock::move ( made ) );

	}

	for ( int32_t l = 0; stock::json_item ( json, layers, l ) >= 0; l++ ) {

		machine_layer layer;

		if ( out.layers.count ( ) >= MACHINES_LAYERS_MOST ) {

			why = stock::text ( "a machine takes at most 8 layers" );

			return false;

		}

		if ( !machines_read_layer ( json, stock::json_item ( json, layers, l ), out, layer, why ) )
			return false;

		out.layers.push ( stock::move ( layer ) );

	}

	if ( !composing_read ( json, out, why ) || !gestures_read ( json, out, why ) || !machines_read_swaps ( json, out, why ) || !machines_read_events ( json, "events", "event", out.events, why ) || !machines_read_events ( json, "marks", "mark", out.marks, why ) )
		return false;

	out.own_events = out.events.count ( );
	out.own_marks = out.marks.count ( );

	return machines_check ( out, why );

}

bool animation::machines_read_swaps ( const stock::json_document& json, machine& out, stock::text& why ) {

	const char* from = stock::json_text_of ( json, stock::json_member ( json, 0, "from" ) );
	int32_t clips = stock::json_member ( json, 0, "clips" );

	out.from = stock::text ( from ? from : "" );

	for ( int32_t c = 0; stock::json_item ( json, clips, c ) >= 0; c++ ) {

		int32_t node = stock::json_item ( json, clips, c );
		const char* clip = stock::json_text_of ( json, stock::json_member ( json, node, "clip" ) );
		const char* to = stock::json_text_of ( json, stock::json_member ( json, node, "to" ) );
		machine_swap made;

		if ( !clip || !clip [ 0 ] || !to || !to [ 0 ] ) {

			why = stock::writer ( ).add ( "clip swap " ).number ( c ).add ( " needs a clip and the one it changes to" ).take ( );

			return false;

		}

		made.clip = stock::text ( clip );
		made.to = stock::text ( to );
		out.swaps.push ( stock::move ( made ) );

	}

	return true;

}

bool animation::machines_read_events ( const stock::json_document& json, const char* list, const char* kind, stock::list < machine_event >& out, stock::text& why ) {

	int32_t events = stock::json_member ( json, 0, list );

	for ( int32_t e = 0; stock::json_item ( json, events, e ) >= 0; e++ ) {

		int32_t node = stock::json_item ( json, events, e );
		const char* clip = stock::json_text_of ( json, stock::json_member ( json, node, "clip" ) );
		const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
		machine_event made;

		if ( !clip || !name || !name [ 0 ] || out.count ( ) >= MACHINES_EVENTS_MOST ) {

			stock::writer said;

			said.add ( kind ).letter ( ' ' ).number ( e );

			if ( out.count ( ) >= MACHINES_EVENTS_MOST )
				said.add ( " is past the " ).number ( MACHINES_EVENTS_MOST ).add ( " a machine takes" );
			else
				said.add ( " needs a clip and a name" );

			why = said.take ( );

			return false;

		}

		made.clip = stock::text ( clip );
		made.time = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "time" ), 0.0 ) );
		machines_event_name ( made, name );
		out.push ( stock::move ( made ) );

	}

	return true;

}

void animation::machines_event_name ( machine_event& into, const char* name ) {

	into.name = stock::text ( name );
	into.key = machines_key ( name );
	into.across = machines_key ( anatomy_across ( into.name ).get ( ) );

}

bool animation::machines_read_layer ( const stock::json_document& json, int32_t node, machine& into, machine_layer& out, stock::text& why ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	const char* weighted = stock::json_text_of ( json, stock::json_member ( json, node, "weight_parameter" ) );
	const char* start = stock::json_text_of ( json, stock::json_member ( json, node, "start" ) );
	const char* from = stock::json_text_of ( json, stock::json_member ( json, node, "from" ) );
	int32_t mask = stock::json_member ( json, node, "mask" );
	int32_t states = stock::json_member ( json, node, "states" );
	int32_t transitions = stock::json_member ( json, node, "transitions" );

	out.name = stock::text ( name ? name : "" );
	out.from = stock::text ( from ? from : "" );
	out.additive = stock::json_truth_of ( json, stock::json_member ( json, node, "additive" ), false );
	out.weight = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "weight" ), 1.0 ) );
	out.weight_parameter = weighted ? machines_parameter_find ( into, weighted ) : MACHINES_NONE;

	if ( weighted && out.weight_parameter < 0 ) {

		why = stock::text ( stock::writer ( ).add ( "layer " ).add ( out.name ).add ( " is weighted by " ).add ( weighted ).add ( ", which is not a parameter" ).get ( ) );

		return false;

	}

	for ( int32_t m = 0; stock::json_item ( json, mask, m ) >= 0; m++ ) {

		const char* joint = stock::json_text_of ( json, stock::json_item ( json, mask, m ) );

		if ( joint )
			out.mask.push ( stock::text ( joint ) );

	}

	for ( int32_t s = 0; stock::json_item ( json, states, s ) >= 0; s++ ) {

		machine_state state;

		if ( out.states.count ( ) >= MACHINES_STATES_MOST ) {

			why = stock::text ( stock::writer ( ).add ( "layer " ).add ( out.name ).add ( " has more than 64 states" ).get ( ) );

			return false;

		}

		machines_place ( state, s );

		if ( !machines_read_state ( json, stock::json_item ( json, states, s ), into, state, why ) )
			return false;

		out.states.push ( stock::move ( state ) );

	}

	out.start = start ? machines_state_find ( out, start ) : 0;

	if ( out.start < 0 ) {

		why = stock::text ( stock::writer ( ).add ( "layer " ).add ( out.name ).add ( " starts in " ).add ( start ).add ( ", which is not one of its states" ).get ( ) );

		return false;

	}

	for ( int32_t t = 0; stock::json_item ( json, transitions, t ) >= 0; t++ ) {

		machine_transition made;

		if ( out.transitions.count ( ) >= MACHINES_TRANSITIONS_MOST ) {

			why = stock::text ( stock::writer ( ).add ( "layer " ).add ( out.name ).add ( " has more than 256 transitions" ).get ( ) );

			return false;

		}

		if ( !machines_read_transition ( json, stock::json_item ( json, transitions, t ), into, out, made, why ) )
			return false;

		out.transitions.push ( stock::move ( made ) );

	}

	return true;

}

void animation::machines_place ( machine_state& state, int32_t index ) {

	state.place [ 0 ] = static_cast < float > ( index % MACHINES_ROW ) * MACHINES_ACROSS;
	state.place [ 1 ] = static_cast < float > ( index / MACHINES_ROW ) * MACHINES_DOWN;

}

bool animation::machines_read_state ( const stock::json_document& json, int32_t node, const machine& into, machine_state& out, stock::text& why ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	const char* clip = stock::json_text_of ( json, stock::json_member ( json, node, "clip" ) );
	const char* across = stock::json_text_of ( json, stock::json_member ( json, node, "x" ) );
	const char* ahead = stock::json_text_of ( json, stock::json_member ( json, node, "y" ) );
	const char* rate = stock::json_text_of ( json, stock::json_member ( json, node, "speed_parameter" ) );
	int32_t choices = stock::json_member ( json, node, "choices" );
	int32_t points = choices >= 0 ? choices : stock::json_member ( json, node, "points" );
	int32_t place = stock::json_member ( json, node, "place" );

	out.name = stock::text ( name ? name : "" );
	out.speed = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "speed" ), 1.0 ) );
	out.loop = stock::json_truth_of ( json, stock::json_member ( json, node, "loop" ), true );
	out.x = across ? machines_parameter_find ( into, across ) : MACHINES_NONE;
	out.y = ahead ? machines_parameter_find ( into, ahead ) : MACHINES_NONE;
	out.speed_parameter = rate ? machines_parameter_find ( into, rate ) : MACHINES_NONE;
	out.place [ 0 ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, place, 0 ), static_cast < double > ( out.place [ 0 ] ) ) );
	out.place [ 1 ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, place, 1 ), static_cast < double > ( out.place [ 1 ] ) ) );

	if ( out.name.empty ( ) ) {

		why = stock::text ( "a state has no name" );

		return false;

	}

	if ( ( across && out.x < 0 ) || ( ahead && out.y < 0 ) || ( rate && out.speed_parameter < 0 ) ) {

		why = stock::text ( stock::writer ( ).add ( "state " ).add ( out.name ).add ( " names a parameter the machine does not have" ).get ( ) );

		return false;

	}

	out.picks = choices >= 0;

	if ( out.picks && ( clip || across || ahead || stock::json_member ( json, node, "points" ) >= 0 ) ) {

		why = stock::writer ( ).add ( "state " ).add ( out.name ).add ( " has choices, so it takes no clip, points, x or y of its own" ).take ( );

		return false;

	}

	if ( clip ) {

		machine_point made;

		made.clip = stock::text ( clip );
		made.mirror = stock::json_truth_of ( json, stock::json_member ( json, node, "mirror" ), false );
		out.points.push ( made );

	}

	for ( int32_t p = 0; stock::json_item ( json, points, p ) >= 0; p++ ) {

		int32_t at = stock::json_item ( json, points, p );
		const char* named = stock::json_text_of ( json, stock::json_member ( json, at, "clip" ) );
		machine_point made;

		if ( !named || out.points.count ( ) >= MACHINES_POINTS_MOST ) {

			why = stock::text ( stock::writer ( ).add ( "state " ).add ( out.name ).add ( !named ? " has a point or a choice without a clip" : " has more than 16 clips" ).get ( ) );

			return false;

		}

		if ( out.picks && !machines_read_conditions ( json, stock::json_member ( json, at, "when" ), into, stock::writer ( ).add ( "state " ).add ( out.name ).take ( ), made.conditions, why ) )
			return false;

		made.clip = stock::text ( named );
		made.x = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, at, "x" ), 0.0 ) );
		made.y = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, at, "y" ), 0.0 ) );
		made.speed = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, at, "speed" ), 1.0 ) );
		made.mirror = stock::json_truth_of ( json, stock::json_member ( json, at, "mirror" ), false );
		out.points.push ( stock::move ( made ) );

	}

	bool empty = stock::json_truth_of ( json, stock::json_member ( json, node, "empty" ), false );

	if ( empty != out.points.empty ( ) || ( empty && ( out.picks || across || ahead ) ) ) {

		why = stock::writer ( ).add ( "state " ).add ( out.name ).add ( empty ? " is empty, so it takes no clip, points, choices, x or y" : " plays no clip" ).take ( );

		return false;

	}

	if ( out.y < 0 && !out.picks )
		stock::sort_stable ( out.points, [ ] ( const machine_point& a, const machine_point& b ) {

			return a.x < b.x;

		} );

	return true;

}

bool animation::machines_read_transition ( const stock::json_document& json, int32_t node, const machine& into, const machine_layer& layer, machine_transition& out, stock::text& why ) {

	const char* from = stock::json_text_of ( json, stock::json_member ( json, node, "from" ) );
	const char* to = stock::json_text_of ( json, stock::json_member ( json, node, "to" ) );

	out.from = !from || stock::text ( from ) == "any" ? MACHINES_ANY : machines_state_find ( layer, from );
	out.to = to ? machines_state_find ( layer, to ) : MACHINES_NONE;
	out.exit = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "exit" ), -1.0 ) );
	out.blend = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "blend" ), 0.2 ) );
	out.sync = stock::json_truth_of ( json, stock::json_member ( json, node, "sync" ), false );

	if ( out.from == MACHINES_NONE || out.to < 0 ) {

		why = stock::text ( stock::writer ( ).add ( "a transition in layer " ).add ( layer.name ).add ( " goes from " ).add ( from ? from : "any" ).add ( " to " ).add ( to ? to : "nothing" ).add ( ", and the layer has no such state" ).get ( ) );

		return false;

	}

	return machines_read_conditions ( json, stock::json_member ( json, node, "when" ), into, stock::writer ( ).add ( "layer " ).add ( layer.name ).take ( ), out.conditions, why );

}

bool animation::machines_read_conditions ( const stock::json_document& json, int32_t when, const machine& into, const stock::text& holder, stock::list < machine_condition >& out, stock::text& why ) {

	for ( int32_t c = 0; stock::json_item ( json, when, c ) >= 0; c++ ) {

		int32_t at = stock::json_item ( json, when, c );
		const char* parameter = stock::json_text_of ( json, stock::json_member ( json, at, "parameter" ) );
		const char* test = stock::json_text_of ( json, stock::json_member ( json, at, "test" ) );
		machine_condition made;

		made.parameter = parameter ? machines_parameter_find ( into, parameter ) : MACHINES_NONE;
		made.value = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, at, "value" ), 0.0 ) );

		if ( made.parameter < 0 || !machines_test_find ( test ? test : "set", made.test ) || out.count ( ) >= MACHINES_CONDITIONS_MOST ) {

			why = stock::text ( stock::writer ( ).add ( "a condition in " ).add ( holder ).add ( made.parameter < 0 ? " names no parameter of the machine" : out.count ( ) >= MACHINES_CONDITIONS_MOST ? " is past the 8 one place takes" : " has a test that is not above, below, at_least, at_most, equal, not_equal, set or unset" ).get ( ) );

			return false;

		}

		out.push ( made );

	}

	return true;

}

bool animation::machines_check ( const machine& made, stock::text& why ) {

	for ( int32_t p = 0; p < made.parameters.count ( ); p++ ) {

		for ( int32_t q = 0; q < p; q++ ) {

			if ( made.parameters [ p ].name == made.parameters [ q ].name ) {

				why = stock::text ( stock::writer ( ).add ( "two parameters are named " ).add ( made.parameters [ p ].name ).get ( ) );

				return false;

			}

		}

		if ( !stock::is_finite ( made.parameters [ p ].value ) ) {

			why = stock::text ( stock::writer ( ).add ( "parameter " ).add ( made.parameters [ p ].name ).add ( " starts at a value that is not a number" ).get ( ) );

			return false;

		}

	}

	if ( !machines_check_shared ( made, why ) )
		return false;

	for ( const machine_layer& layer : made.layers ) {

		if ( ( layer.states.empty ( ) && layer.from.empty ( ) ) || !stock::is_finite ( layer.weight ) ) {

			why = stock::text ( stock::writer ( ).add ( "layer " ).add ( layer.name ).add ( stock::is_finite ( layer.weight ) ? " has no states" : " has a weight that is not a number" ).get ( ) );

			return false;

		}

		for ( int32_t s = 0; s < layer.states.count ( ); s++ ) {

			const machine_state& state = layer.states [ s ];

			for ( int32_t t = 0; t < s; t++ ) {

				if ( layer.states [ t ].name == state.name ) {

					why = stock::text ( stock::writer ( ).add ( "layer " ).add ( layer.name ).add ( " has two states named " ).add ( state.name ).get ( ) );

					return false;

				}

			}

			if ( state.picks && ( state.x >= 0 || state.y >= 0 ) ) {

				why = stock::writer ( ).add ( "state " ).add ( state.name ).add ( " chooses its clip, so it cannot blend them by a parameter" ).take ( );

				return false;

			}

			if ( state.points.empty ( ) && ( state.picks || state.x >= 0 || state.y >= 0 ) ) {

				why = stock::writer ( ).add ( "state " ).add ( state.name ).add ( " is empty, so there are no clips to choose or spread" ).take ( );

				return false;

			}

			bool finite = stock::is_finite ( state.speed );

			for ( const machine_point& point : state.points ) {

				finite = finite && stock::is_finite ( point.x ) && stock::is_finite ( point.y ) && stock::is_finite ( point.speed );

				for ( const machine_condition& condition : point.conditions )
					finite = finite && stock::is_finite ( condition.value );

			}

			if ( !finite ) {

				why = stock::text ( stock::writer ( ).add ( "state " ).add ( state.name ).add ( " has a speed, a point or a condition that is not a number" ).get ( ) );

				return false;

			}

		}

		for ( const machine_transition& one : layer.transitions ) {

			bool finite = stock::is_finite ( one.exit ) && stock::is_finite ( one.blend ) && one.blend >= 0.0f;

			for ( const machine_condition& condition : one.conditions )
				finite = finite && stock::is_finite ( condition.value );

			if ( !finite ) {

				why = stock::text ( stock::writer ( ).add ( "a transition to " ).add ( layer.states [ one.to ].name ).add ( " in layer " ).add ( layer.name ).add ( " has a blend below zero or a number that is not one" ).get ( ) );

				return false;

			}

		}

	}

	return composing_check ( made, why ) && gestures_check ( made, why ) && machines_check_marks ( made, why ) && machines_check_events ( made.events, "event", why ) && machines_check_events ( made.marks, "mark", why );

}

bool animation::machines_check_shared ( const machine& made, stock::text& why ) {

	for ( int32_t s = 0; s < made.swaps.count ( ); s++ ) {

		for ( int32_t t = 0; t < s; t++ ) {

			if ( made.swaps [ s ].clip == made.swaps [ t ].clip ) {

				why = stock::writer ( ).add ( "clip " ).add ( made.swaps [ s ].clip ).add ( " is swapped twice" ).take ( );

				return false;

			}

		}

	}

	if ( made.from.empty ( ) && !made.swaps.empty ( ) ) {

		why = stock::text ( "clips are swapped only in a machine made from another; it names none" );

		return false;

	}

	if ( !made.from.empty ( ) && ( !made.parameters.empty ( ) || !made.layers.empty ( ) || !made.gestures.empty ( ) || !made.nodes.empty ( ) || !made.root.empty ( ) ) ) {

		why = stock::writer ( ).add ( "the machine takes its states from " ).add ( made.from ).add ( "; change them there, or swap its clips here with machine_clip_swap" ).take ( );

		return false;

	}

	for ( const machine_layer& layer : made.layers ) {

		if ( !layer.from.empty ( ) && !layer.states.empty ( ) ) {

			why = stock::writer ( ).add ( "layer " ).add ( layer.name ).add ( " takes its states from " ).add ( layer.from ).add ( "; change them there" ).take ( );

			return false;

		}

	}

	return true;

}

bool animation::machines_check_marks ( const machine& made, stock::text& why ) {

	for ( const machine_event& one : made.marks ) {

		int32_t beside = 0;

		for ( const machine_event& other : made.marks )
			beside += other.clip == one.clip ? 1 : 0;

		if ( beside > MACHINES_MARKS_MOST ) {

			why = stock::writer ( ).add ( "clip " ).add ( one.clip ).add ( " has more than the " ).number ( MACHINES_MARKS_MOST ).add ( " marks a clip takes" ).take ( );

			return false;

		}

	}

	return true;

}

bool animation::machines_check_events ( const stock::list < machine_event >& events, const char* kind, stock::text& why ) {

	for ( const machine_event& one : events ) {

		if ( stock::is_finite ( one.time ) && one.time >= 0.0f )
			continue;

		why = stock::writer ( ).add ( kind ).letter ( ' ' ).add ( one.name ).add ( " is at a time below zero or not a number" ).take ( );

		return false;

	}

	return true;

}

void animation::machines_write ( const machine& from, stock::text& out ) {

	stock::json_writer to;

	to.pretty = true;
	to.indent = 2;
	stock::json_begin_object ( to );

	if ( !from.from.empty ( ) ) {

		machines_write_swaps ( to, from );
		machines_write_events ( to, "events", from.events );
		machines_write_events ( to, "marks", from.marks );
		stock::json_end ( to );
		out = to.out.take ( );

		return;

	}

	if ( !from.root.empty ( ) ) {

		stock::json_key ( to, "root" );
		stock::json_write_text ( to, from.root.get ( ) );

	}

	stock::json_key ( to, "parameters" );
	stock::json_begin_list ( to );

	for ( const machine_parameter& one : from.parameters ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, one.name.get ( ) );

		if ( one.kind == machine_value::TRIGGER ) {

			stock::json_key ( to, "kind" );
			stock::json_write_text ( to, "trigger" );

		} else {

			stock::json_key ( to, "value" );
			stock::json_write_number ( to, one.value );

		}

		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_key ( to, "layers" );
	stock::json_begin_list ( to );

	for ( const machine_layer& layer : from.layers ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, layer.name.get ( ) );

		if ( !layer.mask.empty ( ) ) {

			stock::json_key ( to, "mask" );
			stock::json_begin_list ( to );

			for ( const stock::text& joint : layer.mask )
				stock::json_write_text ( to, joint.get ( ) );

			stock::json_end ( to );

		}

		if ( layer.additive ) {

			stock::json_key ( to, "additive" );
			stock::json_write_truth ( to, true );

		}

		stock::json_key ( to, "weight" );
		stock::json_write_number ( to, layer.weight );

		if ( layer.weight_parameter >= 0 ) {

			stock::json_key ( to, "weight_parameter" );
			stock::json_write_text ( to, from.parameters [ layer.weight_parameter ].name.get ( ) );

		}

		if ( !layer.from.empty ( ) ) {

			stock::json_key ( to, "from" );
			stock::json_write_text ( to, layer.from.get ( ) );
			stock::json_end ( to );

			continue;

		}

		stock::json_key ( to, "start" );
		stock::json_write_text ( to, layer.states [ layer.start ].name.get ( ) );
		stock::json_key ( to, "states" );
		stock::json_begin_list ( to );

		for ( const machine_state& state : layer.states )
			machines_write_state ( to, from, state );

		stock::json_end ( to );
		stock::json_key ( to, "transitions" );
		stock::json_begin_list ( to );

		for ( const machine_transition& one : layer.transitions )
			machines_write_transition ( to, from, layer, one );

		stock::json_end ( to );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	composing_write ( to, from );
	gestures_write ( to, from );
	machines_write_events ( to, "events", from.events );
	machines_write_events ( to, "marks", from.marks );
	stock::json_end ( to );
	out = stock::text ( to.out.get ( ), to.out.size ( ) );

}

void animation::machines_write_swaps ( stock::json_writer& to, const machine& from ) {

	stock::json_key ( to, "from" );
	stock::json_write_text ( to, from.from.get ( ) );
	stock::json_key ( to, "clips" );
	stock::json_begin_list ( to );

	for ( const machine_swap& one : from.swaps ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "clip" );
		stock::json_write_text ( to, one.clip.get ( ) );
		stock::json_key ( to, "to" );
		stock::json_write_text ( to, one.to.get ( ) );
		stock::json_end ( to );

	}

	stock::json_end ( to );

}

void animation::machines_write_events ( stock::json_writer& to, const char* list, const stock::list < machine_event >& events ) {

	if ( events.empty ( ) )
		return;

	stock::json_key ( to, list );
	stock::json_begin_list ( to );

	for ( const machine_event& one : events ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "clip" );
		stock::json_write_text ( to, one.clip.get ( ) );
		stock::json_key ( to, "time" );
		stock::json_write_number ( to, one.time );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, one.name.get ( ) );
		stock::json_end ( to );

	}

	stock::json_end ( to );

}

void animation::machines_write_state ( stock::json_writer& to, const machine& from, const machine_state& state ) {

	stock::json_begin_object ( to );
	stock::json_key ( to, "name" );
	stock::json_write_text ( to, state.name.get ( ) );

	if ( state.points.empty ( ) ) {

		stock::json_key ( to, "empty" );
		stock::json_write_truth ( to, true );

	} else if ( !state.picks && state.points.count ( ) == 1 && state.x < 0 && state.y < 0 && state.points [ 0 ].speed == 1.0f ) {

		stock::json_key ( to, "clip" );
		stock::json_write_text ( to, state.points [ 0 ].clip.get ( ) );
		machines_write_mirror ( to, state.points [ 0 ] );

	} else {

		if ( state.x >= 0 ) {

			stock::json_key ( to, "x" );
			stock::json_write_text ( to, from.parameters [ state.x ].name.get ( ) );

		}

		if ( state.y >= 0 ) {

			stock::json_key ( to, "y" );
			stock::json_write_text ( to, from.parameters [ state.y ].name.get ( ) );

		}

		stock::json_key ( to, state.picks ? "choices" : "points" );
		stock::json_begin_list ( to );

		for ( const machine_point& point : state.points ) {

			stock::json_begin_object ( to );
			stock::json_key ( to, "clip" );
			stock::json_write_text ( to, point.clip.get ( ) );

			if ( state.picks ) {

				machines_write_conditions ( to, from, point.conditions );

			} else {

				stock::json_key ( to, "x" );
				stock::json_write_number ( to, point.x );

			}

			if ( state.y >= 0 ) {

				stock::json_key ( to, "y" );
				stock::json_write_number ( to, point.y );

			}

			if ( point.speed != 1.0f ) {

				stock::json_key ( to, "speed" );
				stock::json_write_number ( to, point.speed );

			}

			machines_write_mirror ( to, point );
			stock::json_end ( to );

		}

		stock::json_end ( to );

	}

	if ( state.speed != 1.0f ) {

		stock::json_key ( to, "speed" );
		stock::json_write_number ( to, state.speed );

	}

	if ( state.speed_parameter >= 0 ) {

		stock::json_key ( to, "speed_parameter" );
		stock::json_write_text ( to, from.parameters [ state.speed_parameter ].name.get ( ) );

	}

	if ( !state.loop ) {

		stock::json_key ( to, "loop" );
		stock::json_write_truth ( to, false );

	}

	stock::json_key ( to, "place" );
	stock::json_begin_list ( to );
	stock::json_write_number ( to, state.place [ 0 ] );
	stock::json_write_number ( to, state.place [ 1 ] );
	stock::json_end ( to );
	stock::json_end ( to );

}

void animation::machines_write_mirror ( stock::json_writer& to, const machine_point& point ) {

	if ( !point.mirror )
		return;

	stock::json_key ( to, "mirror" );
	stock::json_write_truth ( to, true );

}

void animation::machines_write_conditions ( stock::json_writer& to, const machine& from, const stock::list < machine_condition >& conditions ) {

	if ( conditions.empty ( ) )
		return;

	stock::json_key ( to, "when" );
	stock::json_begin_list ( to );

	for ( const machine_condition& condition : conditions ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "parameter" );
		stock::json_write_text ( to, from.parameters [ condition.parameter ].name.get ( ) );
		stock::json_key ( to, "test" );
		stock::json_write_text ( to, machines_test_name ( condition.test ) );

		if ( condition.test != machine_test::SET && condition.test != machine_test::UNSET ) {

			stock::json_key ( to, "value" );
			stock::json_write_number ( to, condition.value );

		}

		stock::json_end ( to );

	}

	stock::json_end ( to );

}

void animation::machines_write_transition ( stock::json_writer& to, const machine& from, const machine_layer& layer, const machine_transition& one ) {

	stock::json_begin_object ( to );
	stock::json_key ( to, "from" );
	stock::json_write_text ( to, one.from == MACHINES_ANY ? "any" : layer.states [ one.from ].name.get ( ) );
	stock::json_key ( to, "to" );
	stock::json_write_text ( to, layer.states [ one.to ].name.get ( ) );
	machines_write_conditions ( to, from, one.conditions );

	if ( one.exit >= 0.0f ) {

		stock::json_key ( to, "exit" );
		stock::json_write_number ( to, one.exit );

	}

	stock::json_key ( to, "blend" );
	stock::json_write_number ( to, one.blend );

	if ( one.sync ) {

		stock::json_key ( to, "sync" );
		stock::json_write_truth ( to, true );

	}

	stock::json_end ( to );

}

int32_t animation::machines_parameter_find ( const machine& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.parameters.count ( ); i++ )
		if ( in.parameters [ i ].name == name )
			return i;

	return MACHINES_NONE;

}

int32_t animation::machines_state_find ( const machine_layer& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.states.count ( ); i++ )
		if ( in.states [ i ].name == name )
			return i;

	return MACHINES_NONE;

}

int32_t animation::machines_layer_find ( const machine& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.layers.count ( ); i++ )
		if ( in.layers [ i ].name == name )
			return i;

	return MACHINES_NONE;

}

int32_t animation::machines_point_move ( machine_state& in, int32_t index, const machine_point& to ) {

	machine_point moved = to;

	in.points.remove ( index );

	if ( in.y < 0 ) {

		index = 0;

		while ( index < in.points.count ( ) && in.points [ index ].x <= moved.x )
			index++;

	}

	in.points.insert ( index, stock::move ( moved ) );

	return index;

}

bool animation::machines_holds ( const machine_condition& condition, float value ) {

	switch ( condition.test ) {

		case machine_test::ABOVE:

			return value > condition.value;

		case machine_test::BELOW:

			return value < condition.value;

		case machine_test::AT_LEAST:

			return value >= condition.value;

		case machine_test::AT_MOST:

			return value <= condition.value;

		case machine_test::EQUAL:

			return value == condition.value;

		case machine_test::NOT_EQUAL:

			return value != condition.value;

		case machine_test::SET:

			return value != 0.0f;

		case machine_test::UNSET:

			return value == 0.0f;

	}

	return false;

}

uint64_t animation::machines_stamp ( const char* letters, int32_t size ) {

	uint64_t hash = 14695981039346656037ull;

	for ( int32_t i = 0; letters && i < size; i++ ) {

		hash ^= static_cast < uint8_t > ( letters [ i ] );
		hash *= 1099511628211ull;

	}

	return hash;

}