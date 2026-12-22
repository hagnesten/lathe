#include "workshop/figures/figures.h"
#include "workshop/journal/journal.h"
#include "workshop/rigging/rigging.h"
#include "play/characters/characters.h"
#include "animation/skeletal/animators/animators.h"
#include "animation/skeletal/spaces/spaces.h"
#include "animation/skeletal/poses/poses.h"
#include "animation/skeletal/sampling/sampling.h"
#include "animation/skeletal/ragdolls/ragdolls.h"
#include "animation/skeletal/machines/machines.h"
#include "world/store/store.h"
#include "world/links/transforms/transforms.h"
#include "os/files/files/files.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::figures_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;
	action_argument mass = actions_argument ( "mass", argument_kind::NUMBER, "Kilograms the ragdoll's bodies share", false, "70" );
	action_argument time = actions_argument ( "time", argument_kind::NUMBER, "Seconds into the clip or state", false, "0" );

	mass.least = 1.0;
	mass.most = 10000.0;
	time.least = 0.0;
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.journaled = true;
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity with the model_3d, as @id", true, nullptr ) );
	made.arguments.push ( actions_argument ( "machine", argument_kind::TEXT, "A state machine file in the game's folder to drive it; empty plays a clip", false, "" ) );
	made.arguments.push ( actions_argument ( "clip", argument_kind::TEXT, "Without a machine, the clip it plays; empty plays the model's first", false, "" ) );
	made.name = stock::text ( "character_create" );
	made.title = stock::text ( "Animated character" );
	made.description = stock::text ( "Gives an entity with a skinned 3D model a skeleton_3d and an animator_3d, so its clips or a state machine pose it on every tick. It is one step." );
	made.menu = stock::text ( "Component/Animated character" );
	made.keywords = stock::text ( "character skeleton animator 3d clips machine pose animate skinned" );
	made.run = figures_character_create;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The character, an entity with a model_3d, as @id", true, nullptr ) );
	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "Where to write the ragdoll in the game's folder; empty puts it beside the model as .ragdoll", false, "" ) );
	made.arguments.push ( mass );
	made.name = stock::text ( "ragdoll_create" );
	made.title = stock::text ( "Create ragdoll" );
	made.description = stock::text ( "Plans a ragdoll from the character's skeleton, a capsule body with a jointed limit for every bone long enough, writes it as a ragdoll file and gives the character a ragdoll_3d naming it. Naming it is one step; the file stays." );
	made.menu = stock::text ( "Component/Ragdoll" );
	made.keywords = stock::text ( "ragdoll physics death bodies capsules joints limits character" );
	made.run = figures_ragdoll_create;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "The state machine file to write in the game's folder, such as hero.machine", true, nullptr ) );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "A character whose clips become the states and whose animator then uses the machine, as @id", false, "none" ) );
	made.name = stock::text ( "machine_create" );
	made.title = stock::text ( "Create state machine" );
	made.description = stock::text ( "Writes a state machine file with one layer and a state for each clip of the character's model, starting in the first, and points the character's animator_3d at it. Pointing at it is one step; the file stays." );
	made.menu = stock::text ( "Component/State machine" );
	made.keywords = stock::text ( "state machine animator states transitions graph animation" );
	made.run = figures_machine_create;
	actions_register ( registry, made, why );

	made.journaled = false;
	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The character, as @id", true, nullptr ) );
	made.arguments.push ( actions_argument ( "clip", argument_kind::TEXT, "A clip of its model to show", false, "" ) );
	made.arguments.push ( actions_argument ( "state", argument_kind::TEXT, "Or a state of its machine, a spread at its parameters' starting values", false, "" ) );
	made.arguments.push ( time );
	made.arguments.push ( actions_argument ( "layer", argument_kind::TEXT, "The layer the state is in, shown over the first layer's start state; the first when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "x", argument_kind::NUMBER, "Where in the state's spread to pose it, across; the starting value when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "y", argument_kind::NUMBER, "Where in the state's spread to pose it, down; the starting value when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "playing", argument_kind::TRUTH, "true plays it in place from there", false, "false" ) );
	made.name = stock::text ( "animation_preview_3d" );
	made.title = stock::text ( "Preview 3D animation" );
	made.description = stock::text ( "Poses a character in the scene view as a clip or a state has it at a time, while the game is stopped. Posing is not a step; with neither a clip nor a state it goes back to rest." );
	made.menu = stock::text ( "" );
	made.keywords = stock::text ( "preview pose clip state scrub animation 3d skeleton" );
	made.run = figures_preview;
	actions_register ( registry, made, why );

	made.needs = ACTION_NEEDS_WINDOW;
	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The character, as @id", true, nullptr ) );
	made.arguments.push ( actions_argument ( "clip", argument_kind::TEXT, "A clip of its model to show; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "state", argument_kind::TEXT, "Or a state of its machine's first layer; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "time", argument_kind::NUMBER, "Where the playhead goes, in seconds; kept when left out", false, "" ) );
	made.arguments.push ( actions_argument ( "playing", argument_kind::TRUTH, "true plays it in place, false pauses it; kept when left out", false, "" ) );
	made.name = stock::text ( "animation_edit_3d" );
	made.title = stock::text ( "Show 3D clips" );
	made.description = stock::text ( "Shows a character's clips in the Animation view at a clip or a state, a time, playing or paused, and poses it there while the game is stopped." );
	made.keywords = stock::text ( "animation view 3d clip state playhead scrub play pause character" );
	made.run = figures_edit;
	actions_register ( registry, made, why );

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

	play::characters_pose_write ( in, one, posed, { 0.0f, 0.0f, 0.0f } );
	at.animation->figure = shown;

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

	layer.name = stock::text ( "Base" );

	for ( int32_t c = 0; model && c < model->clips.count ( ) && c < MACHINES_STATES_MOST; c++ ) {

		animation::machine_state state;
		animation::machine_point point;

		point.clip = model->clips [ c ].name;
		state.name = model->clips [ c ].name;
		state.points.push ( point );
		state.place [ 0 ] = static_cast < float > ( c % FIGURES_ROW ) * FIGURES_ACROSS;
		state.place [ 1 ] = static_cast < float > ( c / FIGURES_ROW ) * FIGURES_DOWN;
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
	out.message = stock::text ( stock::writer ( ).add ( "wrote a machine of " ).number ( made.layers [ 0 ].states.count ( ) ).add ( " states to " ).add ( path ).get ( ) );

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

	play::characters_pose_write ( in, one, posed, { 0.0f, 0.0f, 0.0f } );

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

	if ( shown.probed )
		animation::spaces_weights ( state, shown.probe [ 0 ], shown.probe [ 1 ], out );
	else
		animation::animators_weights ( state, in, input, out );

}

bool workshop::figures_preview_pose ( const animation::shelf_model& model, const char* machine, const shown_figure& shown, animation::pose& out, stock::text& why ) {

	animation::skeletons_rest ( model.bones, out );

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

	float length = animation::animators_length ( model, *state, weights );
	float phase = length > ANIMATORS_SHORTEST ? stock::wrap ( shown.time / length, 0.0f, 1.0f ) : 0.0f;

	animation::animators_state_pose ( model, *state, weights, phase, over && layer.additive, scratch, over ? scratch.layer : out );

	if ( !over )
		return true;

	animation::animator_input input;

	animation::animators_weights ( base.states [ base.start ], kept->made, input, weights );
	animation::animators_state_pose ( model, base.states [ base.start ], weights, 0.0f, false, scratch, out );
	animation::poses_mask ( model.bones, layer.mask, scratch.mask );

	if ( layer.additive )
		animation::poses_add ( out, scratch.layer, 1.0f, layer.mask.empty ( ) ? nullptr : &scratch.mask );
	else
		animation::poses_blend ( out, scratch.layer, 1.0f, layer.mask.empty ( ) ? nullptr : &scratch.mask );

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