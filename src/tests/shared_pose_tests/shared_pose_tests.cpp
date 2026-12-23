#include "tests/shared_pose_tests/shared_pose_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/gestures_tests/gestures_tests.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "play/animating/animating.h"
#include "play/characters/characters.h"
#include "play/hitting/hitting.h"
#include "net/replication/figures/figures.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/smoothing/smoothing.h"
#include "world/store/store.h"
#include "stock/codecs/packing/packing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::shared_pose_machine =
	"{ \"parameters\": [ { \"name\": \"speed\", \"value\": 0 }, { \"name\": \"aim\", \"value\": 0 }, { \"name\": \"jump\", \"kind\": \"trigger\" } ], \"root\": \"Hips\", "
	"\"layers\": [ { \"name\": \"Base\", \"start\": \"Idle\", \"states\": [ "
	"{ \"name\": \"Idle\", \"clip\": \"Idle\" }, "
	"{ \"name\": \"Move\", \"x\": \"speed\", \"points\": [ { \"clip\": \"Walk\", \"x\": 1.4 }, { \"clip\": \"Run\", \"x\": 4 } ] }, "
	"{ \"name\": \"Jump\", \"clip\": \"Aim\", \"loop\": false } ], "
	"\"transitions\": [ "
	"{ \"from\": \"Idle\", \"to\": \"Move\", \"when\": [ { \"parameter\": \"speed\", \"test\": \"above\", \"value\": 0.1 } ], \"blend\": 0.25 }, "
	"{ \"from\": \"Move\", \"to\": \"Idle\", \"when\": [ { \"parameter\": \"speed\", \"test\": \"below\", \"value\": 0.1 } ], \"blend\": 0.25 }, "
	"{ \"from\": \"any\", \"to\": \"Jump\", \"when\": [ { \"parameter\": \"jump\", \"test\": \"set\" } ], \"blend\": 0.1 }, "
	"{ \"from\": \"Jump\", \"to\": \"Idle\", \"exit\": 0.9, \"blend\": 0.2 } ] }, "
	"{ \"name\": \"Upper\", \"mask\": [ \"Spine\" ], \"additive\": true, \"weight_parameter\": \"aim\", \"states\": [ { \"name\": \"Aim\", \"clip\": \"Aim\" } ] } ] }";

void tests::shared_pose_stand ( animator_stage& stage ) {

	world::store_handle hand;
	world::store_handle left;
	world::store_handle right;
	world::entity goal = world::world_create ( stage.game );
	const float offset [ 3 ] = { 0.5f, 1.2f, 0.6f };
	const float weight = 0.7f;

	world::hierarchy_set_parent ( stage.game, goal, stage.hero, 0 );

	uint8_t* reach = world::world_add ( stage.game, goal, stage.game.types.ik_3d );

	world::store_text_set ( stage.game.data, hand, "Hand L" );
	stock::bytes_copy ( reach + 8, &hand, 8 );
	stock::bytes_copy ( reach + 24, offset, 12 );
	stock::bytes_copy ( reach + 60, &weight, 4 );

	uint8_t* feet = world::world_add ( stage.game, stage.hero, stage.game.types.feet_3d );

	world::store_text_set ( stage.game.data, left, "Foot L" );
	world::store_text_set ( stage.game.data, right, "Foot R" );
	stock::bytes_copy ( feet, &left, 8 );
	stock::bytes_copy ( feet + 8, &right, 8 );
	limbs_box ( stage.game, 0.0f, -0.05f, 0.0f, 20.0f, 0.2f, 0.7f );
	limbs_box ( stage.game, 0.0f, -0.15f, 0.0f, 20.0f, 0.2f, 20.0f );

}

void tests::shared_pose_bytes ( const world::world& in, world::entity one, stock::list < uint8_t >& out ) {

	world::store_handle pose;

	stock::bytes_copy ( &pose, world::world_read ( in, one, in.types.skeleton_3d ), 8 );
	out.clear ( );
	out.add ( world::store_bytes ( in.data, pose ), world::store_size ( in.data, pose ) );

}

void tests::shared_pose_place ( const world::world& from, world::world& into, world::entity one ) {

	stock::bytes_copy ( world::world_write ( into, one, into.types.position ), world::world_read ( from, one, from.types.position ), 24 );
	stock::bytes_copy ( world::world_write ( into, one, into.types.rotation ), world::world_read ( from, one, from.types.rotation ), 16 );

}

void tests::poses_come_from_sent_state_alone ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, shared_pose_machine, nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	world::world other;
	world::snapshot start;
	stock::list < uint8_t > sent;
	stock::list < uint8_t > worked;
	stock::list < animation::hit_capsule > sent_boxes;
	stock::list < animation::hit_capsule > worked_boxes;
	world::smoothing smooth;
	uint64_t hash = 14695981039346656037ull;
	int32_t largest = 0;
	int32_t apart = 0;
	int32_t boxes_apart = 0;
	int32_t refused = 0;

	world::world_write ( stage.game, stage.hero, stage.game.types.animator_3d ) [ 46 ] = 1;
	shared_pose_stand ( stage );
	animator_ticks ( stage, 1 );
	world::world_start ( other );
	world::snapshot_take ( stage.game, start );
	report.expect ( world::snapshot_restore ( other, start ), "a second world starts as a copy of the first" );
	smooth.blend = 0.5f;
	other.smooth = &smooth;

	for ( int32_t tick = 0; tick < SHARED_POSE_TICKS; tick++ ) {

		animator_set ( stage, "speed", tick < 180 ? 2.0f + 2.0f * stock::sin ( static_cast < float > ( tick ) * 0.05f ) : 0.0f );
		animator_set ( stage, "aim", static_cast < float > ( tick % 90 ) / 90.0f );

		if ( tick == 130 )
			animator_set ( stage, "jump", 1.0f );

		animator_ticks ( stage, 1 );
		shared_pose_bytes ( stage.game, stage.hero, sent );

		for ( uint8_t one : sent )
			hash = ( hash ^ one ) * 1099511628211ull;

		if ( tick >= SHARED_POSE_AWAY_FROM && tick < SHARED_POSE_AWAY_TO )
			continue;

		stock::pack_writer state;

		refused += !play::characters_state_write ( stage.game, stage.hero, state );
		state.finish ( );
		largest = stock::max ( largest, state.byte_count ( ) );

		stock::pack_reader reader ( state.bytes.data ( ), state.byte_count ( ) );

		refused += !play::characters_state_read ( other, stage.hero, reader );
		shared_pose_place ( stage.game, other, stage.hero );
		play::animating_repose ( other );
		shared_pose_bytes ( other, stage.hero, worked );
		apart += worked.count ( ) != sent.count ( ) || !stock::bytes_equal ( worked.data ( ), sent.data ( ), sent.count ( ) );
		play::hitting_boxes ( stage.game, stage.hero, sent_boxes );
		play::hitting_boxes ( other, stage.hero, worked_boxes );
		boxes_apart += sent_boxes.empty ( ) || worked_boxes.count ( ) != sent_boxes.count ( );

		for ( int32_t i = 0; i < stock::min ( sent_boxes.count ( ), worked_boxes.count ( ) ); i++ )
			boxes_apart += !stock::near ( sent_boxes [ i ].a, worked_boxes [ i ].a, 0.0f ) || !stock::near ( sent_boxes [ i ].b, worked_boxes [ i ].b, 0.0f );

	}

	stock::writer said;

	said.add ( "a second world given only the state machine's state and where the character stands works out the same pose to the bit on every tick, through a walk, a run, a jump, an aim layer, a reaching hand and feet on a step, and after missing " ).number ( SHARED_POSE_AWAY_TO - SHARED_POSE_AWAY_FROM ).add ( " ticks: " ).number ( apart ).add ( " ticks differ" );
	report.expect ( apart == 0 && refused == 0, said.get ( ) );
	report.expect ( boxes_apart == 0, "and the same hit capsules, though it draws between ticks and the first does not" );
	play::characters_repose ( other );
	shared_pose_bytes ( other, stage.hero, worked );
	report.expect ( !stock::bytes_equal ( worked.data ( ), sent.data ( ), sent.count ( ) ), "and the hand and feet were moved, since without them the pose is another one" );
	said.clear ( );
	said.add ( "the state takes at most " ).number ( largest ).add ( " bytes where the pose takes " ).number ( sent.count ( ) );
	report.expect ( largest > 0 && largest <= SHARED_POSE_STATE_MOST, said.get ( ) );
	said.clear ( );
	said.add ( "the poses of every tick are the same bits on every system and build, " ).hex ( hash, 16 );
	report.expect ( hash == SHARED_POSE_HASH, said.get ( ) );
	animator_stage_close ( stage );

}

void tests::clip_fades_come_from_sent_state_alone ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) ) {

		animator_stage_close ( stage );

		return;

	}

	world::world other;
	world::snapshot start;
	stock::list < uint8_t > sent;
	stock::list < uint8_t > worked;
	int32_t apart = 0;

	animator_ticks ( stage, 1 );
	world::world_start ( other );
	world::snapshot_take ( stage.game, start );
	world::snapshot_restore ( other, start );

	for ( int32_t tick = 0; tick < 60; tick++ ) {

		if ( tick == 20 ) {

			animation::animator_input input;

			play::characters_input_read ( stage.game, world::world_read ( stage.game, stage.hero, stage.game.types.animator_3d ), input );
			input.next = stock::text ( "Run" );
			play::characters_input_write ( stage.game, stage.hero, input );

		}

		animator_ticks ( stage, 1 );

		stock::pack_writer state;

		play::characters_state_write ( stage.game, stage.hero, state );
		state.finish ( );

		stock::pack_reader reader ( state.bytes.data ( ), state.byte_count ( ) );
		bool taken = play::characters_state_read ( other, stage.hero, reader );

		play::animating_repose ( other );
		shared_pose_bytes ( stage.game, stage.hero, sent );
		shared_pose_bytes ( other, stage.hero, worked );
		apart += !taken || worked.count ( ) != sent.count ( ) || !stock::bytes_equal ( worked.data ( ), sent.data ( ), sent.count ( ) );

	}

	report.expect ( apart == 0, "an animator without a state machine, fading from its walk to its run, gives the same pose from its sent state on every tick" );
	animator_stage_close ( stage );

}

bool tests::shared_pose_swing_open ( check& report, animator_stage& stage ) {

	stock::text file = gestures_machine (
		"{ \"name\": \"Swing\", \"sections\": [ { \"name\": \"Raise\", \"clip\": \"Walk\", \"to\": 0.3, \"next\": \"Hold\" }, { \"name\": \"Hold\", \"clip\": \"Aim\", \"to\": 0.2, \"next\": \"Hold\" }, { \"name\": \"Lower\", \"clip\": \"Run\" } ] }, "
		"{ \"name\": \"Wave\", \"mask\": [ \"Spine\" ], \"blend\": 0.2, \"sections\": [ { \"name\": \"All\", \"clip\": \"Strafe Left\" } ] }" );

	if ( animator_stage_open ( report, stage, file.get ( ), nullptr ) )
		return true;

	animator_stage_close ( stage );

	return false;

}

void tests::shared_pose_swing ( animator_stage& stage, int32_t tick ) {

	lathe::gesture_3d run;

	if ( tick == 10 )
		gestures_begin ( stage, "Swing", "" );

	if ( tick == 90 )
		gestures_begin ( stage, "Wave", "" );

	if ( tick == 60 || tick == 120 ) {

		world::cells_read ( stage.game, stage.hero, stage.game.types.gesture_3d, run );

		if ( tick == 60 )
			run.then ( "Lower" );
		else
			run.stop ( );

		world::cells_write ( stage.game, stage.hero, stage.game.types.gesture_3d, run );

	}

	animator_ticks ( stage, 1 );

}

void tests::gestures_come_from_sent_state_alone ( check& report ) {

	animator_stage stage;
	world::world other;
	world::snapshot start;
	stock::list < uint8_t > sent;
	stock::list < uint8_t > worked;
	int32_t apart = 0;
	int32_t refused = 0;
	int32_t moved = 0;
	int32_t idle = 0;
	int32_t most = 0;

	if ( !shared_pose_swing_open ( report, stage ) )
		return;

	animator_ticks ( stage, 1 );
	world::world_start ( other );
	world::snapshot_take ( stage.game, start );
	world::snapshot_restore ( other, start );

	for ( int32_t tick = 0; tick < SHARED_POSE_SWING_TICKS; tick++ ) {

		stock::pack_writer state;

		shared_pose_swing ( stage, tick );
		refused += !play::characters_state_write ( stage.game, stage.hero, state );
		state.finish ( );

		stock::pack_reader reader ( state.bytes.data ( ), state.byte_count ( ) );

		refused += !play::characters_state_read ( other, stage.hero, reader );
		play::animating_repose ( other );
		shared_pose_bytes ( stage.game, stage.hero, sent );
		shared_pose_bytes ( other, stage.hero, worked );
		apart += worked.count ( ) != sent.count ( ) || !stock::bytes_equal ( worked.data ( ), sent.data ( ), sent.count ( ) );
		play::characters_repose ( other );
		shared_pose_bytes ( other, stage.hero, worked );
		moved += !stock::bytes_equal ( worked.data ( ), sent.data ( ), sent.count ( ) );
		idle = tick == 5 ? state.byte_count ( ) : idle;
		most = stock::max ( most, state.byte_count ( ) );

	}

	stock::writer said;

	said.add ( "through a gesture that holds, is let go, gives way to another and is stopped, a second world that is only sent the state has the same pose to the bit: " ).number ( apart ).add ( " ticks differ" );
	report.expect ( apart == 0 && refused == 0, said.get ( ) );
	report.expect ( moved > 80, "while the gestures show in it" );
	said.clear ( );
	said.add ( "a character without one takes " ).number ( idle ).add ( " bytes and one between two at most " ).number ( most );
	report.expect ( most <= SHARED_POSE_STATE_MOST && idle < most, said.get ( ) );
	animator_stage_close ( stage );

}

void tests::gestures_are_sent_when_they_change ( check& report ) {

	animator_stage stage;
	net::figure_run kept;
	net::figure_run far;
	net::figure sent;
	int32_t times = 0;
	int32_t wrong = 0;

	if ( !shared_pose_swing_open ( report, stage ) )
		return;

	for ( int32_t tick = 0; tick < SHARED_POSE_SWING_TICKS; tick++ ) {

		int64_t before = sent.tick;
		play::character_work now;
		play::character_work there;

		shared_pose_swing ( stage, tick );
		net::figures_capture ( stage.game, stage.hero, tick, ANIMATOR_TEST_STEP, kept, sent );
		times += sent.tick != before;
		play::characters_work_read ( stage.game, stage.hero, now );
		wrong += !net::figures_at ( stage.game, stage.hero, sent, static_cast < double > ( tick ), ANIMATOR_TEST_STEP, far, there ) || !net::figures_close ( now, there );

	}

	stock::writer said;

	said.add ( "two gestures over " ).number ( SHARED_POSE_SWING_TICKS ).add ( " ticks are sent " ).number ( times ).add ( " times, and the other side is right on every tick: " ).number ( wrong ).add ( " wrong" );
	report.expect ( times <= 8 && wrong == 0, said.get ( ) );
	animator_stage_close ( stage );

}

void tests::damaged_gestures_are_refused ( check& report ) {

	animator_stage stage;

	if ( !shared_pose_swing_open ( report, stage ) )
		return;

	for ( int32_t tick = 0; tick < 94; tick++ )
		shared_pose_swing ( stage, tick );

	stock::pack_writer state;
	uint64_t before = world::snapshot_hash ( stage.game );
	world::snapshot start;
	int32_t taken = 0;
	int32_t wild = 0;

	play::characters_state_write ( stage.game, stage.hero, state );
	state.finish ( );
	world::snapshot_take ( stage.game, start );
	report.expect ( gestures_run ( stage ).left_gesture != 0, "one gesture is giving way to another" );

	for ( int32_t size = 0; size < state.byte_count ( ); size++ ) {

		stock::pack_reader reader ( state.bytes.data ( ), size );

		taken += play::characters_state_read ( stage.game, stage.hero, reader );

	}

	report.expect ( taken == 0 && world::snapshot_hash ( stage.game ) == before, "its state cut short at any byte is refused and changes nothing" );

	for ( int32_t bit = 0; bit < state.byte_count ( ) * 8; bit++ ) {

		stock::list < uint8_t > wrong = state.bytes;

		wrong [ bit / 8 ] = static_cast < uint8_t > ( wrong [ bit / 8 ] ^ ( 1 << ( bit % 8 ) ) );

		stock::pack_reader reader ( wrong.data ( ), wrong.count ( ) );

		if ( !play::characters_state_read ( stage.game, stage.hero, reader ) ) {

			wild += world::snapshot_hash ( stage.game ) != before;

			continue;

		}

		lathe::gesture_3d run = gestures_run ( stage );

		wild += !stock::is_finite ( run.speed ) || !( run.weight >= 0.0f && run.weight <= 1.0f ) || !( run.time >= 0.0f && run.time <= 2.0f ) || !( run.left_time >= 0.0f && run.left_time <= 2.0f ) || !( run.faded >= 0.0f );
		animator_ticks ( stage, 3 );
		world::snapshot_restore ( stage.game, start );

	}

	report.expect ( wild == 0, "and with any one bit turned over it is refused, or is a state a gesture can be in" );
	animator_stage_close ( stage );

}

void tests::damaged_states_are_refused ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, shared_pose_machine, nullptr ) ) {

		animator_stage_close ( stage );

		return;

	}

	animator_set ( stage, "speed", 2.0f );
	animator_ticks ( stage, 5 );

	stock::pack_writer state;
	uint64_t before = animator_hash ( stage );
	int32_t taken = 0;

	report.expect ( play::characters_state_write ( stage.game, stage.hero, state ), "a character's state is written" );
	state.finish ( );

	for ( int32_t size = 0; size < state.byte_count ( ); size++ ) {

		stock::pack_reader reader ( state.bytes.data ( ), size );

		taken += play::characters_state_read ( stage.game, stage.hero, reader );

	}

	report.expect ( taken == 0, "a state cut short at any byte is refused" );

	stock::list < uint8_t > wrong;

	wrong.resize ( state.byte_count ( ) );

	for ( uint8_t& one : wrong )
		one = 0xFF;

	stock::pack_reader reader ( wrong.data ( ), wrong.count ( ) );

	report.expect ( !play::characters_state_read ( stage.game, stage.hero, reader ), "and so is one naming a state the machine does not have" );
	report.expect ( animator_hash ( stage ) == before, "and the character is left as it was" );
	animator_stage_close ( stage );

}

void tests::ragdoll_poses_are_worked_out_again_from_their_state ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) ) {

		animator_stage_close ( stage );

		return;

	}

	stock::list < uint8_t > told;
	stock::list < uint8_t > worked;
	int32_t apart = 0;

	limbs_box ( stage.game, 0.0f, -0.5f, 0.0f, 20.0f, 1.0f, 20.0f );
	world::world_add ( stage.game, stage.hero, stage.game.types.ragdoll_3d );

	for ( int32_t tick = 0; tick < 120; tick++ ) {

		world::world_write ( stage.game, stage.hero, stage.game.types.ragdoll_3d ) [ 0 ] = tick >= 20 && tick < 70;
		animator_ticks ( stage, 1 );
		shared_pose_bytes ( stage.game, stage.hero, told );
		play::animating_repose ( stage.game );
		shared_pose_bytes ( stage.game, stage.hero, worked );
		apart += worked.count ( ) != told.count ( ) || !stock::bytes_equal ( worked.data ( ), told.data ( ), told.count ( ) );

	}

	stock::writer said;

	said.add ( "walking, limp, and blending back to the walk, the pose worked out again from the saved scene is the tick's own: " ).number ( apart ).add ( " of 120 ticks differ" );
	report.expect ( apart == 0, said.get ( ) );
	animator_stage_close ( stage );

}

void tests::shared_pose_tests ( suite& into ) {

	into.add ( "poses_come_from_sent_state_alone", poses_come_from_sent_state_alone );
	into.add ( "clip_fades_come_from_sent_state_alone", clip_fades_come_from_sent_state_alone );
	into.add ( "gestures_come_from_sent_state_alone", gestures_come_from_sent_state_alone );
	into.add ( "gestures_are_sent_when_they_change", gestures_are_sent_when_they_change );
	into.add ( "damaged_gestures_are_refused", damaged_gestures_are_refused );
	into.add ( "damaged_states_are_refused", damaged_states_are_refused );
	into.add ( "ragdoll_poses_are_worked_out_again_from_their_state", ragdoll_poses_are_worked_out_again_from_their_state );

}