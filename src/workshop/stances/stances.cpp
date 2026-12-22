#include "workshop/stances/stances.h"
#include "workshop/figures/figures.h"
#include "workshop/journal/journal.h"
#include "workshop/machining/machining.h"
#include "workshop/resting/resting.h"
#include "workshop/rigging/rigging.h"
#include "workshop/roving/roving.h"
#include "workshop/shaping/shaping.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/sampling/sampling.h"
#include "play/characters/characters.h"
#include "play/stances/stances.h"
#include "world/cells/cells.h"
#include "os/files/files/files.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::stances_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row path = { .name = "path", .tip = "The stances file in the game's folder, such as hero.stances", .required = true };
	const argument_row stance = { .name = "stance", .tip = "The stance, by name", .required = true };
	const argument_row character = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The character it is taken from, as @id", .required = true };
	const argument_row clip = { .name = "clip", .tip = "A clip to take it from; the pose the character is shown in when left out" };
	const argument_row time = { .name = "time", .kind = argument_kind::NUMBER, .tip = "Where in the clip, in seconds", .fallback = "0" };
	const argument_row joints = { .name = "joints", .tip = "Only these joints and all below them, split by commas; every joint and morph target when left out" };
	const argument_row over = { .name = "over", .tip = "The clip an add stance is meant to go over: what differs from its first frame is kept, instead of what differs from rest" };
	const action_row rows [ ] = {
		{
			.name = "stances_create",
			.title = "Create stances",
			.description = "Writes an empty stances file and gives a character a stances_3d that uses it. Giving it to the character is one step; the file stays.",
			.menu = "Component/Stances",
			.keywords = "stance named pose face expression hand morph",
			.needs = editing,
			.run = stances_create,
			.arguments = {
				path,
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The character that uses the stances, as @id", .fallback = "none" }
			}
		},
		{
			.name = "stance_add",
			.title = "Add stance",
			.description = "Adds a named pose to a stances file, taken from a character as it is shown or from a clip, or without a character an empty one to set joint by joint. It is one step.",
			.keywords = "stance pose take capture face hand",
			.needs = editing,
			.run = stances_add,
			.arguments = {
				path,
				{ .name = "name", .tip = "The new stance's name", .required = true },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The character it is taken from, as @id; the stance starts empty when left out", .fallback = "none" },
				clip,
				time,
				over,
				joints,
				{ .name = "way", .kind = argument_kind::CHOICE, .tip = "add moves joints on from wherever they are; hold brings them to the stance", .fallback = "add", .choices = "add hold" }
			}
		},
		{
			.name = "stance_set",
			.title = "Change stance",
			.description = "Renames a stance or changes how it goes over the pose below it. It is one step.",
			.keywords = "stance rename add hold",
			.needs = editing,
			.run = stances_change,
			.arguments = {
				path,
				stance,
				{ .name = "name", .tip = "A new name; kept when left out" },
				{ .name = "way", .kind = argument_kind::CHOICE, .tip = "add moves joints on from wherever they are; hold brings them to the stance; kept when left out", .choices = "add hold" }
			}
		},
		{
			.name = "stance_take",
			.title = "Take stance again",
			.description = "Puts another pose in a stance, taken from a character as it is shown or from a clip. It is one step.",
			.keywords = "stance pose replace capture",
			.needs = editing,
			.run = stances_take,
			.arguments = { path, stance, character, clip, time, over, joints }
		},
		{
			.name = "stance_joint_set",
			.title = "Set stance joint",
			.description = "Sets how far a stance takes one joint from rest. With nothing but the joint it takes the joint out of an add stance and holds it at rest in a hold stance. It is one step.",
			.keywords = "stance joint turn move size",
			.needs = editing,
			.run = stances_joint_set,
			.arguments = {
				path,
				stance,
				{ .name = "joint", .tip = "The joint, by its name in the model", .required = true },
				{ .name = "yaw", .kind = argument_kind::NUMBER, .tip = "Degrees about the parent's up axis", .fallback = "0" },
				{ .name = "pitch", .kind = argument_kind::NUMBER, .tip = "Degrees about the parent's side axis", .fallback = "0" },
				{ .name = "roll", .kind = argument_kind::NUMBER, .tip = "Degrees about the parent's forward axis", .fallback = "0" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Meters along the parent's x axis", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Meters along the parent's y axis", .fallback = "0" },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Meters along the parent's z axis", .fallback = "0" },
				{ .name = "size", .kind = argument_kind::NUMBER, .tip = "Times its size", .fallback = "1" }
			}
		},
		{
			.name = "stance_morph_set",
			.title = "Set stance morph",
			.description = "Sets how far a stance takes one morph target from rest, or without a weight takes the target out. It is one step.",
			.keywords = "stance morph target face weight",
			.needs = editing,
			.run = stances_morph_set,
			.arguments = {
				path,
				stance,
				{ .name = "morph", .tip = "The morph target, by its name in the model", .required = true },
				{ .name = "weight", .kind = argument_kind::NUMBER, .tip = "How much is added to its weight at rest; the target is taken out when left out" }
			}
		},
		{
			.name = "stance_remove",
			.title = "Remove stance",
			.description = "Takes a stance out of a stances file. It is one step.",
			.keywords = "stance delete",
			.needs = editing,
			.run = stances_remove,
			.arguments = { path, stance }
		},
		{
			.name = "stance_weigh",
			.title = "Set stance value",
			.description = "Sets how much of a stance a character shows, from 0 to 1, or without a value none of it. It is one step.",
			.keywords = "stance value blend character face",
			.needs = editing,
			.run = stances_weigh,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The character, as @id", .required = true },
				{ .name = "name", .tip = "The stance, by name", .required = true },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "From 0 to 1; none of it when left out" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::stances_load ( const char* path, stances_edit& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	out = stances_edit ( );

	if ( !path [ 0 ] ) {

		why = stock::text ( "the stances file needs a path" );

		return false;

	}

	out.path = stock::text ( path );

	if ( os::file_load ( animation::shelf_full ( path ), bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "there is no stances file at " ).add ( path ).add ( "; stances_create makes one" ).take ( );

		return false;

	}

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return animation::stances_read ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::stances_store ( action_context& at, stances_edit& edit, const char* title, action_result& out ) {

	animation::stance_set again;
	stock::text after;

	animation::stances_write ( edit.made, after );

	if ( !animation::stances_read ( after.get ( ), after.size ( ), again, out.message ) )
		return false;

	if ( after == edit.before || journal_file ( *at.doc, edit.path.get ( ), edit.before, after, machining_write, title ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

int32_t workshop::stances_pick ( const stances_edit& edit, const char* name, action_result& out ) {

	int32_t found = animation::stances_find ( edit.made, name );

	if ( found < 0 )
		out.message = stock::writer ( ).add ( "there is no stance named " ).add ( name ).take ( );

	return found;

}

const animation::shelf_model* workshop::stances_model ( const action_context& at, const action_values& given, world::entity& one, action_result& out ) {

	one = journal_entity ( *at.doc, actions_id ( given.get ( "id" ) ) );

	if ( one.valid ( ) )
		return figures_model ( *at.doc->in, one, out );

	out.message = stock::text ( "there is no entity with that id in the document" );

	return nullptr;

}

bool workshop::stances_clip_pose ( const animation::shelf_model& model, const char* name, float time, animation::pose& out, action_result& result ) {

	int32_t clip = animation::shelf_clip_find ( model, name );

	if ( clip < 0 ) {

		result.message = stock::writer ( ).add ( "the model has no clip named " ).add ( name ).take ( );

		return false;

	}

	out = model.rest;
	animation::animators_sample ( model, clip, animation::sampling_time ( time, model.clips [ clip ].length, false ), out );

	return true;

}

bool workshop::stances_shown ( const action_context& at, const action_values& given, animation::stance& into, action_result& out ) {

	world::entity one;
	const animation::shelf_model* model = stances_model ( at, given, one, out );
	stock::list < stock::text > joints;
	animation::pose posed;
	animation::pose below;

	if ( !model )
		return false;

	if ( machining_given ( given, "joints" ) )
		roving_joints_read ( given.get ( "joints" ), joints );

	for ( const stock::text& joint : joints ) {

		if ( animation::skeletons_find ( model->bones, joint.get ( ) ) >= 0 )
			continue;

		out.message = stock::writer ( ).add ( "the model has no joint named " ).add ( joint ).take ( );

		return false;

	}

	if ( !machining_given ( given, "clip" ) )
		shaping_shown ( *at.doc->in, one, *model, at.animation ? at.animation->figure : shown_figure ( ), posed );
	else if ( !stances_clip_pose ( *model, given.get ( "clip" ), static_cast < float > ( rigging_number ( given, "time", 0.0 ) ), posed, out ) )
		return false;

	bool over = machining_given ( given, "over" );

	if ( over && into.way == animation::stance_way::HOLD ) {

		out.message = stock::text ( "a hold stance keeps its own pose, so it goes over no clip" );

		return false;

	}

	if ( !over )
		below = model->rest;
	else if ( !stances_clip_pose ( *model, given.get ( "over" ), 0.0f, below, out ) )
		return false;

	animation::stances_take ( model->bones, posed, below, joints, into );

	if ( !into.joints.empty ( ) || !into.morphs.empty ( ) )
		return true;

	out.message = stock::text ( over ? "that pose is the same as the clip it goes over, so there is nothing to add" : "that pose is the model at rest, so there is nothing to add" );

	return false;

}

bool workshop::stances_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one;
	stock::text written;

	if ( !path [ 0 ] || os::file_exists ( animation::shelf_full ( path ) ) ) {

		out.message = path [ 0 ] ? stock::writer ( ).add ( "there is already a file at " ).add ( path ).take ( ) : stock::text ( "the stances file needs a path" );

		return false;

	}

	if ( id && !stances_model ( at, given, one, out ) )
		return false;

	animation::stances_write ( animation::stance_set ( ), written );

	if ( !machining_write ( stock::text ( path ), written, out.message ) )
		return false;

	if ( id && ( ( !world::world_has ( *at.doc->in, one, at.doc->in->types.stances_3d ) && !journal_add ( *at.doc, id, "stances_3d" ) ) || !journal_set ( *at.doc, id, "stances_3d.stances", actions_quoted ( stock::text ( path ) ).get ( ) ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::text ( path );
	out.message = stock::writer ( ).add ( "wrote an empty stances file to " ).add ( path ).take ( );

	return true;

}

bool workshop::stances_add ( action_context& at, const action_values& given, action_result& out ) {

	stances_edit edit;
	animation::stance made;
	const char* name = given.get ( "name" );

	if ( !stances_load ( given.get ( "path" ), edit, out.message ) || !animation::stances_name_fine ( edit.made, name, out.message ) )
		return false;

	made.name = stock::text ( name );
	made.key = animation::machines_key ( name );
	animation::stances_way_find ( given.get ( "way" ), made.way );

	if ( actions_id ( given.get ( "id" ) ) && !stances_shown ( at, given, made, out ) )
		return false;

	out.value = made.name;
	out.message = stock::writer ( ).add ( "added " ).add ( made.name ).add ( " with " ).number ( made.joints.count ( ) ).add ( made.joints.count ( ) == 1 ? " joint and " : " joints and " ).number ( made.morphs.count ( ) ).add ( made.morphs.count ( ) == 1 ? " morph target" : " morph targets" ).take ( );
	edit.made.stances.push ( stock::move ( made ) );

	return stances_store ( at, edit, "Add stance", out );

}

bool workshop::stances_change ( action_context& at, const action_values& given, action_result& out ) {

	stances_edit edit;
	const char* name = given.get ( "name" );

	if ( !stances_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = stances_pick ( edit, given.get ( "stance" ), out );

	if ( found < 0 )
		return false;

	animation::stance& one = edit.made.stances [ found ];

	if ( machining_given ( given, "name" ) && !( one.name == name ) ) {

		if ( !animation::stances_name_fine ( edit.made, name, out.message ) )
			return false;

		one.name = stock::text ( name );
		one.key = animation::machines_key ( name );

	}

	if ( machining_given ( given, "way" ) )
		animation::stances_way_find ( given.get ( "way" ), one.way );

	out.value = one.name;
	out.message = stock::writer ( ).add ( "changed " ).add ( one.name ).take ( );

	return stances_store ( at, edit, "Change stance", out );

}

bool workshop::stances_take ( action_context& at, const action_values& given, action_result& out ) {

	stances_edit edit;

	if ( !stances_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = stances_pick ( edit, given.get ( "stance" ), out );

	if ( found < 0 || !stances_shown ( at, given, edit.made.stances [ found ], out ) )
		return false;

	out.message = stock::writer ( ).add ( "took " ).add ( edit.made.stances [ found ].name ).add ( " again" ).take ( );

	return stances_store ( at, edit, "Take stance again", out );

}

bool workshop::stances_joint_set ( action_context& at, const action_values& given, action_result& out ) {

	stances_edit edit;
	animation::stance_joint made;

	if ( !stances_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = stances_pick ( edit, given.get ( "stance" ), out );

	if ( found < 0 )
		return false;

	animation::stance& one = edit.made.stances [ found ];
	int32_t place = animation::stances_joint_find ( one, given.get ( "joint" ) );
	float size = static_cast < float > ( rigging_number ( given, "size", 1.0 ) );
	float turned [ 3 ] = { };
	const char* turns [ 3 ] = { "yaw", "pitch", "roll" };

	for ( int32_t v = 0; v < 3; v++ )
		turned [ v ] = stock::radians ( static_cast < float > ( rigging_number ( given, turns [ v ], 0.0 ) ) );

	made.joint = stock::text ( given.get ( "joint" ) );
	made.by.position = { static_cast < float > ( rigging_number ( given, "x", 0.0 ) ), static_cast < float > ( rigging_number ( given, "y", 0.0 ) ), static_cast < float > ( rigging_number ( given, "z", 0.0 ) ) };
	made.by.rotation = stock::from_euler ( turned [ 0 ], turned [ 1 ], turned [ 2 ] );
	made.by.scale = { size, size, size };

	bool gone = one.way == animation::stance_way::ADD && animation::stances_still ( made.by );

	out.message = stock::writer ( ).add ( gone ? "took " : "set " ).add ( made.joint ).add ( gone ? " out of " : " in " ).add ( one.name ).take ( );

	if ( gone && place >= 0 )
		one.joints.remove ( place );
	else if ( !gone && place >= 0 )
		one.joints [ place ] = stock::move ( made );
	else if ( !gone )
		one.joints.push ( stock::move ( made ) );

	return stances_store ( at, edit, "Set stance joint", out );

}

bool workshop::stances_morph_set ( action_context& at, const action_values& given, action_result& out ) {

	stances_edit edit;
	animation::stance_morph made;

	if ( !stances_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = stances_pick ( edit, given.get ( "stance" ), out );

	if ( found < 0 )
		return false;

	animation::stance& one = edit.made.stances [ found ];
	int32_t place = animation::stances_morph_find ( one, given.get ( "morph" ) );
	bool gone = !machining_given ( given, "weight" );

	made.morph = stock::text ( given.get ( "morph" ) );
	made.weight = static_cast < float > ( rigging_number ( given, "weight", 0.0 ) );
	out.message = stock::writer ( ).add ( gone ? "took " : "set " ).add ( made.morph ).add ( gone ? " out of " : " in " ).add ( one.name ).take ( );

	if ( gone && place >= 0 )
		one.morphs.remove ( place );
	else if ( !gone && place >= 0 )
		one.morphs [ place ] = stock::move ( made );
	else if ( !gone )
		one.morphs.push ( stock::move ( made ) );

	return stances_store ( at, edit, "Set stance morph", out );

}

bool workshop::stances_remove ( action_context& at, const action_values& given, action_result& out ) {

	stances_edit edit;

	if ( !stances_load ( given.get ( "path" ), edit, out.message ) )
		return false;

	int32_t found = stances_pick ( edit, given.get ( "stance" ), out );

	if ( found < 0 )
		return false;

	edit.made.stances.remove ( found );
	out.message = stock::writer ( ).add ( "removed " ).add ( given.get ( "stance" ) ).take ( );

	return stances_store ( at, edit, "Remove stance", out );

}

bool workshop::stances_weigh ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const animation::shelf_stances* found = one.valid ( ) ? play::stances_of ( *at.doc->in, one ) : nullptr;
	const char* name = given.get ( "name" );
	bool own = machining_given ( given, "value" );
	float value = stock::clamp ( static_cast < float > ( rigging_number ( given, "value", 0.0 ) ), 0.0f, 1.0f );
	lathe::stances_3d kept;

	if ( !found || found->failed || !world::cells_read ( *at.doc->in, one, at.doc->in->types.stances_3d, kept ) ) {

		out.message = found ? found->problem : stock::text ( "no character with stances has that id" );

		return false;

	}

	if ( animation::stances_find ( found->made, name ) < 0 ) {

		out.message = stock::writer ( ).add ( "there is no stance named " ).add ( name ).take ( );

		return false;

	}

	if ( own && resting_recording ( at, id ) ) {

		stock::list < part_value > parts;
		part_value part;

		part.field = stock::writer ( ).add ( "stances_3d." ).add ( name ).take ( );
		part.value = value;
		parts.push ( part );

		if ( !resting_key ( at, id, parts, out.message ) )
			return false;

		out.message = stock::writer ( ).add ( "keyed " ).add ( name ).take ( );

		return true;

	}

	if ( !own ) {

		kept.clear ( name );

	} else if ( !kept.set ( name, value ) ) {

		out.message = stock::text ( "the character already sets 64 stances, the most it can" );

		return false;

	}

	if ( !figures_keys_set ( *at.doc, id, "stances_3d", kept.keys, kept.values, STANCES_SET_MOST ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.message = own ? stock::writer ( ).add ( name ).add ( " is at " ).real ( value ).take ( ) : stock::writer ( ).add ( "none of " ).add ( name ).add ( " is shown" ).take ( );

	return true;

}