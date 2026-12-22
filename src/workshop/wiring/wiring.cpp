#include "workshop/wiring/wiring.h"
#include "workshop/figures/figures.h"
#include "workshop/grips/grips.h"
#include "workshop/journal/journal.h"
#include "workshop/machining/machining.h"
#include "workshop/resting/resting.h"
#include "workshop/rigging/rigging.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/shelf/shelf.h"
#include "play/characters/characters.h"
#include "play/wiring/wiring.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "os/files/files/files.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::wiring_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row path = { .name = "path", .tip = "The rig file in the game's folder, such as hero.rig", .required = true };
	const argument_row control = { .name = "control", .tip = "The control, by name", .required = true };
	const argument_row node = { .name = "node", .tip = "The node, by name", .required = true };
	const action_row rows [ ] = {
		{
			.name = "rig_create_3d",
			.title = "Create 3D rig",
			.description = "Writes an empty rig file and gives a character a rig_3d that uses it. Giving it to the character is one step; the file stays.",
			.menu = "Component/3D rig",
			.keywords = "rig graph controls nodes joints procedural",
			.needs = editing,
			.run = wiring_create,
			.arguments = {
				path,
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The character that uses the rig, as @id", .fallback = "none" }
			}
		},
		{
			.name = "rig_control_add",
			.title = "Add rig control",
			.description = "Adds a named number to a rig that its nodes can read and that characters, clips and game code set. It is one step.",
			.keywords = "rig control slider value",
			.needs = editing,
			.run = wiring_control_add,
			.arguments = {
				path,
				{ .name = "name", .tip = "The new control's name", .required = true },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "What it is until something sets it", .fallback = "0" },
				{ .name = "least", .kind = argument_kind::NUMBER, .tip = "The lowest it goes", .fallback = "0" },
				{ .name = "most", .kind = argument_kind::NUMBER, .tip = "The highest it goes", .fallback = "1" }
			}
		},
		{
			.name = "rig_control_set",
			.title = "Change rig control",
			.description = "Renames a control of a rig or changes its starting value and range. It is one step.",
			.keywords = "rig control rename range value",
			.needs = editing,
			.run = wiring_control_set,
			.arguments = {
				path,
				control,
				{ .name = "name", .tip = "A new name; kept when left out" },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "What it is until something sets it; kept when left out" },
				{ .name = "least", .kind = argument_kind::NUMBER, .tip = "The lowest it goes; kept when left out" },
				{ .name = "most", .kind = argument_kind::NUMBER, .tip = "The highest it goes; kept when left out" }
			}
		},
		{
			.name = "rig_control_remove",
			.title = "Remove rig control",
			.description = "Removes a control from a rig. Inputs that read it go back to the value they start with. It is one step.",
			.keywords = "rig control delete",
			.needs = editing,
			.run = wiring_control_remove,
			.arguments = { path, control }
		},
		{
			.name = "rig_node_add",
			.title = "Add rig node",
			.description = "Adds a node to the end of a rig: one that reads a joint or the time, works out a value, or poses a joint. It is one step.",
			.keywords = "rig node joint math reach point turn move",
			.needs = editing,
			.run = wiring_node_add,
			.arguments = {
				path,
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What it does", .required = true, .choices = "joint time add subtract multiply mix limit remap sine length combine angle turn_by turned move turn place face reach point follow" },
				{ .name = "name", .tip = "Its name; the kind and a number when left out" },
				{ .name = "joint", .tip = "The joint it reads or poses, by its name in the model" },
				{ .name = "source", .tip = "The joint a follow node is taken along by" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across the graph its box sits; the next free spot when left out" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where down the graph its box sits; the next free spot when left out" }
			}
		},
		{
			.name = "rig_node_set",
			.title = "Change rig node",
			.description = "Renames or moves a node of a rig, gives it another joint, or sets one of its inputs. A node an input reads is moved ahead of the one that reads it, with all it needs itself. It is one step.",
			.keywords = "rig node wire connect input rename joint",
			.needs = editing,
			.run = wiring_node_set,
			.arguments = {
				path,
				node,
				{ .name = "name", .tip = "A new name; kept when left out" },
				{ .name = "joint", .tip = "The joint it reads or poses; kept when left out" },
				{ .name = "source", .tip = "The joint a follow node is taken along by; kept when left out" },
				{ .name = "input", .tip = "The input to set, by name" },
				{ .name = "value", .tip = "What the input takes: a number, three or four numbers, a control or another node by name, or a part of one such as foot.y or foot.turn; none goes back to what it starts with" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across the graph its box sits; kept when left out" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where down the graph its box sits; kept when left out" }
			}
		},
		{
			.name = "rig_node_remove",
			.title = "Remove rig node",
			.description = "Removes a node from a rig. Inputs that read it go back to the value they start with. It is one step.",
			.keywords = "rig node delete",
			.needs = editing,
			.run = wiring_node_remove,
			.arguments = { path, node }
		},
		{
			.name = "rig_edit",
			.title = "Edit rig",
			.description = "Shows a rig in the Rig view, with one of its nodes, controls or grips selected.",
			.keywords = "rig edit open graph view",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = wiring_show,
			.arguments = {
				path,
				{ .name = "node", .tip = "A node to select" },
				{ .name = "control", .tip = "A control to select" },
				{ .name = "grip", .tip = "A grip to select" }
			}
		},
		{
			.name = "rig_set",
			.title = "Set rig control",
			.description = "Sets a control of a character's rig, or without a value leaves it at what the rig starts it with. It is one step.",
			.keywords = "rig control pose value character",
			.needs = editing,
			.run = wiring_pose_set,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The character, as @id", .required = true },
				{ .name = "name", .tip = "The control, by name", .required = true },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "Its new value; what the rig starts it with when left out" }
			}
		}
	};

	actions_rows ( registry, rows );

}

void workshop::wiring_still ( world::world& in, const shown_figure& shown, stock::list < uint64_t >& posed ) {

	stock::list < world::entity > rigged;
	stock::list < uint64_t > ids;

	if ( in.types.rig_3d < 0 || in.types.skeleton_3d < 0 )
		return;

	play::characters_gather ( in, in.types.rig_3d, rigged );

	for ( world::entity one : rigged )
		ids.push ( world::scene_key ( in, one ) );

	for ( uint64_t id : posed ) {

		world::entity one = world::scenes_find ( in, id );

		if ( !ids.has ( id ) && one.valid ( ) && world::world_has ( in, one, in.types.skeleton_3d ) )
			rigged.push ( one );

	}

	for ( world::entity one : rigged ) {

		const animation::shelf_model* model = play::characters_model ( in, one );
		animation::pose now;
		animation::pose wanted;
		stock::text why;

		if ( !model || model->failed || !world::world_has ( in, one, in.types.skeleton_3d ) )
			continue;

		if ( !shown.id || world::scenes_find ( in, shown.id ) != one || !figures_preview_pose ( *model, figures_machine ( in, one ), shown, wanted, why ) )
			wanted = model->rest;

		play::wiring_pose ( in, one, 0.0f, wanted );

		if ( !play::characters_pose_read ( in, one, model->bones, now ) || animation::skeletons_pose_hash ( now ) != animation::skeletons_pose_hash ( wanted ) )
			play::characters_pose_write ( in, one, wanted );

	}

	posed = stock::move ( ids );

}

bool workshop::wiring_load ( const char* path, wiring_edit& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	out = wiring_edit ( );

	if ( !path [ 0 ] ) {

		why = stock::text ( "the rig needs a path" );

		return false;

	}

	out.path = stock::text ( path );

	if ( os::file_load ( animation::shelf_full ( path ), bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "there is no rig at " ).add ( path ).add ( "; rig_create_3d makes one" ).take ( );

		return false;

	}

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return animation::wiring_read ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::wiring_store ( action_context& at, wiring_edit& edit, const char* title, action_result& out ) {

	animation::wiring again;
	stock::text after;

	animation::wiring_write ( edit.made, after );

	if ( !animation::wiring_read ( after.get ( ), after.size ( ), again, out.message ) )
		return false;

	if ( after == edit.before || journal_file ( *at.doc, edit.path.get ( ), edit.before, after, machining_write, title ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

int32_t workshop::wiring_node_pick ( const wiring_edit& edit, const char* name, action_result& out ) {

	int32_t found = animation::wiring_node_find ( edit.made, name );

	if ( found < 0 )
		out.message = stock::writer ( ).add ( "the rig has no node named " ).add ( name ).take ( );

	return found;

}

int32_t workshop::wiring_control_pick ( const wiring_edit& edit, const char* name, action_result& out ) {

	int32_t found = animation::wiring_control_find ( edit.made, name );

	if ( found < 0 )
		out.message = stock::writer ( ).add ( "the rig has no control named " ).add ( name ).take ( );

	return found;

}

bool workshop::wiring_rename ( const wiring_edit& edit, const action_values& given, stock::text& name, action_result& out ) {

	const char* wanted = given.get ( "name" );

	if ( !machining_given ( given, "name" ) || name == wanted )
		return true;

	if ( !animation::wiring_name_fine ( edit.made, wanted, out.message ) )
		return false;

	name = stock::text ( wanted );

	return true;

}

bool workshop::wiring_control_values ( const action_values& given, animation::wiring_control& into, action_result& out ) {

	into.least = static_cast < float > ( rigging_number ( given, "least", static_cast < double > ( into.least ) ) );
	into.most = static_cast < float > ( rigging_number ( given, "most", static_cast < double > ( into.most ) ) );
	into.value = static_cast < float > ( rigging_number ( given, "value", static_cast < double > ( into.value ) ) );

	if ( !( into.least < into.most ) ) {

		out.message = stock::text ( "a control's least has to be below its most" );

		return false;

	}

	into.value = stock::clamp ( into.value, into.least, into.most );

	return true;

}

void workshop::wiring_node_values ( const action_values& given, animation::wiring_node& into ) {

	if ( machining_given ( given, "joint" ) )
		into.joint = stock::text ( given.get ( "joint" ) );

	if ( machining_given ( given, "source" ) )
		into.source = stock::text ( given.get ( "source" ) );

	into.place [ 0 ] = static_cast < float > ( rigging_number ( given, "x", static_cast < double > ( into.place [ 0 ] ) ) );
	into.place [ 1 ] = static_cast < float > ( rigging_number ( given, "y", static_cast < double > ( into.place [ 1 ] ) ) );

}

bool workshop::wiring_numbers ( const char* typed, animation::wiring_input& out ) {

	int32_t size = stock::length ( typed );
	int32_t count = 0;
	int32_t at = 0;
	float read [ 4 ] = { };

	while ( at < size ) {

		if ( typed [ at ] == ' ' ) {

			at++;

			continue;

		}

		double value = 0.0;
		stock::scanned one = stock::scan_real ( typed + at, size - at, value );

		if ( !one.fine || count == 4 || ( at + one.used < size && typed [ at + one.used ] != ' ' ) || !stock::is_finite ( static_cast < float > ( value ) ) )
			return false;

		read [ count++ ] = static_cast < float > ( value );
		at += one.used;

	}

	if ( count != 1 && count < 3 )
		return false;

	out = animation::wiring_input ( );
	out.spread = count == 1;

	for ( int32_t v = 0; v < 4; v++ )
		out.value [ v ] = read [ out.spread ? 0 : v ];

	return true;

}

bool workshop::wiring_input_values ( wiring_edit& edit, const action_values& given, int32_t& node, action_result& out ) {

	const char* name = given.get ( "input" );
	const char* typed = given.get ( "value" );
	animation::wiring_node& one = edit.made.nodes [ node ];
	int32_t slot = animation::wiring_slot_find ( one.kind, name );

	if ( slot < 0 ) {

		out.message = stock::writer ( ).add ( "a " ).add ( animation::wiring_shape_of ( one.kind ).name ).add ( " node has no input named " ).add ( name ).take ( );

		return false;

	}

	if ( !typed [ 0 ] || stock::equal ( typed, "none" ) ) {

		one.inputs [ slot ] = animation::wiring_input_start ( one.kind, slot );

		return true;

	}

	if ( wiring_numbers ( typed, one.inputs [ slot ] ) )
		return true;

	animation::wiring_input wanted;

	if ( !animation::wiring_refer ( edit.made, typed, wanted ) ) {

		out.message = stock::writer ( ).add ( typed ).add ( " is not a number, three or four numbers, a control or a node of the rig" ).take ( );

		return false;

	}

	if ( wanted.from == animation::wiring_from::NODE && !animation::wiring_put_ahead ( edit.made, wanted.index, node ) ) {

		out.message = stock::writer ( ).add ( one.name ).add ( " cannot read " ).add ( typed ).add ( ", which needs " ).add ( one.name ).add ( " itself" ).take ( );

		return false;

	}

	edit.made.nodes [ node ].inputs [ slot ] = wanted;

	return true;

}

bool workshop::wiring_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );
	stock::text written;

	if ( !path [ 0 ] || os::file_exists ( animation::shelf_full ( path ) ) ) {

		out.message = path [ 0 ] ? stock::writer ( ).add ( "there is already a file at " ).add ( path ).take ( ) : stock::text ( "the rig needs a path" );

		return false;

	}

	if ( id && ( !one.valid ( ) || !figures_model ( *at.doc->in, one, out ) ) ) {

		if ( !one.valid ( ) )
			out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	animation::wiring_write ( animation::wiring ( ), written );

	if ( !machining_write ( stock::text ( path ), written, out.message ) )
		return false;

	if ( one.valid ( ) && ( ( !world::world_has ( *at.doc->in, one, at.doc->in->types.rig_3d ) && !journal_add ( *at.doc, id, "rig_3d" ) ) || !journal_set ( *at.doc, id, "rig_3d.rig", actions_quoted ( stock::text ( path ) ).get ( ) ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::text ( path );
	out.message = stock::writer ( ).add ( "wrote an empty rig to " ).add ( path ).take ( );

	return true;

}

bool workshop::wiring_control_add ( action_context& at, const action_values& given, action_result& out ) {

	wiring_edit edit;
	animation::wiring_control made;
	const char* name = given.get ( "name" );

	if ( !wiring_load ( given.get ( "path" ), edit, out.message ) || !animation::wiring_name_fine ( edit.made, name, out.message ) || !wiring_control_values ( given, made, out ) )
		return false;

	made.name = stock::text ( name );
	made.key = animation::machines_key ( name );
	edit.made.controls.push ( made );
	out.value = made.name;
	out.message = stock::writer ( ).add ( "added control " ).add ( name ).take ( );

	return wiring_store ( at, edit, "Add rig control", out );

}

bool workshop::wiring_control_set ( action_context& at, const action_values& given, action_result& out ) {

	wiring_edit edit;

	if ( !wiring_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = wiring_control_pick ( edit, given.get ( "control" ), out );

	if ( found < 0 )
		return false;

	animation::wiring_control& one = edit.made.controls [ found ];

	if ( !wiring_rename ( edit, given, one.name, out ) || !wiring_control_values ( given, one, out ) )
		return false;

	one.key = animation::machines_key ( one.name.get ( ) );
	out.value = one.name;
	out.message = stock::writer ( ).add ( "changed control " ).add ( one.name ).take ( );

	return wiring_store ( at, edit, "Change rig control", out );

}

bool workshop::wiring_control_remove ( action_context& at, const action_values& given, action_result& out ) {

	wiring_edit edit;

	if ( !wiring_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = wiring_control_pick ( edit, given.get ( "control" ), out );

	if ( found < 0 )
		return false;

	animation::wiring_drop ( edit.made, animation::wiring_from::CONTROL, found );
	out.message = stock::writer ( ).add ( "removed control " ).add ( given.get ( "control" ) ).take ( );

	return wiring_store ( at, edit, "Remove rig control", out );

}

bool workshop::wiring_node_add ( action_context& at, const action_values& given, action_result& out ) {

	wiring_edit edit;
	animation::wiring_node made;
	animation::wiring_kind kind = animation::wiring_kind::ADD;
	stock::text name = stock::text ( given.get ( "name" ) );

	if ( !wiring_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	if ( !animation::wiring_kind_find ( given.get ( "kind" ), kind ) ) {

		out.message = stock::writer ( ).add ( "there is no kind of node named " ).add ( given.get ( "kind" ) ).take ( );

		return false;

	}

	for ( int32_t number = 1; name.empty ( ); number++ ) {

		stock::text tried = stock::writer ( ).add ( animation::wiring_shape_of ( kind ).name ).add ( " " ).number ( number ).take ( );

		if ( animation::wiring_node_find ( edit.made, tried.get ( ) ) < 0 && animation::wiring_control_find ( edit.made, tried.get ( ) ) < 0 )
			name = tried;

	}

	if ( !animation::wiring_name_fine ( edit.made, name.get ( ), out.message ) )
		return false;

	animation::wiring_node_start ( made, kind, edit.made.nodes.count ( ) );
	made.name = name;
	wiring_node_values ( given, made );
	edit.made.nodes.push ( stock::move ( made ) );
	out.value = name;
	out.message = stock::writer ( ).add ( "added node " ).add ( name ).take ( );

	return wiring_store ( at, edit, "Add rig node", out );

}

bool workshop::wiring_node_set ( action_context& at, const action_values& given, action_result& out ) {

	wiring_edit edit;

	if ( !wiring_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = wiring_node_pick ( edit, given.get ( "node" ), out );

	if ( found < 0 || !wiring_rename ( edit, given, edit.made.nodes [ found ].name, out ) )
		return false;

	wiring_node_values ( given, edit.made.nodes [ found ] );

	if ( machining_given ( given, "input" ) && !wiring_input_values ( edit, given, found, out ) )
		return false;

	out.value = edit.made.nodes [ found ].name;
	out.message = stock::writer ( ).add ( "changed node " ).add ( out.value ).take ( );

	return wiring_store ( at, edit, "Change rig node", out );

}

bool workshop::wiring_node_remove ( action_context& at, const action_values& given, action_result& out ) {

	wiring_edit edit;

	if ( !wiring_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = wiring_node_pick ( edit, given.get ( "node" ), out );

	if ( found < 0 )
		return false;

	animation::wiring_drop ( edit.made, animation::wiring_from::NODE, found );
	out.message = stock::writer ( ).add ( "removed node " ).add ( given.get ( "node" ) ).take ( );

	return wiring_store ( at, edit, "Remove rig node", out );

}

bool workshop::wiring_show ( action_context& at, const action_values& given, action_result& out ) {

	wiring_edit edit;
	int32_t node = -1;
	int32_t control = -1;
	int32_t grip = -1;

	if ( !at.wiring ) {

		out.message = stock::text ( "there is no Rig view here" );

		return false;

	}

	if ( !wiring_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	if ( machining_given ( given, "node" ) && ( node = wiring_node_pick ( edit, given.get ( "node" ), out ) ) < 0 )
		return false;

	if ( machining_given ( given, "control" ) && ( control = wiring_control_pick ( edit, given.get ( "control" ), out ) ) < 0 )
		return false;

	if ( machining_given ( given, "grip" ) && ( grip = grips_pick ( edit, given.get ( "grip" ), out ) ) < 0 )
		return false;

	uint64_t followed = at.wiring->followed;

	if ( !( at.wiring->path == edit.path ) )
		*at.wiring = wiring_sheet ( );

	at.wiring->path = edit.path;
	at.wiring->followed = followed;
	at.wiring->node = node;
	at.wiring->control = control;
	at.wiring->grip = grip;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::RIG ) );

	out.message = stock::writer ( ).add ( "editing " ).add ( edit.path ).take ( );

	return true;

}

bool workshop::wiring_pose_set ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const animation::shelf_wiring* kept = one.valid ( ) ? play::wiring_of ( *at.doc->in, one ) : nullptr;
	const char* name = given.get ( "name" );
	lathe::rig_3d rig;

	if ( !kept || kept->failed || !world::cells_read ( *at.doc->in, one, at.doc->in->types.rig_3d, rig ) ) {

		out.message = kept ? kept->problem : stock::text ( "no character with a rig has that id" );

		return false;

	}

	int32_t control = animation::wiring_control_find ( kept->made, name );

	if ( control < 0 ) {

		out.message = stock::writer ( ).add ( "the rig has no control named " ).add ( name ).take ( );

		return false;

	}

	const animation::wiring_control& found = kept->made.controls [ control ];

	if ( !machining_given ( given, "value" ) ) {

		rig.clear ( name );
		out.message = stock::writer ( ).add ( name ).add ( " is left at " ).real ( found.value ).take ( );

		if ( figures_keys_set ( *at.doc, id, "rig_3d", rig.keys, rig.values, WIRING_CONTROLS_MOST ) )
			return true;

		out.message = at.doc->problem;

		return false;

	}

	float value = stock::clamp ( static_cast < float > ( rigging_number ( given, "value", 0.0 ) ), found.least, found.most );

	if ( resting_recording ( at, id ) ) {

		stock::list < part_value > parts;
		part_value part;

		part.field = stock::writer ( ).add ( "rig_3d." ).add ( name ).take ( );
		part.value = value;
		parts.push ( part );

		if ( !resting_key ( at, id, parts, out.message ) )
			return false;

		out.message = stock::writer ( ).add ( "keyed " ).add ( name ).take ( );

		return true;

	}

	if ( !rig.set ( name, value ) ) {

		out.message = stock::text ( "the character already sets 64 rig controls, the most it can" );

		return false;

	}

	if ( !figures_keys_set ( *at.doc, id, "rig_3d", rig.keys, rig.values, WIRING_CONTROLS_MOST ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.message = stock::writer ( ).add ( name ).add ( " is at " ).real ( value ).take ( );

	return true;

}