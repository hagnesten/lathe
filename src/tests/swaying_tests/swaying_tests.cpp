#include "tests/swaying_tests/swaying_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "world/snapshots/snapshots.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::swaying_bench ( check& report, sway_bench& made ) {

	const char* names [ 3 ] = { "Post", "Rod", "Tip" };
	const float along [ 3 ] = { 0.0f, 0.2f, SWAYING_TEST_LENGTH };
	stock::text why;

	for ( int32_t j = 0; j < 3; j++ ) {

		animation::skeleton_joint one;

		one.name = stock::text ( names [ j ] );
		one.parent = j - 1;
		one.rest.position = { along [ j ], 0.0f, 0.0f };
		made.bones.joints.push ( one );

	}

	report.expect ( animation::skeletons_order ( made.bones, why ), "a post with a rod out along x is a skeleton" );
	animation::skeletons_rest ( made.bones, made.rest );
	made.rule.joint = 1;
	made.chain.push ( 1 );
	made.origin = { 1000.0, 2.0, -3000.0 };

}

stock::vector3 tests::swaying_run ( sway_bench& made, int32_t ticks ) {

	animation::pose posed;

	for ( int32_t t = 0; t < ticks; t++ ) {

		posed = made.rest;
		animation::swaying_step ( made.bones, posed, stock::transform ( ), made.origin, made.rule, made.chain, made.around, SWAYING_TEST_STEP, made.tips );

	}

	return limbs_place ( made.bones, posed, 2 ) - limbs_place ( made.bones, posed, 1 );

}

void tests::sway_hangs_where_pull_and_gravity_balance ( check& report ) {

	sway_bench made;

	swaying_bench ( report, made );

	stock::vector3 still = swaying_run ( made, 120 );

	report.expect ( stock::length ( still - stock::vector3 { SWAYING_TEST_LENGTH, 0.0f, 0.0f } ) < 0.0001f, "without gravity a rod standing still keeps its animated pose" );
	made.rule.pull = 1.0f;
	made.rule.gravity = 1.0f;

	stock::vector3 hung = swaying_run ( made, 1200 );
	float angle = -stock::atan2 ( hung.y, hung.x );
	stock::writer said;

	said.add ( "a 0.5 m rod held level at 1 Hz sags until tan a = 9.81 / ( ( 2 pi )^2 * 0.5 ), a = 0.4612: " ).fixed ( angle, 4 );
	report.expect ( stock::abs ( angle - 0.4612f ) < 0.0005f, said.get ( ) );
	report.expect ( stock::abs ( stock::length ( hung ) - SWAYING_TEST_LENGTH ) < 0.0001f, "and keeps its length" );

}

void tests::sway_lags_swings_past_and_comes_back ( check& report ) {

	sway_bench made;
	float least = 0.0f;
	float most = 0.0f;

	swaying_bench ( report, made );
	made.rule.damping = 0.35f;
	made.rule.air = 1.0f;
	swaying_run ( made, 1 );
	made.origin.z += 0.2;

	stock::vector3 first = swaying_run ( made, 1 );

	for ( int32_t t = 0; t < 60; t++ ) {

		stock::vector3 now = swaying_run ( made, 1 );

		least = stock::min ( least, now.z );
		most = stock::max ( most, now.z );

	}

	report.expect ( first.z < -0.15f, "moved 0.2 m sideways in a tick, the rod's end stays behind" );
	report.expect ( most > 0.02f && most < 0.1f, "then swings past its place by less than half as far" );
	report.expect ( stock::abs ( swaying_run ( made, 180 ).z ) < 0.001f, "and rests on its animated pose within four seconds" );
	made.origin.x += 50.0;
	report.expect ( stock::abs ( swaying_run ( made, 1 ).x - SWAYING_TEST_LENGTH ) < 0.0001f, "a jump of 50 m carries it along instead of flinging it" );

}

void tests::sway_streams_out_by_its_share_of_air ( check& report ) {

	sway_bench made;
	float angles [ 2 ] = { };

	swaying_bench ( report, made );

	for ( int32_t a = 0; a < 2; a++ ) {

		stock::vector3 now;

		made.rule.air = static_cast < float > ( a );
		made.rule.damping = 0.35f;
		made.tips.clear ( );

		for ( int32_t t = 0; t < 300; t++ ) {

			made.origin.z += 1.0 / 60.0;
			now = swaying_run ( made, 1 );

		}

		angles [ a ] = -stock::atan2 ( now.z, now.x );

	}

	stock::writer said;

	said.add ( "carried sideways at 1 m/s with all its damping from the air, a 0.5 m rod trails until tan a = 2 * 0.35 / ( 2 pi 3 * 0.5 ), a = 0.0741: " ).fixed ( angles [ 1 ], 4 );
	report.expect ( stock::abs ( angles [ 0 ] ) < 0.001f, "with none it keeps its animated pose however fast it is carried" );
	report.expect ( stock::abs ( angles [ 1 ] - 0.0741f ) < 0.0005f, said.get ( ) );

}

void tests::sway_hangs_the_same_where_its_body_is_drawn ( check& report ) {

	const double drawn_behind [ 2 ] = { 0.5, 5.0 };
	sway_bench made;
	stock::vector3 now;

	swaying_bench ( report, made );
	made.rule.air = 1.0f;
	made.rule.damping = 0.35f;

	for ( int32_t t = 0; t < 300; t++ ) {

		made.origin.z += 5.0 / 60.0;
		now = swaying_run ( made, 1 );

	}

	stock::list < animation::sway_tip > kept = made.tips;
	float gap = 0.0f;

	for ( double behind : drawn_behind ) {

		animation::pose posed = made.rest;
		stock::vector3d drawn = { made.origin.x, made.origin.y, made.origin.z - behind };

		animation::swaying_step ( made.bones, posed, stock::transform ( ), drawn, made.rule, made.chain, made.around, 0.0f, made.tips );
		gap = stock::max ( gap, stock::length ( limbs_place ( made.bones, posed, 2 ) - limbs_place ( made.bones, posed, 1 ) - now ) );

	}

	report.expect ( now.z < -0.1f, "carried at 5 m/s the rod trails" );
	report.expect ( gap < 0.0001f, "and trails as far when its body is drawn half a meter or five meters behind where the tick has it" );
	report.expect ( stock::bytes_equal ( kept.data ( ), made.tips.data ( ), kept.count ( ) * static_cast < int32_t > ( sizeof ( animation::sway_tip ) ) ), "drawing it there leaves the next tick what it would have had" );

}

void tests::sway_keeps_its_limit_and_stays_out_of_the_body ( check& report ) {

	sway_bench made;
	animation::hit_capsule post;
	float most = 0.0f;
	float nearest = 1.0f;

	swaying_bench ( report, made );
	made.rule.pull = 0.5f;
	made.rule.limit = 0.3f;

	for ( int32_t t = 0; t < 120; t++ ) {

		made.origin.z += t % 40 < 20 ? 0.1 : -0.1;

		stock::vector3 now = swaying_run ( made, 1 );

		most = stock::max ( most, stock::angle_between ( now, { 1.0f, 0.0f, 0.0f } ) );

	}

	report.expect ( most > 0.29f && most < 0.3005f, "shaken hard, the rod turns up to its limit of 0.3 radians and no further" );
	post.a = { 0.6f, -1.0f, 0.3f };
	post.b = { 0.6f, 1.0f, 0.3f };
	post.radius = 0.15f;
	made.around.push ( post );
	made.rule.limit = 1.5f;
	made.tips.clear ( );

	for ( int32_t t = 0; t < 40; t++ ) {

		made.origin.z -= 0.1;

		stock::vector3 now = swaying_run ( made, 1 ) + stock::vector3 { 0.2f, 0.0f, 0.0f };

		nearest = stock::min ( nearest, stock::length ( stock::vector3 { now.x - 0.6f, 0.0f, now.z - 0.3f } ) );

	}

	stock::writer said;

	said.add ( "swung at a capsule 0.15 m thick, the rod's end comes no nearer to its middle than " ).fixed ( nearest, 3 ).add ( " m" );
	report.expect ( nearest > 0.13f && nearest < 0.2f, said.get ( ) );

}

world::entity tests::swaying_add ( animator_stage& stage, const char* joint, int32_t order ) {

	world::entity made = world::world_create ( stage.game );
	world::store_handle name;
	lathe::sway_3d sway;

	world::hierarchy_set_parent ( stage.game, made, stage.hero, 0 );
	world::store_text_set ( stage.game.data, name, joint );
	world::cells_hold ( sway.joint, name );
	sway.order = order;
	world::cells_put ( stage.game, made, stage.game.types.sway_3d, sway );

	return made;

}

void tests::sway_moves_characters_on_the_tick_and_rewinds ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::pose still;
	animation::pose moved;
	world::snapshot kept;
	double place [ 3 ] = { 0.0, 0.0, 0.0 };
	const stock::text& forearm = stage.model->bones.joints [ FIGURE_FOREARM_L ].name;
	world::entity holder = swaying_add ( stage, forearm.get ( ), 0 );

	world::cells_edit < lathe::sway_3d > ( stage.game, holder, stage.game.types.sway_3d )->air = 1.0f;
	animator_ticks ( stage, 1 );
	animator_pose ( stage, still );
	world::snapshot_take ( stage.game, kept );

	for ( int32_t t = 0; t < 20; t++ ) {

		place [ 0 ] += 0.05;
		stock::bytes_copy ( world::world_write ( stage.game, stage.hero, stage.game.types.position ), place, 24 );
		animator_ticks ( stage, 1 );

	}

	animator_pose ( stage, moved );

	uint64_t first = world::snapshot_hash ( stage.game );

	report.expect ( animator_turn_gap ( still.locals [ FIGURE_FOREARM_L ].rotation, moved.locals [ FIGURE_FOREARM_L ].rotation ) > 0.1f, "a sway_3d naming the left forearm, damped by the air alone, lets it trail while the character moves" );
	report.expect ( animator_turn_gap ( still.locals [ FIGURE_FOREARM_R ].rotation, moved.locals [ FIGURE_FOREARM_R ].rotation ) < 0.0001f && animator_turn_gap ( still.locals [ FIGURE_ARM_L ].rotation, moved.locals [ FIGURE_ARM_L ].rotation ) < 0.0001f, "and only it and what hangs from it" );
	report.expect ( world::snapshot_restore ( stage.game, kept ), "the world goes back 20 ticks" );
	place [ 0 ] = 0.0;

	for ( int32_t t = 0; t < 20; t++ ) {

		place [ 0 ] += 0.05;
		stock::bytes_copy ( world::world_write ( stage.game, stage.hero, stage.game.types.position ), place, 24 );
		animator_ticks ( stage, 1 );

	}

	report.expect ( world::snapshot_hash ( stage.game ) == first, "and the same moves sway it to the same bits" );
	animator_stage_close ( stage );

}

void tests::swaying_tests ( suite& into ) {

	into.add ( "sway_hangs_where_pull_and_gravity_balance", sway_hangs_where_pull_and_gravity_balance );
	into.add ( "sway_lags_swings_past_and_comes_back", sway_lags_swings_past_and_comes_back );
	into.add ( "sway_streams_out_by_its_share_of_air", sway_streams_out_by_its_share_of_air );
	into.add ( "sway_hangs_the_same_where_its_body_is_drawn", sway_hangs_the_same_where_its_body_is_drawn );
	into.add ( "sway_keeps_its_limit_and_stays_out_of_the_body", sway_keeps_its_limit_and_stays_out_of_the_body );
	into.add ( "sway_moves_characters_on_the_tick_and_rewinds", sway_moves_characters_on_the_tick_and_rewinds );

}