#include "tests/animator_tests/animator_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "play/animating/animating.h"
#include "play/characters/characters.h"
#include "animation/skeletal/sampling/sampling.h"
#include "animation/skeletal/spaces/spaces.h"
#include "animation/skeletal/poses/poses.h"
#include "animation/skeletal/packing/packing.h"
#include "animation/skeletal/machines/machines.h"
#include "code/reflect/model/model.h"
#include "world/resources/resources.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "world/snapshots/snapshots.h"
#include "world/links/smoothing/smoothing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/positions/positions.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "sdk/lathe/lathe.h"

constinit const char* const tests::animator_test_machine =
	"{ \"parameters\": [ { \"name\": \"speed\", \"value\": 0 }, { \"name\": \"jump\", \"kind\": \"trigger\" }, { \"name\": \"dead\", \"value\": 0 } ], \"root\": \"Hips\", "
	"\"layers\": [ { \"name\": \"Base\", \"start\": \"Idle\", \"states\": [ "
	"{ \"name\": \"Idle\", \"clip\": \"Idle\" }, "
	"{ \"name\": \"Move\", \"x\": \"speed\", \"points\": [ { \"clip\": \"Walk\", \"x\": 1.4 }, { \"clip\": \"Run\", \"x\": 4 } ] }, "
	"{ \"name\": \"Jump\", \"clip\": \"Aim\", \"loop\": false }, "
	"{ \"name\": \"Die\", \"clip\": \"Die\", \"loop\": false } ], "
	"\"transitions\": [ "
	"{ \"from\": \"any\", \"to\": \"Die\", \"when\": [ { \"parameter\": \"dead\", \"test\": \"set\" } ], \"blend\": 0.2 }, "
	"{ \"from\": \"Idle\", \"to\": \"Move\", \"when\": [ { \"parameter\": \"speed\", \"test\": \"above\", \"value\": 0.1 } ], \"blend\": 0.25 }, "
	"{ \"from\": \"Move\", \"to\": \"Idle\", \"when\": [ { \"parameter\": \"speed\", \"test\": \"below\", \"value\": 0.1 } ], \"blend\": 0.25 }, "
	"{ \"from\": \"any\", \"to\": \"Jump\", \"when\": [ { \"parameter\": \"jump\", \"test\": \"set\" }, { \"parameter\": \"dead\", \"test\": \"unset\" } ], \"blend\": 0.1 }, "
	"{ \"from\": \"Jump\", \"to\": \"Idle\", \"exit\": 0.9, \"blend\": 0.2 } ] } ], "
	"\"events\": [ { \"clip\": \"Walk\", \"time\": 0, \"name\": \"step_left\" }, { \"clip\": \"Walk\", \"time\": 0.5, \"name\": \"step_right\" } ] }";

constinit const char* const tests::animator_layered_machine =
	"{ \"parameters\": [ { \"name\": \"aim\", \"value\": 1 } ], "
	"\"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Walk\", \"clip\": \"Walk\" } ] }, "
	"{ \"name\": \"Upper\", \"mask\": [ \"Spine\" ], \"weight_parameter\": \"aim\", \"states\": [ { \"name\": \"Aim\", \"clip\": \"Aim\" } ] } ] }";

const animation::shelf_model* tests::animator_shelf ( check& report, const char* machine, stock::text& root ) {

	if ( !report.expect ( os::folder_temp_make ( "lathe-animator", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return nullptr;

	stock::list < uint8_t > file;

	figure_humanoid ( file );
	os::file_replace ( stock::path_join ( root, "hero.glb" ), file.data ( ), file.count ( ) );

	if ( machine )
		os::file_replace ( stock::path_join ( root, "hero.machine" ), reinterpret_cast < const uint8_t* > ( machine ), stock::text ( machine ).size ( ) );

	animation::shelf_open ( root );

	const animation::shelf_model* model = animation::shelf_model_find ( "hero.glb" );

	if ( !report.expect ( model && !model->failed, model && !model->problem.empty ( ) ? model->problem.get ( ) : "the generated humanoid loads into the animation shelf" ) )
		return nullptr;

	return model;

}

world::entity tests::animator_hero ( world::world& in, const double* place, bool machine, const char* clip ) {

	world::entity made = world::world_create ( in );
	world::store_handle model_path;
	world::store_handle machine_path;
	world::store_handle clip_name;
	const float speed = 1.0f;
	const float fade = 0.25f;

	stock::bytes_copy ( world::world_add ( in, made, in.types.position ), place, 24 );
	world::world_add ( in, made, in.types.rotation );
	world::store_text_set ( in.data, model_path, "hero.glb" );
	stock::bytes_copy ( world::world_add ( in, made, in.types.model_3d ), &model_path, 8 );
	world::world_add ( in, made, in.types.skeleton_3d );

	uint8_t* animator = world::world_add ( in, made, in.types.animator_3d );

	if ( machine ) {

		world::store_text_set ( in.data, machine_path, "hero.machine" );
		stock::bytes_copy ( animator, &machine_path, 8 );

	}

	if ( clip ) {

		world::store_text_set ( in.data, clip_name, clip );
		stock::bytes_copy ( animator + 8, &clip_name, 8 );

	}

	stock::bytes_copy ( animator + 28, &speed, 4 );
	stock::bytes_copy ( animator + 36, &fade, 4 );
	animator [ 44 ] = 1;
	animator [ 45 ] = 1;

	return made;

}

bool tests::animator_stage_open ( check& report, animator_stage& stage, const char* machine, const char* clip ) {

	const double step [ 2 ] = { ANIMATOR_TEST_STEP, 0.0 };
	const double place [ 3 ] = { };

	stage.model = animator_shelf ( report, machine, stage.root );

	if ( !stage.model )
		return false;

	world::world_start ( stage.game );
	play::animating_add ( stage.plan );
	world::schedule_build ( stage.plan );
	stock::bytes_copy ( world::resource_add ( stage.game, stage.game.types.tick ), step, 16 );
	stage.hero = animator_hero ( stage.game, place, machine != nullptr, clip );

	return true;

}
void tests::animator_stage_close ( animator_stage& stage ) {

	animation::shelf_close ( );

	if ( !stage.root.empty ( ) )
		os::folder_remove_tree ( stage.root );

}

void tests::animator_ticks ( animator_stage& stage, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		world::schedule_run_phase ( stage.plan, stage.game, world::phase::TICK, nullptr );
		world::events_advance ( stage.game );

		int32_t heard = 0;
		const uint8_t* events = world::events_read ( stage.game, stage.game.types.animation_event_3d, heard );

		for ( int32_t e = 0; e < heard; e++ )
			stock::bytes_copy ( &stage.last_key, events + e * TYPES_ANIMATION_EVENT_3D_SIZE + 12, 4 );

		stage.heard += heard;

	}

}

void tests::animator_pose ( animator_stage& stage, animation::pose& out ) {

	play::characters_pose_read ( stage.game, stage.hero, stage.model->bones, out );

}

void tests::animator_set ( animator_stage& stage, const char* name, float value ) {

	animation::animator_input input;

	play::characters_input_read ( stage.game, world::world_read ( stage.game, stage.hero, stage.game.types.animator_3d ), input );
	animation::animators_value_set ( input, animation::machines_key ( name ), value );
	play::characters_input_write ( stage.game, stage.hero, input );

}

float tests::animator_get ( animator_stage& stage, const char* name ) {

	animation::animator_input input;
	uint32_t key = animation::machines_key ( name );

	play::characters_input_read ( stage.game, world::world_read ( stage.game, stage.hero, stage.game.types.animator_3d ), input );

	for ( int32_t i = 0; i < ANIMATORS_KEYS; i++ )
		if ( input.keys [ i ] == key )
			return input.values [ i ];

	return -1.0f;

}

bool tests::animator_layer ( animator_stage& stage, int32_t layer, animation::animator_layer& out ) {

	const uint8_t* cell = world::world_read ( stage.game, stage.hero, stage.game.types.animator_3d );
	world::store_handle handle;
	animation::animator_run run;

	stock::bytes_copy ( &handle, cell + TYPES_ANIMATOR_3D_STATE, 8 );

	if ( !animation::animators_run_read ( world::store_bytes ( stage.game.data, handle ), world::store_size ( stage.game.data, handle ), run ) || layer >= run.layers.count ( ) )
		return false;

	out = run.layers [ layer ];

	return true;

}

float tests::animator_angle ( stock::quaternion turn ) {

	return 2.0f * stock::acos ( stock::min ( stock::abs ( turn.w ) / stock::max ( stock::length ( turn ), 0.000001f ), 1.0f ) );

}

float tests::animator_turn_gap ( stock::quaternion a, stock::quaternion b ) {

	const float one [ 4 ] = { a.x, a.y, a.z, a.w };
	const float other [ 4 ] = { b.x, b.y, b.z, b.w };

	return animation::packing_gap ( MODEL_TURN, one, other, 4 );

}

uint64_t tests::animator_hash ( animator_stage& stage ) {

	const uint8_t* skeleton = world::world_read ( stage.game, stage.hero, stage.game.types.skeleton_3d );
	const uint8_t* animator = world::world_read ( stage.game, stage.hero, stage.game.types.animator_3d );
	world::store_handle pose;
	world::store_handle run;
	uint64_t hash = 14695981039346656037ull;
	stock::list < uint8_t > bytes;

	stock::bytes_copy ( &pose, skeleton, 8 );
	stock::bytes_copy ( &run, animator + TYPES_ANIMATOR_3D_STATE, 8 );
	bytes.add ( world::store_bytes ( stage.game.data, pose ), world::store_size ( stage.game.data, pose ) );
	bytes.add ( skeleton + TYPES_SKELETON_3D_JOINTS, TYPES_SKELETON_3D_SIZE - TYPES_SKELETON_3D_JOINTS );
	bytes.add ( world::store_bytes ( stage.game.data, run ), world::store_size ( stage.game.data, run ) );
	bytes.add ( animator + 24, TYPES_ANIMATOR_3D_STATE - 24 );
	bytes.add ( world::world_read ( stage.game, stage.hero, stage.game.types.position ), 24 );

	for ( uint8_t one : bytes ) {

		hash ^= one;
		hash *= 1099511628211ull;

	}

	return hash;

}

void tests::animator_expected ( const animation::shelf_model& model, const char* clip, float time, animation::pose& out ) {

	animation::animators_sample ( model, animation::shelf_clip_find ( model, clip ), time, out );

}

void tests::animators_play_clips_on_the_tick ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::pose posed;
	animation::pose wanted;
	float time = 0.0f;

	report.expect ( stage.model->bones.joints.count ( ) == FIGURE_JOINTS + 1 && stage.model->bones.skinned.count ( ) == FIGURE_JOINTS && stage.model->clips.count ( ) == 8, "the humanoid has 60 skinned joints and its mesh node, and eight clips" );
	animator_ticks ( stage, 15 );
	stock::bytes_copy ( &time, world::world_read ( stage.game, stage.hero, stage.game.types.animator_3d ) + 24, 4 );
	animator_pose ( stage, posed );
	animator_expected ( *stage.model, "Walk", time, wanted );

	stock::quaternion thigh = posed.locals [ FIGURE_THIGH_L ].rotation;
	stock::quaternion swung = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, 0.4f * stock::sin ( stock::pi_float * 0.4f ) );
	stock::writer said;

	said.add ( "fifteen ticks of a sixtieth of a second play a quarter of the walk: time " ).fixed ( time, 6 ).add ( ", the left thigh swung forward by " ).fixed ( animator_angle ( thigh ), 4 ).add ( " radians, as its keys at 0.2 and 0.3 seconds both say" );
	report.expect ( stock::abs ( time - 0.25f ) < 0.00001f && animator_turn_gap ( thigh, swung ) < 0.002f, said.get ( ) );
	report.expect ( animator_turn_gap ( thigh, wanted.locals [ FIGURE_THIGH_L ].rotation ) == 0.0f && posed.locals.count ( ) == stage.model->bones.joints.count ( ), "the pose kept in the scene is the packed clip sampled at the animator's time, joint for joint" );

	const uint8_t* skeleton = world::world_read ( stage.game, stage.hero, stage.game.types.skeleton_3d );
	uint32_t joints = 0;

	stock::bytes_copy ( &joints, skeleton + TYPES_SKELETON_3D_JOINTS, 4 );
	report.expect ( joints == static_cast < uint32_t > ( FIGURE_JOINTS + 1 ), "the skeleton says how many joints its pose holds" );
	animator_ticks ( stage, 60 );
	stock::bytes_copy ( &time, world::world_read ( stage.game, stage.hero, stage.game.types.animator_3d ) + 24, 4 );
	report.expect ( stock::abs ( time - 0.25f ) < 0.0001f, "a looping clip wraps: 75 ticks in, the one second walk is a quarter through again" );

	world::world_write ( stage.game, stage.hero, stage.game.types.animator_3d ) [ 45 ] = 0;
	animator_ticks ( stage, 10 );

	float held = 0.0f;

	stock::bytes_copy ( &held, world::world_read ( stage.game, stage.hero, stage.game.types.animator_3d ) + 24, 4 );
	report.expect ( held == time, "a paused animator keeps its time" );

	stock::list < graphics::mesh_item > items;
	graphics::mesh_item drawn;

	play::characters_drawn ( stage.game, stage.hero, drawn );
	report.expect ( drawn.pose.count ( ) == posed.locals.count ( ) && animator_turn_gap ( drawn.pose [ FIGURE_THIGH_L ].rotation, posed.locals [ FIGURE_THIGH_L ].rotation ) == 0.0f, "the drawer takes the pose from the skeleton, so the graphics card bends the mesh to it" );
	animator_stage_close ( stage );

}

void tests::poses_draw_between_ticks ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::pose before;
	animation::pose now;
	world::smoothing smooth;
	graphics::mesh_item half;
	graphics::mesh_item whole;

	animator_ticks ( stage, 10 );
	animator_pose ( stage, before );
	animator_ticks ( stage, 1 );
	animator_pose ( stage, now );
	smooth.blend = 0.5f;
	stage.game.smooth = &smooth;
	play::characters_drawn ( stage.game, stage.hero, half );
	stage.game.smooth = nullptr;
	play::characters_drawn ( stage.game, stage.hero, whole );
	animation::poses_blend ( before, now, 0.5f, nullptr );

	report.expect ( half.pose.count ( ) == now.locals.count ( ) && animator_turn_gap ( half.pose [ FIGURE_THIGH_L ].rotation, before.locals [ FIGURE_THIGH_L ].rotation ) == 0.0f && animator_turn_gap ( half.pose [ FIGURE_THIGH_L ].rotation, now.locals [ FIGURE_THIGH_L ].rotation ) > 0.0f, "drawn half way between two ticks, a character's pose is half way from the last tick's to this one's" );
	report.expect ( animator_turn_gap ( whole.pose [ FIGURE_THIGH_L ].rotation, now.locals [ FIGURE_THIGH_L ].rotation ) == 0.0f, "and drawn without smoothing it is this tick's" );
	animator_stage_close ( stage );

}

void tests::animators_fade_between_clips ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) ) {

		animator_stage_close ( stage );

		return;

	}

	const float fade = 0.5f;
	world::store_handle next;
	animation::pose posed;
	animation::pose walk;
	animation::pose run;

	animator_ticks ( stage, 6 );
	world::store_text_set ( stage.game.data, next, "Run" );

	uint8_t* animator = world::world_write ( stage.game, stage.hero, stage.game.types.animator_3d );

	stock::bytes_copy ( animator + 16, &next, 8 );
	stock::bytes_copy ( animator + 36, &fade, 4 );
	animator_ticks ( stage, 15 );

	float time = 0.0f;
	float next_time = 0.0f;
	float faded = 0.0f;

	animator = world::world_write ( stage.game, stage.hero, stage.game.types.animator_3d );
	stock::bytes_copy ( &time, animator + 24, 4 );
	stock::bytes_copy ( &next_time, animator + 32, 4 );
	stock::bytes_copy ( &faded, animator + 40, 4 );
	animator_pose ( stage, posed );
	animator_expected ( *stage.model, "Walk", time, walk );
	animator_expected ( *stage.model, "Run", next_time, run );
	animation::poses_blend ( walk, run, faded / fade, nullptr );

	stock::writer said;

	said.add ( "half way through a half second fade the pose is half the walk and half the run: " ).fixed ( faded, 4 ).add ( " seconds faded, the thighs " ).fixed ( animator_turn_gap ( posed.locals [ FIGURE_THIGH_L ].rotation, walk.locals [ FIGURE_THIGH_L ].rotation ), 6 ).add ( " radians from the blend" );
	report.expect ( stock::abs ( faded - 0.25f ) < 0.0001f && stock::abs ( next_time - 0.25f ) < 0.0001f && animator_turn_gap ( posed.locals [ FIGURE_THIGH_L ].rotation, walk.locals [ FIGURE_THIGH_L ].rotation ) < 0.00001f, said.get ( ) );
	animator_ticks ( stage, 16 );
	animator = world::world_write ( stage.game, stage.hero, stage.game.types.animator_3d );

	world::store_handle clip;
	world::store_handle after;

	stock::bytes_copy ( &clip, animator + 8, 8 );
	stock::bytes_copy ( &after, animator + 16, 8 );

	const char* playing = world::store_text ( stage.game.data, clip );
	const char* waiting = world::store_text ( stage.game.data, after );

	report.expect ( playing && stock::text ( playing ) == "Run" && ( !waiting || !waiting [ 0 ] ), "when the fade is done the run is the clip and nothing waits" );
	animator_stage_close ( stage );

}

void tests::state_machines_take_transitions_over_ticks ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, animator_test_machine, nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::animator_layer layer;

	animator_ticks ( stage, 5 );
	report.expect ( animator_layer ( stage, 0, layer ) && layer.state == 0 && layer.previous == MACHINES_NONE, "the machine starts in Idle" );
	animator_set ( stage, "speed", 2.0f );
	animator_ticks ( stage, 1 );
	report.expect ( animator_layer ( stage, 0, layer ) && layer.state == 1 && layer.previous == 0 && stock::abs ( layer.faded - static_cast < float > ( ANIMATOR_TEST_STEP ) ) < 0.000001f, "the tick after speed goes above 0.1 it moves to Move, fading from Idle" );
	animator_ticks ( stage, 15 );
	report.expect ( animator_layer ( stage, 0, layer ) && layer.state == 1 && layer.previous == MACHINES_NONE, "after the quarter second blend Idle is gone" );
	animator_set ( stage, "jump", 1.0f );
	animator_ticks ( stage, 1 );
	report.expect ( animator_layer ( stage, 0, layer ) && layer.state == 2 && animator_get ( stage, "jump" ) == 0.0f, "a trigger takes the transition from anywhere and is used up" );

	int32_t ticks = 0;

	while ( ticks < 120 && animator_layer ( stage, 0, layer ) && layer.state == 2 ) {

		animator_ticks ( stage, 1 );
		ticks++;

	}

	stock::writer said;

	said.add ( "the one second jump leaves for Idle at 0.9 of its cycle: after " ).number ( ticks ).add ( " ticks" );
	report.expect ( layer.state == 0 && ticks >= 53 && ticks <= 55, said.get ( ) );
	animator_set ( stage, "dead", 1.0f );
	animator_ticks ( stage, 1 );
	report.expect ( animator_layer ( stage, 0, layer ) && layer.state == 3, "dying is taken from anywhere" );
	animator_set ( stage, "jump", 1.0f );
	animator_ticks ( stage, 30 );
	report.expect ( animator_layer ( stage, 0, layer ) && layer.state == 3 && animator_get ( stage, "jump" ) == 1.0f, "and a jump whose conditions say not while dead is not taken, nor its trigger used" );
	animator_stage_close ( stage );

}

void tests::state_machines_read_write_and_refuse ( check& report ) {

	animation::machine made;
	animation::machine again;
	stock::text why;
	stock::text written;

	if ( !report.expect ( animation::machines_read ( animator_test_machine, stock::text ( animator_test_machine ).size ( ), made, why ), why.empty ( ) ? "the test machine is read" : why.get ( ) ) )
		return;

	report.expect ( made.parameters.count ( ) == 3 && made.parameters [ 1 ].kind == animation::machine_value::TRIGGER && made.layers.count ( ) == 1 && made.layers [ 0 ].states.count ( ) == 4 && made.layers [ 0 ].transitions.count ( ) == 5 && made.events.count ( ) == 2, "its parameters, states, transitions and events are read" );
	report.expect ( made.layers [ 0 ].states [ 1 ].points.count ( ) == 2 && made.layers [ 0 ].states [ 1 ].x == 0 && made.layers [ 0 ].transitions [ 0 ].from == MACHINES_ANY && made.layers [ 0 ].transitions [ 4 ].exit == 0.9f, "a spread keeps its points and its parameter, as do a transition from anywhere and one that waits for part of the cycle" );
	animation::machines_write ( made, written );
	report.expect ( animation::machines_read ( written.get ( ), written.size ( ), again, why ) && again.layers [ 0 ].transitions.count ( ) == 5 && again.layers [ 0 ].states [ 2 ].loop == false && again.events [ 1 ].time == 0.5f && again.root == "Hips", "written out and read again it is the same machine" );

	bool apart = true;

	for ( int32_t a = 0; a < 4; a++ )
		for ( int32_t b = a + 1; b < 4; b++ )
			apart = apart && ( made.layers [ 0 ].states [ a ].place [ 0 ] != made.layers [ 0 ].states [ b ].place [ 0 ] || made.layers [ 0 ].states [ a ].place [ 1 ] != made.layers [ 0 ].states [ b ].place [ 1 ] );

	report.expect ( apart, "states written without a place in the graph are laid out side by side" );

	const char* broken [ 5 ] = {
		"{ \"parameters\": [ { \"name\": \"a\" }, { \"name\": \"a\" } ], \"layers\": [ ] }",
		"{ \"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Idle\", \"clip\": \"Idle\" } ], \"transitions\": [ { \"from\": \"Idle\", \"to\": \"Gone\" } ] } ] }",
		"{ \"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Idle\" } ] } ] }",
		"{ \"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Idle\", \"clip\": \"Idle\" } ], \"transitions\": [ { \"from\": \"Idle\", \"to\": \"Idle\", \"when\": [ { \"parameter\": \"nope\" } ] } ] } ] }",
		"{ \"layers\": [ { \"name\": \"Base\", \"states\": [ { \"name\": \"Idle\", \"clip\": \"Idle\" } ], \"transitions\": [ { \"from\": \"Idle\", \"to\": \"Idle\", \"blend\": -1 } ] } ] }"
	};
	const char* reasons [ 5 ] = { "two parameters", "no such state", "plays no clip", "no parameter", "blend below zero" };

	for ( int32_t b = 0; b < 5; b++ ) {

		bool refused = !animation::machines_read ( broken [ b ], stock::text ( broken [ b ] ).size ( ), again, why ) && why.find ( reasons [ b ] ) >= 0;

		report.expect ( refused, stock::writer ( ).add ( "a machine with " ).add ( reasons [ b ] ).add ( " is refused with the reason: " ).add ( why ).get ( ) );

	}

}

void tests::spreads_weigh_their_points ( check& report ) {

	animation::machine_state line;
	animation::machine_state plane;
	const float spots [ 4 ] [ 2 ] = { { 0.0f, 1.0f }, { 0.0f, -1.0f }, { 1.0f, 0.0f }, { -1.0f, 0.0f } };
	float weights [ MACHINES_POINTS_MOST ] = { };

	for ( int32_t p = 0; p < 3; p++ ) {

		animation::machine_point one;

		one.x = static_cast < float > ( p ) * 2.0f;
		line.points.push ( one );

	}

	line.x = 0;
	animation::spaces_weights ( line, 3.0f, 0.0f, weights );
	report.expect ( weights [ 0 ] == 0.0f && weights [ 1 ] == 0.5f && weights [ 2 ] == 0.5f, "a line of points at 0, 2 and 4 weighs 3 half to each of 2 and 4" );
	animation::spaces_weights ( line, -1.0f, 0.0f, weights );
	report.expect ( weights [ 0 ] == 1.0f && weights [ 1 ] == 0.0f, "and below its first point takes all of the first" );
	animation::spaces_weights ( line, 9.0f, 0.0f, weights );
	report.expect ( weights [ 2 ] == 1.0f && weights [ 0 ] == 0.0f, "and past its last all of the last" );

	for ( int32_t p = 0; p < 4; p++ ) {

		animation::machine_point one;

		one.x = spots [ p ] [ 0 ];
		one.y = spots [ p ] [ 1 ];
		plane.points.push ( one );

	}

	plane.x = 0;
	plane.y = 1;
	animation::spaces_weights ( plane, 0.0f, 1.0f, weights );
	report.expect ( weights [ 0 ] == 1.0f && weights [ 1 ] == 0.0f && weights [ 2 ] == 0.0f && weights [ 3 ] == 0.0f, "on a point of the plane its clip plays alone" );
	animation::spaces_weights ( plane, 0.0f, 0.0f, weights );
	report.expect ( weights [ 0 ] == 0.25f && weights [ 1 ] == 0.25f && weights [ 2 ] == 0.25f && weights [ 3 ] == 0.25f, "in the middle of four points around it all four weigh a quarter" );
	animation::spaces_weights ( plane, 0.0f, 0.5f, weights );
	report.expect ( stock::abs ( weights [ 0 ] - 0.5f ) < 0.000001f && stock::abs ( weights [ 1 ] - 1.0f / 6.0f ) < 0.000001f && stock::abs ( weights [ 2 ] - 1.0f / 6.0f ) < 0.000001f, "half way up, by gradient bands, ahead weighs 0.75 over 1.5 and the other three 0.25 over 1.5 each" );

}

void tests::layers_mask_and_add_over_the_base ( check& report ) {

	animation::machine made;
	stock::text why;
	stock::text added;

	animation::machines_read ( animator_layered_machine, stock::text ( animator_layered_machine ).size ( ), made, why );
	made.layers [ 1 ].additive = true;
	animation::machines_write ( made, added );

	for ( int32_t round = 0; round < 3; round++ ) {

		animator_stage stage;

		if ( !animator_stage_open ( report, stage, round == 1 ? added.get ( ) : animator_layered_machine, nullptr ) ) {

			animator_stage_close ( stage );

			return;

		}

		if ( round == 2 )
			animator_set ( stage, "aim", 0.5f );

		animator_ticks ( stage, 12 );

		animation::pose posed;
		animation::pose walk;
		animation::pose aim;
		animation::animator_layer base;

		animator_layer ( stage, 0, base );
		animator_pose ( stage, posed );
		animator_expected ( *stage.model, "Walk", base.phase * FIGURE_WALK_LENGTH, walk );
		animator_expected ( *stage.model, "Aim", 0.0f, aim );

		stock::quaternion arm = posed.locals [ FIGURE_ARM_L ].rotation;
		stock::quaternion wanted = round == 0 ? aim.locals [ FIGURE_ARM_L ].rotation : round == 1 ? stock::normalize ( aim.locals [ FIGURE_ARM_L ].rotation * walk.locals [ FIGURE_ARM_L ].rotation ) : stock::nlerp ( walk.locals [ FIGURE_ARM_L ].rotation, aim.locals [ FIGURE_ARM_L ].rotation, 0.5f );
		bool legs = animator_turn_gap ( posed.locals [ FIGURE_THIGH_L ].rotation, walk.locals [ FIGURE_THIGH_L ].rotation ) == 0.0f;
		const char* said [ 3 ] = {
			"an upper body layer masked to the spine puts the aiming arm over the walk and leaves the legs walking",
			"an additive upper layer adds the aim's turn from rest to the walking arm, and the legs still walk",
			"a layer weighted half by its parameter blends the arm half way from the walk to the aim"
		};

		report.expect ( legs && animator_turn_gap ( arm, wanted ) < 0.00001f, said [ round ] );
		animator_stage_close ( stage );

	}

}

void tests::blended_foot_cycles_stay_in_step ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, animator_test_machine, nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::animator_layer layer;
	animation::pose posed;
	float speed = ( FIGURE_WALK_SPEED + FIGURE_RUN_SPEED ) * 0.5f;

	animator_set ( stage, "speed", speed );
	animator_ticks ( stage, 1 );
	animator_layer ( stage, 0, layer );

	float start = layer.phase;

	animator_ticks ( stage, 23 );
	animator_layer ( stage, 0, layer );
	animator_pose ( stage, posed );

	float cycle = ( FIGURE_WALK_LENGTH + FIGURE_RUN_LENGTH ) * 0.5f;
	float wanted = stock::wrap ( start + 23.0f * static_cast < float > ( ANIMATOR_TEST_STEP ) / cycle, 0.0f, 1.0f );
	float thigh = animator_angle ( posed.locals [ FIGURE_THIGH_L ].rotation );
	stock::writer said;

	said.add ( "half way between the walk and the run both clips share one phase, moving by the tick over their mean length of 0.8 s: phase " ).fixed ( layer.phase, 5 ).add ( " against " ).fixed ( wanted, 5 ).add ( ", and at half a cycle both feet pass under the hips: the left thigh is " ).fixed ( thigh, 4 ).add ( " radians from straight" );
	report.expect ( stock::abs ( layer.phase - wanted ) < 0.00001f && stock::abs ( layer.phase - 0.5f ) < 0.03f && thigh < 0.08f, said.get ( ) );
	animator_stage_close ( stage );

}

void tests::root_motion_moves_the_entity ( check& report ) {

	for ( int32_t round = 0; round < 2; round++ ) {

		animator_stage stage;

		if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) ) {

			animator_stage_close ( stage );

			return;

		}

		if ( round == 1 ) {

			stock::quaternion turned = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::half_pi_float );

			stock::bytes_copy ( world::world_write ( stage.game, stage.hero, stage.game.types.rotation ), &turned, 16 );

		}

		world::world_write ( stage.game, stage.hero, stage.game.types.animator_3d ) [ 46 ] = 1;
		animator_ticks ( stage, 90 );

		stock::vector3d place;
		animation::pose posed;

		stock::bytes_copy ( &place, world::world_read ( stage.game, stage.hero, stage.game.types.position ), 24 );
		animator_pose ( stage, posed );

		stock::writer said;
		double along = round == 0 ? place.z : place.x;
		double aside = round == 0 ? place.x : place.z;

		said.add ( round == 0 ? "a second and a half of a 1.4 m/s walk with root motion moves the entity 2.1 m forward: " : "turned a quarter about Y it walks along +X instead: " ).fixed ( along, 4 ).add ( " m, " ).fixed ( aside, 4 ).add ( " aside" );
		report.expect ( stock::abs ( along - 2.1 ) < 0.01 && stock::abs ( aside ) < 0.001, said.get ( ) );

		if ( round == 0 )
			report.expect ( stock::abs ( posed.locals [ FIGURE_HIPS ].position.z ) < 0.00001f && posed.locals [ FIGURE_HIPS ].position.y > 0.9f, "and the hips stay over the entity, keeping their bob" );

		animator_stage_close ( stage );

	}

}

void tests::animator_events_reach_game_systems ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, animator_test_machine, nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	animator_set ( stage, "speed", FIGURE_WALK_SPEED );
	animator_ticks ( stage, 120 );

	stock::writer said;

	said.add ( "two seconds of walking hear the walk's two footsteps a cycle: " ).number ( stage.heard ).add ( " events" );
	report.expect ( stage.heard >= 3 && stage.heard <= 5 && ( stage.last_key == lathe::event_key ( "step_left" ) || stage.last_key == lathe::event_key ( "step_right" ) ), said.get ( ) );
	animator_stage_close ( stage );

}

void tests::animators_give_the_same_bits_every_run ( check& report ) {

	uint64_t hashes [ 2 ] = { };

	for ( int32_t round = 0; round < 2; round++ ) {

		animator_stage stage;

		if ( !animator_stage_open ( report, stage, animator_test_machine, nullptr ) ) {

			animator_stage_close ( stage );

			return;

		}

		world::world_write ( stage.game, stage.hero, stage.game.types.animator_3d ) [ 46 ] = 1;

		for ( int32_t tick = 0; tick < 300; tick++ ) {

			if ( tick == 20 )
				animator_set ( stage, "speed", 1.0f );

			if ( tick == 90 )
				animator_set ( stage, "speed", 3.3f );

			if ( tick == 150 )
				animator_set ( stage, "jump", 1.0f );

			if ( tick == 260 )
				animator_set ( stage, "dead", 1.0f );

			animator_ticks ( stage, 1 );

		}

		hashes [ round ] = animator_hash ( stage );
		animator_stage_close ( stage );

	}

	stock::writer said;

	said.add ( "300 ticks of walking, running, jumping and dying with root motion give the same pose, animator and place bits each run: " ).hex ( hashes [ 0 ], 16 );
	report.expect ( hashes [ 0 ] == hashes [ 1 ], said.get ( ) );
	said.clear ( );
	said.add ( "and the same bits on every system and build, " ).hex ( hashes [ 0 ], 16 );
	report.expect ( hashes [ 0 ] == ANIMATOR_TEST_HASH, said.get ( ) );

}

void tests::snapshots_rewind_animators ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, animator_test_machine, nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	world::snapshot kept;

	animator_set ( stage, "speed", 2.0f );
	animator_ticks ( stage, 50 );
	world::snapshot_take ( stage.game, kept );
	animator_set ( stage, "jump", 1.0f );
	animator_ticks ( stage, 50 );

	uint64_t first = world::snapshot_hash ( stage.game );

	report.expect ( world::snapshot_restore ( stage.game, kept ), "the world goes back to tick 50" );
	animator_set ( stage, "jump", 1.0f );
	animator_ticks ( stage, 50 );
	report.expect ( world::snapshot_hash ( stage.game ) == first, "and running the same ticks again gives the same animators, poses and places" );
	animator_stage_close ( stage );

}

void tests::animators_go_on_after_a_speed_that_is_no_number ( check& report ) {

	const float speeds [ 3 ] = { stock::float_nan, stock::float_infinity, 3e38f };
	animation::machine made;
	stock::text why;
	stock::text fast;

	animation::machines_read ( animator_test_machine, stock::text ( animator_test_machine ).size ( ), made, why );
	made.layers [ 0 ].states [ 0 ].speed = 1000.0f;
	animation::machines_write ( made, fast );

	for ( int32_t round = 0; round < 6; round++ ) {

		bool machine = round >= 3;
		animator_stage stage;

		if ( !animator_stage_open ( report, stage, machine ? fast.get ( ) : nullptr, machine ? nullptr : "Walk" ) ) {

			animator_stage_close ( stage );

			return;

		}

		float reached [ 2 ] = { };

		for ( int32_t part = 0; part < 2; part++ ) {

			float speed = part == 0 ? speeds [ round % 3 ] : machine ? 0.001f : 1.0f;
			animation::animator_layer layer;

			stock::bytes_copy ( world::world_write ( stage.game, stage.hero, stage.game.types.animator_3d ) + 28, &speed, 4 );
			animator_ticks ( stage, 5 );
			stock::bytes_copy ( &reached [ part ], world::world_read ( stage.game, stage.hero, stage.game.types.animator_3d ) + 24, 4 );

			if ( machine && report.expect ( animator_layer ( stage, 0, layer ), "the machine keeps its place" ) )
				reached [ part ] = layer.phase;

		}

		stock::writer said;

		said.add ( machine ? "a machine" : "a clip" ).add ( " told to play at a speed of " ).real ( speeds [ round % 3 ] ).add ( " stands at " ).real ( reached [ 0 ] ).add ( ", and at " ).real ( reached [ 1 ] ).add ( " once the speed is right again" );
		report.expect ( stock::is_finite ( reached [ 0 ] ) && stock::is_finite ( reached [ 1 ] ) && reached [ 0 ] != reached [ 1 ], said.get ( ) );
		animator_stage_close ( stage );

	}

	animation::animator_input input;

	made.parameters [ 0 ].value = 1.5f;
	animation::animators_value_set ( input, made.parameters [ 0 ].key, stock::float_nan );
	report.expect ( animation::animators_value ( input, made, 0 ) == 1.5f, "a parameter set to something that is no number keeps the machine's own value" );

}

void tests::skeletal_types_match_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::skeleton_3d skeleton;
	lathe::animator_3d animator;
	lathe::animation_event_3d heard;
	lathe::ik_3d reach;
	lathe::feet_3d feet;
	lathe::ragdoll_3d doll;
	lathe::hit_3d shot;
	lathe::sway_3d sway;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const int32_t types [ 8 ] = { game.types.skeleton_3d, game.types.animator_3d, game.types.animation_event_3d, game.types.ik_3d, game.types.feet_3d, game.types.ragdoll_3d, game.types.hit_3d, game.types.sway_3d };
	const void* looks [ 8 ] = { &skeleton, &animator, &heard, &reach, &feet, &doll, &shot, &sway };
	const int32_t sizes [ 8 ] = { static_cast < int32_t > ( sizeof ( skeleton ) ), static_cast < int32_t > ( sizeof ( animator ) ), static_cast < int32_t > ( sizeof ( heard ) ), static_cast < int32_t > ( sizeof ( reach ) ), static_cast < int32_t > ( sizeof ( feet ) ), static_cast < int32_t > ( sizeof ( doll ) ), static_cast < int32_t > ( sizeof ( shot ) ), static_cast < int32_t > ( sizeof ( sway ) ) };

	for ( int32_t t = 0; t < 8; t++ ) {

		const world::type_record* record = world::types_at ( game.types, types [ t ] );
		bool same = record && record->size == sizes [ t ];
		int32_t found = record ? code::model_find_type ( mirror, stock::text ( stock::writer ( ).add ( "lathe::" ).add ( record->name ).get ( ) ), stock::text ( ) ) : MODEL_NONE;
		bool mirrored = found >= 0 && mirror.types [ found ].builtin && mirror.types [ found ].fields.count ( ) == record->fields.count ( );

		for ( int32_t f = 0; same && f < record->fields.count ( ); f++ ) {

			const world::field_record& field = record->fields [ f ];
			int32_t bytes = world::field_bytes ( game.types, field );

			same = field.kind == world::field_kind::ENTITY || field.kind == world::field_kind::TEXT || field.kind == world::field_kind::BUFFER || stock::bytes_equal ( record->defaults.data ( ) + field.offset, static_cast < const uint8_t* > ( looks [ t ] ) + field.offset, bytes );
			mirrored = mirrored && mirror.types [ found ].fields [ f ].name == field.name && mirror.types [ found ].fields [ f ].count == field.count;

		}

		report.expect ( same, stock::writer ( ).add ( record ? record->name.get ( ) : "a type" ).add ( " has the SDK's size and defaults" ).get ( ) );
		report.expect ( mirrored, stock::writer ( ).add ( record ? record->name.get ( ) : "a type" ).add ( " is in the reflection mirror with its fields" ).get ( ) );

	}

	report.expect ( __builtin_offsetof ( lathe::animator_3d, values ) == 112 && __builtin_offsetof ( lathe::animator_3d, state ) == TYPES_ANIMATOR_3D_STATE && __builtin_offsetof ( lathe::skeleton_3d, moved ) == TYPES_SKELETON_3D_MOVED && __builtin_offsetof ( lathe::skeleton_3d, joints ) == TYPES_SKELETON_3D_JOINTS && __builtin_offsetof ( lathe::animation_event_3d, time ) == 16 && __builtin_offsetof ( lathe::ik_3d, order ) == TYPES_IK_3D_ORDER && __builtin_offsetof ( lathe::ik_3d, joint ) == 8 && __builtin_offsetof ( lathe::feet_3d, hips ) == 48 && __builtin_offsetof ( lathe::ragdoll_3d, reaction ) == 56 && __builtin_offsetof ( lathe::hit_3d, impulse ) == 20 && __builtin_offsetof ( lathe::sway_3d, order ) == TYPES_SWAY_3D_ORDER && __builtin_offsetof ( lathe::sway_3d, state ) == TYPES_SWAY_3D_STATE, "fields sit where the engine keeps them" );

	animation::animator_input input;

	animator.set ( "speed", 2.5f );
	animator.fire ( "jump" );
	stock::bytes_copy ( input.keys, animator.keys, sizeof ( animator.keys ) );
	stock::bytes_copy ( input.values, animator.values, sizeof ( animator.values ) );

	animation::machine made;
	stock::text why;

	animation::machines_read ( animator_test_machine, stock::text ( animator_test_machine ).size ( ), made, why );
	report.expect ( animation::animators_value ( input, made, 0 ) == 2.5f && animation::animators_value ( input, made, 1 ) == 1.0f && animation::animators_value ( input, made, 2 ) == 0.0f && animator.get ( "speed" ) == 2.5f, "game code sets parameters by name and the engine finds them by the same key" );

}

void tests::animator_tests ( suite& into ) {

	into.add ( "animators_play_clips_on_the_tick", animators_play_clips_on_the_tick );
	into.add ( "poses_draw_between_ticks", poses_draw_between_ticks );
	into.add ( "animators_fade_between_clips", animators_fade_between_clips );
	into.add ( "state_machines_take_transitions_over_ticks", state_machines_take_transitions_over_ticks );
	into.add ( "state_machines_read_write_and_refuse", state_machines_read_write_and_refuse );
	into.add ( "spreads_weigh_their_points", spreads_weigh_their_points );
	into.add ( "layers_mask_and_add_over_the_base", layers_mask_and_add_over_the_base );
	into.add ( "blended_foot_cycles_stay_in_step", blended_foot_cycles_stay_in_step );
	into.add ( "root_motion_moves_the_entity", root_motion_moves_the_entity );
	into.add ( "animator_events_reach_game_systems", animator_events_reach_game_systems );
	into.add ( "animators_give_the_same_bits_every_run", animators_give_the_same_bits_every_run );
	into.add ( "snapshots_rewind_animators", snapshots_rewind_animators );
	into.add ( "animators_go_on_after_a_speed_that_is_no_number", animators_go_on_after_a_speed_that_is_no_number );
	into.add ( "skeletal_types_match_the_sdk", skeletal_types_match_the_sdk );

}