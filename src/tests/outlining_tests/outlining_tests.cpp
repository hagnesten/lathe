#include "tests/outlining_tests/outlining_tests.h"
#include "physics/geometry/outlines/outlines.h"
#include "play/bodies/bodies.h"
#include "play/shadowing/shadowing.h"
#include "stock/math/polygons/polygons.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

world::entity tests::outlining_add ( world::world& game, double x, double y, const lathe::vector2* points, int32_t count, bool closed, bool moving ) {

	world::entity one = bodies_flat ( game, x, y, lathe::COLLIDER_2D_OUTLINE, moving );
	lathe::outline_2d outline;

	outline.count = static_cast < uint32_t > ( count );
	outline.closed = closed;

	for ( int32_t i = 0; i < count; i++ )
		outline.points [ i ] = points [ i ];

	stock::bytes_copy ( world::world_add ( game, one, game.types.outline_2d ), &outline, sizeof ( outline ) );

	return one;

}

stock::vector2 tests::outlining_where ( const world::world& game, world::entity one ) {

	double at [ 2 ] = { };

	stock::bytes_copy ( at, world::world_read ( game, one, game.types.position_2d ), 16 );

	return { static_cast < float > ( at [ 0 ] ), static_cast < float > ( at [ 1 ] ) };

}

void tests::outlining_scene ( world::world& game ) {

	const lathe::vector2 hills [ 9 ] = { { -8.0f, 4.0f }, { -6.0f, 1.0f }, { -4.0f, 0.2f }, { -2.0f, 0.0f }, { 0.0f, 0.5f }, { 2.0f, 0.0f }, { 4.0f, 0.4f }, { 6.0f, 1.5f }, { 8.0f, 5.0f } };
	const lathe::vector2 cup [ 8 ] = { { -0.6f, -0.5f }, { 0.6f, -0.5f }, { 0.6f, 0.5f }, { 0.4f, 0.5f }, { 0.4f, -0.3f }, { -0.4f, -0.3f }, { -0.4f, 0.5f }, { -0.6f, 0.5f } };
	const lathe::vector2 arrow [ 4 ] = { { -0.5f, -0.4f }, { 0.0f, -0.15f }, { 0.5f, -0.4f }, { 0.0f, 0.5f } };

	outlining_add ( game, 0.0, 0.0, hills, 9, false, false );
	outlining_add ( game, -6.5, 4.0, cup, 8, true, true );
	outlining_add ( game, 0.2, 3.0, arrow, 4, true, true );
	outlining_add ( game, 6.0, 5.0, arrow, 4, true, true );
	bodies_flat ( game, -5.0, 5.0, lathe::COLLIDER_2D_CIRCLE, true );
	bodies_flat ( game, 1.5, 5.0, lathe::COLLIDER_2D_BOX, true );
	bodies_flat ( game, 5.0, 4.0, lathe::COLLIDER_2D_CAPSULE, true );

}

void tests::outlining_splits_into_few_convex_loops ( check& report ) {

	const stock::vector2 corner [ 6 ] = { { 0.0f, 0.0f }, { 2.0f, 0.0f }, { 2.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 2.0f }, { 0.0f, 2.0f } };
	stock::list < stock::vector2 > points;
	stock::list < physics::outline_loop > loops;
	float area = 0.0f;

	for ( stock::vector2 one : corner )
		points.push ( one );

	report.close ( static_cast < double > ( physics::outlines_area ( points ) ), 3.0, 0.0, "a corner of three squares" );
	report.expect ( !physics::outlines_cross ( points ), "whose sides do not cross" );
	physics::outlines_split ( points, loops );
	report.same ( loops.count ( ), 2, "splits into two convex loops, the fewest there can be" );

	for ( const physics::outline_loop& loop : loops ) {

		stock::list < stock::vector2 > part;

		for ( int32_t at : loop.corners )
			part.push ( points [ at ] );

		area += physics::outlines_area ( part );

	}

	report.close ( static_cast < double > ( area ), 3.0, 1e-6, "which cover it once" );
	stock::swap ( points [ 1 ], points [ 2 ] );
	report.expect ( physics::outlines_cross ( points ), "with two corners swapped its sides cross" );

}

void tests::outlining_ground_never_catches_what_slides ( check& report ) {

	bodies_bench bench;
	lathe::vector2 points [ 32 ];
	lathe::collider_2d smooth;
	lathe::rigid_body_2d body;

	for ( int32_t i = 0; i < 32; i++ )
		points [ i ] = { static_cast < float > ( i ) * 0.5f - 1.0f, 0.0f };

	bodies_bench_start ( bench );

	world::entity ground = outlining_add ( bench.game, 0.0, 0.0, points, 32, false, false );
	world::entity crate = bodies_flat ( bench.game, 0.0, 0.5, lathe::COLLIDER_2D_BOX, true );

	smooth.friction = 0.0f;
	body.velocity = { 5.0f, 0.0f };
	stock::bytes_copy ( world::world_write ( bench.game, crate, bench.game.types.rigid_body_2d ), &body, sizeof ( body ) );
	stock::bytes_copy ( world::world_write ( bench.game, crate, bench.game.types.collider_2d ), &smooth, sizeof ( smooth ) );
	smooth.shape = lathe::COLLIDER_2D_OUTLINE;
	stock::bytes_copy ( world::world_write ( bench.game, ground, bench.game.types.collider_2d ), &smooth, sizeof ( smooth ) );
	bodies_run ( bench, 120 );
	stock::vector2 at = outlining_where ( bench.game, crate );

	report.close ( static_cast < double > ( at.x ), 10.0, 0.01, "a crate on smooth ground of 31 pieces slides 10 units in two seconds at 5 a second" );
	report.close ( static_cast < double > ( at.y ), 0.5, 0.006, "without a hop at any corner" );

}

void tests::outlining_ground_is_open_on_its_left ( check& report ) {

	bodies_bench bench;
	const lathe::vector2 points [ 2 ] = { { -2.0f, 0.0f }, { 2.0f, 0.0f } };
	const float above [ 3 ] = { 0.0f, 3.0f, 0.0f };
	const float below [ 3 ] = { 0.0f, -3.0f, 0.0f };
	const float down [ 3 ] = { 0.0f, -1.0f, 0.0f };
	const float up [ 3 ] = { 0.0f, 1.0f, 0.0f };
	lathe::rigid_body_2d rising;
	lathe::hit hit;

	bodies_bench_start ( bench );
	outlining_add ( bench.game, 0.0, 0.0, points, 2, false, false );

	world::entity ball = bodies_flat ( bench.game, 1.0, -2.0, lathe::COLLIDER_2D_CIRCLE, true );

	rising.velocity = { 0.0f, 9.0f };
	stock::bytes_copy ( world::world_write ( bench.game, ball, bench.game.types.rigid_body_2d ), &rising, sizeof ( rising ) );
	report.expect ( play::bodies_ray ( bench.game, true, above, down, 10.0f, 0xFFFFFFFFu, world::entity ( ), hit ) && stock::abs ( hit.distance - 3.0f ) < 1e-5f, "a ray down the middle of a piece meets it" );
	report.expect ( !play::bodies_ray ( bench.game, true, below, up, 3.5f, 0xFFFFFFFFu, world::entity ( ), hit ), "a ray from under it does not" );
	bodies_run ( bench, 300 );
	report.close ( static_cast < double > ( outlining_where ( bench.game, ball ).y ), 0.5, 0.01, "a ball thrown up from under it comes through and lands on top" );

}

void tests::outlining_cups_hold_what_falls_in ( check& report ) {

	bodies_bench bench;
	const lathe::vector2 cup [ 8 ] = { { -0.9f, 0.0f }, { 0.9f, 0.0f }, { 0.9f, 1.5f }, { 0.7f, 1.5f }, { 0.7f, 0.2f }, { -0.7f, 0.2f }, { -0.7f, 1.5f }, { -0.9f, 1.5f } };
	const lathe::vector2 floor [ 2 ] = { { -9.0f, 0.0f }, { 9.0f, 0.0f } };

	bodies_bench_start ( bench );
	outlining_add ( bench.game, 0.0, 0.0, floor, 2, false, false );

	world::entity held = outlining_add ( bench.game, 0.0, 0.0, cup, 8, true, true );
	world::entity ball = bodies_flat ( bench.game, 0.1, 3.0, lathe::COLLIDER_2D_CIRCLE, true );

	bodies_run ( bench, 300 );
	report.close ( static_cast < double > ( outlining_where ( bench.game, held ).y ), 0.0, 0.01, "a cup stands on the floor" );
	report.close ( static_cast < double > ( outlining_where ( bench.game, ball ).y ), 0.7, 0.02, "and the ball that fell in lies on its bottom, 0.2 up" );

}

void tests::outlining_follows_a_changed_point ( check& report ) {

	bodies_bench bench;
	const lathe::vector2 block [ 4 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 0.0f }, { -1.0f, 0.0f } };

	bodies_bench_start ( bench );

	world::entity ground = outlining_add ( bench.game, 0.0, 0.0, block, 4, true, false );
	world::entity ball = bodies_flat ( bench.game, 0.0, 0.5, lathe::COLLIDER_2D_CIRCLE, true );

	bodies_run ( bench, 120 );
	report.close ( static_cast < double > ( outlining_where ( bench.game, ball ).y ), 0.5, 0.01, "a ball sleeps on a block" );
	reinterpret_cast < lathe::outline_2d* > ( world::world_write ( bench.game, ground, bench.game.types.outline_2d ) )->points [ 2 ].y = -0.8f;
	bodies_run ( bench, 120 );
	report.expect ( outlining_where ( bench.game, ball ).x > 1.0f, "and rolls off once one of its corners goes down" );

}

void tests::outlining_casts_shadows ( check& report ) {

	bodies_bench bench;
	const lathe::vector2 corner [ 6 ] = { { 0.0f, 0.0f }, { 2.0f, 0.0f }, { 2.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 2.0f }, { 0.0f, 2.0f } };
	const lathe::vector2 ground [ 3 ] = { { -4.0f, 0.0f }, { 0.0f, 0.0f }, { 4.0f, 1.0f } };
	stock::list < float > points;
	stock::list < int32_t > counts;
	play::drawing_frame frame;

	frame.x = 10.0;
	bodies_bench_start ( bench );

	world::entity drawn = outlining_add ( bench.game, 10.0, 0.0, corner, 6, true, false );

	play::shadowing_outlines ( bench.game, frame, points, counts );

	const stock::vector2* from = reinterpret_cast < const stock::vector2* > ( points.data ( ) );
	bool inside = false;
	bool notch = false;

	for ( int32_t count : counts ) {

		inside = inside || stock::polygon_holds ( from, count, { 0.5f, -1.5f } );
		notch = notch || stock::polygon_holds ( from, count, { 1.5f, -1.5f } );
		from += count;

	}

	report.expect ( inside && !notch, "a corner casts a shadow from where it is solid and not from its notch" );
	world::world_destroy ( bench.game, drawn );
	outlining_add ( bench.game, 10.0, 0.0, ground, 3, false, false );
	play::shadowing_outlines ( bench.game, frame, points, counts );
	report.expect ( counts.count ( ) == 2 && counts [ 0 ] == 2 && counts [ 1 ] == 2 && points [ 0 ] == -4.0f && points [ 7 ] == -1.0f, "and a line of ground casts one from each of its pieces" );

}

void tests::outlining_scene_ends_in_fixed_bits ( check& report ) {

	jobs::pool workers;
	uint64_t found [ 2 ] = { };

	workers.start ( 4 );

	for ( int32_t i = 0; i < 2; i++ ) {

		bodies_bench bench;

		bodies_bench_start ( bench );
		bench.plan.workers = i == 0 ? nullptr : &workers;
		outlining_scene ( bench.game );
		bodies_run ( bench, 400 );
		found [ i ] = bodies_hash ( bench.game );

	}

	workers.stop ( );

	report.expect ( found [ 0 ] == found [ 1 ], "one worker and four agree" );
	report.expect ( found [ 0 ] == OUTLINING_SCENE_HASH, stock::writer ( ).add ( "outlines rolling and resting on a line of hills end in the known state; it is now " ).hex ( found [ 0 ], 16 ).get ( ) );

}

void tests::outlining_tests ( suite& into ) {

	into.add ( "outlining_splits_into_few_convex_loops", outlining_splits_into_few_convex_loops );
	into.add ( "outlining_ground_never_catches_what_slides", outlining_ground_never_catches_what_slides );
	into.add ( "outlining_ground_is_open_on_its_left", outlining_ground_is_open_on_its_left );
	into.add ( "outlining_cups_hold_what_falls_in", outlining_cups_hold_what_falls_in );
	into.add ( "outlining_follows_a_changed_point", outlining_follows_a_changed_point );
	into.add ( "outlining_casts_shadows", outlining_casts_shadows );
	into.add ( "outlining_scene_ends_in_fixed_bits", outlining_scene_ends_in_fixed_bits );

}