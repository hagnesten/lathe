#include "workshop/composing/composing.h"
#include "workshop/rigging/rigging.h"
#include "stock/strings/writer/writer.h"

void workshop::composing_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row path = { .name = "path", .tip = "The state machine file in the game's folder, such as hero.machine", .required = true };
	const argument_row pose = { .name = "pose", .tip = "The pose, by name", .required = true };
	const argument_row layer = { .name = "layer", .tip = "The layer it plays, or a clip keeps in step with; none for no layer" };
	const argument_row clip = { .name = "clip", .tip = "The clip a clip pose holds" };
	const argument_row amount = { .name = "amount", .kind = argument_kind::NUMBER, .tip = "How much of the second pose, 0 to 1; which pose of an among, counted from 0; or the seconds into a clip" };
	const argument_row parameter = { .name = "parameter", .tip = "A parameter that sets the amount, or none. A blend's or an add's amount is multiplied by it, the others' is added to it, and it goes through a clip from 0 to 1" };
	const argument_row mask = { .name = "mask", .tip = "The joints a blend or an add works on with all below them, with spaces between, or all" };
	const argument_row across = { .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across the graph its box sits" };
	const argument_row down = { .name = "y", .kind = argument_kind::NUMBER, .tip = "Where down the graph its box sits" };
	const action_row rows [ ] = {
		{
			.name = "machine_poses_start",
			.title = "Wire poses",
			.shape = gui::glyph::BRANCH,
			.description = "Gives a state machine a graph of poses that shows what its layers showed: a pose for each layer, blended or added in their order with their weights and joints. From then on the graph decides how they are put together. It is one step.",
			.keywords = "state machine poses graph wire blend layers nodes",
			.needs = editing,
			.run = composing_start,
			.arguments = { path }
		},
		{
			.name = "machine_poses_stop",
			.title = "Remove pose graph",
			.description = "Drops a state machine's graph of poses, so its layers are put together in their order again. It is one step.",
			.keywords = "state machine poses graph remove layers",
			.needs = editing,
			.run = composing_stop,
			.arguments = { path }
		},
		{
			.name = "machine_pose_add",
			.title = "Add pose",
			.description = "Adds a pose to a state machine's graph: what a layer plays, a clip at a time, the rest pose, or one made from others by blending, adding, taking the difference, picking among several or mirroring. The first one is shown. It is one step.",
			.keywords = "state machine pose node add blend add difference among mirror layer clip",
			.needs = editing,
			.run = composing_add,
			.arguments = {
				path,
				{ .name = "name", .tip = "The new pose's name", .required = true },
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What it does", .required = true, .choices = "layer clip rest blend add difference among mirror" },
				layer,
				clip,
				amount,
				parameter,
				mask,
				across,
				down
			}
		},
		{
			.name = "machine_pose_set",
			.title = "Change pose",
			.description = "Changes a pose of a state machine's graph, connects another to one of its inputs, or makes it the one the character shows; what is left out stays. Poses cannot go around in a circle. It is one step.",
			.keywords = "state machine pose node connect wire amount parameter joints result",
			.needs = editing,
			.run = composing_set,
			.arguments = {
				path,
				pose,
				{ .name = "name", .tip = "A new name" },
				{ .name = "input", .tip = "One of its inputs: from and to of a blend, pose and added of an add, pose and without of a difference, first to fourth of an among, pose of a mirror" },
				{ .name = "value", .tip = "The pose to connect to that input, or none" },
				{ .name = "shown", .kind = argument_kind::TRUTH, .tip = "true makes it the pose the character shows" },
				layer,
				clip,
				amount,
				parameter,
				mask,
				across,
				down
			}
		},
		{
			.name = "machine_pose_remove",
			.title = "Remove pose",
			.description = "Removes a pose from a state machine's graph; what it was connected to is left open. The one the character shows is removed only when it is the last. It is one step.",
			.keywords = "state machine pose node remove delete",
			.needs = editing,
			.run = composing_remove,
			.arguments = { path, pose }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::composing_open ( const action_values& given, machine_edit& out, action_result& result ) {

	if ( !machining_load ( given.get ( "path" ), out, result.message ) )
		return false;

	if ( out.made.from.empty ( ) )
		return true;

	result.message = stock::writer ( ).add ( out.path ).add ( " takes its poses from " ).add ( out.made.from ).add ( "; change them there" ).take ( );

	return false;

}

int32_t workshop::composing_pick ( const machine_edit& edit, const char* name, action_result& out ) {

	int32_t found = animation::composing_find ( edit.made, name );

	if ( found < 0 )
		out.message = stock::writer ( ).add ( edit.path ).add ( " has no pose named " ).add ( name ).take ( );

	return found;

}

void workshop::composing_from_layers ( animation::machine& made ) {

	int32_t last = MACHINES_NONE;

	made.nodes.clear ( );

	for ( int32_t l = 0; l < made.layers.count ( ); l++ ) {

		const animation::machine_layer& layer = made.layers [ l ];
		animation::pose_node plays;
		int32_t at = made.nodes.count ( );

		plays.name = layer.name;
		plays.kind = animation::pose_kind::LAYER;
		plays.layer = l;
		plays.place [ 1 ] = static_cast < float > ( l ) * COMPOSING_DOWN;
		made.nodes.push ( stock::move ( plays ) );

		if ( l == 0 ) {

			last = at;

			continue;

		}

		animation::pose_node joined;

		joined.name = stock::writer ( ).add ( "With " ).add ( layer.name ).take ( );

		for ( int32_t tried = 2; animation::machines_layer_find ( made, joined.name.get ( ) ) >= 0 || animation::composing_find ( made, joined.name.get ( ) ) >= 0; tried++ )
			joined.name = stock::writer ( ).add ( "With " ).add ( layer.name ).letter ( ' ' ).number ( tried ).take ( );

		joined.kind = layer.additive ? animation::pose_kind::ADD : animation::pose_kind::BLEND;
		joined.inputs [ 0 ] = last;
		joined.inputs [ 1 ] = at;
		joined.amount = layer.weight;
		joined.parameter = layer.weight_parameter;
		joined.mask = layer.mask;
		joined.place [ 0 ] = static_cast < float > ( l ) * COMPOSING_ACROSS;
		joined.place [ 1 ] = static_cast < float > ( l - 1 ) * COMPOSING_DOWN;
		last = made.nodes.count ( );
		made.nodes.push ( stock::move ( joined ) );

	}

	made.result = last;

}

bool workshop::composing_values ( machine_edit& edit, const action_values& given, animation::pose_node& into, action_result& out ) {

	const char* layer = given.get ( "layer" );

	if ( machining_given ( given, "layer" ) ) {

		into.layer = stock::equal ( layer, "none" ) ? MACHINES_NONE : animation::machines_layer_find ( edit.made, layer );

		if ( into.layer < 0 && !stock::equal ( layer, "none" ) ) {

			out.message = stock::writer ( ).add ( "the machine has no layer named " ).add ( layer ).take ( );

			return false;

		}

	}

	if ( machining_given ( given, "clip" ) )
		into.clip = stock::text ( given.get ( "clip" ) );

	into.amount = static_cast < float > ( rigging_number ( given, "amount", static_cast < double > ( into.amount ) ) );
	into.place [ 0 ] = static_cast < float > ( rigging_number ( given, "x", static_cast < double > ( into.place [ 0 ] ) ) );
	into.place [ 1 ] = static_cast < float > ( rigging_number ( given, "y", static_cast < double > ( into.place [ 1 ] ) ) );
	machining_mask ( given, into.mask );

	return !machining_given ( given, "parameter" ) || machining_parameter ( edit.made, given.get ( "parameter" ), into.parameter, out );

}

bool workshop::composing_input ( machine_edit& edit, const action_values& given, int32_t node, action_result& out ) {

	animation::pose_node& into = edit.made.nodes [ node ];
	int32_t slot = animation::composing_slot_find ( into.kind, given.get ( "input" ) );
	bool open = !machining_given ( given, "value" ) || stock::equal ( given.get ( "value" ), "none" );

	if ( slot < 0 ) {

		out.message = stock::writer ( ).add ( "pose " ).add ( into.name ).add ( " has no input named " ).add ( given.get ( "input" ) ).take ( );

		return false;

	}

	int32_t from = open ? MACHINES_NONE : composing_pick ( edit, given.get ( "value" ), out );

	if ( from < 0 && !open )
		return false;

	into.inputs [ slot ] = from;

	return animation::composing_sort ( edit.made, out.message );

}

bool workshop::composing_start ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !composing_open ( given, edit, out ) )
		return false;

	if ( !edit.made.nodes.empty ( ) ) {

		out.message = stock::writer ( ).add ( edit.path ).add ( " already has a graph of poses" ).take ( );

		return false;

	}

	composing_from_layers ( edit.made );
	out.message = stock::text ( "the poses are wired as the layers were" );

	return machining_store ( at, edit, "Wire poses", out );

}

bool workshop::composing_stop ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !composing_open ( given, edit, out ) )
		return false;

	edit.made.nodes.clear ( );
	edit.made.result = MACHINES_NONE;
	out.message = stock::text ( "the layers are put together in their order again" );

	return machining_store ( at, edit, "Remove pose graph", out );

}

bool workshop::composing_add ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	animation::pose_node made;
	const char* name = given.get ( "name" );

	if ( !composing_open ( given, edit, out ) )
		return false;

	if ( edit.made.nodes.count ( ) >= MACHINES_POSES_MOST ) {

		out.message = stock::writer ( ).add ( "a machine takes at most " ).number ( MACHINES_POSES_MOST ).add ( " poses" ).take ( );

		return false;

	}

	if ( !machining_name_free ( edit.path, "pose", name, animation::composing_find ( edit.made, name ) >= 0, out ) )
		return false;

	if ( !animation::composing_kind_find ( given.get ( "kind" ), made.kind ) ) {

		out.message = stock::writer ( ).add ( given.get ( "kind" ) ).add ( " is not a kind of pose" ).take ( );

		return false;

	}

	made.name = stock::text ( name );
	made.amount = animation::composing_amount ( made.kind );
	animation::composing_place ( made, edit.made.nodes.count ( ) );

	if ( !composing_values ( edit, given, made, out ) )
		return false;

	if ( edit.made.nodes.empty ( ) )
		edit.made.result = 0;

	edit.made.nodes.push ( stock::move ( made ) );
	out.message = stock::writer ( ).add ( "added pose " ).add ( name ).take ( );

	return machining_store ( at, edit, "Add pose", out );

}

bool workshop::composing_set ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;
	const char* name = given.get ( "name" );

	if ( !composing_open ( given, edit, out ) )
		return false;

	int32_t node = composing_pick ( edit, given.get ( "pose" ), out );

	if ( node < 0 || !composing_values ( edit, given, edit.made.nodes [ node ], out ) )
		return false;

	if ( machining_given ( given, "name" ) && !( edit.made.nodes [ node ].name == name ) ) {

		if ( !machining_name_free ( edit.path, "pose", name, animation::composing_find ( edit.made, name ) >= 0, out ) )
			return false;

		edit.made.nodes [ node ].name = stock::text ( name );

	}

	if ( stock::equal ( given.get ( "shown" ), "true" ) )
		edit.made.result = node;

	out.message = stock::writer ( ).add ( "changed pose " ).add ( edit.made.nodes [ node ].name ).take ( );

	if ( machining_given ( given, "input" ) && !composing_input ( edit, given, node, out ) )
		return false;

	return machining_store ( at, edit, "Change pose", out );

}

bool workshop::composing_remove ( action_context& at, const action_values& given, action_result& out ) {

	machine_edit edit;

	if ( !composing_open ( given, edit, out ) )
		return false;

	int32_t node = composing_pick ( edit, given.get ( "pose" ), out );

	if ( node < 0 )
		return false;

	if ( node == edit.made.result && edit.made.nodes.count ( ) > 1 ) {

		out.message = stock::writer ( ).add ( "the character shows " ).add ( edit.made.nodes [ node ].name ).add ( "; show another pose first" ).take ( );

		return false;

	}

	out.message = stock::writer ( ).add ( "removed pose " ).add ( edit.made.nodes [ node ].name ).take ( );
	animation::composing_drop ( edit.made, node );

	return machining_store ( at, edit, "Remove pose", out );

}