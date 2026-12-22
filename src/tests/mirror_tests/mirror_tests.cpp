#include "tests/mirror_tests/mirror_tests.h"
#include "tests/animator_tests/animator_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/limbs_tests/limbs_tests.h"
#include "animation/skeletal/mirroring/mirroring.h"
#include "animation/skeletal/sampling/sampling.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::mirrored_poses_swap_left_and_right ( check& report ) {

	models::model made;
	animation::skeleton bones;
	animation::anatomy body;
	animation::pose posed;
	animation::pose mirrored;
	animation::pose back;
	stock::list < animation::mirror_link > plan;
	stock::list < stock::transform > rest;
	stock::list < stock::transform > places;
	stock::list < stock::transform > swapped;
	float missed = 0.0f;
	float returned = 0.0f;
	stock::writer said;

	if ( !limbs_humanoid ( report, made, bones ) )
		return;

	animation::anatomy_make ( bones, body );
	animation::skeletons_rest ( bones, posed );
	animation::skeletons_places ( bones, posed, rest );
	animation::sampling_clip ( bones, made.clips [ 1 ], 0.3f, posed );
	posed.locals [ FIGURE_CHEST ].rotation = stock::axis_angle ( stock::normalize ( stock::vector3 { 0.2f, 1.0f, 0.4f } ), 0.7f );
	posed.locals [ FIGURE_FOREARM_L ].rotation = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, 1.1f );
	animation::mirroring_plan ( bones, rest, body.partners, plan );
	animation::mirroring_pose ( plan, posed, mirrored );
	animation::mirroring_pose ( plan, mirrored, back );
	animation::skeletons_places ( bones, posed, places );
	animation::skeletons_places ( bones, mirrored, swapped );

	for ( int32_t j = 0; j < FIGURE_JOINTS; j++ ) {

		stock::vector3 wanted = places [ body.partners [ j ] ].position;

		wanted.x = -wanted.x;
		missed = stock::max ( missed, stock::length ( swapped [ j ].position - wanted ) );
		returned = stock::max ( returned, stock::angle_between ( back.locals [ j ].rotation, posed.locals [ j ].rotation ) );

	}

	said.add ( "every joint stands where its partner stood, on the other side of the middle: off by at most " ).fixed ( missed, 6 );
	report.expect ( missed < 0.00001f, said.get ( ) );
	report.expect ( stock::length ( swapped [ FIGURE_HAND_R ].position - places [ FIGURE_HAND_R ].position ) > 0.1f, "and the pose is another one: the right hand has moved over 10 cm" );
	report.expect ( returned < 0.002f, "mirrored twice the pose is the first one again" );

}

void tests::joints_without_a_partner_rest ( check& report ) {

	models::model made;
	animation::skeleton bones;
	animation::anatomy body;
	animation::skeleton_joint prop;
	animation::pose posed;
	animation::pose mirrored;
	stock::list < animation::mirror_link > plan;
	stock::list < stock::transform > rest;
	stock::text why;

	if ( !limbs_humanoid ( report, made, bones ) )
		return;

	prop.name = stock::text ( "Sword" );
	prop.parent = FIGURE_HAND_R;
	prop.rest.position = { -0.1f, 0.02f, 0.0f };
	bones.joints.push ( prop );

	int32_t sword = bones.joints.count ( ) - 1;

	bones.joints [ FIGURE_FOREARM_L ].name = stock::text ( "Cap" );
	report.expect ( animation::skeletons_order ( bones, why ), "a sword is put in the right hand" );
	animation::anatomy_make ( bones, body );
	report.expect ( body.partners [ sword ] == -1 && body.partners [ FIGURE_FOREARM_R ] == -1, "neither the sword nor a forearm whose other side has a strange name has a partner" );
	body.parts [ animation::anatomy_part ( 0, ANATOMY_FOREARM ) ] = FIGURE_FOREARM_L;
	animation::anatomy_finish ( bones, body );
	report.expect ( body.partners [ FIGURE_FOREARM_R ] == FIGURE_FOREARM_L && body.partners [ FIGURE_HAND_L ] == FIGURE_HAND_R, "set as the left forearm by hand it pairs with the right one, and so do the hands below" );
	animation::skeletons_rest ( bones, posed );
	animation::skeletons_places ( bones, posed, rest );
	posed.locals [ sword ].position.y = 0.5f;
	animation::mirroring_plan ( bones, rest, body.partners, plan );
	animation::mirroring_pose ( plan, posed, mirrored );
	report.expect ( mirrored.locals [ sword ].position.x == -0.1f && mirrored.locals [ sword ].position.y == 0.02f, "mirrored, the sword rests in the right hand" );

}

void tests::mirrored_points_strafe_the_other_way ( check& report ) {

	float went [ 2 ] = { };
	float hand [ 2 ] = { };

	for ( int32_t round = 0; round < 2; round++ ) {

		animator_stage stage;

		if ( !animator_stage_open ( report, stage, MIRROR_TEST_FILE, nullptr ) ) {

			animator_stage_close ( stage );

			return;

		}

		stock::vector3d place;
		animation::pose posed;

		world::world_write ( stage.game, stage.hero, stage.game.types.animator_3d ) [ 46 ] = 1;
		animator_set ( stage, "side", round == 0 ? -1.0f : 1.0f );
		animator_ticks ( stage, 50 );
		stock::bytes_copy ( &place, world::world_read ( stage.game, stage.hero, stage.game.types.position ), 24 );
		animator_pose ( stage, posed );
		went [ round ] = static_cast < float > ( place.x );
		hand [ round ] = limbs_place ( stage.model->bones, posed, round == 0 ? FIGURE_HAND_L : FIGURE_HAND_R ).x;
		animator_stage_close ( stage );

	}

	stock::writer said;

	said.add ( "one clip strafes both ways: with root motion it goes " ).fixed ( went [ 0 ], 3 ).add ( " m and mirrored " ).fixed ( went [ 1 ], 3 );
	report.expect ( stock::abs ( went [ 0 ] ) > 0.5f && stock::abs ( went [ 0 ] + went [ 1 ] ) < 0.0001f, said.get ( ) );
	report.expect ( stock::abs ( hand [ 0 ] ) > 0.1f && stock::abs ( hand [ 0 ] + hand [ 1 ] ) < 0.0001f, "and the right hand swings as the left one did" );

}

void tests::mirror_marks_are_kept_in_machine_files ( check& report ) {

	const stock::text file ( MIRROR_TEST_FILE );
	animation::machine made;
	animation::machine again;
	stock::text written;
	stock::text why;

	report.expect ( animation::machines_read ( file.get ( ), file.size ( ), made, why ), why.empty ( ) ? "a machine with mirrored clips is read" : why.get ( ) );
	animation::machines_write ( made, written );

	if ( !report.expect ( animation::machines_read ( written.get ( ), written.size ( ), again, why ) && again.layers.count ( ) == 1 && again.layers [ 0 ].states.count ( ) == 2, "and reads back once written" ) )
		return;

	const animation::machine_state& strafe = again.layers [ 0 ].states [ 0 ];

	report.expect ( strafe.points.count ( ) == 2 && !strafe.points [ 0 ].mirror && strafe.points [ 1 ].mirror && again.layers [ 0 ].states [ 1 ].points [ 0 ].mirror, "with the same clips mirrored, in the spread and in the state with one clip" );

}

void tests::mirror_tests ( suite& into ) {

	into.add ( "mirrored_poses_swap_left_and_right", mirrored_poses_swap_left_and_right );
	into.add ( "joints_without_a_partner_rest", joints_without_a_partner_rest );
	into.add ( "mirrored_points_strafe_the_other_way", mirrored_points_strafe_the_other_way );
	into.add ( "mirror_marks_are_kept_in_machine_files", mirror_marks_are_kept_in_machine_files );

}