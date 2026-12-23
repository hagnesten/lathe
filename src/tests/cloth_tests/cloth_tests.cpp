#include "tests/cloth_tests/cloth_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::cloth_hang ( cloth_bench& bench, const physics::pose& at, int32_t rows_held ) {

	float top = bench.form.rest [ 0 ].y;
	float below = bench.form.rest.back ( ).y;
	float row = 0.0f;

	for ( stock::vector3 point : bench.form.rest )
		if ( point.y < top && ( row == 0.0f || top - point.y < row ) )
			row = top - point.y;

	physics::softness_start ( bench.form, at, { }, bench.state );
	bench.pins.clear ( );

	for ( int32_t i = 0; i < bench.form.rest.count ( ) && below < top; i++ )
		if ( top - bench.form.rest [ i ].y < row * ( static_cast < float > ( rows_held ) - 0.5f ) )
			bench.pins.push ( { i, bench.state.points [ i ] } );

}

void tests::cloth_run ( cloth_bench& bench, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks; i++ ) {

		physics::soft_run run;

		physics::softness_solve ( bench.space, bench.form, bench.rule, bench.zones, bench.pins, bench.state, CLOTH_STEP, run );
		physics::softness_finish ( bench.space, run, CLOTH_STEP );
		physics::space_step ( bench.space, CLOTH_STEP );

	}

}

int32_t tests::cloth_ground ( cloth_bench& bench ) {

	physics::body_definition made;

	made.kind = physics::body_kind::STATIC;
	made.collider.half = { 10.0f, 0.5f, 10.0f };
	made.position = { 0.0f, -0.5f, 0.0f };

	return physics::space_add_body ( bench.space, made );

}

void tests::cloth_weighs_and_rows_stand_apart ( check& report ) {

	cloth_bench bench;
	double mass = 0.0;
	bool apart = true;

	physics::weaving_sheet ( { 2.0f, 3.0f }, 12, 17, bench.fabric, bench.form );

	for ( float light : bench.form.light )
		mass += 1.0 / static_cast < double > ( light );

	report.close ( mass, 2.0 * 3.0 * 0.2, 1.0e-5, "a sheet weighs its size times its weight" );
	report.same ( bench.form.links.count ( ), 12 * 18 + 13 * 17 + 12 * 17, "with a link along every edge" );

	for ( const physics::chain_lanes& chain : bench.form.chain_rows )
		for ( int32_t i = 0; i < chain.count * 4; i++ )
			for ( int32_t k = 0; k < i; k++ )
				apart = apart && ( bench.form.link_rows [ chain.first + i / 4 ].points [ 0 ] [ i % 4 ] != bench.form.link_rows [ chain.first + k / 4 ].points [ 0 ] [ k % 4 ] || bench.form.link_rows [ chain.first + i / 4 ].points [ 0 ] [ i % 4 ] == bench.form.rest.count ( ) );

	for ( const physics::fold_lanes& row : bench.form.fold_rows )
		for ( int32_t i = 0; i < 16; i++ )
			for ( int32_t k = 0; k < i; k++ )
				apart = apart && ( row.points [ i / 4 ] [ i % 4 ] != row.points [ k / 4 ] [ k % 4 ] || row.points [ i / 4 ] [ i % 4 ] == bench.form.rest.count ( ) );

	report.expect ( apart, "and no four that are solved together share a point" );

}

void tests::cloth_stretches_by_its_own_weight ( check& report ) {

	cloth_bench bench;

	bench.fabric.stretch = 0.5f;
	bench.fabric.shear = 100.0f;
	bench.rule.damping = 4.0f;
	physics::weaving_sheet ( { 1.0f, 2.0f }, 10, 20, bench.fabric, bench.form );
	cloth_hang ( bench, physics::pose ( ), 1 );
	cloth_run ( bench, 300 );
	report.close ( static_cast < double > ( -1.0f - bench.state.points [ 20 * 11 + 5 ].y ), 0.2 * 9.81 * 2.0 * 2.0 / ( 2.0 * 200.0 ), 0.001, "two meters of it hang longer by what their weight stretches them" );

}

void tests::cloth_bends_like_a_beam ( check& report ) {

	cloth_bench bench;
	physics::pose at;

	at.rotation = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -stock::pi_float * 0.5f );
	bench.fabric.bend = 0.1f;
	bench.rule.rate = 9600.0f;
	bench.rule.damping = 4.0f;
	bench.rule.air = 0.0f;
	physics::weaving_sheet ( { 0.3f, 0.36f }, 5, 6, bench.fabric, bench.form );
	cloth_hang ( bench, at, 2 );
	cloth_run ( bench, 300 );
	report.close ( static_cast < double > ( -bench.state.points.back ( ).y ), 0.2 * 9.81 * 0.06 * 0.06 * 0.06 * 0.06 * ( 1.0 + 8.0 + 27.0 + 64.0 + 125.0 ) / ( 2.0 * 0.1 ), 0.003, "a stiff strip held at one end sags as a beam of its five rows does" );

}

void tests::cloth_falls_as_fast_as_the_air_lets_it ( check& report ) {

	cloth_bench bench;
	physics::pose at;

	at.rotation = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -stock::pi_float * 0.5f );
	bench.rule.damping = 0.0f;
	physics::weaving_sheet ( { 1.0f, 1.0f }, 8, 8, bench.fabric, bench.form );
	cloth_hang ( bench, at, 0 );
	cloth_run ( bench, 45 );
	report.close ( static_cast < double > ( -bench.state.velocities [ 40 ].y ), static_cast < double > ( stock::sqrt ( 2.0f * 0.2f * 9.81f / 1.2f ) ), 0.03, "a flat sheet falls no faster than the air under it lets it" );

}

void tests::cloth_lies_over_a_ball ( check& report ) {

	cloth_bench bench;
	physics::body_definition ball;
	physics::pose at;
	float least = 1.0f;
	float lowest = 1.0f;

	cloth_ground ( bench );
	ball.kind = physics::body_kind::STATIC;
	ball.collider.kind = physics::shape_kind::SPHERE;
	ball.collider.radius = 0.5f;
	ball.position = { 0.0f, 0.5f, 0.0f };
	physics::space_add_body ( bench.space, ball );
	at.position = { 0.0f, 1.3f, 0.0f };
	at.rotation = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -stock::pi_float * 0.5f );
	physics::weaving_sheet ( { 2.4f, 2.4f }, 30, 30, bench.fabric, bench.form );
	cloth_hang ( bench, at, 0 );

	for ( int32_t i = 0; i < 240; i++ ) {

		cloth_run ( bench, 1 );

		for ( stock::vector3 point : bench.state.points ) {

			least = stock::min ( least, stock::length ( point - ball.position ) - 0.5f );
			lowest = stock::min ( lowest, point.y );

		}

	}

	report.expect ( least > 0.008f, stock::writer ( ).add ( "it never comes nearer to the ball than its thickness, nearest " ).fixed ( static_cast < double > ( least ), 4 ).get ( ) );
	report.expect ( lowest > 0.008f, stock::writer ( ).add ( "nor to the ground, nearest " ).fixed ( static_cast < double > ( lowest ), 4 ).get ( ) );
	report.close ( static_cast < double > ( bench.state.points [ 15 * 31 + 15 ].y ), 1.01, 0.01, "its middle lies on top" );
	report.expect ( bench.state.points [ 0 ].y < 0.05f, stock::writer ( ).add ( "and its corners reach the ground, at " ).fixed ( static_cast < double > ( bench.state.points [ 0 ].y ), 3 ).get ( ) );

}

void tests::cloth_catches_a_falling_ball ( check& report ) {

	cloth_bench bench;
	physics::body_definition ball;
	physics::pose at;

	at.rotation = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -stock::pi_float * 0.5f );
	ball.collider.kind = physics::shape_kind::SPHERE;
	ball.collider.radius = 0.25f;
	ball.mass = 5.0f;
	ball.position = { 0.0f, 1.0f, 0.0f };
	bench.rule.damping = 2.0f;

	int32_t held = physics::space_add_body ( bench.space, ball );

	physics::weaving_sheet ( { 2.0f, 2.0f }, 20, 20, bench.fabric, bench.form );
	cloth_hang ( bench, at, 0 );

	const int32_t held_corners [ 4 ] = { 0, 20, 20 * 21, 21 * 21 - 1 };

	for ( int32_t corner : held_corners )
		bench.pins.push ( { corner, bench.state.points [ corner ] * 0.9f } );

	cloth_run ( bench, 1500 );

	stock::vector3 rests = bench.space.bodies [ held ].place.position;

	report.expect ( rests.y > -1.0f && rests.y < 0.0f && stock::abs ( rests.x ) < 0.05f && stock::abs ( rests.z ) < 0.05f, stock::writer ( ).add ( "a sheet held at its corners catches it, at " ).fixed ( static_cast < double > ( rests.x ), 3 ).add ( " " ).fixed ( static_cast < double > ( rests.y ), 3 ).add ( " " ).fixed ( static_cast < double > ( rests.z ), 3 ).get ( ) );
	cloth_run ( bench, 60 );
	report.close ( static_cast < double > ( stock::length ( bench.space.bodies [ held ].place.position - rests ) ), 0.0, 0.005, "and holds it still" );
	bench.pins.clear ( );
	cloth_run ( bench, 60 );
	report.expect ( bench.space.bodies [ held ].place.position.y < rests.y - 1.0f, "until it is let go" );

}

void tests::cloth_keeps_its_layers_apart ( check& report ) {

	cloth_bench bench;
	physics::soft_form half;
	physics::pose at;
	float nearest = 1.0f;

	cloth_ground ( bench );
	bench.rule.folds = true;
	bench.rule.thickness = 0.015f;
	physics::weaving_sheet ( { 1.0f, 1.0f }, 16, 16, bench.fabric, half );

	stock::list < stock::vector3 > points = half.rest;
	stock::list < int32_t > corners = half.look.corners;
	stock::text why;

	for ( int32_t i = 0; i < half.rest.count ( ); i++ )
		points.push ( half.rest [ i ] * 0.8f + stock::vector3 { 0.02f, 0.01f, 0.2f } );

	for ( int32_t corner : half.look.corners )
		corners.push ( corner + half.rest.count ( ) );

	report.expect ( physics::weaving_model ( points.data ( ), nullptr, points.count ( ), corners.data ( ), corners.count ( ) / 3, bench.fabric, bench.form, why ), "two sheets above each other are one cloth" );
	at.position.y = 0.1f;
	at.rotation = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -stock::pi_float * 0.5f );
	cloth_hang ( bench, at, 0 );

	cloth_run ( bench, 180 );

	stock::vector3 upper;
	stock::vector3 lower;

	for ( int32_t i = 0; i < bench.form.rest.count ( ); i++ ) {

		bool above = bench.form.rest [ i ].z > 0.1f;

		( above ? upper : lower ) = ( above ? upper : lower ) + bench.state.points [ i ] / static_cast < float > ( half.rest.count ( ) );
		nearest = above ? stock::min ( nearest, bench.state.points [ i ].y ) : nearest;

	}

	report.close ( static_cast < double > ( lower.y ), 0.015, 0.002, "the lower one lies on the ground" );
	report.close ( static_cast < double > ( upper.y ), 0.03, 0.003, "and the upper one on it" );
	report.expect ( nearest > 0.025f, stock::writer ( ).add ( "nowhere sinking through, lowest " ).fixed ( static_cast < double > ( nearest ), 4 ).get ( ) );

}

void tests::cloth_sleeps_and_wakes ( check& report ) {

	cloth_bench bench;
	physics::body_definition ball;
	physics::pose at;

	cloth_ground ( bench );
	at.position.y = 0.05f;
	at.rotation = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -stock::pi_float * 0.5f );
	physics::weaving_sheet ( { 1.0f, 1.0f }, 10, 10, bench.fabric, bench.form );
	cloth_hang ( bench, at, 0 );
	cloth_run ( bench, 120 );

	stock::vector3 before = bench.state.points [ 60 ];

	report.expect ( bench.state.quiet >= bench.space.settings.sleep_after, "a sheet on the ground falls asleep" );
	cloth_run ( bench, 30 );
	report.expect ( stock::bytes_equal ( &before, &bench.state.points [ 60 ], sizeof ( before ) ), "and no longer moves at all" );
	ball.collider.kind = physics::shape_kind::SPHERE;
	ball.collider.radius = 0.2f;
	ball.position = { 0.3f, 0.35f, 0.0f };
	ball.velocity = { -2.0f, 0.0f, 0.0f };
	physics::space_add_body ( bench.space, ball );
	cloth_run ( bench, 60 );
	report.expect ( stock::length ( bench.state.points [ 60 ] - before ) > 0.0005f, "until something rolls onto it" );

}

void tests::cloth_tests ( suite& into ) {

	into.add ( "cloth_weighs_and_rows_stand_apart", cloth_weighs_and_rows_stand_apart );
	into.add ( "cloth_stretches_by_its_own_weight", cloth_stretches_by_its_own_weight );
	into.add ( "cloth_bends_like_a_beam", cloth_bends_like_a_beam );
	into.add ( "cloth_falls_as_fast_as_the_air_lets_it", cloth_falls_as_fast_as_the_air_lets_it );
	into.add ( "cloth_lies_over_a_ball", cloth_lies_over_a_ball );
	into.add ( "cloth_catches_a_falling_ball", cloth_catches_a_falling_ball );
	into.add ( "cloth_keeps_its_layers_apart", cloth_keeps_its_layers_apart );
	into.add ( "cloth_sleeps_and_wakes", cloth_sleeps_and_wakes );

}