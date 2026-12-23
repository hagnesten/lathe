#include "tests/triangles_tests/triangles_tests.h"
#include "tests/physics_tests/physics_tests.h"
#include "tests/solver_tests/solver_tests.h"
#include "tests/walking_tests/walking_tests.h"
#include "physics/dynamics/queries/queries.h"
#include "physics/moving/walking/walking.h"
#include "jobs/pool/pool.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void tests::triangles_quad ( mesh_soup& into, stock::vector3 a, stock::vector3 b, stock::vector3 c, stock::vector3 d ) {

	int32_t first = into.points.count ( );
	const stock::vector3 points [ 4 ] = { a, b, c, d };
	const int32_t corners [ 6 ] = { first, first + 1, first + 2, first, first + 2, first + 3 };

	into.points.add ( points, 4 );
	into.corners.add ( corners, 6 );

}

void tests::triangles_cube ( mesh_soup& into, float half ) {

	float h = half;

	triangles_quad ( into, { -h, h, -h }, { -h, h, h }, { h, h, h }, { h, h, -h } );
	triangles_quad ( into, { -h, -h, -h }, { h, -h, -h }, { h, -h, h }, { -h, -h, h } );
	triangles_quad ( into, { h, -h, -h }, { h, h, -h }, { h, h, h }, { h, -h, h } );
	triangles_quad ( into, { -h, -h, -h }, { -h, -h, h }, { -h, h, h }, { -h, h, -h } );
	triangles_quad ( into, { -h, -h, h }, { h, -h, h }, { h, h, h }, { -h, h, h } );
	triangles_quad ( into, { -h, -h, -h }, { -h, h, -h }, { h, h, -h }, { h, -h, -h } );

}

void tests::triangles_field ( mesh_soup& into, int32_t along, int32_t across, float cell, float bump ) {

	auto point = [ & ] ( int32_t x, int32_t z ) {

		return stock::vector3 { static_cast < float > ( x ) * cell, bump * stock::sin ( static_cast < float > ( x * 7 + z * 13 ) ), static_cast < float > ( z ) * cell };

	};

	for ( int32_t x = 0; x < along; x++ )
		for ( int32_t z = 0; z < across; z++ )
			triangles_quad ( into, point ( x, z ), point ( x, z + 1 ), point ( x + 1, z + 1 ), point ( x + 1, z ) );

}

void tests::triangles_place ( physics::space& in, const mesh_soup& soup, const physics::pose& at ) {

	physics::shape form;
	stock::text why;

	if ( physics::space_shape_mesh ( in, soup.points.data ( ), soup.points.count ( ), soup.corners.data ( ), soup.corners.count ( ) / 3, form, why ) )
		solver_add ( in, form, at, physics::body_kind::STATIC );

}

void tests::triangles_know_which_edges_are_ridges ( check& report ) {

	mesh_soup soup;
	physics::mesh cube;
	physics::mesh floor;
	stock::text why;
	int32_t flat = 0;
	int32_t ridges = 0;
	int32_t open = 0;

	triangles_cube ( soup, 0.5f );
	report.expect ( physics::meshes_build ( soup.points.data ( ), soup.points.count ( ), soup.corners.data ( ), soup.corners.count ( ) / 3, cube, why ) && cube.points.count ( ) == 8 && cube.faces.count ( ) == 12, "a cube of 24 corners welds to 8 points and 12 triangles" );

	for ( const physics::mesh_face& face : cube.faces )
		for ( physics::mesh_edge edge : face.edges )
			edge == physics::mesh_edge::FLAT ? flat++ : edge == physics::mesh_edge::RIDGE ? ridges++ : open++;

	report.expect ( flat == 12 && ridges == 24 && open == 0, "its six diagonals are flat and its twelve edges are ridges, each seen from both sides" );

	mesh_soup dent;

	triangles_quad ( dent, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 0.0f } );
	triangles_quad ( dent, { 1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 0.0f } );
	physics::meshes_build ( dent.points.data ( ), dent.points.count ( ), dent.corners.data ( ), 4, floor, why );
	flat = 0;
	ridges = 0;

	for ( const physics::mesh_face& face : floor.faces )
		for ( physics::mesh_edge edge : face.edges )
			edge == physics::mesh_edge::FLAT ? flat++ : ridges += edge == physics::mesh_edge::RIDGE ? 1 : 0;

	report.expect ( flat == 6 && ridges == 0, "and the corner where a floor meets a wall is no ridge" );

}

void tests::triangles_refuse_what_is_no_mesh ( check& report ) {

	const stock::vector3 points [ 3 ] = { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 2.0f, 0.0f, 0.0f } };
	const int32_t line [ 3 ] = { 0, 1, 2 };
	const int32_t wrong [ 3 ] = { 0, 1, 3 };
	physics::mesh made;
	stock::text why;

	report.expect ( !physics::meshes_build ( points, 3, line, 1, made, why ) && !why.empty ( ), "three points on a line are no mesh" );
	report.expect ( !physics::meshes_build ( points, 3, wrong, 1, made, why ), "nor is a triangle that names a missing point" );
	report.expect ( !physics::meshes_build ( points, 3, line, 0, made, why ), "nor are no triangles at all" );

}

void tests::triangles_find_what_a_full_search_finds ( check& report ) {

	mesh_soup soup;
	physics::mesh field;
	stock::text why;
	bool areas = true;
	bool rays = true;
	int32_t met = 0;

	triangles_field ( soup, 40, 40, 0.5f, 0.3f );
	physics::meshes_build ( soup.points.data ( ), soup.points.count ( ), soup.corners.data ( ), soup.corners.count ( ) / 3, field, why );

	for ( int32_t i = 0; i < 200; i++ ) {

		float x = 8.0f * stock::sin ( static_cast < float > ( i ) * 1.7f );
		float z = 8.0f * stock::sin ( static_cast < float > ( i ) * 2.9f );
		physics::bounds area = physics::bounds_grow ( physics::bounds_around ( { x, 0.0f, z } ), 0.1f + 0.01f * static_cast < float > ( i ) );
		stock::list < int32_t > found;
		stock::list < int32_t > near;
		int32_t expected = 0;
		stock::vector3 from = { x, 3.0f, z };
		stock::vector3 way = { 2.0f * stock::sin ( static_cast < float > ( i ) ), -6.0f, 1.0f };
		int32_t crossed = 0;
		int32_t crossed_near = 0;
		float fraction = 0.0f;
		bool front = false;

		physics::meshes_find ( field, area, found );
		physics::meshes_find_along ( field, from, way, near );

		for ( int32_t f = 0; f < field.faces.count ( ); f++ ) {

			physics::bounds box;

			for ( int32_t c : field.faces [ f ].corners )
				box = physics::bounds_add ( box, field.points [ c ] );

			if ( physics::bounds_overlap ( box, area ) ) {

				areas = areas && expected < found.count ( ) && found [ expected ] == f;
				expected++;

			}

			crossed += physics::meshes_ray ( field, f, from, way, fraction, front ) ? 1 : 0;

		}

		for ( int32_t f : near )
			crossed_near += physics::meshes_ray ( field, f, from, way, fraction, front ) ? 1 : 0;

		areas = areas && expected == found.count ( );
		rays = rays && crossed == crossed_near;
		met += crossed;

	}

	report.expect ( areas, "every search of an area gives the triangles a look at all 3200 gives, in order" );
	report.expect ( rays && met > 100, "and so does every ray" );

}

void tests::triangles_slides_never_catch_on_seams ( check& report ) {

	mesh_soup soup;

	triangles_field ( soup, 260, 12, 1.0f, 0.0f );

	const char* names [ 4 ] = { "ball", "capsule", "box", "drum" };

	for ( int32_t kind = 0; kind < 4; kind++ ) {

		physics::space world;
		physics::space_settings settings;
		physics::shape form = kind == 0 ? physics_sphere ( 0.4f ) : kind == 1 ? physics_capsule ( 0.3f, 0.4f ) : physics_box ( 0.5f, 0.3f, 0.4f );
		physics::hull drum;

		physics::space_start ( world, settings );

		if ( kind == 3 ) {

			physics::hulls_prism ( 0.5f, 0.6f, 16, drum );
			form.kind = physics::shape_kind::HULL;
			form.hull = physics::space_keep_hull ( world, stock::move ( drum ) );

		}

		triangles_place ( world, soup, physics_at ( 0.0f, 0.0f, 0.0f ) );
		form.friction = 0.0f;

		float rest = kind == 0 ? 0.4f : kind == 1 ? 0.7f : 0.3f;
		int32_t one = solver_add ( world, form, physics_turned ( 3.0f, rest, 6.3f, { 0.0f, 1.0f, 0.0f }, 0.3f ), physics::body_kind::DYNAMIC );
		float highest = 0.0f;
		float slowest = TRIANGLES_SLIDE_SPEED;
		float aside = 0.0f;

		if ( kind == 1 )
			world.bodies [ one ].locks = BODIES_TURN_X | BODIES_TURN_Y | BODIES_TURN_Z;

		world.bodies [ one ].linear_damping = 0.0f;
		physics::space_set_velocity ( world, one, { TRIANGLES_SLIDE_SPEED, 0.0f, 0.0f }, { } );

		for ( int32_t t = 0; t < TRIANGLES_SLIDE_TICKS; t++ ) {

			solver_run ( world, 1 );

			const physics::body& now = world.bodies [ one ];

			highest = stock::max ( highest, stock::abs ( now.place.position.y - rest ) );
			slowest = stock::min ( slowest, now.velocity.x );
			aside = stock::max ( aside, stock::abs ( now.velocity.z ) + stock::length ( now.angular_velocity ) );

		}

		stock::writer line;

		line.add ( "a " ).add ( names [ kind ] ).add ( " slides 200 m over 6240 joined triangles at 60 m/s and never leaves the plane or slows: " ).fixed ( static_cast < double > ( highest ) * 1000.0, 3 ).add ( " mm, slowest " ).fixed ( static_cast < double > ( slowest ), 4 ).add ( " m/s, turning " ).fixed ( static_cast < double > ( aside ), 5 );
		report.expect ( highest < 0.006f && slowest > TRIANGLES_SLIDE_SPEED - 0.01f && aside < 0.01f && physics::bodies_pose ( world.bodies [ one ], { } ).position.x > 200.0f, line.get ( ) );

	}

}

void tests::triangles_steps_and_walls_still_stop_bodies ( check& report ) {

	mesh_soup soup;
	physics::space world;
	physics::space_settings settings;

	triangles_quad ( soup, { -5.0f, 0.0f, -2.0f }, { -5.0f, 0.0f, 2.0f }, { 2.0f, 0.0f, 2.0f }, { 2.0f, 0.0f, -2.0f } );
	triangles_quad ( soup, { 2.0f, 0.0f, -2.0f }, { 2.0f, 0.0f, 2.0f }, { 2.0f, 0.2f, 2.0f }, { 2.0f, 0.2f, -2.0f } );
	triangles_quad ( soup, { 2.0f, 0.2f, -2.0f }, { 2.0f, 0.2f, 2.0f }, { 5.0f, 0.2f, 2.0f }, { 5.0f, 0.2f, -2.0f } );
	physics::space_start ( world, settings );
	triangles_place ( world, soup, physics_at ( 0.0f, 0.0f, 0.0f ) );

	physics::shape crate = physics_box ( 0.3f, 0.3f, 0.3f );

	crate.friction = 0.0f;

	int32_t one = solver_add ( world, crate, physics_at ( 0.0f, 0.3f, 0.0f ), physics::body_kind::DYNAMIC );

	world.bodies [ one ].locks = BODIES_TURN_X | BODIES_TURN_Y | BODIES_TURN_Z;
	physics::space_set_velocity ( world, one, { 4.0f, 0.0f, 0.0f }, { } );
	solver_run ( world, 120 );

	const physics::body& now = world.bodies [ one ];

	report.expect ( physics_near ( now.place.position.x, 1.7f, 0.01f ) && physics_near ( now.place.position.y, 0.3f, 0.006f ) && stock::abs ( now.velocity.x ) < 0.01f, "a crate sliding into a step of 0.2 m stops flat against it" );

	int32_t ball = solver_add ( world, physics_sphere ( 0.25f ), physics_at ( 1.99f, 0.8f, 1.0f ), physics::body_kind::DYNAMIC );

	solver_run ( world, 60 );
	report.expect ( world.bodies [ ball ].place.position.x < 1.99f && world.bodies [ ball ].place.position.y < 0.3f, "a ball dropped just past the step's edge rolls off it to the lower floor" );

}

void tests::triangles_bodies_rest_as_on_a_box ( check& report ) {

	mesh_soup soup;
	physics::space world;
	physics::space_settings settings;

	triangles_cube ( soup, 2.0f );
	physics::space_start ( world, settings );
	triangles_place ( world, soup, physics_turned ( 0.0f, -2.0f, 0.0f, { 0.0f, 1.0f, 0.0f }, 0.4f ) );

	int32_t low = solver_add ( world, physics_box ( 0.4f, 0.4f, 0.4f ), physics_at ( 0.0f, 0.6f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t high = solver_add ( world, physics_box ( 0.4f, 0.4f, 0.4f ), physics_at ( 0.05f, 1.6f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t pill = solver_add ( world, physics_capsule ( 0.2f, 0.4f ), physics_turned ( 1.2f, 0.5f, 0.0f, { 1.0f, 0.0f, 0.0f }, 1.5707963f ), physics::body_kind::DYNAMIC );

	solver_run ( world, 240 );
	report.expect ( physics_near ( world.bodies [ low ].place.position.y, 0.4f, 0.01f ) && physics_near ( world.bodies [ high ].place.position.y, 1.2f, 0.015f ), "two boxes stack on a mesh cube" );
	report.expect ( physics_near ( world.bodies [ pill ].place.position.y, 0.2f, 0.01f ), "a capsule lies on it" );
	report.expect ( world.bodies [ low ].sleeping && world.bodies [ high ].sleeping && world.bodies [ pill ].sleeping, "and all three fall asleep" );

	int32_t edge = solver_add ( world, physics_box ( 0.3f, 0.3f, 0.3f ), physics_turned ( -1.9f, 0.5f, -0.6f, { 0.0f, 1.0f, 0.0f }, 0.4f ), physics::body_kind::DYNAMIC );

	solver_run ( world, 180 );
	report.expect ( physics_near ( world.bodies [ edge ].place.position.y, 0.3f, 0.01f ) || world.bodies [ edge ].place.position.y < -1.0f, "one half over the cube's edge rests on it or falls clear" );

}

void tests::triangles_let_bodies_through_from_behind ( check& report ) {

	mesh_soup soup;
	physics::space world;
	physics::space_settings settings;

	triangles_field ( soup, 8, 8, 1.0f, 0.0f );
	physics::space_start ( world, settings );
	triangles_place ( world, soup, physics_at ( -4.0f, 0.0f, -4.0f ) );

	int32_t one = solver_add ( world, physics_sphere ( 0.3f ), physics_at ( 0.2f, -1.0f, 0.1f ), physics::body_kind::DYNAMIC );

	physics::space_set_velocity ( world, one, { 0.0f, 8.0f, 0.0f }, { } );
	solver_run ( world, 30 );
	report.expect ( world.bodies [ one ].place.position.y > 1.0f, "a ball thrown up from under the sheet passes through" );
	solver_run ( world, 180 );
	report.expect ( physics_near ( world.bodies [ one ].place.position.y, 0.3f, 0.01f ), "and lands on top of it" );

}

void tests::triangles_tell_one_begin_and_one_end ( check& report ) {

	mesh_soup soup;
	physics::space world;
	physics::space_settings settings;
	int32_t begins = 0;
	int32_t ends = 0;

	triangles_field ( soup, 20, 20, 0.25f, 0.0f );
	physics::space_start ( world, settings );
	triangles_place ( world, soup, physics_at ( -2.5f, 0.0f, -2.5f ) );

	physics::shape crate = physics_box ( 0.5f, 0.5f, 0.5f );

	crate.friction = 0.0f;

	int32_t one = solver_add ( world, crate, physics_at ( 0.0f, 0.7f, 0.0f ), physics::body_kind::DYNAMIC );
	int32_t most = 0;

	physics::space_set_velocity ( world, one, { 2.0f, 0.0f, 0.0f }, { } );

	for ( int32_t t = 0; t < 240; t++ ) {

		solver_run ( world, 1 );
		most = stock::max ( most, world.contacts.count ( ) );

		for ( const physics::contact_event& change : world.events )
			change.begin ? begins++ : ends++;

	}

	report.expect ( most > 20, "a crate on small triangles touches dozens of them at once" );
	report.expect ( begins == 1 && ends == 1, "yet landing on the mesh is one begin, and sliding off its end one end" );

}

void tests::triangles_answer_queries_as_the_box_does ( check& report ) {

	mesh_soup soup;
	physics::space solid;
	physics::space hollow;
	physics::space_settings settings;
	physics::query_filter all;
	bool rays = true;
	bool sweeps = true;
	bool lines = true;
	bool points = true;
	int32_t met = 0;
	physics::pose at = physics_turned ( 0.3f, 0.2f, -0.1f, { 1.0f, 2.0f, 0.5f }, 0.7f );

	triangles_cube ( soup, 0.8f );
	physics::space_start ( solid, settings );
	physics::space_start ( hollow, settings );
	solver_add ( solid, physics_box ( 0.8f, 0.8f, 0.8f ), at, physics::body_kind::STATIC );
	triangles_place ( hollow, soup, at );

	for ( int32_t i = 0; i < 300; i++ ) {

		float turn = static_cast < float > ( i );
		stock::vector3 from = stock::vector3 { stock::sin ( turn * 1.3f ), stock::sin ( turn * 2.1f + 1.0f ), stock::sin ( turn * 0.7f + 2.0f ) } * 3.0f;
		stock::vector3 to = stock::vector3 { stock::sin ( turn * 3.1f ), stock::sin ( turn * 1.1f ), stock::sin ( turn * 5.3f ) } * 0.9f - from * 0.5f;
		physics::query_hit one;
		physics::query_hit two;
		stock::list < physics::query_passage > through_one;
		stock::list < physics::query_passage > through_two;
		physics::pose start = { from, { } };
		stock::list < int32_t > touching;
		bool outside = physics::queries_overlap ( solid, physics_sphere ( 0.3f ), nullptr, start, all, touching ) == 0;

		bool a = physics::queries_ray ( solid, from, to, all, one );
		bool b = physics::queries_ray ( hollow, from, to, all, two );

		rays = rays && a == b && ( !a || ( physics_near ( one.fraction, two.fraction, 1.0e-4f ) && physics_near ( one.normal, two.normal, 1.0e-4f ) ) );
		met += a ? 1 : 0;
		physics::queries_through ( solid, from, to, all, through_one );
		physics::queries_through ( hollow, from, to, all, through_two );
		lines = lines && through_one.count ( ) == through_two.count ( );

		if ( lines && !through_one.empty ( ) )
			lines = physics_near ( through_one [ 0 ].enter, through_two [ 0 ].enter, 1.0e-4f ) && physics_near ( through_one [ 0 ].leave, through_two [ 0 ].leave, 1.0e-4f ) && through_one [ 0 ].enters == through_two [ 0 ].enters && through_one [ 0 ].leaves == through_two [ 0 ].leaves;

		if ( !outside )
			continue;

		a = physics::queries_cast ( solid, physics_sphere ( 0.3f ), nullptr, start, to - from, all, one );
		b = physics::queries_cast ( hollow, physics_sphere ( 0.3f ), nullptr, start, to - from, all, two );
		sweeps = sweeps && a == b && ( !a || ( physics_near ( one.fraction, two.fraction, 1.0e-3f ) && physics_near ( one.normal, two.normal, 0.03f ) ) );
		a = physics::queries_closest ( solid, from, 4.0f, all, one );
		b = physics::queries_closest ( hollow, from, 4.0f, all, two );
		points = points && a == b && ( !a || ( physics_near ( one.fraction, two.fraction, 1.0e-3f ) && physics_near ( one.point, two.point, 2.0e-3f ) ) );

	}

	report.expect ( rays && met > 100, "rays meet a mesh cube where they meet the box, with the same normals" );
	report.expect ( sweeps, "swept balls stop at the same place" );
	report.expect ( points, "the nearest point is the same" );
	report.expect ( lines, "and lines enter and leave it at the same places" );

}

void tests::triangles_walkers_cross_seams_at_full_speed ( check& report ) {

	mesh_soup soup;
	walked runs [ 2 ];
	physics::walk_settings how;
	stock::list < physics::walk_order > keys;

	triangles_field ( soup, 60, 16, 0.5f, 0.0f );

	for ( int32_t x = 0; x < 60; x++ ) {

		float from = static_cast < float > ( x ) * 0.5f;

		for ( int32_t y = 0; y < 6; y++ ) {

			float low = static_cast < float > ( y ) * 0.5f;

			triangles_quad ( soup, { from, low, 8.0f }, { from, low + 0.5f, 8.0f }, { from + 0.5f, low + 0.5f, 8.0f }, { from + 0.5f, low, 8.0f } );

		}

	}

	how.speed = 12.0;
	keys.push ( { 0.0, { 1.0, 0.0, 0.0 } } );
	keys.push ( { 0.4, { 0.8, 0.0, 0.6 } } );

	for ( int32_t kind = 0; kind < 2; kind++ ) {

		physics::space level;

		physics::space_start ( level, { } );

		if ( kind == 0 ) {

			walking_box ( level, { 15.0f, -0.5f, 4.0f }, { 15.0f, 0.5f, 4.0f } );
			walking_box ( level, { 15.0f, 1.5f, 8.5f }, { 15.0f, 1.5f, 0.5f } );

		} else {

			triangles_place ( level, soup, physics_at ( 0.0f, 0.0f, 0.0f ) );

		}

		runs [ kind ].state.place = { 1.0, 0.0, 6.0 };
		runs [ kind ].state.grounded = true;
		walking_go ( level, how, keys, 2.0, 64, runs [ kind ] );

	}

	stock::vector3d apart = runs [ 1 ].state.place - runs [ 0 ].state.place;
	stock::writer line;

	line.add ( "a walker running over seams and then along a wall of them at 12 m/s ends where it does between two boxes, " ).fixed ( stock::length ( apart ) * 1000.0, 4 ).add ( " mm apart after " ).fixed ( runs [ 1 ].state.place.x, 1 ).add ( " m" );
	report.expect ( stock::length ( apart ) < 1.0e-3 && runs [ 1 ].state.place.x > 15.0 && runs [ 1 ].state.grounded, line.get ( ) );

}

void tests::triangles_rewind_and_workers_give_the_same_bits ( check& report ) {

	mesh_soup soup;
	uint64_t hashes [ 3 ] = { };

	triangles_field ( soup, 30, 30, 0.6f, 0.25f );

	for ( int32_t round = 0; round < 3; round++ ) {

		physics::space world;
		physics::space_settings settings;
		jobs::pool workers;
		stock::list < uint8_t > saved;

		physics::space_start ( world, settings );
		triangles_place ( world, soup, physics_at ( -9.0f, 0.0f, -9.0f ) );

		for ( int32_t i = 0; i < 60; i++ )
			solver_add ( world, i % 3 == 0 ? physics_sphere ( 0.3f ) : i % 3 == 1 ? physics_capsule ( 0.2f, 0.3f ) : physics_box ( 0.3f, 0.2f, 0.4f ), physics_turned ( static_cast < float > ( i % 8 ) * 1.5f - 6.0f, 1.0f + static_cast < float > ( i / 8 ) * 0.9f, static_cast < float > ( i % 5 ) * 2.0f - 4.0f, { 1.0f, 0.3f, 0.2f }, static_cast < float > ( i ) ), physics::body_kind::DYNAMIC );

		if ( round == 1 )
			workers.start ( 4 );

		for ( int32_t t = 0; t < 180; t++ ) {

			physics::space_step ( world, SOLVER_STEP, round == 1 ? &workers : nullptr );

			if ( round == 2 && t == 90 ) {

				physics::space_save_contacts ( world, saved );
				world.contacts.clear ( );
				report.expect ( physics::space_load_contacts ( world, saved.data ( ), saved.count ( ) ), "contacts with a mesh load back" );

			}

		}

		workers.stop ( );
		hashes [ round ] = physics::space_hash ( world );

	}

	report.expect ( hashes [ 0 ] == hashes [ 1 ], "sixty bodies tumbling over hills end in the same bits on one thread or five" );
	report.expect ( hashes [ 0 ] == hashes [ 2 ], "and after their contacts are saved and loaded halfway" );

}

physics::field_definition tests::triangles_heights ( stock::list < float >& heights, int32_t columns, int32_t rows, float cell, float bump ) {

	physics::field_definition made;

	heights.clear ( );

	for ( int32_t z = 0; z <= rows; z++ )
		for ( int32_t x = 0; x <= columns; x++ )
			heights.push ( bump * ( stock::sin ( static_cast < float > ( x ) * 0.7f ) + stock::sin ( static_cast < float > ( z ) * 0.9f + static_cast < float > ( x ) * 0.2f ) ) );

	made.columns = columns;
	made.rows = rows;
	made.cell = { cell, cell };
	made.heights = heights.data ( );

	return made;

}

void tests::triangles_of_field ( const physics::field_definition& from, mesh_soup& into ) {

	auto point = [ & ] ( int32_t x, int32_t z ) {

		return stock::vector3 { static_cast < float > ( x ) * from.cell.x, from.heights [ z * ( from.columns + 1 ) + x ], static_cast < float > ( z ) * from.cell.y };

	};

	for ( int32_t z = 0; z < from.rows; z++ )
		for ( int32_t x = 0; x < from.columns; x++ )
			if ( !from.holes || !from.holes [ z * from.columns + x ] )
				triangles_quad ( into, point ( x, z ), point ( x, z + 1 ), point ( x + 1, z + 1 ), point ( x + 1, z ) );

}

void tests::triangles_field_has_the_faces_of_its_triangles ( check& report ) {

	stock::list < float > heights;
	stock::list < uint8_t > holes;
	mesh_soup soup;
	physics::mesh field;
	physics::mesh wanted;
	stock::text why;
	int32_t same = 0;
	bool found = true;
	bool rays = true;

	holes.fill ( 13 * 9, 0 );
	holes [ 4 * 13 + 6 ] = 1;

	physics::field_definition given = triangles_heights ( heights, 13, 9, 0.5f, 0.4f );

	given.holes = holes.data ( );
	triangles_of_field ( given, soup );
	report.expect ( physics::fields_build ( given, field, why ) && physics::meshes_build ( soup.points.data ( ), soup.points.count ( ), soup.corners.data ( ), soup.corners.count ( ) / 3, wanted, why ), "a field of 13 by 9 cells with a hole is made, and a mesh of its triangles" );
	report.expect ( stock::length ( field.center - wanted.center ) < 1e-6f && stock::length ( field.half - wanted.half ) < 1e-6f, "of the same size" );

	for ( const physics::mesh_face& face : wanted.faces ) {

		int32_t cell = face.source / 2;
		physics::mesh_face room;
		const physics::mesh_face& mine = physics::meshes_face ( field, ( cell < 4 * 13 + 6 ? cell : cell + 1 ) * 2 + face.source % 2, room );
		bool equal = stock::length ( mine.normal - face.normal ) < 1e-5f && stock::abs ( mine.offset - face.offset ) < 1e-5f;

		for ( int32_t s = 0; s < 3; s++ )
			equal = equal && mine.edges [ s ] == face.edges [ s ] && stock::length ( mine.sides [ s ] - face.sides [ s ] ) + stock::length ( mine.far [ s ] - face.far [ s ] ) + stock::length ( mine.past [ s ] - face.past [ s ] ) < 3e-5f && stock::length ( physics::meshes_point ( field, mine.corners [ s ] ) - wanted.points [ face.corners [ s ] ] ) < 1e-6f;

		same += equal ? 1 : 0;

	}

	report.same ( same, 2 * ( 13 * 9 - 1 ), "each triangle has the same corners, sides and neighbors in both" );

	for ( int32_t i = 0; i < 300; i++ ) {

		stock::vector3 from = { 3.4f * stock::sin ( static_cast < float > ( i ) * 1.7f ), 2.0f, 2.4f * stock::sin ( static_cast < float > ( i ) * 2.9f ) };
		stock::vector3 way = { 3.0f * stock::sin ( static_cast < float > ( i ) ), -4.0f, 1.5f * stock::sin ( static_cast < float > ( i ) * 0.3f ) };
		physics::bounds area = physics::bounds_grow ( physics::bounds_around ( { from.x, 0.0f, from.z } ), 0.05f + 0.002f * static_cast < float > ( i ) );
		stock::list < int32_t > mine;
		stock::list < int32_t > theirs;
		float nearest [ 2 ] = { 2.0f, 2.0f };
		float fraction = 0.0f;
		bool front = false;

		physics::meshes_find ( field, area, mine );
		physics::meshes_find ( wanted, area, theirs );
		found = found && mine.count ( ) == theirs.count ( );
		mine.clear ( );
		theirs.clear ( );
		physics::meshes_find_along ( field, from, way, mine );
		physics::meshes_find_along ( wanted, from, way, theirs );

		for ( int32_t face : mine )
			nearest [ 0 ] = physics::meshes_ray ( field, face, from, way, fraction, front ) ? stock::min ( nearest [ 0 ], fraction ) : nearest [ 0 ];

		for ( int32_t face : theirs )
			nearest [ 1 ] = physics::meshes_ray ( wanted, face, from, way, fraction, front ) ? stock::min ( nearest [ 1 ], fraction ) : nearest [ 1 ];

		rays = rays && stock::abs ( nearest [ 0 ] - nearest [ 1 ] ) < 1e-5f;

	}

	report.expect ( found, "300 boxes meet as many triangles of either" );
	report.expect ( rays, "and 300 rays end at the same points, or go through the hole of both" );

}

void tests::triangles_field_moves_bodies_as_its_triangles_do ( check& report ) {

	stock::list < float > heights;
	mesh_soup soup;
	physics::field_definition given = triangles_heights ( heights, 24, 24, 0.5f, 0.25f );
	float apart = 0.0f;
	bool above = true;
	stock::vector3 ends [ 2 ] [ 3 ];

	triangles_of_field ( given, soup );

	for ( int32_t i = 0; i < 2; i++ ) {

		physics::space world;
		physics::space_settings settings;
		physics::shape form;
		stock::text why;
		int32_t bodies [ 3 ];

		physics::space_start ( world, settings );

		if ( i == 0 )
			physics::space_shape_field ( world, given, form, why );
		else
			physics::space_shape_mesh ( world, soup.points.data ( ), soup.points.count ( ), soup.corners.data ( ), soup.corners.count ( ) / 3, form, why );

		solver_add ( world, form, physics_at ( -6.0f, 0.0f, -6.0f ), physics::body_kind::STATIC );
		bodies [ 0 ] = solver_add ( world, physics_sphere ( 0.3f ), physics_at ( -1.0f, 1.5f, 0.4f ), physics::body_kind::DYNAMIC );
		bodies [ 1 ] = solver_add ( world, physics_box ( 0.4f, 0.3f, 0.5f ), physics_at ( 1.5f, 1.5f, 1.2f ), physics::body_kind::DYNAMIC );
		bodies [ 2 ] = solver_add ( world, physics_capsule ( 0.2f, 0.4f ), physics_at ( 0.6f, 1.6f, -2.1f ), physics::body_kind::DYNAMIC );
		solver_run ( world, 60 );

		for ( int32_t b = 0; b < 3; b++ )
			ends [ i ] [ b ] = world.bodies [ bodies [ b ] ].place.position;

		solver_run ( world, 400 );

		for ( int32_t b : bodies )
			above = above && world.bodies [ b ].place.position.y > -0.5f;

	}

	for ( int32_t b = 0; b < 3; b++ )
		apart = stock::max ( apart, stock::length ( ends [ 0 ] [ b ] - ends [ 1 ] [ b ] ) );

	report.close ( static_cast < double > ( apart ), 0.0, 0.02, "a ball, a box and a capsule that fall and tumble for a second end within 2 cm of where the triangles take them" );
	report.expect ( above, "and stay on top" );

}

void tests::triangles_field_answers_questions_as_its_triangles_do ( check& report ) {

	stock::list < float > heights;
	stock::list < uint8_t > holes;
	mesh_soup soup;
	physics::field_definition given = triangles_heights ( heights, 12, 8, 0.5f, 0.3f );
	physics::space worlds [ 2 ];
	physics::space_settings settings;
	physics::query_filter filter;
	stock::text why;
	int32_t alike [ 3 ] = { };
	int32_t met = 0;

	holes.fill ( 12 * 8, 0 );
	holes [ 3 * 12 + 5 ] = 1;
	given.holes = holes.data ( );
	triangles_of_field ( given, soup );

	for ( int32_t i = 0; i < 2; i++ ) {

		physics::shape form;

		physics::space_start ( worlds [ i ], settings );

		if ( i == 0 )
			physics::space_shape_field ( worlds [ i ], given, form, why );
		else
			physics::space_shape_mesh ( worlds [ i ], soup.points.data ( ), soup.points.count ( ), soup.corners.data ( ), soup.corners.count ( ) / 3, form, why );

		solver_add ( worlds [ i ], form, physics_at ( -3.0f, 0.0f, -2.0f ), physics::body_kind::STATIC );

	}

	for ( int32_t i = 0; i < 200; i++ ) {

		stock::vector3 from = { 2.9f * stock::sin ( static_cast < float > ( i ) * 1.7f ), 2.0f, 1.9f * stock::sin ( static_cast < float > ( i ) * 2.9f ) };
		stock::vector3 to = { from.x + 0.5f * stock::sin ( static_cast < float > ( i ) ), -2.0f, from.z + 0.3f };
		stock::vector3 near = { from.x, 0.6f, from.z };
		physics::query_hit rays [ 2 ];
		physics::query_hit spots [ 2 ];
		stock::list < physics::query_passage > ways [ 2 ];
		bool seen [ 2 ];
		bool close [ 2 ];

		for ( int32_t w = 0; w < 2; w++ ) {

			seen [ w ] = physics::queries_ray ( worlds [ w ], from, to, filter, rays [ w ] );
			close [ w ] = physics::queries_closest ( worlds [ w ], near, 2.0f, filter, spots [ w ] );
			physics::queries_through ( worlds [ w ], from, to, filter, ways [ w ] );

		}

		met += seen [ 0 ] ? 1 : 0;
		alike [ 0 ] += seen [ 0 ] == seen [ 1 ] && stock::length ( rays [ 0 ].point - rays [ 1 ].point ) + stock::length ( rays [ 0 ].normal - rays [ 1 ].normal ) < 1.0e-4f ? 1 : 0;
		alike [ 1 ] += close [ 0 ] && close [ 1 ] && stock::length ( spots [ 0 ].point - near ) - stock::length ( spots [ 1 ].point - near ) < 1.0e-4f && stock::length ( spots [ 1 ].point - near ) - stock::length ( spots [ 0 ].point - near ) < 1.0e-4f ? 1 : 0;
		alike [ 2 ] += ways [ 0 ].count ( ) == ways [ 1 ].count ( ) ? 1 : 0;

	}

	report.expect ( met > 150 && met < 200, "most of 200 rays down meet the ground, and some go through its hole" );
	report.same ( alike [ 0 ], 200, "rays meet a field where they meet a mesh of its triangles, with the same normal" );
	report.same ( alike [ 1 ], 200, "the nearest spot is as far" );
	report.same ( alike [ 2 ], 200, "and rays that go on pass the same number of walls" );

}

void tests::triangles_field_searches_look_at_little ( check& report ) {

	stock::list < float > heights;
	physics::field_definition given = triangles_heights ( heights, 1024, 1024, 1.0f, 2.0f );
	physics::mesh field;
	stock::text why;
	stock::list < int32_t > faces;
	int32_t looks = 0;

	physics::fields_build ( given, field, why );
	report.expect ( field.field.spans.count ( ) < 1024 * 1024 * 3 / 2 && field.faces.empty ( ), "a square kilometer keeps its heights and a third more spans than cells, not its two million triangles" );
	physics::fields_visit ( field, [ & ] ( const physics::bounds& box ) {

		looks++;

		return physics::bounds_ray ( box, { -500.0f, 12.0f, -480.0f }, { 1000.0f, -9.0f, 950.0f }, 1.0f );

	}, faces );
	report.expect ( looks < 2000, stock::writer ( ).add ( "a ray a kilometer and a half long just over the hills looks at under 2000 boxes, now " ).number ( looks ).get ( ) );

}

void tests::triangles_tests ( suite& into ) {

	into.add ( "triangles_field_has_the_faces_of_its_triangles", triangles_field_has_the_faces_of_its_triangles );
	into.add ( "triangles_field_moves_bodies_as_its_triangles_do", triangles_field_moves_bodies_as_its_triangles_do );
	into.add ( "triangles_field_answers_questions_as_its_triangles_do", triangles_field_answers_questions_as_its_triangles_do );
	into.add ( "triangles_field_searches_look_at_little", triangles_field_searches_look_at_little );
	into.add ( "triangles_know_which_edges_are_ridges", triangles_know_which_edges_are_ridges );
	into.add ( "triangles_refuse_what_is_no_mesh", triangles_refuse_what_is_no_mesh );
	into.add ( "triangles_find_what_a_full_search_finds", triangles_find_what_a_full_search_finds );
	into.add ( "triangles_slides_never_catch_on_seams", triangles_slides_never_catch_on_seams );
	into.add ( "triangles_steps_and_walls_still_stop_bodies", triangles_steps_and_walls_still_stop_bodies );
	into.add ( "triangles_bodies_rest_as_on_a_box", triangles_bodies_rest_as_on_a_box );
	into.add ( "triangles_let_bodies_through_from_behind", triangles_let_bodies_through_from_behind );
	into.add ( "triangles_tell_one_begin_and_one_end", triangles_tell_one_begin_and_one_end );
	into.add ( "triangles_answer_queries_as_the_box_does", triangles_answer_queries_as_the_box_does );
	into.add ( "triangles_walkers_cross_seams_at_full_speed", triangles_walkers_cross_seams_at_full_speed );
	into.add ( "triangles_rewind_and_workers_give_the_same_bits", triangles_rewind_and_workers_give_the_same_bits );

}