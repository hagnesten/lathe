#include "tests/limbs_tests/limbs_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "play/characters/characters.h"
#include "play/posture/posture.h"
#include "animation/skeletal/limbs/limbs.h"
#include "models/gltf/gltf.h"
#include "world/store/store.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/positions/positions.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::limbs_humanoid ( check& report, models::model& made, animation::skeleton& bones ) {

	stock::list < uint8_t > file;
	stock::text why;

	figure_humanoid ( file );

	return report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), made, why ) && animation::skeletons_make ( made, bones, why ), why.empty ( ) ? "the humanoid and its skeleton are made" : why.get ( ) );

}

stock::vector3 tests::limbs_place ( const animation::skeleton& bones, const animation::pose& posed, int32_t joint ) {

	stock::list < stock::transform > places;

	animation::skeletons_places ( bones, posed, places );

	return places [ joint ].position;

}

stock::vector3 tests::limbs_pointing ( const animation::skeleton& bones, const animation::pose& posed, int32_t joint, stock::vector3 axis ) {

	stock::list < stock::transform > places;

	animation::skeletons_places ( bones, posed, places );

	return stock::rotate ( places [ joint ].rotation, axis );

}

world::entity tests::limbs_box ( world::world& game, float x, float y, float z, float wide, float high, float deep ) {

	world::entity made = world::world_create ( game );
	const double place [ 3 ] = { x, y, z };
	const float size [ 3 ] = { wide, high, deep };
	uint32_t shape = TYPES_COLLIDER_BOX;
	uint8_t* collider = nullptr;

	stock::bytes_copy ( world::world_add ( game, made, game.types.position ), place, 24 );
	collider = world::world_add ( game, made, game.types.collider_3d );
	stock::bytes_copy ( collider, &shape, 4 );
	stock::bytes_copy ( collider + 4, size, 12 );

	return made;

}

void tests::limbs_two_bone_reaches_known_targets ( check& report ) {

	models::model made;
	animation::skeleton bones;
	animation::pose posed;

	if ( !limbs_humanoid ( report, made, bones ) )
		return;

	animation::skeletons_rest ( bones, posed );

	stock::vector3 shoulder = limbs_place ( bones, posed, FIGURE_ARM_L );
	stock::vector3 target = { 0.4f, 1.2f, 0.2f };

	report.expect ( stock::near ( shoulder, { 0.17f, 1.45f, 0.0f }, 0.00001f ) && stock::near ( limbs_place ( bones, posed, FIGURE_HAND_L ), { 0.7f, 1.45f, 0.0f }, 0.00001f ), "at rest the left arm runs along +X from 0.17 to 0.7 at shoulder height 1.45" );
	report.expect ( animation::limbs_two_bone ( bones, posed, FIGURE_HAND_L, target, { 0.0f, 0.0f, -1.0f }, 1.0f ), "the arm is solved" );

	stock::vector3 hand = limbs_place ( bones, posed, FIGURE_HAND_L );
	stock::vector3 elbow = limbs_place ( bones, posed, FIGURE_FOREARM_L );
	stock::vector3 along = stock::normalize ( target - shoulder );
	stock::vector3 bent = elbow - shoulder - along * stock::dot ( elbow - shoulder, along );
	stock::writer said;

	said.add ( "the hand reaches a point 0.39 away within a ten thousandth: " ).fixed ( stock::length ( hand - target ), 6 ).add ( ", with the upper arm still 0.28 and the forearm 0.25 long" );
	report.expect ( stock::length ( hand - target ) < 0.0001f && stock::abs ( stock::length ( elbow - shoulder ) - 0.28f ) < 0.0001f && stock::abs ( stock::length ( hand - elbow ) - 0.25f ) < 0.0001f, said.get ( ) );
	report.expect ( bent.z < -0.05f, "and the elbow bends toward the pole, behind the line from the shoulder to the hand" );

	animation::skeletons_rest ( bones, posed );
	animation::limbs_two_bone ( bones, posed, FIGURE_HAND_L, { 1.17f, 2.45f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 1.0f );
	hand = limbs_place ( bones, posed, FIGURE_HAND_L );
	said.clear ( );
	said.add ( "a target out of reach straightens the arm toward it: the hand at " ).fixed ( hand.x, 4 ).letter ( ' ' ).fixed ( hand.y, 4 ).letter ( ' ' ).fixed ( hand.z, 4 );
	report.expect ( stock::near ( hand, shoulder + stock::normalize ( stock::vector3 { 1.0f, 1.0f, 0.0f } ) * 0.53f, 0.0002f ), said.get ( ) );

	animation::skeletons_rest ( bones, posed );
	animation::limbs_two_bone ( bones, posed, FIGURE_HAND_L, target, { 0.0f, 0.0f, -1.0f }, 0.5f );
	hand = limbs_place ( bones, posed, FIGURE_HAND_L );
	report.expect ( stock::length ( hand - target ) > 0.05f && stock::length ( hand - stock::vector3 { 0.7f, 1.45f, 0.0f } ) > 0.05f, "at half weight the hand stops between where the clip put it and the target" );

}

void tests::limbs_aim_chains_point_through_the_spine ( check& report ) {

	models::model made;
	animation::skeleton bones;
	animation::pose posed;
	const float weights [ LIMBS_CHAIN_MOST ] = { 0.4f, 0.2f, 0.2f, 0.0f, 0.3f, 0.3f, 0.0f, 0.0f };
	stock::vector3 target = { 1.0f, 1.6f, 1.5f };
	stock::vector3 axis = { 1.0f, 0.0f, 0.0f };

	if ( !limbs_humanoid ( report, made, bones ) )
		return;

	animation::skeletons_rest ( bones, posed );

	stock::quaternion shoulder = posed.locals [ FIGURE_ARM_L - 1 ].rotation;

	report.expect ( animation::limbs_aim ( bones, posed, FIGURE_HAND_L, axis, target, 6, weights, 0.0f, 1.0f ), "the aim chain is solved" );

	stock::vector3 pointing = limbs_pointing ( bones, posed, FIGURE_HAND_L, axis );
	stock::vector3 wanted = stock::normalize ( target - limbs_place ( bones, posed, FIGURE_HAND_L ) );
	float missed = stock::angle_between ( pointing, wanted );
	float chest = 2.0f * stock::acos ( stock::min ( stock::abs ( posed.locals [ FIGURE_CHEST ].rotation.w ), 1.0f ) );
	stock::writer said;

	said.add ( "a gun along the left hand points at a target ahead and to the left, the turn shared by the hand, forearm, arm, upper chest and chest: off by " ).fixed ( missed, 5 ).add ( " radians, the chest turned " ).fixed ( chest, 3 );
	report.expect ( missed < 0.002f && chest > 0.05f, said.get ( ) );
	report.expect ( stock::angle_between ( posed.locals [ FIGURE_ARM_L - 1 ].rotation, shoulder ) == 0.0f, "a link weighted zero does not turn" );

}

void tests::limbs_look_at_turns_the_head_within_its_limit ( check& report ) {

	models::model made;
	animation::skeleton bones;
	animation::pose posed;
	animation::limb_goal look;
	stock::vector3 forward = { 0.0f, 0.0f, 1.0f };

	if ( !limbs_humanoid ( report, made, bones ) )
		return;

	animation::skeletons_rest ( bones, posed );
	look.kind = LIMBS_LOOK;
	look.joint = FIGURE_HEAD;
	look.axis = forward;
	look.target = limbs_place ( bones, posed, FIGURE_HEAD ) + stock::vector3 { 2.0f, 0.0f, 0.0f };
	look.limit = 0.5f;
	animation::limbs_solve ( bones, posed, look );

	float turned = stock::angle_between ( limbs_pointing ( bones, posed, FIGURE_HEAD, forward ), forward );
	stock::writer said;

	said.add ( "a head told to look a quarter turn to its left with a limit of 0.5 radians turns 0.5: " ).fixed ( turned, 5 );
	report.expect ( stock::abs ( turned - 0.5f ) < 0.001f && limbs_pointing ( bones, posed, FIGURE_HEAD, forward ).x > 0.0f, said.get ( ) );
	animation::skeletons_rest ( bones, posed );
	look.limit = 0.0f;
	animation::limbs_solve ( bones, posed, look );
	report.expect ( stock::angle_between ( limbs_pointing ( bones, posed, FIGURE_HEAD, forward ), { 1.0f, 0.0f, 0.0f } ) < 0.001f, "without a limit it looks straight at the target" );

}

void tests::ik_goals_reach_on_the_tick ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	const double place [ 3 ] = { 5.0, 0.0, 3.0 };
	const double aimed [ 3 ] = { 5.2, 1.3, 2.6 };
	stock::quaternion turned = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::half_pi_float );
	world::entity target = world::world_create ( stage.game );
	world::entity goal = world::world_create ( stage.game );
	world::store_handle joint;
	uint32_t kind = LIMBS_TWO_BONE;
	const float pole [ 3 ] = { 0.0f, 0.0f, -1.0f };
	const float weight = 1.0f;

	stock::bytes_copy ( world::world_write ( stage.game, stage.hero, stage.game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_write ( stage.game, stage.hero, stage.game.types.rotation ), &turned, 16 );
	stock::bytes_copy ( world::world_add ( stage.game, target, stage.game.types.position ), aimed, 24 );
	world::hierarchy_set_parent ( stage.game, goal, stage.hero, 0 );

	uint8_t* cell = world::world_add ( stage.game, goal, stage.game.types.ik_3d );

	world::store_text_set ( stage.game.data, joint, "Hand L" );
	stock::bytes_copy ( cell, &kind, 4 );
	stock::bytes_copy ( cell + 8, &joint, 8 );
	stock::bytes_copy ( cell + 16, &target, 8 );
	stock::bytes_copy ( cell + 36, pole, 12 );
	stock::bytes_copy ( cell + 60, &weight, 4 );
	animator_ticks ( stage, 1 );

	animation::pose posed;

	animator_pose ( stage, posed );

	world::placed_transform body = world::transforms_world ( stage.game, stage.hero );
	stock::vector3d hand = play::posture_to_world ( body, limbs_place ( stage.model->bones, posed, FIGURE_HAND_L ) );
	double missed = stock::length ( stock::vector3 { static_cast < float > ( hand.x - aimed [ 0 ] ), static_cast < float > ( hand.y - aimed [ 1 ] ), static_cast < float > ( hand.z - aimed [ 2 ] ) } );
	stock::writer said;

	said.add ( "an ik_3d under a character moved and turned a quarter puts its left hand on the target entity after a tick: " ).fixed ( missed, 5 ).add ( " away" );
	report.expect ( missed < 0.001, said.get ( ) );
	animator_stage_close ( stage );

}

void tests::feet_stand_on_uneven_ground ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	world::store_handle left;
	world::store_handle right;
	uint8_t* feet = world::world_add ( stage.game, stage.hero, stage.game.types.feet_3d );

	world::store_text_set ( stage.game.data, left, "Foot L" );
	world::store_text_set ( stage.game.data, right, "Foot R" );
	stock::bytes_copy ( feet, &left, 8 );
	stock::bytes_copy ( feet + 8, &right, 8 );
	limbs_box ( stage.game, 0.1f, 0.0f, 0.0f, 0.15f, 0.2f, 0.4f );
	limbs_box ( stage.game, -0.1f, -0.25f, 0.0f, 0.15f, 0.2f, 0.4f );
	animator_ticks ( stage, 1 );

	animation::pose posed;

	animator_pose ( stage, posed );

	float rest = FIGURE_HIP_HEIGHT - 0.05f - 0.84f;
	stock::vector3 foot_left = limbs_place ( stage.model->bones, posed, FIGURE_FOOT_L );
	stock::vector3 foot_right = limbs_place ( stage.model->bones, posed, FIGURE_FOOT_R );
	stock::writer said;

	said.add ( "on a step 0.1 up under the left foot and a hole 0.15 down under the right, the ankles stand their rest height of 0.06 over each: " ).fixed ( foot_left.y, 4 ).add ( " and " ).fixed ( foot_right.y, 4 ).add ( ", the hips lowered to " ).fixed ( posed.locals [ FIGURE_HIPS ].position.y, 4 );
	report.expect ( stock::abs ( foot_left.y - ( 0.1f + rest ) ) < 0.001f && stock::abs ( foot_right.y - ( -0.15f + rest ) ) < 0.001f && stock::abs ( posed.locals [ FIGURE_HIPS ].position.y - ( FIGURE_HIP_HEIGHT - 0.15f ) ) < 0.0001f, said.get ( ) );
	report.expect ( stock::abs ( foot_left.x - 0.1f ) < 0.001f && stock::abs ( foot_left.z ) < 0.01f, "and each foot stays over its spot" );
	animator_stage_close ( stage );

}

void tests::limbs_tests ( suite& into ) {

	into.add ( "limbs_two_bone_reaches_known_targets", limbs_two_bone_reaches_known_targets );
	into.add ( "limbs_aim_chains_point_through_the_spine", limbs_aim_chains_point_through_the_spine );
	into.add ( "limbs_look_at_turns_the_head_within_its_limit", limbs_look_at_turns_the_head_within_its_limit );
	into.add ( "ik_goals_reach_on_the_tick", ik_goals_reach_on_the_tick );
	into.add ( "feet_stand_on_uneven_ground", feet_stand_on_uneven_ground );

}