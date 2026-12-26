#include "workshop/figures/figures.h"
#include "workshop/journal/journal.h"
#include "workshop/molding/molding.h"
#include "workshop/rigging/rigging.h"
#include "workshop/filling/filling.h"
#include "workshop/resting/resting.h"
#include "play/characters/characters.h"
#include "play/striding/striding.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/spaces/spaces.h"
#include "animation/skeletal/poses/poses.h"
#include "animation/skeletal/sampling/sampling.h"
#include "animation/skeletal/ragdolls/ragdolls.h"
#include "animation/skeletal/ties/ties.h"
#include "animation/skeletal/machines/machines.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "world/links/transforms/transforms.h"
#include "os/files/files/files.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::figures_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row character = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The character, as @id", .required = true };
	const action_row rows [ ] = {
		{
			.name = "character_create",
			.title = "Animated character",
			.description = "Gives an entity with a skinned 3D model a skeleton_3d and an animator_3d, so its clips or a state machine pose it on every tick. It is one step.",
			.menu = "Component/Character/Animated character",
			.keywords = "character skeleton animator 3d clips machine pose animate skinned",
			.needs = editing,
			.run = figures_character_create,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the model_3d, as @id", .required = true },
				{ .name = "machine", .tip = "A state machine file in the game's folder to drive it; empty plays a clip" },
				{ .name = "clip", .tip = "Without a machine, the clip it plays; empty plays the model's first" }
			}
		},
		{
			.name = "character_value_set",
			.title = "Set starting value",
			.description = "Sets what a parameter of a character's state machine starts at for this character alone, or without a value starts it at the machine's own again. It is one step.",
			.keywords = "character state machine parameter start value override",
			.needs = editing,
			.run = figures_value_set,
			.arguments = {
				character,
				{ .name = "name", .tip = "The parameter", .required = true },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "What it starts at here; the machine's own value when left out" }
			}
		},
		{
			.name = "morph_set",
			.title = "Set morph target",
			.description = "Sets the weight of one of a model's morph targets over whatever its clips do, adding a morph_3d when the entity has none, or without a value leaves the target to the clips again. On a sprite with shapes of its own it sets how much one of them shows, 0 without a value. It is one step.",
			.keywords = "morph target shape weight face smile blink model sprite",
			.needs = editing,
			.run = figures_morph_set,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the model_3d, or the sprite with shapes, as @id", .required = true },
				{ .name = "name", .tip = "The morph target or shape", .required = true },
				{ .name = "value", .kind = argument_kind::NUMBER, .tip = "Its weight, 1 for the whole shape; the clips' own when left out" }
			}
		},
		{
			.name = "ragdoll_create",
			.title = "Create ragdoll",
			.description = "Plans a ragdoll from the character's skeleton, a capsule body with a jointed limit for every bone long enough, writes it as a ragdoll file and gives the character a ragdoll_3d naming it. Naming it is one step; the file stays.",
			.menu = "Component/Character/Ragdoll",
			.keywords = "ragdoll physics death bodies capsules joints limits character",
			.needs = editing,
			.run = figures_ragdoll_create,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The character, an entity with a model_3d, as @id", .required = true },
				{ .name = "path", .tip = "Where to write the ragdoll in the game's folder; empty puts it beside the model as .ragdoll" },
				{ .name = "mass", .kind = argument_kind::NUMBER, .tip = "Kilograms the ragdoll's bodies share", .fallback = "70", .least = 1.0, .most = 10000.0 }
			}
		},
		{
			.name = "sway_create",
			.title = "Sway a joint",
			.description = "Adds an entity under a character with a sway_3d, so a joint and everything hanging from it, such as hair, a tail or a cloak, lags behind the character's movement and swings back. It is one step.",
			.menu = "Component/Limbs/Swaying joint",
			.keywords = "sway spring hair tail cloak strap secondary motion jiggle physics character joint",
			.needs = editing,
			.run = figures_sway_create,
			.arguments = {
				character,
				{ .name = "joint", .tip = "The topmost joint that sways; empty leaves it to pick in the inspector" }
			}
		},
		{
			.name = "legs_create",
			.title = "Walk by itself",
			.description = "Gives a character a legs_3d, so its legs walk without clips however it is moved: each foot stays where it stands until the body has gone on, then steps to the ground ahead, and the body rides on the feet. It is one step.",
			.menu = "Component/Limbs/Walking legs",
			.keywords = "legs walk procedural spider insect creature many legged feet step gait ground",
			.needs = editing,
			.run = figures_legs_create,
			.arguments = {
				character,
				{ .name = "feet", .tip = "The foot joints' names with commas between; empty finds them" }
			}
		},
		{
			.name = "tie_create",
			.title = "Tie a joint",
			.description = "Adds an entity under a character with a tie_3d, so a joint follows another joint or an entity, points at it, or passes on a share of a joint's twist. It is one step.",
			.menu = "Component/Limbs/Tied joint",
			.keywords = "tie constraint follow attach parent copy point aim eyes twist forearm roll bone joint character",
			.needs = editing,
			.run = figures_tie_create,
			.arguments = {
				character,
				{ .name = "joint", .tip = "The joint that is tied; empty leaves it to pick in the inspector" },
				{ .name = "source", .tip = "The joint it is tied to, of this character or of the target; empty takes the target itself" },
				{ .name = "target", .kind = argument_kind::ENTITY, .tip = "The entity it is tied to, as @id; left out, the source is this character's own joint" },
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What the tie does", .fallback = "follow", .choices = "follow point twist" }
			}
		},
		{
			.name = "ik_create_3d",
			.title = "Reach with a joint",
			.description = "Adds an entity under a character with an ik_3d, so a joint reaches for a target, points at it or stays where the clips have it. Without a target it makes one where the joint is now, or ahead of it for aim and look, so nothing moves until the target does. It is one step.",
			.menu = "Component/Limbs/Reaching joint",
			.keywords = "ik inverse kinematics goal reach hand grip aim gun look head target limb arm leg joint character",
			.needs = editing,
			.run = figures_ik_create,
			.arguments = {
				character,
				{ .name = "joint", .tip = "The joint that reaches, such as a hand; empty takes the body's right hand, or its head for look" },
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What the joint does", .fallback = "two_bone", .choices = "two_bone aim look body hold" },
				{ .name = "target", .kind = argument_kind::ENTITY, .tip = "The entity reached for, as @id; left out, one is made" }
			}
		},
		{
			.name = "feet_create_3d",
			.title = "Feet on the ground",
			.description = "Gives a character a feet_3d, so its feet stand on the ground under them whatever its clips do. It is one step.",
			.menu = "Component/Limbs/Feet on the ground",
			.keywords = "feet foot placement ground slope stairs steps ik inverse kinematics legs character",
			.needs = editing,
			.run = figures_feet_create,
			.arguments = {
				character,
				{ .name = "left", .tip = "The left foot's joint; empty takes the body's" },
				{ .name = "right", .tip = "The right foot's joint; empty takes the body's" }
			}
		},
		{
			.name = "machine_create",
			.title = "Create state machine",
			.description = "Writes a state machine file with one layer and a state for each clip of the character's model, starting in the first, or with from one that shares another's states and plays its own clips in them, and points the character's animator_3d at it. Pointing at it is one step; the file stays.",
			.menu = "Component/Character/State machine",
			.keywords = "state machine animator states transitions graph animation",
			.needs = editing,
			.run = figures_machine_create,
			.arguments = {
				{ .name = "path", .tip = "The state machine file to write in the game's folder, such as hero.machine", .required = true },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "A character whose clips become the states and whose animator then uses the machine, as @id", .fallback = "none" },
				{ .name = "from", .tip = "Another state machine file to share the states, transitions and parameters of; its clips are then swapped with machine_clip_swap" }
			}
		},
		{
			.name = "animation_preview_3d",
			.title = "Preview 3D animation",
			.description = "Poses a character in the scene view as a clip or a state has it at a time, while the game is stopped. Posing is not a step; with neither a clip nor a state it goes back to rest.",
			.keywords = "preview pose clip state scrub animation 3d skeleton",
			.needs = editing,
			.journaled = false,
			.run = figures_preview,
			.arguments = {
				character,
				{ .name = "clip", .tip = "A clip of its model to show" },
				{ .name = "state", .tip = "Or a state of its machine, a spread at its parameters' starting values" },
				{ .name = "time", .kind = argument_kind::NUMBER, .tip = "Seconds into the clip or state", .fallback = "0", .least = 0.0 },
				{ .name = "layer", .tip = "The layer the state is in, shown over the first layer's start state; the first when left out" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where in the state's spread to pose it, across; the starting value when left out" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where in the state's spread to pose it, down; the starting value when left out" },
				{ .name = "playing", .kind = argument_kind::TRUTH, .tip = "true plays it in place from there", .fallback = "false" }
			}
		},
		{
			.name = "animation_edit_3d",
			.title = "Show 3D clips",
			.description = "Shows a character's clips in the Animation view at a clip or a state, a time, playing or paused, and poses it there while the game is stopped.",
			.keywords = "animation view 3d clip state playhead scrub play pause character",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = figures_edit,
			.arguments = {
				character,
				{ .name = "clip", .tip = "A clip of its model to show; kept when left out" },
				{ .name = "state", .tip = "Or a state of its machine's first layer; kept when left out" },
				{ .name = "time", .kind = argument_kind::NUMBER, .tip = "Where the playhead goes, in seconds; kept when left out" },
				{ .name = "playing", .kind = argument_kind::TRUTH, .tip = "true plays it in place, false pauses it; kept when left out" },
				{ .name = "joint", .tip = "A joint to pick in the clip, its channels open" },
				{ .name = "channel", .kind = argument_kind::CHOICE, .tip = "And one of its channels", .choices = "move turn size" }
			}
		}
	};

	actions_rows ( registry, rows );

}

void workshop::figures_joint ( joint_sheet& sheet, uint64_t id, const stock::text& clip, int32_t joint, int32_t channel ) {

	if ( sheet.id != id || !( sheet.clip == clip ) )
		sheet = joint_sheet ( );

	sheet.id = id;
	sheet.clip = clip;
	sheet.joint = joint;
	sheet.channel = channel;
	sheet.revealing = true;

	if ( !sheet.open.has ( joint ) )
		sheet.open.push ( joint );

}

const char* workshop::figures_machine ( const world::world& in, world::entity one ) {

	if ( in.types.animator_3d < 0 || !world::world_has ( in, one, in.types.animator_3d ) )
		return nullptr;

	world::store_handle handle;

	stock::bytes_copy ( &handle, world::world_read ( in, one, in.types.animator_3d ), 8 );

	return world::store_text ( in.data, handle );

}

bool workshop::figures_edit ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = at.doc ? journal_entity ( *at.doc, id ) : world::entity ( );
	const char* clip = given.get ( "clip" );
	const char* state = given.get ( "state" );
	const char* playing = given.get ( "playing" );

	if ( !at.animation || !one.valid ( ) ) {

		out.message = stock::text ( at.animation ? "there is no entity with that id in the document" : "there is no Animation view here" );

		return false;

	}

	world::world& in = *at.doc->in;
	const animation::shelf_model* model = figures_model ( in, one, out );

	if ( !model )
		return false;

	if ( !world::world_has ( in, one, in.types.skeleton_3d ) ) {

		out.message = stock::text ( "the entity has no skeleton_3d to pose; run character_create first" );

		return false;

	}

	shown_figure shown = at.animation->figure;
	animation::pose posed;

	if ( shown.id != id )
		shown = figures_first ( id, *model );

	if ( clip && clip [ 0 ] ) {

		shown.clip = stock::text ( clip );
		shown.state = stock::text ( );

	}

	if ( state && state [ 0 ] ) {

		shown.state = stock::text ( state );
		shown.clip = stock::text ( );
		shown.layer = 0;
		shown.probed = false;

	}

	if ( given.get ( "time" ) && given.get ( "time" ) [ 0 ] )
		shown.time = stock::max ( 0.0f, static_cast < float > ( rigging_number ( given, "time", 0.0 ) ) );

	if ( playing && playing [ 0 ] )
		shown.playing = stock::equal ( playing, "true" );

	if ( !figures_preview_pose ( *model, figures_machine ( in, one ), shown, posed, out.message ) )
		return false;

	const char* joint = given.get ( "joint" );
	const char* channel = given.get ( "channel" );
	int32_t picked = joint && joint [ 0 ] ? animation::skeletons_find ( model->bones, joint ) : -1;

	if ( joint && joint [ 0 ] && picked < 0 ) {

		out.message = stock::writer ( ).add ( "the model has no joint named " ).add ( joint ).take ( );

		return false;

	}

	play::characters_pose_write ( in, one, posed );
	at.animation->figure = shown;

	if ( picked >= 0 && !shown.clip.empty ( ) )
		figures_joint ( at.animation->joints, id, shown.clip, picked, animation::motions_channel_find ( channel ? channel : "" ) );

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::ANIMATION ) );

	out.message = stock::text ( stock::writer ( ).add ( shown.state.empty ( ) ? "clip " : "state " ).add ( shown.state.empty ( ) ? shown.clip : shown.state ).add ( " at " ).fixed ( shown.time, 2 ).add ( shown.playing ? " s, playing" : " s" ).get ( ) );

	return true;

}

const animation::shelf_model* workshop::figures_model ( const world::world& in, world::entity one, action_result& out ) {

	if ( in.types.model_3d < 0 || !world::world_has ( in, one, in.types.model_3d ) ) {

		out.message = stock::text ( "the entity has no model_3d" );

		return nullptr;

	}

	const animation::shelf_model* model = play::characters_model ( in, one );

	if ( !model || model->failed ) {

		out.message = model ? model->problem : stock::text ( "the model cannot be read" );

		return nullptr;

	}

	if ( model->bones.skinned.empty ( ) ) {

		out.message = stock::text ( "the model has no skin, so it has no skeleton to animate" );

		return nullptr;

	}

	return model;

}

bool workshop::figures_character_create ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* machine = given.get ( "machine" );
	const char* clip = given.get ( "clip" );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	world::world& in = *at.doc->in;
	const animation::shelf_model* model = figures_model ( in, one, out );

	if ( !model )
		return false;

	bool fine = ( world::world_has ( in, one, in.types.skeleton_3d ) || journal_add ( *at.doc, id, "skeleton_3d" ) ) && ( world::world_has ( in, one, in.types.animator_3d ) || journal_add ( *at.doc, id, "animator_3d" ) );

	fine = fine && ( !machine || !machine [ 0 ] || journal_set ( *at.doc, id, "animator_3d.machine", actions_quoted ( stock::text ( machine ) ).get ( ) ) );
	fine = fine && ( !clip || !clip [ 0 ] || journal_set ( *at.doc, id, "animator_3d.clip", actions_quoted ( stock::text ( clip ) ).get ( ) ) );

	if ( !fine ) {

		out.message = at.doc->problem;

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "animated a character of " ).number ( model->bones.skinned.count ( ) ).add ( " joints and " ).number ( model->clips.count ( ) ).add ( " clips" ).get ( ) );

	return true;

}

bool workshop::figures_value_set ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* name = given.get ( "name" );
	const char* typed = given.get ( "value" );
	bool own = typed && typed [ 0 ];
	play::character_work read;

	if ( !one.valid ( ) || !play::characters_work_read ( *at.doc->in, one, read ) || !read.made ) {

		out.message = stock::text ( "no character with a state machine has that id" );

		return false;

	}

	int32_t found = animation::machines_parameter_find ( *read.made, name );

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( "the machine has no parameter named " ).add ( name ).take ( );

		return false;

	}

	const animation::machine_parameter& parameter = read.made->parameters [ found ];

	if ( own )
		animation::animators_value_set ( read.input, parameter.key, static_cast < float > ( rigging_number ( given, "value", 0.0 ) ) );
	else
		animation::animators_value_clear ( read.input, parameter.key );

	if ( own && !animation::animators_value_own ( read.input, parameter.key ) ) {

		out.message = stock::text ( "the character already keeps a value for 16 parameters, the most it can" );

		return false;

	}

	if ( !figures_keys_set ( *at.doc, id, "animator_3d", read.input.keys, read.input.values, ANIMATORS_KEYS ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.message = stock::writer ( ).add ( name ).add ( own ? " starts at " : " starts at the machine's own " ).real ( animation::animators_value ( read.input, *read.made, found ) ).take ( );

	return true;

}

bool workshop::figures_keys_set ( document& doc, uint64_t id, const char* type, const uint32_t* keys, const float* values, int32_t count ) {

	stock::writer names;
	stock::writer amounts;

	for ( int32_t i = 0; i < count; i++ ) {

		names.add ( i > 0 ? " " : "" ).natural ( keys [ i ] );
		amounts.add ( i > 0 ? " " : "" ).real ( values [ i ] );

	}

	return journal_set ( doc, id, stock::writer ( ).add ( type ).add ( ".keys" ).get ( ), names.get ( ) ) && journal_set ( doc, id, stock::writer ( ).add ( type ).add ( ".values" ).get ( ), amounts.get ( ) );

}

bool workshop::figures_morph_set ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* name = given.get ( "name" );
	const char* typed = given.get ( "value" );
	bool own = typed && typed [ 0 ];
	const animation::shelf_model* model = one.valid ( ) ? play::characters_model ( *at.doc->in, one ) : nullptr;
	lathe::morph_3d kept;

	if ( one.valid ( ) && !model && animation::molds_is ( *at.doc->in, one ) )
		return molding_set ( at, given, out );

	if ( !model || model->failed ) {

		out.message = model ? model->problem : stock::text ( "no entity with a 3D model has that id" );

		return false;

	}

	if ( animation::skeletons_morph_find ( model->bones, animation::machines_key ( name ) ) < 0 ) {

		out.message = stock::writer ( ).add ( "the model has no morph target named " ).add ( name ).take ( );

		return false;

	}

	bool had = world::cells_read ( *at.doc->in, one, at.doc->in->types.morph_3d, kept );

	if ( !own )
		kept.clear ( name );
	else if ( !kept.set ( name, static_cast < float > ( rigging_number ( given, "value", 0.0 ) ) ) ) {

		out.message = stock::text ( "the entity already sets 64 morph targets, the most it can" );

		return false;

	}

	if ( own && resting_recording ( at, id ) ) {

		stock::list < part_value > parts;
		part_value part;

		part.field = stock::writer ( ).add ( "morph_3d." ).add ( name ).take ( );
		part.value = kept.get ( name );
		parts.push ( part );

		if ( !had && !journal_add ( *at.doc, id, "morph_3d" ) ) {

			out.message = at.doc->problem;

			return false;

		}

		if ( !resting_key ( at, id, parts, out.message ) )
			return false;

		out.message = stock::writer ( ).add ( "keyed " ).add ( name ).take ( );

		return true;

	}

	if ( ( !had && !journal_add ( *at.doc, id, "morph_3d" ) ) || !figures_keys_set ( *at.doc, id, "morph_3d", kept.keys, kept.values, 64 ) ) {

		out.message = at.doc->problem;

		return false;

	}

	stock::writer said;

	said.add ( name );

	if ( own )
		said.add ( " is at " ).real ( kept.get ( name ) );
	else
		said.add ( " is left to the clips" );

	out.message = said.take ( );

	return true;

}

uint64_t workshop::figures_hold ( action_context& at, const action_values& given, const char* type, const char* title, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* joint = given.get ( "joint" );
	stock::text named = stock::text ( joint ? joint : "" );

	if ( !one.valid ( ) || !world::world_has ( *at.doc->in, one, at.doc->in->types.skeleton_3d ) ) {

		out.message = stock::text ( "no animated character has that id; character_create makes one" );

		return 0;

	}

	const animation::shelf_model* model = figures_model ( *at.doc->in, one, out );

	if ( !model )
		return 0;

	if ( !named.empty ( ) && animation::skeletons_find ( model->bones, named.get ( ) ) < 0 ) {

		out.message = stock::writer ( ).add ( "the model has no joint named " ).add ( named ).take ( );

		return 0;

	}

	uint64_t made = journal_create ( *at.doc );
	stock::text called = named.empty ( ) ? stock::text ( title ) : stock::writer ( ).add ( title ).letter ( ' ' ).add ( named ).take ( );
	stock::text path = stock::writer ( ).add ( type ).add ( ".joint" ).take ( );
	bool fine = made && journal_add ( *at.doc, made, "name" ) && journal_set ( *at.doc, made, "name.value", actions_quoted ( called ).get ( ) ) && journal_move ( *at.doc, made, id, 0 ) && journal_add ( *at.doc, made, type );

	if ( !fine || ( !named.empty ( ) && !journal_set ( *at.doc, made, path.get ( ), actions_quoted ( named ).get ( ) ) ) ) {

		out.message = at.doc->problem;

		return 0;

	}

	out.value = stock::writer ( ).letter ( '@' ).natural ( made ).take ( );
	out.message = stock::writer ( ).add ( "added " ).add ( called ).take ( );

	return made;

}

bool workshop::figures_sway_create ( action_context& at, const action_values& given, action_result& out ) {

	return figures_hold ( at, given, "sway_3d", "Sway", out ) != 0;

}

bool workshop::figures_legs_create ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* typed = given.get ( "feet" );
	stock::list < int32_t > feet;
	animation::stride_plan plan;
	stock::writer names;

	if ( !one.valid ( ) || !world::world_has ( in, one, in.types.skeleton_3d ) ) {

		out.message = stock::text ( "no animated character has that id; character_create makes one" );

		return false;

	}

	const animation::shelf_model* model = figures_model ( in, one, out );

	if ( !model )
		return false;

	play::striding_named ( typed, *model, feet );

	if ( feet.find ( -1 ) >= 0 ) {

		out.message = stock::writer ( ).add ( "the model does not have all of these joints: " ).add ( typed ).take ( );

		return false;

	}

	if ( !animation::striding_plan ( model->bones, feet, 2, plan ) ) {

		out.message = stock::text ( typed && typed [ 0 ] ? "each foot needs a leg of its own under a joint they share" : "found no legs that rest on the ground; name the foot joints in feet" );

		return false;

	}

	for ( int32_t foot : feet )
		names.add ( names.size ( ) > 0 ? ", " : "" ).add ( model->bones.joints [ foot ].name );

	if ( ( !world::world_has ( in, one, in.types.legs_3d ) && !journal_add ( *at.doc, id, "legs_3d" ) ) || !journal_set ( *at.doc, id, "legs_3d.feet", actions_quoted ( names.get ( ) ).get ( ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.message = stock::writer ( ).add ( "walks on " ).natural ( feet.count ( ) ).add ( " feet: " ).add ( names.get ( ) ).take ( );

	return true;

}

bool workshop::figures_tie_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* kinds [ ] = { "follow", "point", "twist" };
	const char* source = given.get ( "source" );
	const char* target = given.get ( "target" );
	const char* kind = given.get ( "kind" );
	stock::text named = stock::text ( source ? source : "" );
	uint64_t to = target ? actions_id ( target ) : 0;
	uint64_t character = actions_id ( given.get ( "id" ) );
	uint32_t wanted = 0;

	for ( uint32_t k = 0; kind && k < TIES_KINDS; k++ )
		if ( stock::text ( kind ) == kinds [ k ] )
			wanted = k;

	if ( to && !journal_entity ( *at.doc, to ).valid ( ) ) {

		out.message = stock::text ( "there is no entity with the target's id in the document" );

		return false;

	}

	if ( to && wanted == TIES_TWIST ) {

		out.message = stock::text ( "a twist is taken from a joint of the same character, so it has no target" );

		return false;

	}

	if ( !named.empty ( ) ) {

		world::entity holder = journal_entity ( *at.doc, to ? to : character );
		const animation::shelf_model* model = figures_model ( *at.doc->in, holder, out );

		if ( !model )
			return false;

		if ( animation::skeletons_find ( model->bones, named.get ( ) ) < 0 ) {

			out.message = stock::writer ( ).add ( to ? "the target's model has no joint named " : "the model has no joint named " ).add ( named ).take ( );

			return false;

		}

	}

	uint64_t made = figures_hold ( at, given, "tie_3d", "Tie", out );

	if ( !made )
		return false;

	bool fine = journal_set ( *at.doc, made, "tie_3d.kind", stock::writer ( ).natural ( wanted ).get ( ) );

	if ( fine && !named.empty ( ) )
		fine = journal_set ( *at.doc, made, "tie_3d.source", actions_quoted ( named ).get ( ) );

	if ( fine && to )
		fine = journal_set ( *at.doc, made, "tie_3d.target", stock::writer ( ).letter ( '@' ).natural ( to ).get ( ) );

	if ( !fine )
		out.message = at.doc->problem;

	return fine;

}

stock::text workshop::figures_part ( const animation::shelf_model& model, const char* typed, int32_t part ) {

	int32_t joint = typed && typed [ 0 ] ? -1 : model.body.parts [ part ];

	if ( joint >= 0 )
		return model.bones.joints [ joint ].name;

	return stock::text ( typed ? typed : "" );

}

bool workshop::figures_ik_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* kinds [ ] = { "two_bone", "aim", "look", "body", "hold" };
	const char* kind = given.get ( "kind" );
	const char* target = given.get ( "target" );
	uint64_t to = target ? actions_id ( target ) : 0;
	uint64_t character = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, character );
	uint32_t wanted = lathe::IK_3D_TWO_BONE;

	for ( uint32_t k = 0; kind && k <= lathe::IK_3D_HOLD; k++ )
		if ( stock::text ( kind ) == kinds [ k ] )
			wanted = k;

	if ( to && !journal_entity ( *at.doc, to ).valid ( ) ) {

		out.message = stock::text ( "there is no entity with the target's id in the document" );

		return false;

	}

	if ( !one.valid ( ) || !world::world_has ( *at.doc->in, one, at.doc->in->types.skeleton_3d ) ) {

		out.message = stock::text ( "no animated character has that id; character_create makes one" );

		return false;

	}

	const animation::shelf_model* model = figures_model ( *at.doc->in, one, out );

	if ( !model )
		return false;

	bool looks = wanted == lathe::IK_3D_LOOK;
	stock::text joint = figures_part ( *model, given.get ( "joint" ), looks ? ANATOMY_HEAD : animation::anatomy_part ( 1, ANATOMY_HAND ) );
	int32_t found = animation::skeletons_find ( model->bones, joint.get ( ) );

	if ( found < 0 ) {

		out.message = joint.empty ( ) ? stock::text ( "name the joint; the model has no hand or head that Lathe knows" ) : stock::writer ( ).add ( "the model has no joint named " ).add ( joint ).take ( );

		return false;

	}

	action_values named;

	named.names.push ( stock::text ( "id" ) );
	named.values.push ( stock::text ( given.get ( "id" ) ) );
	named.names.push ( stock::text ( "joint" ) );
	named.values.push ( joint );

	uint64_t made = figures_hold ( at, named, "ik_3d", "Reach", out );

	if ( !made )
		return false;

	bool fine = journal_set ( *at.doc, made, "ik_3d.kind", stock::writer ( ).natural ( wanted ).get ( ) );

	if ( fine && !to && wanted != lathe::IK_3D_HOLD ) {

		float ahead = looks || wanted == lathe::IK_3D_AIM ? FIGURES_AHEAD : 0.0f;
		stock::vector3d place = figures_joint_place ( *at.doc->in, one, *model, found, ahead );

		to = journal_create ( *at.doc );
		fine = to && entity_filler ( *at.doc, to ).text ( "name.value", stock::writer ( ).add ( joint ).add ( " target" ).take ( ) ).place ( "position.value", place.x, place.y, place.z ).fine;

	}

	if ( fine && to )
		fine = journal_set ( *at.doc, made, "ik_3d.target", stock::writer ( ).letter ( '@' ).natural ( to ).get ( ) );

	if ( !fine )
		out.message = at.doc->problem;

	return fine;

}

stock::vector3d workshop::figures_joint_place ( const world::world& in, world::entity one, const animation::shelf_model& model, int32_t joint, float ahead ) {

	animation::pose posed;
	stock::list < stock::transform > places;

	if ( !play::characters_pose_read ( in, one, model.bones, posed ) )
		posed = model.rest;

	animation::skeletons_places ( model.bones, posed, places );

	world::placed_transform body = world::transforms_world ( in, one );
	stock::vector3 local = places [ joint ].position;
	stock::vector3 forward = stock::rotate ( stock::normalize ( places [ joint ].rotation ), { 0.0f, 0.0f, ahead } );
	stock::vector3 turned = stock::rotate ( stock::normalize ( body.rotation ), stock::vector3 { local.x * body.scale.x, local.y * body.scale.y, local.z * body.scale.z } + forward );

	return { body.position.x + static_cast < double > ( turned.x ), body.position.y + static_cast < double > ( turned.y ), body.position.z + static_cast < double > ( turned.z ) };

}

bool workshop::figures_feet_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* sides [ 2 ] = { "left", "right" };
	world::world& in = *at.doc->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	stock::text feet [ 2 ];

	if ( !one.valid ( ) || !world::world_has ( in, one, in.types.skeleton_3d ) ) {

		out.message = stock::text ( "no animated character has that id; character_create makes one" );

		return false;

	}

	const animation::shelf_model* model = figures_model ( in, one, out );

	if ( !model )
		return false;

	for ( int32_t s = 0; s < 2; s++ ) {

		feet [ s ] = figures_part ( *model, given.get ( sides [ s ] ), animation::anatomy_part ( s, ANATOMY_FOOT ) );

		if ( animation::skeletons_find ( model->bones, feet [ s ].get ( ) ) < 0 ) {

			out.message = feet [ s ].empty ( ) ? stock::writer ( ).add ( "found no " ).add ( sides [ s ] ).add ( " foot; name its joint in " ).add ( sides [ s ] ).take ( ) : stock::writer ( ).add ( "the model has no joint named " ).add ( feet [ s ] ).take ( );

			return false;

		}

	}

	bool fine = world::world_has ( in, one, in.types.feet_3d ) || journal_add ( *at.doc, id, "feet_3d" );

	if ( !fine || !journal_set ( *at.doc, id, "feet_3d.left", actions_quoted ( feet [ 0 ] ).get ( ) ) || !journal_set ( *at.doc, id, "feet_3d.right", actions_quoted ( feet [ 1 ] ).get ( ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.message = stock::writer ( ).add ( feet [ 0 ] ).add ( " and " ).add ( feet [ 1 ] ).add ( " stand on the ground" ).take ( );

	return true;

}

bool workshop::figures_ragdoll_create ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* path = given.get ( "path" );
	float mass = static_cast < float > ( rigging_number ( given, "mass", 70.0 ) );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	world::world& in = *at.doc->in;
	const animation::shelf_model* model = figures_model ( in, one, out );
	animation::ragdoll_plan plan;
	stock::text written;

	if ( !model )
		return false;

	if ( !animation::ragdolls_plan_make ( *model, mass, plan ) ) {

		out.message = stock::text ( "the model has no bone long enough for a ragdoll body" );

		return false;

	}

	stock::text folder = stock::path_parent ( model->path );
	stock::text named = path && path [ 0 ] ? stock::text ( path ) : stock::text ( stock::writer ( ).add ( folder ).add ( folder.empty ( ) ? "" : "/" ).add ( stock::path_stem ( model->path ) ).add ( ".ragdoll" ).get ( ) );

	animation::ragdolls_write ( plan, *model, written );

	if ( os::file_replace ( animation::shelf_full ( named.get ( ) ), written.get ( ), written.size ( ) ) != os::file_error::NONE ) {

		out.message = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( named ).get ( ) );

		return false;

	}

	animation::shelf_forget ( named.get ( ) );

	if ( !journal_set ( *at.doc, id, "ragdoll_3d.description", actions_quoted ( named ).get ( ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = named;
	out.message = stock::text ( stock::writer ( ).add ( "planned a ragdoll of " ).number ( plan.parts.count ( ) ).add ( " bodies in " ).add ( named ).get ( ) );

	return true;

}

bool workshop::figures_machine_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	const char* from = given.get ( "from" );
	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = id ? journal_entity ( *at.doc, id ) : world::entity ( );
	animation::machine made;
	animation::machine_layer layer;
	stock::text why;

	if ( !path || !path [ 0 ] ) {

		out.message = stock::text ( "the machine needs a path" );

		return false;

	}

	if ( id && !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	const animation::shelf_model* model = one.valid ( ) ? figures_model ( *at.doc->in, one, out ) : nullptr;

	if ( one.valid ( ) && !model )
		return false;

	const animation::shelf_machine* base = from [ 0 ] ? animation::shelf_machine_find ( from ) : nullptr;

	if ( from [ 0 ] && ( !base || base->failed || stock::equal ( from, path ) ) ) {

		out.message = base && base->failed ? base->problem : stock::text ( "a machine is made from another file than its own" );

		return false;

	}

	made.from = stock::text ( from );
	layer.name = stock::text ( "Base" );

	for ( int32_t c = 0; !from [ 0 ] && model && c < model->clips.count ( ) && c < MACHINES_STATES_MOST; c++ ) {

		animation::machine_state state;
		animation::machine_point point;

		point.clip = model->clips [ c ].name;
		state.name = model->clips [ c ].name;
		state.points.push ( point );
		animation::machines_place ( state, c );
		layer.states.push ( stock::move ( state ) );

	}

	if ( layer.states.empty ( ) ) {

		animation::machine_state state;
		animation::machine_point point;

		state.name = stock::text ( "Idle" );
		point.clip = stock::text ( "Idle" );
		state.points.push ( point );
		layer.states.push ( stock::move ( state ) );

	}

	if ( !from [ 0 ] )
		made.layers.push ( stock::move ( layer ) );

	if ( !animation::shelf_machine_save ( path, made, why ) ) {

		out.message = why;

		return false;

	}

	if ( one.valid ( ) && !journal_set ( *at.doc, id, "animator_3d.machine", actions_quoted ( stock::text ( path ) ).get ( ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::text ( path );

	if ( from [ 0 ] )
		out.message = stock::writer ( ).add ( "wrote a machine with the states of " ).add ( from ).add ( " to " ).add ( path ).take ( );
	else
		out.message = stock::writer ( ).add ( "wrote a machine of " ).number ( made.layers [ 0 ].states.count ( ) ).add ( " states to " ).add ( path ).take ( );

	return true;

}

bool workshop::figures_preview ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	animation::pose posed;
	stock::text why;
	shown_figure shown;
	const char* layer = given.get ( "layer" );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	world::world& in = *at.doc->in;
	const animation::shelf_model* model = figures_model ( in, one, out );

	if ( !model )
		return false;

	if ( !world::world_has ( in, one, in.types.skeleton_3d ) ) {

		out.message = stock::text ( "the entity has no skeleton_3d to pose; run character_create first" );

		return false;

	}

	const char* machine = figures_machine ( in, one );
	const animation::shelf_machine* kept = animation::shelf_machine_find ( machine );

	shown.id = id;
	shown.clip = stock::text ( given.get ( "clip" ) ? given.get ( "clip" ) : "" );
	shown.state = stock::text ( given.get ( "state" ) ? given.get ( "state" ) : "" );
	shown.time = static_cast < float > ( rigging_number ( given, "time", 0.0 ) );
	shown.playing = given.get ( "playing" ) && stock::equal ( given.get ( "playing" ), "true" );

	if ( layer && layer [ 0 ] ) {

		shown.layer = kept && !kept->failed ? animation::machines_layer_find ( kept->made, layer ) : -1;

		if ( shown.layer < 0 ) {

			out.message = stock::text ( stock::writer ( ).add ( "the character's machine has no layer named " ).add ( layer ).get ( ) );

			return false;

		}

	}

	if ( kept && !kept->failed )
		figures_probe ( kept->made, given, shown );

	if ( !figures_preview_pose ( *model, machine, shown, posed, why ) ) {

		out.message = why;

		return false;

	}

	play::characters_pose_write ( in, one, posed );

	if ( at.animation )
		at.animation->figure = shown;

	out.message = stock::text ( "posed" );

	return true;

}

workshop::shown_figure workshop::figures_first ( uint64_t id, const animation::shelf_model& model ) {

	shown_figure shown;

	shown.id = id;

	if ( !model.clips.empty ( ) )
		shown.clip = model.clips [ 0 ].name;

	return shown;

}

void workshop::figures_probe ( const animation::machine& in, const action_values& given, shown_figure& shown ) {

	const char* names [ 2 ] = { "x", "y" };
	const animation::machine_state* state = figures_state ( in, shown );
	animation::animator_input input;

	if ( !state )
		return;

	shown.probe [ 0 ] = animation::animators_value ( input, in, state->x );
	shown.probe [ 1 ] = animation::animators_value ( input, in, state->y );

	for ( int32_t i = 0; i < 2; i++ ) {

		if ( !given.get ( names [ i ] ) || !given.get ( names [ i ] ) [ 0 ] )
			continue;

		shown.probed = true;
		shown.probe [ i ] = static_cast < float > ( rigging_number ( given, names [ i ], 0.0 ) );

	}

}

const animation::machine_state* workshop::figures_state ( const animation::machine& in, const shown_figure& shown ) {

	if ( shown.state.empty ( ) || shown.layer < 0 || shown.layer >= in.layers.count ( ) )
		return nullptr;

	const animation::machine_layer& layer = in.layers [ shown.layer ];
	int32_t found = animation::machines_state_find ( layer, shown.state.get ( ) );

	return found >= 0 ? &layer.states [ found ] : nullptr;

}

void workshop::figures_weights ( const animation::machine& in, const animation::machine_state& state, const shown_figure& shown, float* out ) {

	animation::animator_input input;

	if ( shown.probed && !state.picks )
		animation::spaces_weights ( state, shown.probe [ 0 ], shown.probe [ 1 ], out );
	else
		animation::animators_weights ( state, in, input, MACHINES_NONE, out );

}

bool workshop::figures_preview_pose ( const animation::shelf_model& model, const char* machine, const shown_figure& shown, animation::pose& out, stock::text& why ) {

	animation::poses_copy ( model.rest, out );

	if ( !shown.clip.empty ( ) ) {

		int32_t found = animation::shelf_clip_find ( model, shown.clip.get ( ) );

		if ( found < 0 ) {

			why = stock::text ( stock::writer ( ).add ( "the model has no clip named " ).add ( shown.clip ).get ( ) );

			return false;

		}

		animation::animators_sample ( model, found, animation::sampling_time ( shown.time, model.clips [ found ].length, true ), out );

		return true;

	}

	if ( shown.state.empty ( ) )
		return true;

	const animation::shelf_machine* kept = animation::shelf_machine_find ( machine );

	if ( !kept || kept->failed || kept->made.layers.empty ( ) ) {

		why = kept && kept->failed ? kept->problem : stock::text ( "the character has no state machine" );

		return false;

	}

	const animation::machine_state* state = figures_state ( kept->made, shown );

	if ( !state ) {

		why = stock::text ( stock::writer ( ).add ( "the machine has no state named " ).add ( shown.state ).add ( " in that layer" ).get ( ) );

		return false;

	}

	const animation::machine_layer& layer = kept->made.layers [ shown.layer ];
	const animation::machine_layer& base = kept->made.layers [ 0 ];
	bool over = shown.layer > 0;
	animation::animator_scratch scratch;
	float weights [ MACHINES_POINTS_MOST ] = { };

	figures_weights ( kept->made, *state, shown, weights );

	float length = animation::animators_length ( model, kept->made, *state, weights );
	float phase = animation::animators_phase ( model, kept->made, *state, weights, stock::wrap ( shown.time, 0.0f, length ) );

	animation::animators_spread_pose ( model, kept->made, *state, weights, phase, over && layer.additive, scratch, over ? scratch.layer : out );

	if ( !over )
		return true;

	animation::animator_input input;

	animation::animators_state_pose ( model, kept->made, base, base.start, MACHINES_NONE, input, 0.0f, scratch, out );
	animation::animators_lay ( model, layer, state->points.empty ( ) ? 0.0f : 1.0f, scratch, out );

	return true;

}

void workshop::figures_skeleton_lines ( const world::world& in, world::entity one, const double* eye, const float* color, stock::list < graphics::mesh_line >& out ) {

	if ( in.types.skeleton_3d < 0 || !world::world_has ( in, one, in.types.skeleton_3d ) )
		return;

	const animation::shelf_model* model = play::characters_model ( in, one );
	animation::pose posed;
	stock::list < stock::transform > places;
	stock::list < uint8_t > shown;

	if ( !model || model->failed )
		return;

	play::characters_pose_read ( in, one, model->bones, posed );
	animation::skeletons_places ( model->bones, posed, places );
	shown.fill ( model->bones.joints.count ( ), 0 );

	for ( int32_t joint : model->bones.skinned )
		shown [ joint ] = 1;

	world::placed_transform placed = world::transforms_world ( in, one );
	stock::transform body;
	const double shift [ 3 ] = { placed.position.x - eye [ 0 ], placed.position.y - eye [ 1 ], placed.position.z - eye [ 2 ] };

	body.rotation = stock::normalize ( placed.rotation );
	body.scale = placed.scale;

	for ( int32_t joint : model->bones.skinned ) {

		int32_t parent = model->bones.joints [ joint ].parent;

		if ( parent < 0 || !shown [ parent ] )
			continue;

		stock::vector3 from = stock::transform_point ( body, places [ parent ].position );
		stock::vector3 to = stock::transform_point ( body, places [ joint ].position );
		graphics::mesh_line line;

		line.from [ 0 ] = static_cast < float > ( from.x + shift [ 0 ] );
		line.from [ 1 ] = static_cast < float > ( from.y + shift [ 1 ] );
		line.from [ 2 ] = static_cast < float > ( from.z + shift [ 2 ] );
		line.to [ 0 ] = static_cast < float > ( to.x + shift [ 0 ] );
		line.to [ 1 ] = static_cast < float > ( to.y + shift [ 1 ] );
		line.to [ 2 ] = static_cast < float > ( to.z + shift [ 2 ] );

		for ( int32_t c = 0; c < 4; c++ )
			line.color [ c ] = color [ c ];

		out.push ( line );

	}

}

bool workshop::figures_box ( const world::world& in, world::entity one, world::placed_transform& out ) {

	const float color [ 4 ] = { };
	world::placed_transform placed = world::transforms_world ( in, one );
	const double at [ 3 ] = { placed.position.x, placed.position.y, placed.position.z };
	stock::list < graphics::mesh_line > bones;
	float low [ 3 ] = { };
	float high [ 3 ] = { };

	figures_skeleton_lines ( in, one, at, color, bones );

	if ( bones.empty ( ) )
		return false;

	for ( int32_t a = 0; a < 3; a++ ) {

		low [ a ] = bones [ 0 ].from [ a ];
		high [ a ] = low [ a ];

		for ( const graphics::mesh_line& bone : bones ) {

			low [ a ] = stock::min ( low [ a ], stock::min ( bone.from [ a ], bone.to [ a ] ) );
			high [ a ] = stock::max ( high [ a ], stock::max ( bone.from [ a ], bone.to [ a ] ) );

		}

		low [ a ] -= FIGURES_FLESH;
		high [ a ] += FIGURES_FLESH;

	}

	out.position = { at [ 0 ] + ( low [ 0 ] + high [ 0 ] ) * 0.5f, at [ 1 ] + ( low [ 1 ] + high [ 1 ] ) * 0.5f, at [ 2 ] + ( low [ 2 ] + high [ 2 ] ) * 0.5f };
	out.rotation = stock::quaternion ( );
	out.scale = { high [ 0 ] - low [ 0 ], high [ 1 ] - low [ 1 ], high [ 2 ] - low [ 2 ] };

	return true;

}