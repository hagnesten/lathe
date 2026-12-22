#include "workshop/choices/choices.h"
#include "workshop/rigging/rigging.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::choices_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row path = { .name = "path", .tip = "The state machine file in the game's folder, such as hero.machine", .required = true };
	const argument_row layer = { .name = "layer", .tip = "The layer, by name; the first when left out" };
	const argument_row state = { .name = "state", .tip = "The state, by name", .required = true };
	const argument_row index = { .name = "index", .kind = argument_kind::WHOLE, .tip = "Which choice, counted from 0", .required = true, .least = 0.0 };
	const action_row rows [ ] = {
		{
			.name = "machine_choice_add",
			.title = "Add clip choice",
			.description = "Gives a state another clip to choose from. On entering the state the first choice whose conditions hold plays until the state is left, and the last plays when none do. It is one step.",
			.keywords = "state machine choice clip pick condition variation table",
			.needs = editing,
			.run = choices_add,
			.arguments = {
				path,
				layer,
				state,
				{ .name = "clip", .tip = "The clip to play when it is chosen", .required = true },
				{ .name = "when", .tip = "Conditions as on a transition, such as speed above 8, armed set; always when left out" },
				{ .name = "speed", .kind = argument_kind::NUMBER, .tip = "How fast the clip plays", .fallback = "1" },
				{ .name = "mirror", .kind = argument_kind::TRUTH, .tip = "Whether it plays with left and right swapped", .fallback = "false" },
				{ .name = "place", .kind = argument_kind::WHOLE, .tip = "Where in the list it goes, counted from 0; before the first choice without conditions when left out, or last if it has none itself", .least = 0.0 }
			}
		},
		{
			.name = "machine_choice_set",
			.title = "Change clip choice",
			.description = "Changes one of the clips a state chooses from, its conditions, or its place in the list. It is one step.",
			.keywords = "state machine choice clip pick condition order move",
			.needs = editing,
			.run = choices_set,
			.arguments = {
				path,
				layer,
				state,
				index,
				{ .name = "clip", .tip = "The clip to play when it is chosen; kept when left out" },
				{ .name = "when", .tip = "Its conditions, or none for always; kept when left out" },
				{ .name = "speed", .kind = argument_kind::NUMBER, .tip = "How fast the clip plays; kept when left out" },
				{ .name = "mirror", .kind = argument_kind::TRUTH, .tip = "Whether it plays with left and right swapped; kept when left out" },
				{ .name = "place", .kind = argument_kind::WHOLE, .tip = "Where in the list it moves to, counted from 0; kept when left out", .least = 0.0 }
			}
		},
		{
			.name = "machine_choice_remove",
			.title = "Remove clip choice",
			.description = "Takes one of the clips a state chooses from away. A state left with one clip just plays it. It is one step.",
			.keywords = "state machine choice clip remove delete",
			.needs = editing,
			.run = choices_remove,
			.arguments = { path, layer, state, index }
		}
	};

	actions_rows ( registry, rows );

}

animation::machine_state* workshop::choices_open ( const action_values& given, machine_edit& edit, action_result& out ) {

	if ( !machining_open ( given, edit, out ) )
		return nullptr;

	int32_t found = machining_state ( edit, given.get ( "state" ), out );

	return found >= 0 ? &edit.made.layers [ edit.layer ].states [ found ] : nullptr;

}

int32_t workshop::choices_index ( const action_values& given, const animation::machine_state& state, action_result& out ) {

	int32_t index = static_cast < int32_t > ( rigging_number ( given, "index", -1.0 ) );

	if ( state.picks && index >= 0 && index < state.points.count ( ) )
		return index;

	out.message = stock::writer ( ).add ( state.name ).add ( state.picks ? " has no choice at that index" : " has no choices; add one with machine_choice_add" ).take ( );

	return -1;

}

bool workshop::choices_values ( const action_values& given, const machine_edit& edit, animation::machine_point& into, action_result& out ) {

	if ( machining_given ( given, "clip" ) )
		into.clip = stock::text ( given.get ( "clip" ) );

	if ( machining_given ( given, "speed" ) )
		into.speed = static_cast < float > ( rigging_number ( given, "speed", 1.0 ) );

	if ( machining_given ( given, "mirror" ) )
		into.mirror = stock::equal ( given.get ( "mirror" ), "true" );

	return !machining_given ( given, "when" ) || machining_conditions ( edit.made, given.get ( "when" ), into.conditions, out.message );

}

int32_t workshop::choices_place ( const action_values& given, const animation::machine_state& state, const animation::machine_point& one ) {

	int32_t count = state.points.count ( );

	if ( machining_given ( given, "place" ) )
		return stock::clamp ( static_cast < int32_t > ( rigging_number ( given, "place", 0.0 ) ), 0, count );

	for ( int32_t i = 0; i < count && !one.conditions.empty ( ); i++ )
		if ( state.points [ i ].conditions.empty ( ) )
			return i;

	return count;

}

bool workshop::choices_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	animation::machine_state* state = choices_open ( given, edit, out );
	animation::machine_point made;

	if ( !state || !choices_values ( given, edit, made, out ) )
		return false;

	if ( !state->picks && ( state->points.count ( ) > 1 || state->x >= 0 ) ) {

		out.message = stock::writer ( ).add ( state->name ).add ( " blends its clips; give it a single clip with machine_state_set before it can choose" ).take ( );

		return false;

	}

	if ( state->points.count ( ) >= MACHINES_POINTS_MOST ) {

		out.message = stock::writer ( ).add ( "a state takes at most " ).number ( MACHINES_POINTS_MOST ).add ( " choices" ).take ( );

		return false;

	}

	int32_t place = choices_place ( given, *state, made );

	out.value = stock::writer ( ).number ( place ).take ( );
	out.message = stock::writer ( ).add ( state->name ).add ( " can now choose " ).add ( made.clip ).take ( );
	state->picks = true;
	state->points.insert ( place, stock::move ( made ) );

	return machining_store ( at, edit, "Add clip choice", out );

}

bool workshop::choices_set ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	animation::machine_state* state = choices_open ( given, edit, out );
	int32_t index = state ? choices_index ( given, *state, out ) : -1;

	if ( index < 0 )
		return false;

	animation::machine_point one = state->points [ index ];

	if ( !choices_values ( given, edit, one, out ) )
		return false;

	state->points.remove ( index );

	int32_t place = machining_given ( given, "place" ) ? choices_place ( given, *state, one ) : index;

	out.value = stock::writer ( ).number ( place ).take ( );
	out.message = stock::writer ( ).add ( "changed choice " ).add ( one.clip ).add ( " of " ).add ( state->name ).take ( );
	state->points.insert ( place, stock::move ( one ) );

	return machining_store ( at, edit, "Change clip choice", out );

}

bool workshop::choices_remove ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	animation::machine_state* state = choices_open ( given, edit, out );
	int32_t index = state ? choices_index ( given, *state, out ) : -1;

	if ( index < 0 )
		return false;

	if ( state->points.count ( ) <= 1 ) {

		out.message = stock::text ( "a state keeps at least one clip" );

		return false;

	}

	out.message = stock::writer ( ).add ( state->name ).add ( " no longer chooses " ).add ( state->points [ index ].clip ).take ( );
	state->points.remove ( index );

	if ( state->points.count ( ) == 1 ) {

		state->picks = false;
		state->points [ 0 ].conditions.clear ( );

	}

	return machining_store ( at, edit, "Remove clip choice", out );

}