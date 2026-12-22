#include "tests/waking_tests/waking_tests.h"
#include "play/sharing/sharing.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void tests::waking_bench_start ( waking_bench& bench ) {

	world::world& game = bench.bodies.game;

	bodies_bench_start ( bench.bodies );
	bench.floor = bodies_solid ( game, 0.0, -0.5, 0.0, lathe::COLLIDER_BOX, false );
	bench.wall = bodies_solid ( game, 0.0, 20.0, 0.0, lathe::COLLIDER_BOX, false );
	bench.lower = bodies_solid ( game, 0.0, 0.5, 0.0, lathe::COLLIDER_BOX, true );
	bench.upper = bodies_solid ( game, 0.0, 1.5, 0.0, lathe::COLLIDER_BOX, true );
	bodies_size ( game, bench.floor, 10.0f, 1.0f, 10.0f );
	bodies_size ( game, bodies_solid ( game, 30.0, -0.5, 0.0, lathe::COLLIDER_BOX, false ), 10.0f, 1.0f, 10.0f );
	bench.far = bodies_solid ( game, 30.0, 0.5, 0.0, lathe::COLLIDER_BOX, true );
	bodies_run ( bench.bodies, 90 );

}

void tests::waking_put ( world::world& game, world::entity one, double x, double y, double z ) {

	const double at [ 3 ] = { x, y, z };

	stock::bytes_copy ( world::world_write ( game, one, game.types.position ), at, 24 );

}

bool tests::waking_asleep ( const world::world& game, world::entity one ) {

	lathe::rigid_body_3d body;

	stock::bytes_copy ( &body, world::world_read ( game, one, game.types.rigid_body_3d ), sizeof ( body ) );

	return body.asleep;

}

void tests::waking_a_moved_floor_drops_what_slept_on_it ( check& report ) {

	waking_bench bench;
	world::world& game = bench.bodies.game;

	waking_bench_start ( bench );
	report.expect ( waking_asleep ( game, bench.lower ) && waking_asleep ( game, bench.upper ), "two stacked boxes fall asleep" );
	waking_put ( game, bench.floor, 0.0, -3.0, 0.0 );
	bodies_run ( bench.bodies, 120 );
	report.expect ( stock::abs ( bodies_where ( game, bench.lower ).y + 2.0 ) < 0.02 && stock::abs ( bodies_where ( game, bench.upper ).y + 1.0 ) < 0.02, "and drop to the floor when it is moved down two and a half meters" );
	report.expect ( waking_asleep ( game, bench.lower ), "where they sleep again" );

}

void tests::waking_a_body_moved_by_hand_falls_again ( check& report ) {

	waking_bench bench;
	world::world& game = bench.bodies.game;

	waking_bench_start ( bench );
	waking_put ( game, bench.upper, 3.0, 2.5, 0.0 );
	bodies_run ( bench.bodies, 90 );

	stock::vector3d at = bodies_where ( game, bench.upper );

	report.expect ( stock::abs ( at.x - 3.0 ) < 0.01 && stock::abs ( at.y - 0.5 ) < 0.02, "a sleeping box put in the air falls to the floor without being woken" );

}

void tests::waking_a_wall_put_into_a_body_pushes_it_out ( check& report ) {

	waking_bench bench;
	world::world& game = bench.bodies.game;

	waking_bench_start ( bench );
	waking_put ( game, bench.wall, -0.75, 0.5, 0.0 );
	bodies_run ( bench.bodies, 120 );
	report.expect ( bodies_where ( game, bench.lower ).x > 0.22, "a wall put a quarter of a meter into a sleeping box pushes it out" );

}

void tests::waking_leaves_the_rest_asleep ( check& report ) {

	waking_bench bench;
	world::world& game = bench.bodies.game;

	waking_bench_start ( bench );
	waking_put ( game, bench.wall, 0.0, 12.0, 0.0 );
	waking_put ( game, bench.floor, 0.0, -0.5, 0.0 );
	bodies_run ( bench.bodies, 1 );
	report.expect ( waking_asleep ( game, bench.lower ) && waking_asleep ( game, bench.upper ), "moving something far off, or writing the same place again, wakes nothing" );
	waking_put ( game, bench.floor, 0.0, -3.0, 0.0 );
	bodies_run ( bench.bodies, 1 );
	report.expect ( !waking_asleep ( game, bench.lower ) && !waking_asleep ( game, bench.upper ) && waking_asleep ( game, bench.far ), "and moving the floor wakes only what stood on it" );

	world::entity placed = bodies_solid ( game, 30.0, 8.0, 0.0, lathe::COLLIDER_BOX, true );

	world::world_write ( game, placed, game.types.rigid_body_3d ) [ __builtin_offsetof ( lathe::rigid_body_3d, asleep ) ] = 1;
	bodies_run ( bench.bodies, 30 );
	report.expect ( bodies_where ( game, placed ).y == 8.0, "a body placed asleep waits where it is" );

}

void tests::waking_is_the_same_from_a_rebuilt_space ( check& report ) {

	waking_bench kept;
	waking_bench rebuilt;
	waking_bench* both [ 2 ] = { &kept, &rebuilt };
	bool same = true;

	for ( waking_bench* bench : both )
		waking_bench_start ( *bench );

	for ( int32_t tick = 0; tick < 300 && same; tick++ ) {

		for ( waking_bench* bench : both ) {

			world::world& game = bench->bodies.game;

			if ( tick % 60 == 7 )
				waking_put ( game, bench->floor, 0.05 * tick, -0.5 - 0.004 * ( tick / 60 ), 0.0 );

			if ( tick == 130 )
				waking_put ( game, bench->wall, -0.8, 0.5, 0.0 );

			if ( tick == 200 )
				waking_put ( game, bench->far, 31.0, 0.502, 0.0 );

			if ( bench == &rebuilt )
				play::sharing_of ( game, false ).built = false;

			bodies_run ( bench->bodies, 1 );

		}

		same = bodies_hash ( kept.bodies.game ) == bodies_hash ( rebuilt.bodies.game );

	}

	report.expect ( same, "300 ticks of moving the floor, a wall and a sleeping box give the same bits when the space is built anew every tick" );

}

void tests::waking_tests ( suite& into ) {
	into.add ( "waking_a_moved_floor_drops_what_slept_on_it", waking_a_moved_floor_drops_what_slept_on_it );
	into.add ( "waking_a_body_moved_by_hand_falls_again", waking_a_body_moved_by_hand_falls_again );
	into.add ( "waking_a_wall_put_into_a_body_pushes_it_out", waking_a_wall_put_into_a_body_pushes_it_out );
	into.add ( "waking_leaves_the_rest_asleep", waking_leaves_the_rest_asleep );
	into.add ( "waking_is_the_same_from_a_rebuilt_space", waking_is_the_same_from_a_rebuilt_space );

}