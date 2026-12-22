#include "tests/paces_tests/paces_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "play/characters/characters.h"
#include "play/pacing/pacing.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "world/links/smoothing/smoothing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

world::entity tests::paces_add ( animator_stage& stage, double away ) {

	world::entity made = world::world_create ( stage.game );
	lathe::animator_3d animator;
	world::store_handle path;
	world::store_handle clip;
	const double place [ 3 ] = { 0.0, 0.0, -away };

	world::store_text_set ( stage.game.data, path, "hero.glb" );
	world::store_text_set ( stage.game.data, clip, "Walk" );
	world::cells_hold ( animator.clip, clip );
	stock::bytes_copy ( world::world_add ( stage.game, made, stage.game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( stage.game, made, stage.game.types.model_3d ), &path, 8 );
	world::world_add ( stage.game, made, stage.game.types.skeleton_3d );
	world::cells_put ( stage.game, made, stage.game.types.animator_3d, animator );
	world::cells_put ( stage.game, made, stage.game.types.pace_3d, lathe::pace_3d ( ) );

	return made;

}

world::entity tests::paces_camera ( animator_stage& stage ) {

	world::entity made = world::world_create ( stage.game );
	const double place [ 3 ] = { 0.0, 0.0, 0.0 };

	stock::bytes_copy ( world::world_add ( stage.game, made, stage.game.types.position ), place, 24 );
	world::cells_put ( stage.game, made, stage.game.types.camera_3d, lathe::camera_3d ( ) );

	return made;

}

bool tests::paces_open ( check& report, animator_stage& stage ) {

	if ( animator_stage_open ( report, stage, nullptr, "Walk" ) )
		return true;

	animator_stage_close ( stage );

	return false;

}

void tests::paces_tick ( animator_stage& stage ) {

	int64_t number = 0;
	uint8_t* tick = world::resource_write ( stage.game, stage.game.types.tick );

	stock::bytes_copy ( &number, tick + 8, 8 );
	number++;
	stock::bytes_copy ( tick + 8, &number, 8 );
	animator_ticks ( stage, 1 );

}

void tests::paces_slow_down_with_distance ( check& report ) {

	animator_stage stage;

	if ( !paces_open ( report, stage ) )
		return;

	const double places [ 4 ] = { 5.0, 30.0, 49.0, 400.0 };
	const int32_t wanted [ 4 ] = { 80, 20, 12, 10 };
	stock::list < world::entity > crowd;
	int32_t posed [ 4 ] = { };

	for ( double place : places )
		crowd.push ( paces_add ( stage, place ) );

	for ( int32_t t = 0; t < 10; t++ )
		paces_tick ( stage );

	bool all = true;

	for ( world::entity one : crowd )
		all = all && play::pacing_poses ( stage.game, one );

	report.expect ( all, "with no camera every character is posed on every tick" );
	paces_camera ( stage );

	for ( int32_t t = 0; t < 84; t++ ) {

		paces_tick ( stage );

		for ( int32_t c = 0; c < 4; c++ )
			posed [ c ] += t >= 4 && play::pacing_poses ( stage.game, crowd [ c ] ) ? 1 : 0;

	}

	stock::writer said;
	bool close = true;

	said.add ( "in 80 ticks, characters 5, 30, 49 and 400 m away are posed" );

	for ( int32_t c = 0; c < 4; c++ ) {

		said.letter ( ' ' ).natural ( posed [ c ] );
		close = close && stock::abs ( posed [ c ] - wanted [ c ] ) <= 1;

	}

	report.expect ( close, said.add ( " times" ).get ( ) );

	lathe::animator_3d near;
	lathe::animator_3d far;

	world::cells_read ( stage.game, crowd [ 0 ], stage.game.types.animator_3d, near );
	world::cells_read ( stage.game, crowd [ 3 ], stage.game.types.animator_3d, far );
	report.expect ( near.time == far.time, "and the far one's clip is as far along as the near one's" );
	animator_stage_close ( stage );

}

void tests::paces_keep_to_a_budget_of_joints ( check& report ) {

	animator_stage stage;

	if ( !paces_open ( report, stage ) )
		return;

	world::world_destroy ( stage.game, stage.hero );
	paces_camera ( stage );

	stock::list < world::entity > crowd;
	int32_t joints = stage.model->bones.joints.count ( );
	lathe::pace_budget budget;

	for ( int32_t c = 0; c < 16; c++ )
		crowd.push ( paces_add ( stage, 1.0 + static_cast < double > ( c ) * 0.5 ) );

	budget.joints = joints * 6;
	stock::bytes_copy ( world::resource_add ( stage.game, stage.game.types.pace_budget ), &budget, sizeof ( budget ) );

	int32_t whole = 0;
	int32_t most = 0;
	int32_t nearest = 0;
	int32_t farthest = 0;

	for ( int32_t t = 0; t < 96; t++ ) {

		int32_t now = 0;

		paces_tick ( stage );

		if ( t < 16 )
			continue;

		for ( world::entity one : crowd )
			now += play::pacing_poses ( stage.game, one ) ? joints : 0;

		whole += now;
		most = stock::max ( most, now );
		nearest += play::pacing_poses ( stage.game, crowd [ 0 ] ) ? 1 : 0;
		farthest += play::pacing_poses ( stage.game, crowd [ 15 ] ) ? 1 : 0;

	}

	stock::writer said;

	said.add ( "sixteen near characters of " ).natural ( joints ).add ( " joints under a budget of " ).natural ( budget.joints ).add ( " pose " ).fixed ( static_cast < float > ( whole ) / 80.0f, 1 ).add ( " joints a tick, at most " ).natural ( most ).add ( ", the nearest " ).natural ( nearest ).add ( " times in 80 ticks and the farthest " ).natural ( farthest );
	report.expect ( whole <= budget.joints * 80 && most <= budget.joints + joints && nearest >= farthest * 2 && farthest >= 10, said.get ( ) );
	animator_stage_close ( stage );

}

void tests::paces_draw_smoothly_between_poses ( check& report ) {

	animator_stage stage;

	if ( !paces_open ( report, stage ) )
		return;

	world::entity camera = paces_camera ( stage );
	world::entity far = paces_add ( stage, 100.0 );
	float worst = 0.0f;
	float quickest = 0.0f;
	graphics::mesh_item before;
	graphics::mesh_item each;

	for ( int32_t t = 0; t < 60; t++ ) {

		if ( t == 45 ) {

			const double place [ 3 ] = { 0.0, 0.0, -98.0 };

			stock::bytes_copy ( world::world_write ( stage.game, camera, stage.game.types.position ), place, 24 );

		}

		paces_tick ( stage );

		graphics::mesh_item drawn;
		graphics::mesh_item steady;

		play::characters_drawn ( stage.game, far, drawn );
		play::characters_drawn ( stage.game, stage.hero, steady );

		if ( t >= 20 ) {

			worst = stock::max ( worst, animator_turn_gap ( drawn.pose [ FIGURE_THIGH_L ].rotation, before.pose [ FIGURE_THIGH_L ].rotation ) );
			quickest = stock::max ( quickest, animator_turn_gap ( steady.pose [ FIGURE_THIGH_L ].rotation, each.pose [ FIGURE_THIGH_L ].rotation ) );

		}

		before = drawn;
		each = steady;

	}

	stock::writer said;

	said.add ( "a thigh posed every eighth tick is drawn turning at most " ).fixed ( worst, 4 ).add ( " radians from one tick to the next, also when a camera comes close, where one posed on every tick turns " ).fixed ( quickest, 4 );
	report.expect ( worst > 0.0f && worst < quickest * 4.0f, said.get ( ) );
	animator_stage_close ( stage );

}

void tests::paces_hurry_for_ragdolls_and_rewind ( check& report ) {

	animator_stage stage;

	if ( !paces_open ( report, stage ) )
		return;

	paces_camera ( stage );

	world::entity far = paces_add ( stage, 100.0 );
	world::snapshot kept;
	lathe::ragdoll_3d doll;
	lathe::pace_3d pace;

	for ( int32_t t = 0; t < 13; t++ )
		paces_tick ( stage );

	world::snapshot_take ( stage.game, kept );

	uint64_t hashes [ 2 ] = { };

	for ( uint64_t& hash : hashes ) {

		world::snapshot_restore ( stage.game, kept );

		for ( int32_t t = 0; t < 21; t++ )
			paces_tick ( stage );

		hash = world::snapshot_hash ( stage.game );

	}

	report.expect ( hashes [ 0 ] == hashes [ 1 ], "21 ticks played again after going back come to the same bits" );
	doll.faded = 0.0f;
	world::cells_put ( stage.game, far, stage.game.types.ragdoll_3d, doll );
	paces_tick ( stage );
	world::cells_read ( stage.game, far, stage.game.types.pace_3d, pace );
	report.expect ( pace.every == 1 && pace.since == 0, "a character getting up from a ragdoll is posed on every tick however far it is" );
	animator_stage_close ( stage );

}

void tests::paces_tests ( suite& into ) {

	into.add ( "paces_slow_down_with_distance", paces_slow_down_with_distance );
	into.add ( "paces_keep_to_a_budget_of_joints", paces_keep_to_a_budget_of_joints );
	into.add ( "paces_draw_smoothly_between_poses", paces_draw_smoothly_between_poses );
	into.add ( "paces_hurry_for_ragdolls_and_rewind", paces_hurry_for_ragdolls_and_rewind );

}