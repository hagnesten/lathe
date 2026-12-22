#include "tests/leaning_tests/leaning_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

animation::limb_goal tests::leaning_goal ( uint32_t kind, int32_t joint, stock::vector3 target ) {

	animation::limb_goal made;

	made.kind = kind;
	made.joint = joint;
	made.target = target;

	return made;

}

void tests::leaning_stand ( const animation::skeleton& bones, animation::pose& posed ) {

	const stock::vector3 down [ 2 ] = { { 0.25f, 0.95f, 0.05f }, { -0.25f, 0.95f, 0.05f } };
	const int32_t hands [ 2 ] = { FIGURE_HAND_L, FIGURE_HAND_R };

	animation::skeletons_rest ( bones, posed );

	for ( int32_t h = 0; h < 2; h++ )
		animation::limbs_two_bone ( bones, posed, hands [ h ], down [ h ], { 0.0f, 0.0f, -1.0f }, 1.0f );

}

void tests::leaning_reaches ( const animation::skeleton& bones, animation::pose& posed, const stock::list < animation::limb_goal >& goals ) {

	stock::list < animation::limb_goal > all = goals;
	const int32_t feet [ 2 ] = { FIGURE_FOOT_L, FIGURE_FOOT_R };

	for ( int32_t foot : feet ) {

		animation::limb_goal hold = leaning_goal ( LIMBS_HOLD, foot, stock::vector3 ( ) );

		hold.pole = { 0.0f, 0.0f, 1.0f };
		all.push ( hold );

	}

	animation::leaning_solve ( bones, posed, FIGURE_HIPS, all );

}

float tests::leaning_missed ( const animation::skeleton& bones, const animation::pose& posed, int32_t joint, stock::vector3 place ) {

	return stock::length ( limbs_place ( bones, posed, joint ) - place );

}

void tests::body_reach_leaves_the_trunk_for_near_targets ( check& report ) {

	models::model made;
	animation::skeleton bones;
	animation::pose before;
	stock::list < animation::limb_goal > goals;

	if ( !limbs_humanoid ( report, made, bones ) )
		return;

	report.expect ( animation::leaning_limb ( bones, FIGURE_HIPS, FIGURE_HAND_L ) && animation::leaning_limb ( bones, FIGURE_HIPS, FIGURE_FOOT_R ) && !animation::leaning_limb ( bones, FIGURE_HIPS, FIGURE_HEAD ) && !animation::leaning_limb ( bones, FIGURE_HIPS, FIGURE_CHEST ), "hands and feet end limbs of two bones, the head and the chest are the trunk's" );
	leaning_stand ( bones, before );

	animation::pose posed = before;
	stock::vector3 target = { -0.3f, 1.3f, 0.35f };

	goals.push ( leaning_goal ( LIMBS_BODY, FIGURE_HAND_R, target ) );
	leaning_reaches ( bones, posed, goals );
	report.expect ( leaning_missed ( bones, posed, FIGURE_HAND_R, target ) < 0.0005f, "the hand reaches a point within the arm's length" );
	report.expect ( posed.locals [ FIGURE_HIPS ].position == before.locals [ FIGURE_HIPS ].position && stock::angle_between ( posed.locals [ FIGURE_SPINE ].rotation, before.locals [ FIGURE_SPINE ].rotation ) == 0.0f && stock::angle_between ( posed.locals [ FIGURE_CHEST ].rotation, before.locals [ FIGURE_CHEST ].rotation ) == 0.0f, "with the arm alone" );

}

void tests::body_reach_crouches_with_both_feet_down ( check& report ) {

	models::model made;
	animation::skeleton bones;
	animation::pose before;
	stock::list < animation::limb_goal > goals;

	if ( !limbs_humanoid ( report, made, bones ) )
		return;

	leaning_stand ( bones, before );

	animation::pose posed = before;
	stock::vector3 target = { -0.2f, 0.1f, 0.45f };
	stock::vector3 left = limbs_place ( bones, before, FIGURE_FOOT_L );
	stock::vector3 right = limbs_place ( bones, before, FIGURE_FOOT_R );

	goals.push ( leaning_goal ( LIMBS_BODY, FIGURE_HAND_R, target ) );
	leaning_reaches ( bones, posed, goals );

	float missed = leaning_missed ( bones, posed, FIGURE_HAND_R, target );
	float slid = stock::max ( leaning_missed ( bones, posed, FIGURE_FOOT_L, left ), leaning_missed ( bones, posed, FIGURE_FOOT_R, right ) );
	float lowered = limbs_place ( bones, before, FIGURE_HIPS ).y - limbs_place ( bones, posed, FIGURE_HIPS ).y;
	float bent = stock::angle_between ( limbs_pointing ( bones, posed, FIGURE_CHEST, { 0.0f, 1.0f, 0.0f } ), { 0.0f, 1.0f, 0.0f } );
	float knees = stock::min ( limbs_place ( bones, posed, FIGURE_SHIN_L ).z - left.z, limbs_place ( bones, posed, FIGURE_SHIN_R ).z - right.z );
	float back = limbs_place ( bones, posed, FIGURE_HIPS ).z;
	stock::writer said;

	said.add ( "a point near the floor ahead is reached within " ).fixed ( missed, 5 ).add ( ", the feet staying within " ).fixed ( slid, 5 );
	report.expect ( missed < 0.0005f && slid < 0.0005f, said.get ( ) );
	said.clear ( );
	said.add ( "the hips go down " ).fixed ( lowered, 3 ).add ( " and back to " ).fixed ( back, 3 ).add ( ", the chest leans " ).fixed ( bent, 3 ).add ( " and the knees come " ).fixed ( knees, 3 ).add ( " forward" );
	report.expect ( lowered > 0.1f && lowered < 0.75f && back < 0.02f && bent > 0.3f && knees > 0.1f, said.get ( ) );
	report.expect ( stock::angle_between ( limbs_pointing ( bones, posed, FIGURE_FOOT_L, { 0.0f, 1.0f, 0.0f } ), limbs_pointing ( bones, before, FIGURE_FOOT_L, { 0.0f, 1.0f, 0.0f } ) ) < 0.001f, "and the soles stay flat" );

}

void tests::body_reach_takes_several_goals_at_once ( check& report ) {

	models::model made;
	animation::skeleton bones;
	animation::pose posed;
	stock::list < animation::limb_goal > goals;

	if ( !limbs_humanoid ( report, made, bones ) )
		return;

	leaning_stand ( bones, posed );

	const int32_t joints [ 3 ] = { FIGURE_HAND_L, FIGURE_HAND_R, FIGURE_HEAD };
	const stock::vector3 places [ 3 ] = { { 0.45f, 1.05f, 0.5f }, { -0.2f, 1.5f, 0.6f }, { 0.1f, 1.5f, 0.25f } };
	float missed = 0.0f;

	for ( int32_t g = 0; g < 3; g++ )
		goals.push ( leaning_goal ( LIMBS_BODY, joints [ g ], places [ g ] ) );

	leaning_reaches ( bones, posed, goals );

	for ( int32_t g = 0; g < 3; g++ )
		missed = stock::max ( missed, leaning_missed ( bones, posed, joints [ g ], places [ g ] ) );

	stock::writer said;

	said.add ( "both hands and the head reach three places at once within " ).fixed ( missed, 5 );
	report.expect ( missed < 0.001f, said.get ( ) );

}

void tests::body_reach_moves_smoothly_and_ends_when_out_of_reach ( check& report ) {

	models::model made;
	animation::skeleton bones;
	animation::pose stand;
	stock::vector3 last [ 3 ];
	const int32_t watched [ 3 ] = { FIGURE_HIPS, FIGURE_ARM_R, FIGURE_FOREARM_R };
	float leap = 0.0f;
	float slid = 0.0f;
	bool fine = true;
	int32_t where = 0;
	int32_t when = 0;

	if ( !limbs_humanoid ( report, made, bones ) )
		return;

	leaning_stand ( bones, stand );

	stock::vector3 foot = limbs_place ( bones, stand, FIGURE_FOOT_R );

	for ( int32_t i = 0; i <= 400; i++ ) {

		float share = static_cast < float > ( i ) / 400.0f;
		animation::pose posed = stand;
		stock::list < animation::limb_goal > goals;

		goals.push ( leaning_goal ( LIMBS_BODY, FIGURE_HAND_R, { -0.25f, 1.2f - share * 0.6f, 0.3f + share * 1.7f } ) );
		leaning_reaches ( bones, posed, goals );
		slid = stock::max ( slid, leaning_missed ( bones, posed, FIGURE_FOOT_R, foot ) );

		for ( int32_t w = 0; w < 3; w++ ) {

			stock::vector3 now = limbs_place ( bones, posed, watched [ w ] );

			fine = fine && stock::length ( now ) < 10.0f;

			if ( i > 0 && stock::length ( now - last [ w ] ) > leap ) {

				leap = stock::length ( now - last [ w ] );
				where = w;
				when = i;

			}

			last [ w ] = now;

		}

	}

	stock::writer said;

	said.add ( "with the target going 1.8 away in 400 steps no joint leaps more than " ).fixed ( leap, 4 ).add ( " in one (joint " ).number ( watched [ where ] ).add ( " at step " ).number ( when ).add ( "), and the feet slide " ).fixed ( slid, 4 );
	report.expect ( fine && leap < 0.03f && slid < 0.01f, said.get ( ) );

}

uint8_t* tests::leaning_holder ( animator_stage& stage, uint32_t kind, const char* joint, const float* place ) {

	world::entity goal = world::world_create ( stage.game );
	world::store_handle name;
	const float weight = 1.0f;

	world::hierarchy_set_parent ( stage.game, goal, stage.hero, 0 );

	uint8_t* cell = world::world_add ( stage.game, goal, stage.game.types.ik_3d );

	world::store_text_set ( stage.game.data, name, joint );
	stock::bytes_copy ( cell, &kind, 4 );
	stock::bytes_copy ( cell + 8, &name, 8 );
	stock::bytes_copy ( cell + 24, place, 12 );
	stock::bytes_copy ( cell + 60, &weight, 4 );

	return cell;

}

void tests::body_reach_goals_are_solved_together_on_the_tick ( check& report ) {

	animator_stage stage;
	animation::pose before;
	animation::pose posed;
	const float low [ 3 ] = { 0.35f, 0.7f, 0.5f };
	const float none [ 3 ] = { };

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	animator_ticks ( stage, 1 );
	animator_pose ( stage, before );
	leaning_holder ( stage, LIMBS_HOLD, "Hand R", none );
	animator_ticks ( stage, 1 );
	animator_pose ( stage, posed );
	report.expect ( leaning_missed ( stage.model->bones, posed, FIGURE_HIPS, limbs_place ( stage.model->bones, before, FIGURE_HIPS ) ) == 0.0f, "a hold alone changes nothing" );
	leaning_holder ( stage, LIMBS_BODY, "Hand L", low );
	animator_ticks ( stage, 1 );
	animator_pose ( stage, posed );

	const animation::skeleton& bones = stage.model->bones;
	float missed = leaning_missed ( bones, posed, FIGURE_HAND_L, { low [ 0 ], low [ 1 ], low [ 2 ] } );
	float held = leaning_missed ( bones, posed, FIGURE_HAND_R, limbs_place ( bones, before, FIGURE_HAND_R ) );
	float slid = stock::max ( leaning_missed ( bones, posed, FIGURE_FOOT_L, limbs_place ( bones, before, FIGURE_FOOT_L ) ), leaning_missed ( bones, posed, FIGURE_FOOT_R, limbs_place ( bones, before, FIGURE_FOOT_R ) ) );
	stock::writer said;

	said.add ( "one hand reaches low within " ).fixed ( missed, 5 ).add ( ", the held one stays within " ).fixed ( held, 5 ).add ( " and the feet, held without being asked, within " ).fixed ( slid, 5 );
	report.expect ( missed < 0.001f && held < 0.001f && slid < 0.001f, said.get ( ) );
	animator_stage_close ( stage );

}

void tests::leaning_tests ( suite& into ) {

	into.add ( "body_reach_leaves_the_trunk_for_near_targets", body_reach_leaves_the_trunk_for_near_targets );
	into.add ( "body_reach_crouches_with_both_feet_down", body_reach_crouches_with_both_feet_down );
	into.add ( "body_reach_takes_several_goals_at_once", body_reach_takes_several_goals_at_once );
	into.add ( "body_reach_moves_smoothly_and_ends_when_out_of_reach", body_reach_moves_smoothly_and_ends_when_out_of_reach );
	into.add ( "body_reach_goals_are_solved_together_on_the_tick", body_reach_goals_are_solved_together_on_the_tick );

}