#include "tests/ties_tests/ties_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "animation/skeletal/ties/ties.h"
#include "play/posture/posture.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "world/snapshots/snapshots.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::ties_arm ( check& report, animation::skeleton& bones ) {

	const char* names [ 5 ] = { "Body", "Forearm", "Hand", "Roll", "Pouch" };
	const int32_t parents [ 5 ] = { -1, 0, 1, 1, 0 };
	const stock::vector3 places [ 5 ] = { { 0.0f, 1.0f, 0.0f }, { 0.2f, 0.0f, 0.0f }, { 0.3f, 0.0f, 0.0f }, { 0.15f, 0.0f, 0.0f }, { 0.0f, -0.2f, 0.1f } };
	stock::text why;

	for ( int32_t j = 0; j < 5; j++ ) {

		animation::skeleton_joint one;

		one.name = stock::text ( names [ j ] );
		one.parent = parents [ j ];
		one.rest.position = places [ j ];
		bones.joints.push ( one );

	}

	return report.expect ( animation::skeletons_order ( bones, why ), "a body with a forearm, a hand, a roll joint and a pouch is a skeleton" );

}

void tests::ties_follow_at_the_resting_distance ( check& report ) {

	animation::skeleton bones;
	animation::pose posed;
	animation::tie_rule rule;
	const float quarter = stock::pi_float * 0.5f;

	if ( !ties_arm ( report, bones ) )
		return;

	animation::skeletons_rest ( bones, posed );
	rule.joint = 4;
	rule.source = 2;
	posed.locals [ 1 ].rotation = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, quarter );
	report.expect ( animation::ties_solve ( bones, posed, rule ), "a pouch is tied to a hand whose forearm points straight up" );

	stock::vector3 kept = limbs_place ( bones, posed, 4 );

	report.expect ( stock::length ( kept - stock::vector3 { 0.4f, 0.8f, 0.1f } ) < 0.0001f, "it keeps the 0.5, 0.2 and 0.1 m it rests from the hand, turned with it" );
	report.expect ( animator_turn_gap ( posed.locals [ 4 ].rotation, posed.locals [ 1 ].rotation ) < 0.0001f, "and turns a quarter with it" );
	rule.keep = false;
	rule.offset = { 0.1f, 0.0f, 0.0f };
	animation::ties_solve ( bones, posed, rule );
	report.expect ( stock::length ( limbs_place ( bones, posed, 4 ) - stock::vector3 { 0.2f, 1.4f, 0.0f } ) < 0.0001f, "without keep it sits on the hand, 0.1 m further along it" );

	animation::pose before = posed;

	rule.source = 4;
	report.expect ( !animation::ties_solve ( bones, posed, rule ) && animation::skeletons_pose_hash ( before ) == animation::skeletons_pose_hash ( posed ), "a joint tied to itself is refused and left alone" );

}

void tests::ties_take_the_share_they_are_given ( check& report ) {

	animation::skeleton bones;
	animation::pose rest;
	animation::tie_rule rule;

	if ( !ties_arm ( report, bones ) )
		return;

	animation::skeletons_rest ( bones, rest );
	rule.joint = 4;
	rule.place.position = { 1.0f, 2.0f, 3.0f };
	rule.place.rotation = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, 1.0f );
	rule.across = { 1.0f, 0.0f, 1.0f };
	rule.turn = 0.5f;

	animation::pose posed = rest;

	animation::ties_solve ( bones, posed, rule );
	report.expect ( stock::length ( limbs_place ( bones, posed, 4 ) - stock::vector3 { 1.0f, 0.8f, 3.0f } ) < 0.0001f, "across 1 0 1 takes the place along x and z and leaves the height" );
	report.expect ( stock::abs ( animator_turn_gap ( rest.locals [ 4 ].rotation, posed.locals [ 4 ].rotation ) - 0.5f ) < 0.001f, "and a turn of 0.5 takes half of the 1 radian" );
	posed = rest;
	rule.weight = 0.5f;
	animation::ties_solve ( bones, posed, rule );
	report.expect ( stock::length ( limbs_place ( bones, posed, 4 ) - stock::vector3 { 0.5f, 0.8f, 1.55f } ) < 0.0001f, "half the weight goes half the way" );
	rule.weight = 0.0f;
	posed = rest;
	animation::ties_solve ( bones, posed, rule );
	report.expect ( animation::skeletons_pose_hash ( posed ) == animation::skeletons_pose_hash ( rest ), "and none leaves the pose alone to the bit" );

}

void tests::ties_point_and_stay_upright ( check& report ) {

	animation::skeleton bones;
	animation::pose posed;
	animation::tie_rule rule;
	float worst = 1.0f;
	float level = 0.0f;

	if ( !ties_arm ( report, bones ) )
		return;

	rule.kind = TIES_POINT;
	rule.joint = 2;

	for ( int32_t k = 0; k < 24; k++ ) {

		float angle = static_cast < float > ( k ) * stock::pi_float / 12.0f;

		animation::skeletons_rest ( bones, posed );
		posed.locals [ 1 ].rotation = stock::from_euler ( angle, 0.4f, 0.9f );
		rule.place.position = { 3.0f * stock::sin ( angle ), 1.0f + stock::sin ( angle * 2.0f ), 3.0f * stock::cos ( angle ) };
		animation::ties_solve ( bones, posed, rule );

		stock::vector3 toward = stock::normalize ( rule.place.position - limbs_place ( bones, posed, 2 ) );

		worst = stock::min ( worst, stock::dot ( limbs_pointing ( bones, posed, 2, { 0.0f, 0.0f, 1.0f } ), toward ) );
		level = stock::max ( level, stock::abs ( limbs_pointing ( bones, posed, 2, { 1.0f, 0.0f, 0.0f } ).y ) );

	}

	report.expect ( worst > 0.99999f, "from every arm pose, the joint's axis points at a place going around it" );
	report.expect ( level < 0.0001f, "and its side stays level, so it never rolls" );

}

void tests::ties_pass_on_a_share_of_the_twist ( check& report ) {

	animation::skeleton bones;
	animation::pose posed;
	animation::tie_rule rule;
	const stock::vector3 along = { 1.0f, 0.0f, 0.0f };

	if ( !ties_arm ( report, bones ) )
		return;

	animation::skeletons_rest ( bones, posed );
	posed.locals [ 2 ].rotation = stock::axis_angle ( along, 1.2f );
	rule.kind = TIES_TWIST;
	rule.joint = 3;
	rule.source = 2;
	rule.axis = along;
	rule.turn = 0.5f;
	animation::ties_solve ( bones, posed, rule );
	report.expect ( stock::abs ( animation::ties_twist_angle ( posed.locals [ 3 ].rotation, along ) - 0.6f ) < 0.0001f, "a hand rolled 1.2 radians rolls the forearm's joint 0.6" );
	animation::skeletons_rest ( bones, posed );
	posed.locals [ 2 ].rotation = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, 0.8f );
	animation::ties_solve ( bones, posed, rule );
	report.expect ( animator_turn_gap ( posed.locals [ 3 ].rotation, stock::quaternion ( ) ) < 0.0001f, "a hand that only bends does not roll it" );
	rule.turn = -0.5f;
	posed.locals [ 2 ].rotation = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, 0.8f ) * stock::axis_angle ( along, 1.0f );
	posed.locals [ 3 ].rotation = stock::quaternion ( );
	animation::ties_solve ( bones, posed, rule );
	report.expect ( stock::abs ( animation::ties_twist_angle ( posed.locals [ 3 ].rotation, along ) + 0.5f ) < 0.0001f, "and one that bends and rolls gives its roll alone, the other way with a turn below 0" );

}

world::entity tests::ties_add ( animator_stage& stage, uint32_t kind, const char* joint, const char* source, world::entity target ) {

	world::entity made = world::world_create ( stage.game );
	world::store_handle name;
	world::store_handle from;
	lathe::tie_3d tie;

	world::hierarchy_set_parent ( stage.game, made, stage.hero, 0 );
	world::store_text_set ( stage.game.data, name, joint );
	world::cells_hold ( tie.joint, name );

	if ( source [ 0 ] ) {

		world::store_text_set ( stage.game.data, from, source );
		world::cells_hold ( tie.source, from );

	}

	tie.kind = kind;
	stock::bytes_copy ( &tie.target, &target, sizeof ( target ) );
	world::cells_put ( stage.game, made, stage.game.types.tie_3d, tie );

	return made;

}

void tests::ties_hold_characters_on_the_tick_and_rewind ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Walk" ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::pose posed;
	world::snapshot kept;
	const double place [ 3 ] = { 2.0, 1.5, -1.0 };
	const float turn [ 4 ] = { 0.0f, 0.6f, 0.0f, 0.8f };
	const stock::text& hand = stage.model->bones.joints [ FIGURE_FOREARM_L ].name;
	world::entity post = world::world_create ( stage.game );

	stock::bytes_copy ( world::world_add ( stage.game, post, stage.game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_write ( stage.game, stage.hero, stage.game.types.position ), place, 8 );
	stock::bytes_copy ( world::world_add ( stage.game, stage.hero, stage.game.types.rotation ), turn, 16 );

	world::entity holder = ties_add ( stage, TIES_FOLLOW, hand.get ( ), "", post );

	world::snapshot_take ( stage.game, kept );
	animator_ticks ( stage, 12 );
	animator_pose ( stage, posed );

	uint64_t first = world::snapshot_hash ( stage.game );
	stock::vector3d there = play::posture_to_world ( world::transforms_world ( stage.game, stage.hero ), limbs_place ( stage.model->bones, posed, FIGURE_FOREARM_L ) );

	report.expect ( stock::abs ( there.x - place [ 0 ] ) + stock::abs ( there.y - place [ 1 ] ) + stock::abs ( there.z - place [ 2 ] ) < 0.0001, "a tie_3d puts the left forearm of a turned, walking character on an entity" );
	report.expect ( world::snapshot_restore ( stage.game, kept ), "the world goes back 12 ticks" );
	animator_ticks ( stage, 12 );
	report.expect ( world::snapshot_hash ( stage.game ) == first, "and comes to the same bits again" );
	world::world_destroy ( stage.game, post );
	animator_ticks ( stage, 1 );
	animator_pose ( stage, posed );
	report.expect ( stock::length ( limbs_place ( stage.model->bones, posed, FIGURE_FOREARM_L ) - limbs_place ( stage.model->bones, posed, FIGURE_ARM_L ) ) < 0.5f && world::world_has ( stage.game, holder, stage.game.types.tie_3d ), "with the entity gone the arm goes back to the walk" );
	animator_stage_close ( stage );

}

void tests::ties_tests ( suite& into ) {

	into.add ( "ties_follow_at_the_resting_distance", ties_follow_at_the_resting_distance );
	into.add ( "ties_take_the_share_they_are_given", ties_take_the_share_they_are_given );
	into.add ( "ties_point_and_stay_upright", ties_point_and_stay_upright );
	into.add ( "ties_pass_on_a_share_of_the_twist", ties_pass_on_a_share_of_the_twist );
	into.add ( "ties_hold_characters_on_the_tick_and_rewind", ties_hold_characters_on_the_tick_and_rewind );

}