#include "tests/muscles_tests/muscles_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/ragdoll_tests/ragdoll_tests.h"
#include "animation/skeletal/muscles/muscles.h"
#include "animation/skeletal/ragdolls/ragdolls.h"
#include "physics/dynamics/space/space.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "tests/limbs_tests/limbs_tests.h"

bool tests::muscles_stage ( check& report, animator_stage& stage, const char* clip, float muscle, float carry ) {

	lathe::ragdoll_3d doll;

	if ( !animator_stage_open ( report, stage, nullptr, clip ) )
		return false;

	doll.active = true;
	doll.muscle = muscle;
	doll.carry = carry;
	ragdoll_ground ( stage );

	return world::cells_put ( stage.game, stage.hero, stage.game.types.ragdoll_3d, doll );

}

float tests::muscles_gap ( animator_stage& stage, const char* clip, float time, int32_t joint ) {

	animation::pose posed;
	animation::pose wanted;

	animator_pose ( stage, posed );
	animator_expected ( *stage.model, clip, time, wanted );

	return animator_turn_gap ( posed.locals [ joint ].rotation, wanted.locals [ joint ].rotation );

}

float tests::muscles_hips ( animator_stage& stage ) {

	animation::pose posed;
	stock::list < stock::transform > places;

	animator_pose ( stage, posed );
	animation::skeletons_places ( stage.model->bones, posed, places );

	return places [ FIGURE_HIPS ].position.y;

}

float tests::muscles_raised ( const animator_stage& stage, const animation::pose& posed ) {

	stock::list < stock::transform > places;

	animation::skeletons_places ( stage.model->bones, posed, places );

	return stock::max ( places [ FIGURE_HAND_L ].position.y - places [ FIGURE_ARM_L ].position.y, places [ FIGURE_HAND_R ].position.y - places [ FIGURE_ARM_R ].position.y );

}

float tests::muscles_bent ( animator_stage& stage ) {

	const int32_t joints [ 7 ] = { FIGURE_HIPS, FIGURE_SPINE, FIGURE_CHEST, FIGURE_THIGH_L, FIGURE_THIGH_R, FIGURE_SHIN_L, FIGURE_SHIN_R };
	float total = 0.0f;

	for ( int32_t joint : joints )
		total += muscles_gap ( stage, "Aim", 0.0f, joint );

	return total;

}

void tests::muscles_hit ( animator_stage& stage, stock::vector3 point, stock::vector3 push ) {

	lathe::hit_3d hit;

	hit.who = world::cells_entity ( stage.hero );
	hit.point = { point.x, point.y, point.z };
	hit.impulse = { push.x, push.y, push.z };
	world::events_post ( stage.game, stage.game.types.hit_3d, reinterpret_cast < const uint8_t* > ( &hit ), TYPES_HIT_3D_SIZE );

}

void tests::muscles_hold_a_pose_against_gravity ( check& report ) {

	const float strengths [ 4 ] = { 0.0f, 0.15f, 0.3f, 1.0f };
	float gaps [ 4 ] = { };
	float hips [ 4 ] = { };
	float raised [ 4 ] = { };
	float given [ 4 ] = { };
	float clip = 0.0f;

	for ( int32_t round = 0; round < 4; round++ ) {

		animator_stage stage;

		if ( muscles_stage ( report, stage, "Aim", strengths [ round ], 1.0f ) ) {

			animation::pose posed;
			animation::pose wanted;

			animator_ticks ( stage, 600 );
			animator_pose ( stage, posed );
			animator_expected ( *stage.model, "Aim", 0.0f, wanted );
			clip = muscles_raised ( stage, wanted );
			raised [ round ] = muscles_raised ( stage, posed );
			gaps [ round ] = muscles_gap ( stage, "Aim", 0.0f, FIGURE_ARM_L ) + muscles_gap ( stage, "Aim", 0.0f, FIGURE_ARM_R );
			hips [ round ] = muscles_hips ( stage );

			stock::list < stock::transform > places;

			animation::skeletons_places ( stage.model->bones, posed, places );
			muscles_hit ( stage, places [ FIGURE_HAND_L ].position, { 0.0f, -6.0f, 0.0f } );

			stock::vector3 before = places [ FIGURE_HAND_L ].position;

			for ( int32_t tick = 0; tick < 60; tick++ ) {

				animator_ticks ( stage, 1 );
				animator_pose ( stage, posed );
				animation::skeletons_places ( stage.model->bones, posed, places );
				given [ round ] = stock::max ( given [ round ], stock::length ( places [ FIGURE_HAND_L ].position - before ) );

			}

		}

		animator_stage_close ( stage );

	}

	report.expect ( hips [ 0 ] > 0.9f && hips [ 3 ] > 0.9f, stock::writer ( ).add ( "carried, the hips stay up: " ).fixed ( static_cast < double > ( hips [ 0 ] ), 3 ).add ( " m limp, " ).fixed ( static_cast < double > ( hips [ 3 ] ), 3 ).add ( " m with muscles" ).get ( ) );
	report.expect ( raised [ 0 ] < clip - 0.4f && raised [ 1 ] > raised [ 0 ] + 0.05f && raised [ 2 ] > raised [ 1 ] + 0.05f && stock::abs ( raised [ 2 ] - clip ) < 0.005f && stock::abs ( raised [ 3 ] - clip ) < 0.005f, stock::writer ( ).add ( "the clip holds the higher hand " ).fixed ( static_cast < double > ( clip ), 3 ).add ( " m over its shoulder, and after ten seconds it is at " ).fixed ( static_cast < double > ( raised [ 0 ] ), 3 ).add ( " m limp, " ).fixed ( static_cast < double > ( raised [ 1 ] ), 3 ).add ( " m with muscles of 0.15, " ).fixed ( static_cast < double > ( raised [ 2 ] ), 3 ).add ( " m with 0.3 and " ).fixed ( static_cast < double > ( raised [ 3 ] ), 3 ).add ( " m with 1" ).get ( ) );
	report.expect ( given [ 2 ] < given [ 1 ] * 0.9f && given [ 3 ] < given [ 2 ] * 0.5f, stock::writer ( ).add ( "pushed down, a hand gives less the stronger its muscles are: " ).fixed ( static_cast < double > ( given [ 1 ] ), 3 ).add ( " m with 0.15, " ).fixed ( static_cast < double > ( given [ 2 ] ), 3 ).add ( " m with 0.3 and " ).fixed ( static_cast < double > ( given [ 3 ] ), 3 ).add ( " m with 1" ).get ( ) );
	report.expect ( gaps [ 0 ] > 1.0f && gaps [ 3 ] < 0.01f, stock::writer ( ).add ( "raised arms hang when limp and are held up by muscles: " ).fixed ( static_cast < double > ( gaps [ 0 ] ), 3 ).add ( " and " ).fixed ( static_cast < double > ( gaps [ 3 ] ), 3 ).add ( " radians off the clip" ).get ( ) );

}

void tests::muscles_stand_as_straight_as_the_clip ( check& report ) {

	const int32_t joints [ 4 ] = { FIGURE_THIGH_L, FIGURE_THIGH_R, FIGURE_SHIN_L, FIGURE_SHIN_R };
	const float strengths [ 2 ] = { 1.0f, 0.6f };

	for ( float strength : strengths ) {

		animator_stage stage;

		if ( muscles_stage ( report, stage, "Aim", strength, strength ) ) {

			float worst = 0.0f;

			limbs_box ( stage.game, 0.0f, -0.45f, 0.0f, 20.0f, 1.0f, 20.0f );

			for ( int32_t tick = 0; tick < 600; tick++ ) {

				animator_ticks ( stage, 1 );

				for ( int32_t joint : joints )
					worst = stock::max ( worst, muscles_gap ( stage, "Aim", 0.0f, joint ) );

			}

			report.expect ( worst < 0.03f, stock::writer ( ).add ( "standing for ten seconds on a floor five centimeters higher than the clip has it, legs held by muscles of " ).fixed ( static_cast < double > ( strength ), 1 ).add ( " are never more than " ).fixed ( static_cast < double > ( worst ), 4 ).add ( " radians off the clip" ).get ( ) );

		}

		animator_stage_close ( stage );

	}

}

void tests::ragdoll_feet_end_at_the_sole ( check& report ) {

	animator_stage stage;

	if ( animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animation::ragdoll_plan plan;
		animation::ragdoll_state state;
		animation::pose rest;
		float lowest = 10.0f;

		animation::ragdolls_plan_make ( *stage.model, 70.0f, plan );
		animation::skeletons_rest ( stage.model->bones, rest );
		animation::ragdolls_start ( *stage.model, plan, rest, stock::transform ( ), { }, state );

		for ( int32_t p = 0; p < plan.parts.count ( ); p++ ) {

			stock::vector3 reach = stock::rotate ( state.bodies [ p ].rotation, { 0.0f, stock::length ( plan.parts [ p ].b - plan.parts [ p ].a ) * 0.5f, 0.0f } );

			lowest = stock::min ( lowest, state.bodies [ p ].position.y - stock::abs ( reach.y ) - plan.parts [ p ].radius );

		}

		float sole = animation::ragdolls_sole ( *stage.model );

		report.expect ( stock::abs ( lowest - sole ) < 0.005f, stock::writer ( ).add ( "the model's lowest point is at " ).fixed ( static_cast < double > ( sole ), 4 ).add ( " m and its ragdoll's at " ).fixed ( static_cast < double > ( lowest ), 4 ).get ( ) );

	}

	animator_stage_close ( stage );

}

void tests::carried_ragdolls_walk_with_their_clip ( check& report ) {

	animator_stage stage;

	if ( !muscles_stage ( report, stage, "Walk", 1.0f, 1.0f ) ) {

		animator_stage_close ( stage );

		return;

	}

	float worst = 0.0f;
	float lowest = 10.0f;

	animator_ticks ( stage, 60 );

	for ( int32_t tick = 60; tick < 180; tick++ ) {

		animator_ticks ( stage, 1 );
		worst = stock::max ( worst, muscles_gap ( stage, "Walk", static_cast < float > ( ( tick + 1 ) % 60 ) / 60.0f, FIGURE_THIGH_L ) );
		lowest = stock::min ( lowest, muscles_hips ( stage ) );

	}

	report.expect ( lowest > 0.85f && worst < 0.35f, stock::writer ( ).add ( "over two seconds of a walk the hips never sink under " ).fixed ( static_cast < double > ( lowest ), 3 ).add ( " m and a thigh follows its clip within " ).fixed ( static_cast < double > ( worst ), 3 ).add ( " radians" ).get ( ) );
	animator_stage_close ( stage );

}

void tests::hit_ragdolls_give_way_and_come_back ( check& report ) {

	const char* names [ 5 ] = { "in the chest from the front", "hard in the chest from the front", "hard in the chest from behind", "hard in the chest from the side", "on a shin from the side" };
	const stock::vector3 points [ 5 ] = { { 0.0f, 1.25f, 0.05f }, { 0.0f, 1.25f, 0.05f }, { 0.0f, 1.25f, -0.05f }, { 0.1f, 1.25f, 0.0f }, { 0.1f, 0.3f, 0.0f } };
	const stock::vector3 pushes [ 5 ] = { { 0.0f, 0.0f, -20.0f }, { 0.0f, 0.0f, -60.0f }, { 0.0f, 0.0f, 60.0f }, { -60.0f, 0.0f, 0.0f }, { 25.0f, 0.0f, 0.0f } };

	for ( int32_t round = 0; round < 5; round++ ) {

		animator_stage stage;

		if ( muscles_stage ( report, stage, "Aim", 0.6f, 0.6f ) ) {

			animator_ticks ( stage, 60 );

			float calm = muscles_bent ( stage );
			float most = 0.0f;

			muscles_hit ( stage, points [ round ], pushes [ round ] );

			for ( int32_t tick = 0; tick < 30; tick++ ) {

				animator_ticks ( stage, 1 );
				most = stock::max ( most, muscles_bent ( stage ) );

			}

			animator_ticks ( stage, 90 );

			float after = muscles_bent ( stage );

			report.expect ( most > calm + 0.05f && after < calm + 0.02f && muscles_hips ( stage ) > 0.9f, stock::writer ( ).add ( "hit " ).add ( names [ round ] ).add ( ", standing on a floor, back and legs give way by " ).fixed ( static_cast < double > ( most - calm ), 3 ).add ( " radians, are back within " ).fixed ( static_cast < double > ( stock::abs ( after - calm ) ), 4 ).add ( " after two seconds, and the hips stay at " ).fixed ( static_cast < double > ( muscles_hips ( stage ) ), 3 ).add ( " m" ).get ( ) );

		}

		animator_stage_close ( stage );

	}

}

void tests::muscles_leave_momentum_as_it_was ( check& report ) {

	animator_stage stage;

	if ( !animator_stage_open ( report, stage, nullptr, "Aim" ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::ragdoll_plan plan;
	animation::ragdoll_state state;
	animation::ragdoll_state wanted;
	animation::pose posed;
	animation::pose rest;
	physics::space space;
	stock::list < int32_t > bodies;
	stock::list < int32_t > joints;

	animation::ragdolls_plan_make ( *stage.model, 70.0f, plan );
	animator_expected ( *stage.model, "Aim", 0.0f, posed );
	animation::skeletons_rest ( stage.model->bones, rest );
	animation::ragdolls_start ( *stage.model, plan, rest, stock::transform ( ), { }, state );
	animation::ragdolls_start ( *stage.model, plan, posed, stock::transform ( ), { }, wanted );
	animation::ragdolls_build ( space, plan, state, 0, 31, 1, bodies, joints );
	animation::muscles_drive ( space, plan, wanted, bodies, 0, 1, 1.0f, 0.0f, 1.0f / 60.0f );

	stock::vector3 linear;
	stock::vector3 turning;
	float moving = 0.0f;
	float parted = 0.0f;

	for ( int32_t p = 0; p < bodies.count ( ); p++ ) {

		const physics::body& one = *physics::space_body ( space, bodies [ p ] );
		animation::muscles_side side;

		animation::muscles_weigh ( one, { }, side );
		linear = linear + one.velocity * one.mass;
		turning = turning + stock::cross ( one.center, one.velocity * one.mass ) + side.inertia * one.angular_velocity;
		moving += stock::length ( one.velocity ) * one.mass;

		if ( plan.parts [ p ].parent < 0 )
			continue;

		const physics::body& above = *physics::space_body ( space, bodies [ plan.parts [ p ].parent ] );
		stock::vector3 joint = above.place.position + stock::rotate ( above.place.rotation, plan.parts [ p ].anchor );
		stock::vector3 apart = one.velocity + stock::cross ( one.angular_velocity, joint - one.center ) - above.velocity - stock::cross ( above.angular_velocity, joint - above.center );

		parted = stock::max ( parted, stock::length ( apart ) );

	}

	report.expect ( moving > 1.0f && stock::length ( linear ) < moving * 0.0001f && stock::length ( turning ) < moving * 0.0001f, stock::writer ( ).add ( "muscles raising both arms move " ).fixed ( static_cast < double > ( moving ), 2 ).add ( " kg m/s about and leave " ).fixed ( static_cast < double > ( stock::length ( linear ) ), 6 ).add ( " over and " ).fixed ( static_cast < double > ( stock::length ( turning ) ), 6 ).add ( " turning" ).get ( ) );
	report.expect ( parted < 0.0001f, "and pull no joint apart" );
	animator_stage_close ( stage );

}

void tests::ragdoll_joints_stay_inside_their_cones ( check& report ) {

	animator_stage stage;

	if ( !muscles_stage ( report, stage, "Aim", 0.0f, 0.0f ) ) {

		animator_stage_close ( stage );

		return;

	}

	animation::ragdoll_plan plan;
	float worst = 0.0f;
	float most = 0.0f;
	float resting = 0.0f;
	int32_t late [ RAGDOLLS_PARTS_MOST ] = { };
	int32_t longest = 0;
	int32_t furthest = 0;

	animation::ragdolls_plan_make ( *stage.model, 70.0f, plan );

	for ( int32_t tick = 0; tick < 300; tick++ ) {

		animation::ragdoll_state state;
		world::store_handle kept;

		animator_ticks ( stage, 1 );
		stock::bytes_copy ( &kept, world::world_read ( stage.game, stage.hero, stage.game.types.ragdoll_3d ) + 40, 8 );

		if ( !animation::ragdolls_state_read ( world::store_bytes ( stage.game.data, kept ), world::store_size ( stage.game.data, kept ), plan.parts.count ( ), state ) )
			continue;

		for ( int32_t p = 0; p < plan.parts.count ( ); p++ ) {

			const animation::ragdoll_part& part = plan.parts [ p ];

			if ( part.parent < 0 || tick < 30 )
				continue;

			stock::vector3 along = stock::rotate ( state.bodies [ p ].rotation, { 0.0f, 1.0f, 0.0f } );
			stock::vector3 rest = stock::rotate ( state.bodies [ part.parent ].rotation * part.rest, { 0.0f, 1.0f, 0.0f } );
			float swung = stock::acos ( stock::clamp ( stock::dot ( along, rest ), -1.0f, 1.0f ) );
			float past = swung - part.swing;

			if ( part.kind == RAGDOLLS_HINGE )
				past = swung - stock::max ( stock::abs ( part.lower ), stock::abs ( part.upper ) );
			else
				most = stock::max ( most, swung );

			if ( past > worst )
				furthest = part.joint;

			worst = stock::max ( worst, past );
			late [ p ] = past > 0.1f ? late [ p ] + 1 : 0;
			longest = stock::max ( longest, late [ p ] );

			if ( tick >= 240 )
				resting = stock::max ( resting, past );

		}

	}

	report.expect ( most > 0.5f && longest <= 6, stock::writer ( ).add ( "falling limp, bones swing up to " ).fixed ( static_cast < double > ( most ), 3 ).add ( " radians; hitting the floor knocks " ).add ( stage.model->bones.joints [ furthest ].name ).add ( " " ).fixed ( static_cast < double > ( stock::max ( worst, 0.0f ) ), 3 ).add ( " past its limit, and no bone stays a tenth past for more than " ).number ( longest ).add ( " ticks" ).get ( ) );
	report.expect ( resting < 0.02f, stock::writer ( ).add ( "lying still, no bone is more than " ).fixed ( static_cast < double > ( stock::max ( resting, 0.0f ) ), 4 ).add ( " radians past its limit" ).get ( ) );
	animator_stage_close ( stage );

}

void tests::muscled_ragdolls_give_the_same_bits ( check& report ) {

	uint64_t hashes [ 2 ] = { };

	for ( int32_t round = 0; round < 2; round++ ) {

		animator_stage stage;

		if ( muscles_stage ( report, stage, "Walk", 0.7f, 0.7f ) ) {

			animator_ticks ( stage, 40 );
			muscles_hit ( stage, { 0.0f, 1.25f, 0.05f }, { 0.0f, 0.0f, -50.0f } );
			animator_ticks ( stage, 260 );
			hashes [ round ] = ragdoll_hash ( stage );

		}

		animator_stage_close ( stage );

	}

	report.expect ( hashes [ 0 ] != 0 && hashes [ 0 ] == hashes [ 1 ], stock::writer ( ).add ( "a walking ragdoll shot in the chest ends in the same bits each run: " ).hex ( hashes [ 0 ], 16 ).get ( ) );

}

void tests::muscles_tests ( suite& into ) {

	into.add ( "muscles_hold_a_pose_against_gravity", muscles_hold_a_pose_against_gravity );
	into.add ( "muscles_stand_as_straight_as_the_clip", muscles_stand_as_straight_as_the_clip );
	into.add ( "ragdoll_feet_end_at_the_sole", ragdoll_feet_end_at_the_sole );
	into.add ( "carried_ragdolls_walk_with_their_clip", carried_ragdolls_walk_with_their_clip );
	into.add ( "hit_ragdolls_give_way_and_come_back", hit_ragdolls_give_way_and_come_back );
	into.add ( "muscles_leave_momentum_as_it_was", muscles_leave_momentum_as_it_was );
	into.add ( "ragdoll_joints_stay_inside_their_cones", ragdoll_joints_stay_inside_their_cones );
	into.add ( "muscled_ragdolls_give_the_same_bits", muscled_ragdolls_give_the_same_bits );

}