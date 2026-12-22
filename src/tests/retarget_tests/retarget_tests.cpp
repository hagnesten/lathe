#include "tests/retarget_tests/retarget_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "animation/skeletal/retargeting/retargeting.h"
#include "animation/skeletal/sampling/sampling.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/strings/writer/writer.h"

stock::text tests::retarget_joint_name ( const stock::text& name ) {

	bool left = name.ends ( " L" );
	stock::writer out;

	out.add ( "rig:" ).add ( left ? "Left" : name.ends ( " R" ) ? "Right" : "" );

	for ( int32_t i = 0; i < name.size ( ) - ( left || name.ends ( " R" ) ? 2 : 0 ); i++ )
		if ( name [ i ] != ' ' )
			out.letter ( name [ i ] );

	return out.take ( );

}

bool tests::retarget_other_body ( float legs, animation::skeleton& out, stock::text& why ) {

	figure_body body;
	stock::list < stock::quaternion > turned;
	const int32_t left_out = FIGURE_CHEST + 1;

	figure_joints ( body );
	out = animation::skeleton ( );

	for ( int32_t j = 0; j < FIGURE_JOINTS; j++ ) {

		animation::skeleton_joint made;
		int32_t parent = body.parents [ j ];
		stock::vector3 offset = { body.offsets [ j ] [ 0 ], body.offsets [ j ] [ 1 ], body.offsets [ j ] [ 2 ] };
		stock::quaternion axes = stock::axis_angle ( stock::normalize ( stock::vector3 { 1.0f, 0.5f, -0.25f } ), 0.3f * static_cast < float > ( j ) );
		float dropped = j >= FIGURE_ARM_L && j < FIGURE_ARM_L + 18 ? -RETARGET_TEST_DROP : j >= FIGURE_ARM_R && j < FIGURE_ARM_R + 18 ? RETARGET_TEST_DROP : 0.0f;
		bool leg = j == FIGURE_SHIN_L || j == FIGURE_SHIN_R || j == FIGURE_FOOT_L || j == FIGURE_FOOT_R;

		if ( j == left_out )
			continue;

		if ( parent == left_out ) {

			offset.y += body.offsets [ left_out ] [ 1 ];
			parent = FIGURE_CHEST;

		} else if ( parent > left_out ) {

			parent--;

		}

		if ( j != FIGURE_ARM_L && j != FIGURE_ARM_R )
			offset = stock::rotate ( stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, dropped ), offset );

		offset = offset * ( leg ? legs : RETARGET_TEST_SIZE );

		if ( j == FIGURE_HIPS )
			offset.y += 0.84f * ( legs - RETARGET_TEST_SIZE );

		stock::quaternion above = parent >= 0 ? turned [ parent ] : stock::quaternion ( );

		made.name = retarget_joint_name ( body.names [ j ] );
		made.parent = parent;
		made.rest.position = stock::rotate ( stock::conjugate ( above ), offset );
		made.rest.rotation = stock::normalize ( stock::conjugate ( above ) * axes );
		turned.push ( axes );
		out.joints.push ( stock::move ( made ) );

	}

	return animation::skeletons_order ( out, why );

}

bool tests::retarget_pair ( check& report, float legs, models::model& made, animation::skeleton& from, animation::skeleton& to, animation::anatomy& from_body, animation::anatomy& to_body ) {

	stock::text why;

	if ( !limbs_humanoid ( report, made, from ) || !report.expect ( retarget_other_body ( legs, to, why ), "a second body with other names, sizes and joint axes is made" ) )
		return false;

	animation::anatomy_make ( from, from_body );
	animation::anatomy_make ( to, to_body );

	return true;

}

void tests::joint_names_of_many_rigs_are_read ( check& report ) {

	const retarget_known_name known [ 18 ] = {
		{ "rig:Hips", "hips" }, { "pelvis", "hips" }, { "neck_01", "neck" }, { "Bip01 Head", "head" },
		{ "rig:LeftForeArm", "left forearm" }, { "lowerarm_r", "right forearm" }, { "L_Elbow", "left forearm" }, { "Bip01 R UpperArm", "right arm" },
		{ "clavicle_l", "left shoulder" }, { "Wrist.R", "right hand" }, { "rig:LeftHandIndex1", "left index 1" }, { "pinky_01_r", "right little 1" },
		{ "RightUpLeg", "right thigh" }, { "Bip01 L Thigh", "left thigh" }, { "R_Hip", "right thigh" }, { "calf_l", "left shin" }, { "ankle_l", "left foot" }, { "rig:LeftToeBase", "left toe" }
	};

	const char* ignored [ 6 ] = { "upperarm_twist_01_l", "ik_hand_l", "HeadTop_End", "spine_02", "weapon", "index_metacarpal_l" };
	animation::anatomy none;

	for ( int32_t& part : none.parts )
		part = -1;

	for ( const retarget_known_name& one : known ) {

		int32_t part = animation::anatomy_guess ( animation::anatomy_name_read ( stock::text ( one.joint ) ), none );
		stock::writer said;

		said.add ( one.joint ).add ( " is the " ).add ( one.part ).add ( ", read as " ).add ( part >= 0 ? animation::anatomy_part_name ( part ) : stock::text ( "nothing" ) );
		report.expect ( part >= 0 && animation::anatomy_part_name ( part ) == one.part && animation::anatomy_part_find ( one.part ) == part, said.get ( ) );

	}

	for ( const char* one : ignored )
		report.expect ( animation::anatomy_guess ( animation::anatomy_name_read ( stock::text ( one ) ), none ) < 0, stock::writer ( ).add ( one ).add ( " is no part of the body map" ).get ( ) );

}

void tests::bodies_are_mapped_and_kept_in_files ( check& report ) {

	models::model made;
	animation::skeleton bones;
	animation::anatomy body;
	animation::anatomy again;
	stock::text missing;
	stock::text written;
	stock::text why;
	bool every = true;

	if ( !limbs_humanoid ( report, made, bones ) )
		return;

	animation::anatomy_make ( bones, body );

	for ( int32_t part : body.parts )
		every = every && part >= 0;

	report.expect ( every && animation::anatomy_whole ( body, missing ), "the humanoid's 49 parts are all found by name" );
	report.expect ( body.parts [ animation::anatomy_part ( 1, ANATOMY_SHIN ) ] == FIGURE_SHIN_R && body.parts [ ANATOMY_HIPS ] == FIGURE_HIPS, "the right shin and the hips are the joints of those names" );
	report.expect ( body.spine.count ( ) == 3 && body.spine [ 0 ] == FIGURE_SPINE && body.spine [ 1 ] == FIGURE_CHEST, "the spine is the three joints between the hips and the neck, lowest first" );
	report.expect ( body.partners [ FIGURE_ARM_L ] == FIGURE_ARM_R && body.partners [ FIGURE_ARM_R ] == FIGURE_ARM_L && body.partners [ FIGURE_HEAD ] == FIGURE_HEAD, "left and right joints are paired and the head stands alone" );

	body.parts [ ANATOMY_HEAD ] = FIGURE_HEAD - 1;
	body.parts [ animation::anatomy_part ( 0, ANATOMY_TOE ) ] = -1;
	body.borrowed.push ( stock::text ( "art/walks.glb" ) );
	animation::anatomy_write ( body, bones, written );
	animation::anatomy_make ( bones, again );
	report.expect ( animation::anatomy_read ( written.get ( ), written.size ( ), bones, again, why ), why.empty ( ) ? "the body file reads back" : why.get ( ) );

	bool same = again.borrowed.count ( ) == 1 && again.borrowed [ 0 ] == "art/walks.glb";

	for ( int32_t p = 0; p < ANATOMY_PARTS; p++ )
		same = same && again.parts [ p ] == body.parts [ p ];

	report.expect ( same, "a head moved to another joint, a toe set to none and the models borrowed from come back as they were" );

	const stock::text wrong ( "{ \"parts\": { \"left hand\": \"Claw\" } }" );

	report.expect ( !animation::anatomy_read ( wrong.get ( ), wrong.size ( ), bones, again, why ) && why == "the body file puts the left hand on Claw, a joint the model does not have", why.get ( ) );

}

void tests::walks_carry_over_to_another_body ( check& report ) {

	models::model made;
	animation::skeleton from;
	animation::skeleton to;
	animation::anatomy from_body;
	animation::anatomy to_body;
	animation::retarget_plan plan;
	models::model_clip carried;
	stock::text why;
	const int32_t limbs [ RETARGET_TEST_PAIRS / 2 ] [ 2 ] = { { ANATOMY_ARM, ANATOMY_FOREARM }, { ANATOMY_FOREARM, ANATOMY_HAND }, { ANATOMY_HAND, ANATOMY_FINGERS + 6 }, { ANATOMY_THIGH, ANATOMY_SHIN }, { ANATOMY_SHIN, ANATOMY_FOOT } };
	const float times [ 5 ] = { 0.0f, 0.2f, 0.45f, 0.8f, 1.0f };
	float bent = 0.0f;
	float missed = 0.0f;

	if ( !retarget_pair ( report, RETARGET_TEST_SIZE, made, from, to, from_body, to_body ) )
		return;

	report.expect ( animation::retargeting_plan ( from, from_body, to, to_body, plan, why ), why.empty ( ) ? "the two bodies are matched" : why.get ( ) );
	report.expect ( animation::retargeting_clip ( plan, made.clips [ 1 ], carried, why ) && carried.name == "Walk" && carried.length == made.clips [ 1 ].length, "the walk is carried over with its name and length" );

	for ( float time : times ) {

		animation::pose given;
		animation::pose posed;
		stock::list < stock::transform > source;
		stock::list < stock::transform > target;

		animation::skeletons_rest ( from, given );
		animation::skeletons_rest ( to, posed );
		animation::sampling_clip ( from, made.clips [ 1 ], time, given );
		animation::sampling_clip ( to, carried, time, posed );
		animation::skeletons_places ( from, given, source );
		animation::skeletons_places ( to, posed, target );

		for ( int32_t p = 0; p < RETARGET_TEST_PAIRS; p++ ) {

			int32_t upper = animation::anatomy_part ( p % 2, limbs [ p / 2 ] [ 0 ] );
			int32_t lower = animation::anatomy_part ( p % 2, limbs [ p / 2 ] [ 1 ] );

			bent = stock::max ( bent, stock::angle_between ( source [ from_body.parts [ lower ] ].position - source [ from_body.parts [ upper ] ].position, target [ to_body.parts [ lower ] ].position - target [ to_body.parts [ upper ] ].position ) );

		}

		stock::vector3 hips = source [ FIGURE_HIPS ].position * RETARGET_TEST_SIZE;

		missed = stock::max ( missed, stock::length ( target [ to_body.parts [ ANATOMY_HIPS ] ].position - hips ) );

	}

	stock::writer said;

	said.add ( "every arm, hand and leg points the way it does on the first body, though the arms rest 0.8 lower: off by at most " ).fixed ( bent, 5 ).add ( " radians" );
	report.expect ( bent < 0.003f, said.get ( ) );
	said.clear ( );
	said.add ( "and a body a quarter larger walks a quarter further and higher: the hips are off by at most " ).fixed ( missed, 5 );
	report.expect ( missed < 0.0005f, said.get ( ) );

}

void tests::feet_land_where_longer_legs_put_them ( check& report ) {

	models::model made;
	animation::skeleton from;
	animation::skeleton to;
	animation::anatomy from_body;
	animation::anatomy to_body;
	animation::retarget_plan plan;
	animation::pose given;
	animation::pose posed;
	stock::text why;
	const float times [ 4 ] = { 0.1f, 0.3f, 0.6f, 0.9f };
	float missed = 0.0f;

	if ( !retarget_pair ( report, 1.5f, made, from, to, from_body, to_body ) )
		return;

	report.expect ( animation::retargeting_plan ( from, from_body, to, to_body, plan, why ) && stock::abs ( plan.size - 1.5f ) < 0.0001f, "legs one and a half times as long size the travel by one and a half" );

	for ( float time : times ) {

		animation::skeletons_rest ( from, given );
		animation::sampling_clip ( from, made.clips [ 1 ], time, given );
		animation::retargeting_pose ( plan, given, posed );

		for ( int32_t side = 0; side < 2; side++ ) {

			int32_t foot = animation::anatomy_part ( side, ANATOMY_FOOT );
			animation::pose still;
			animation::pose other_still;

			animation::skeletons_rest ( from, still );
			animation::skeletons_rest ( to, other_still );

			stock::vector3 moved = limbs_place ( from, given, from_body.parts [ foot ] ) - limbs_place ( from, still, from_body.parts [ foot ] );
			stock::vector3 wanted = limbs_place ( to, other_still, to_body.parts [ foot ] ) + moved * 1.5f;

			missed = stock::max ( missed, stock::length ( limbs_place ( to, posed, to_body.parts [ foot ] ) - wanted ) );

		}

	}

	stock::writer said;

	said.add ( "each foot moves one and a half times as far from its rest place as on the first body: off by at most " ).fixed ( missed, 5 );
	report.expect ( missed < 0.002f, said.get ( ) );

}

void tests::bodies_without_a_joint_are_refused_by_name ( check& report ) {

	models::model made;
	animation::skeleton from;
	animation::skeleton to;
	animation::anatomy from_body;
	animation::anatomy to_body;
	animation::retarget_plan plan;
	stock::text why;

	if ( !retarget_pair ( report, RETARGET_TEST_SIZE, made, from, to, from_body, to_body ) )
		return;

	to_body.parts [ animation::anatomy_part ( 1, ANATOMY_HAND ) ] = -1;
	report.expect ( !animation::retargeting_plan ( from, from_body, to, to_body, plan, why ) && why == "this model has no joint marked as the right hand", why.get ( ) );
	from_body.parts [ ANATOMY_HIPS ] = -1;
	report.expect ( !animation::retargeting_plan ( from, from_body, to, to_body, plan, why ) && why == "the model the clips come from has no joint marked as the hips", why.get ( ) );

}

void tests::retarget_tests ( suite& into ) {

	into.add ( "joint_names_of_many_rigs_are_read", joint_names_of_many_rigs_are_read );
	into.add ( "bodies_are_mapped_and_kept_in_files", bodies_are_mapped_and_kept_in_files );
	into.add ( "walks_carry_over_to_another_body", walks_carry_over_to_another_body );
	into.add ( "feet_land_where_longer_legs_put_them", feet_land_where_longer_legs_put_them );
	into.add ( "bodies_without_a_joint_are_refused_by_name", bodies_without_a_joint_are_refused_by_name );

}