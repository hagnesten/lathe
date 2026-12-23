#include "tests/stopping_tests/stopping_tests.h"
#include "tests/physics_tests/physics_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::stopping_shoot ( physics::space& in, int32_t body, float x, float y, float z ) {

	in.bodies [ body ].velocity = { x, y, z };
	in.bodies [ body ].gravity_scale = 0.0f;

}

void tests::stopping_fast_shapes_never_pass_a_thin_wall ( check& report ) {

	const char* names [ 4 ] = { "ball", "box", "capsule", "drum" };
	const float speeds [ 4 ] = { 20.0f, 75.0f, 180.0f, 390.0f };

	for ( int32_t kind = 0; kind < 4; kind++ ) {

		for ( float speed : speeds ) {

			physics::space world;
			physics::space_settings settings;
			physics::hull drum;
			physics::shape form = kind == 0 ? physics_sphere ( 0.05f ) : kind == 1 ? physics_box ( 0.05f, 0.05f, 0.05f ) : physics_capsule ( 0.05f, 0.1f );

			settings.speed_most = 400.0f;
			physics::space_start ( world, settings );

			if ( kind == 3 ) {

				physics::hulls_prism ( 0.05f, 0.1f, 12, drum );
				form.kind = physics::shape_kind::HULL;
				form.hull = physics::space_keep_hull ( world, stock::move ( drum ) );

			}

			solver_add ( world, physics_box ( 0.01f, 2.0f, 2.0f ), physics_at ( 0.0f, 0.0f, 0.0f ), physics::body_kind::STATIC );

			bool held = true;

			for ( int32_t i = 0; i < 16; i++ ) {

				int32_t shot = solver_add ( world, form, physics_turned ( -3.0f - 0.37f * static_cast < float > ( i ), 0.2f * static_cast < float > ( i % 4 ) - 0.3f, 0.2f * static_cast < float > ( i / 4 ) - 0.3f, { 0.3f, 1.0f, 0.5f }, 0.4f * static_cast < float > ( i ) ), physics::body_kind::DYNAMIC );

				stopping_shoot ( world, shot, speed, 0.0f, 0.0f );

			}

			for ( int32_t tick = 0; tick < 60; tick++ ) {

				solver_run ( world, 1 );

				for ( const physics::body& one : world.bodies )
					held = held && ( one.kind != physics::body_kind::DYNAMIC || physics::bodies_center ( one, { } ).x < 0.0f );

			}

			stock::writer line;

			line.add ( "a " ).add ( names [ kind ] ).add ( " of ten centimeters stays in front of a wall of two at " ).fixed ( speed, 0 ).add ( " meters a second" );
			report.expect ( held, line.get ( ) );

		}

	}

}

void tests::stopping_works_on_a_sheet_of_triangles ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::shape sheet;
	stock::text why;
	const stock::vector3 points [ 4 ] = { { -5.0f, 0.0f, -5.0f }, { -5.0f, 0.0f, 5.0f }, { 5.0f, 0.0f, 5.0f }, { 5.0f, 0.0f, -5.0f } };
	const int32_t corners [ 6 ] = { 0, 1, 2, 0, 2, 3 };

	physics::space_start ( world, settings );

	if ( !report.expect ( physics::space_shape_mesh ( world, points, 4, corners, 2, sheet, why ), why.get ( ) ) )
		return;

	solver_add ( world, sheet, physics_at ( 0.0f, 0.0f, 0.0f ), physics::body_kind::STATIC );

	int32_t ball = solver_add ( world, physics_sphere ( 0.1f ), physics_at ( 0.3f, 5.0f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t crate = solver_add ( world, physics_box ( 0.1f, 0.1f, 0.1f ), physics_turned ( -2.0f, 5.0f, 0.0f, { 1.0f, 0.3f, 0.2f }, 0.7f ), physics::body_kind::DYNAMIC );

	world.bodies [ ball ].velocity.y = -150.0f;
	world.bodies [ crate ].velocity.y = -150.0f;
	float lowest = 5.0f;

	for ( int32_t tick = 0; tick < 120; tick++ ) {

		solver_run ( world, 1 );

		if ( stock::abs ( world.bodies [ crate ].center.x ) < 4.8f && stock::abs ( world.bodies [ crate ].center.z ) < 4.8f )
			lowest = stock::min ( lowest, world.bodies [ crate ].center.y );

	}

	stock::writer line;

	line.add ( "and a tumbling box never gets under them, its middle no lower than " ).fixed ( lowest, 3 );
	report.close ( world.bodies [ ball ].place.position.y, 0.1, 0.01, "a ball falling at 150 meters a second lands on two triangles without thickness" );
	report.expect ( lowest > 0.0f, line.get ( ) );

}

void tests::stopping_a_fast_ball_bounces_where_it_hits ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::shape form = physics_sphere ( 0.1f );

	form.restitution = 1.0f;
	form.friction = 0.0f;
	physics::space_start ( world, settings );
	solver_add ( world, physics_box ( 0.05f, 2.0f, 2.0f ), physics_at ( 0.0f, 0.0f, 0.0f ), physics::body_kind::STATIC );

	int32_t ball = solver_add ( world, form, physics_at ( -4.0f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );
	float nearest = -4.0f;

	stopping_shoot ( world, ball, 90.0f, 0.0f, 0.0f );

	for ( int32_t tick = 0; tick < 6; tick++ ) {

		solver_run ( world, 1 );
		nearest = stock::max ( nearest, world.bodies [ ball ].place.position.x );

	}

	report.close ( nearest, -0.15, 0.002, "a ball of 0.1 meters at 90 meters a second stops at the wall's face" );
	report.close ( world.bodies [ ball ].velocity.x, -90.0, 0.5, "and with full bounce comes back as fast" );

}

void tests::stopping_two_fast_balls_meet_in_the_middle ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::shape form = physics_sphere ( 0.1f );

	form.restitution = 1.0f;
	physics::space_start ( world, settings );

	int32_t left = solver_add ( world, form, physics_at ( -2.0f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t right = solver_add ( world, form, physics_at ( 2.0f, 0.0f, 0.0f ), physics::body_kind::DYNAMIC );

	stopping_shoot ( world, left, 100.0f, 0.0f, 0.0f );
	stopping_shoot ( world, right, -100.0f, 0.0f, 0.0f );
	solver_run ( world, 6 );
	report.expect ( world.bodies [ left ].place.position.x < world.bodies [ right ].place.position.x, "two balls shot at each other do not pass through" );
	report.close ( world.bodies [ left ].velocity.x, -100.0, 1.0, "they trade their speed" );
	report.close ( world.bodies [ right ].velocity.x, 100.0, 1.0, "both ways" );

}

void tests::stopping_leaves_sliding_and_passing_bodies_alone ( check& report ) {

	physics::space world;
	physics::space_settings settings;
	physics::shape slick = physics_box ( 0.25f, 0.25f, 0.25f );

	slick.friction = 0.0f;
	physics::space_start ( world, settings );

	physics::shape floor = physics_box ( 200.0f, 0.5f, 5.0f );

	floor.friction = 0.0f;
	solver_add ( world, floor, physics_at ( 0.0f, -0.5f, 0.0f ), physics::body_kind::STATIC );

	int32_t sled = solver_add ( world, slick, physics_at ( -50.0f, 0.25f, 0.0f ), physics::body_kind::DYNAMIC );

	solver_run ( world, 5 );
	world.bodies [ sled ].velocity.x = 60.0f;
	solver_run ( world, 60 );
	report.close ( world.bodies [ sled ].place.position.x, 10.0, 0.05, "a box sliding at 60 meters a second over a floor without friction covers 60 meters in a second" );
	report.close ( world.bodies [ sled ].place.position.y, 0.25, 0.01, "without leaving it" );

	physics::shape gate = physics_box ( 0.05f, 2.0f, 2.0f );

	gate.sensor = true;
	solver_add ( world, gate, physics_at ( 20.0f, 0.0f, 0.0f ), physics::body_kind::STATIC );
	solver_run ( world, 20 );
	report.close ( world.bodies [ sled ].place.position.x, 30.0, 0.05, "and a sensor does not hold it" );

}

void tests::stopping_tests ( suite& into ) {
	into.add ( "stopping_fast_shapes_never_pass_a_thin_wall", stopping_fast_shapes_never_pass_a_thin_wall );
	into.add ( "stopping_works_on_a_sheet_of_triangles", stopping_works_on_a_sheet_of_triangles );
	into.add ( "stopping_a_fast_ball_bounces_where_it_hits", stopping_a_fast_ball_bounces_where_it_hits );
	into.add ( "stopping_two_fast_balls_meet_in_the_middle", stopping_two_fast_balls_meet_in_the_middle );
	into.add ( "stopping_leaves_sliding_and_passing_bodies_alone", stopping_leaves_sliding_and_passing_bodies_alone );

}