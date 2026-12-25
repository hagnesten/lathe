#include "tests/climbing_tests/climbing_tests.h"
#include "tests/zones_tests/zones_tests.h"
#include "play/moving/moving.h"
#include "play/zone_lines/zone_lines.h"
#include "workshop/actions/actions.h"
#include "world/events/events.h"
#include "world/snapshots/snapshots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::climbing_start ( climbing_bench& bench, stock::vector3d place, bool faces ) {

	physics::space_start ( bench.ground, { } );
	walking_box ( bench.ground, { 0.0f, -0.5f, 0.0f }, { 20.0f, 0.5f, 20.0f } );
	walking_box ( bench.ground, { 0.0f, 2.0f, -5.0f }, { 5.0f, 2.0f, 5.0f } );
	bench.ladder.body = walking_pool ( bench.ground, { 0.0f, 2.0f, 0.1f }, { 0.4f, 2.0f, 0.1f } );
	bench.ladder.up = { 0.0, 1.0, 0.0 };

	if ( faces ) {

		bench.ladder.out = { 0.0, 0.0, 1.0 };
		bench.ladder.side = { 1.0, 0.0, 0.0 };

	}

	bench.how.ladders = &bench.ladder;
	bench.how.ladder_count = 1;
	bench.one.state.place = place;

}

void tests::climbing_go ( climbing_bench& bench, stock::vector3d wish, double seconds, int32_t rate, bool jump, bool drop ) {

	stock::list < physics::walk_order > keys;

	keys.push ( { 0.0, wish, jump, false, drop } );
	walking_go ( bench.ground, bench.how, keys, seconds, rate, bench.one );

}

void tests::climbing_goes_up_over_the_top_and_down_again ( check& report ) {

	climbing_bench bench;
	const physics::walk_state& state = bench.one.state;

	climbing_start ( bench, { 0.0, 0.0, 2.0 }, true );
	bench.one.state.grounded = true;
	climbing_go ( bench, { 0.0, 0.0, -1.0 }, 0.5 );

	const physics::walk_event* began = walking_event ( bench.one, physics::walk_happening::CLIMB_BEGAN, 0 );

	report.expect ( began && state.climbing && !state.grounded, "walking against a ladder climbs it" );
	report.close ( began ? began->time : 0.0, 0.05 + ( 2.0 - 0.55 ) / 5.0, 0.0001, "from the moment the walker touches it" );
	climbing_go ( bench, { 0.0, 0.0, -1.0 }, 0.5 );
	report.close ( state.velocity.y, 2.5, 1.0e-6, "at the speed it climbs" );
	report.close ( state.place.y, 2.5 * ( 1.0 - 0.05 - 1.45 / 5.0 - 0.05 ), 0.001, "as far up as the sums say" );
	climbing_go ( bench, { }, 1.0 );

	double hangs = state.place.y;

	climbing_go ( bench, { }, 2.0 );
	report.expect ( state.climbing && state.place.y == hangs && hangs < 3.0, "with nothing asked it hangs still" );
	climbing_go ( bench, { 0.0, 0.0, -1.0 }, 2.0 );
	report.expect ( state.grounded && !state.climbing && state.place.z < -0.5, "at the top it goes over the edge" );
	report.close ( state.place.y, 4.0, 0.001, "and stands on the floor the ladder leads to" );
	report.same ( walking_count ( bench.one, physics::walk_happening::CLIMB_BEGAN ), 1, "in one climb" );
	climbing_go ( bench, { 0.0, 0.0, 1.0 }, 5.0 );
	report.expect ( walking_count ( bench.one, physics::walk_happening::CLIMB_BEGAN ) == 2 && walking_count ( bench.one, physics::walk_happening::CLIMB_ENDED ) == 2, "walking back over the edge catches the ladder and climbs down" );
	report.expect ( state.grounded && state.place.z > 1.0, "to walk away at the bottom" );
	report.close ( state.place.y, 0.0, 0.001, "on the ground" );

	const physics::walk_event* landed = walking_event ( bench.one, physics::walk_happening::LANDED, walking_count ( bench.one, physics::walk_happening::LANDED ) - 1 );

	report.expect ( landed && landed->speed < 2.6, "without a fall" );

}

void tests::climbing_hangs_jumps_and_lets_go ( check& report ) {

	climbing_bench bench;
	const physics::walk_state& state = bench.one.state;

	climbing_start ( bench, { 0.0, 2.0, 0.5 }, true );
	climbing_go ( bench, { }, 1.0 );
	report.expect ( state.climbing && state.place.y > 1.9, "a walker that falls past a ladder takes hold of it" );
	climbing_go ( bench, { }, 1.0 / 64.0, 64, true );
	report.expect ( !state.climbing && state.velocity.z > 2.99 && state.velocity.y > 4.0, "a jump leaves it backward and up" );
	climbing_go ( bench, { }, 2.0 );
	report.expect ( state.grounded && state.place.z > 2.0, "and does not come back to it" );

	climbing_bench other;

	climbing_start ( other, { 0.0, 2.0, 0.5 }, true );
	climbing_go ( other, { }, 0.25 );
	climbing_go ( other, { }, 1.0 / 64.0, 64, false, true );
	climbing_go ( other, { }, 1.0 );
	report.expect ( other.one.state.grounded && stock::abs ( other.one.state.place.y ) < 0.001, "one that lets go falls all the way" );
	report.same ( walking_count ( other.one, physics::walk_happening::CLIMB_BEGAN ), 1, "and is not caught again" );

	climbing_bench passing;

	climbing_start ( passing, { -2.0, 0.0, 0.5 }, true );
	climbing_go ( passing, { 1.0, 0.0, 0.0 }, 1.0 );
	report.expect ( walking_count ( passing.one, physics::walk_happening::CLIMB_BEGAN ) == 0 && passing.one.state.place.x > 1.0, "walking along the wall past a ladder does not take it" );

}

void tests::climbing_ends_at_sides_and_stops_at_tops ( check& report ) {

	climbing_bench bench;
	const physics::walk_state& state = bench.one.state;

	climbing_start ( bench, { 0.0, 1.0, 0.5 }, true );
	climbing_go ( bench, { 0.7, 0.7, 0.0 }, 1.5 );
	report.expect ( !state.climbing && state.place.x > 0.7, "climbing up and to the side ends past its edge" );

	climbing_bench vine;

	climbing_start ( vine, { 0.0, 0.0, 0.6 }, false );
	vine.one.state.grounded = true;
	climbing_go ( vine, { 0.0, 0.0, -1.0 }, 0.5 );
	report.expect ( vine.one.state.grounded, "a ladder without a side is not taken by walking into it" );
	climbing_go ( vine, { 0.0, 1.0, 0.0 }, 4.0 );
	report.expect ( vine.one.state.climbing, "it is taken by a wish up" );
	report.expect ( vine.one.state.place.y > 3.9 && vine.one.state.place.y < 4.1, "and holds the walker at its top" );

	double top = vine.one.state.place.y;

	climbing_go ( vine, { 0.0, 1.0, 0.0 }, 1.0 );
	report.close ( vine.one.state.place.y, top, 0.0001, "where it hangs still" );
	climbing_go ( vine, { 0.0, -1.0, 0.0 }, 3.0 );
	report.expect ( vine.one.state.grounded && !vine.one.state.climbing, "a wish down brings it to the ground" );
	climbing_go ( vine, { 0.0, -1.0, 0.0 }, 1.0 );
	report.same ( walking_count ( vine.one, physics::walk_happening::CLIMB_BEGAN ), 1, "where it stays standing" );

}

void tests::climbing_is_the_same_at_every_tick_rate ( check& report ) {

	const int32_t rates [ WALKING_RATES ] = { 30, 60, 64, 128, 1000 };
	const physics::walk_happening kinds [ 2 ] = { physics::walk_happening::CLIMB_BEGAN, physics::walk_happening::CLIMB_ENDED };
	climbing_bench runs [ WALKING_RATES ];

	for ( int32_t r = 0; r < WALKING_RATES; r++ ) {

		stock::list < physics::walk_order > keys;

		climbing_start ( runs [ r ], { 0.0, 0.0, 2.0 }, true );
		runs [ r ].one.state.grounded = true;
		keys.push ( { 0.0137, { 0.0, 0.0, -1.0 } } );
		keys.push ( { 1.1071, { } } );
		keys.push ( { 1.5333, { 0.0, 0.0, -1.0 } } );
		keys.push ( { 3.2119, { 0.0, 0.0, 1.0 } } );
		keys.push ( { 5.0303, { 0.0, 0.0, 0.0 }, true } );
		keys.push ( { 6.3101, { 1.0, 0.0, 0.0 } } );
		walking_go ( runs [ r ].ground, runs [ r ].how, keys, 7.0, rates [ r ], runs [ r ].one );

	}

	const walked& best = runs [ WALKING_RATES - 1 ].one;

	report.expect ( walking_count ( best, kinds [ 0 ] ) == 2 && walking_count ( best, kinds [ 1 ] ) == 2 && best.state.grounded, "up, over the top, back down and off with a jump" );

	for ( int32_t r = 0; r + 1 < WALKING_RATES; r++ ) {

		double apart = stock::length ( runs [ r ].one.state.place - best.state.place );
		double late = 0.0;

		for ( physics::walk_happening kind : kinds ) {

			for ( int32_t which = 0; which < 2; which++ ) {

				const physics::walk_event* mine = walking_event ( runs [ r ].one, kind, which );
				const physics::walk_event* wanted = walking_event ( best, kind, which );

				late = stock::max ( late, mine && wanted ? stock::abs ( mine->time - wanted->time ) : 1.0 );

			}

		}

		report.expect ( apart < 0.005, stock::writer ( ).add ( "it ends within 5 mm at " ).number ( rates [ r ] ).add ( " and 1000 ticks a second, off by " ).fixed ( apart * 1000.0, 4 ).add ( " mm" ).get ( ) );
		report.expect ( late < 0.002, stock::writer ( ).add ( "with the ends of both climbs within 2 ms, off by " ).fixed ( late * 1000.0, 4 ).add ( " ms" ).get ( ) );

	}

}

void tests::climbing_works_from_zones_in_3d_and_2d ( check& report ) {

	bodies_bench bench;
	lathe::force_zone_3d rungs;
	int32_t began = 0;

	moving_start ( bench, 1.0 / 60.0 );
	rungs.kind = lathe::ZONE_CLIMB;
	rungs.push = { 0.0f, 0.0f, 1.0f };
	bodies_size ( bench.game, bodies_solid ( bench.game, 0.0, 1.5, -6.0, TYPES_COLLIDER_BOX, false ), 4.0f, 3.0f, 12.0f );
	zones_make ( bench.game, rungs, 0.0, 1.5, 0.1, 0.8f, 3.0f, 0.2f );

	world::entity crate = bodies_solid ( bench.game, 0.6, 2.0, 0.6, TYPES_COLLIDER_BOX, true );
	world::entity one = moving_walker ( bench.game, 0.0, 0.0, 1.5 );
	lathe::walker who = moving_read ( bench.game, one );

	bodies_run ( bench, 60 );
	report.expect ( bodies_where ( bench.game, crate ).y < 0.55, "a crate falls past a ladder" );
	who.wish = { 0.0f, 0.0f, -1.0f };
	who.layers = 1;
	stock::bytes_copy ( world::world_write ( bench.game, one, bench.game.types.walker ), &who, sizeof ( who ) );
	world::world_destroy ( bench.game, crate );

	for ( int32_t tick = 0; tick < 150; tick++ ) {

		int32_t count = 0;

		bodies_run ( bench, 1 );

		const uint8_t* events = world::events_read ( bench.game, bench.game.types.walker_event, count );

		for ( int32_t e = 0; e < count; e++ ) {

			lathe::walker_event told;

			stock::bytes_copy ( &told, events + e * static_cast < int32_t > ( sizeof ( told ) ), sizeof ( told ) );
			began += told.kind == lathe::WALKER_CLIMB_BEGAN ? 1 : 0;

		}

		if ( tick == 45 )
			report.expect ( moving_read ( bench.game, one ).climbing, "a walker climbs a zone of kind climb" );

	}

	report.same ( began, 1, "and tells of it" );
	report.close ( bodies_where ( bench.game, one ).y, 3.0, 0.001, "up to the floor above" );

	bodies_bench plane;
	lathe::force_zone_2d vine;
	const double place [ 2 ] = { 0.0, 0.0 };
	double height = 0.0;

	moving_start ( plane, 1.0 / 60.0 );
	vine.kind = lathe::ZONE_CLIMB;
	zones_make_flat ( plane.game, vine, 0.0, 2.0, 0.8f, 4.0f );
	bodies_flat ( plane.game, 0.0, -0.5, lathe::COLLIDER_2D_BOX, false );
	one = world::world_create ( plane.game );
	who = { };
	who.wish = { 0.0f, 1.0f, 0.0f };
	stock::bytes_copy ( world::world_add ( plane.game, one, plane.game.types.position_2d ), place, 16 );
	stock::bytes_copy ( world::world_add ( plane.game, one, plane.game.types.walker ), &who, sizeof ( who ) );
	bodies_run ( plane, 60 );
	stock::bytes_copy ( &height, world::world_read ( plane.game, one, plane.game.types.position_2d ) + 8, 8 );
	report.expect ( moving_read ( plane.game, one ).climbing, "in 2D a wish up climbs a zone behind the walker" );
	report.close ( height, 2.5 - 0.125, 0.001, "2.4 m in a second" );

}

void tests::climbing_gives_the_same_bits_again_and_on_every_worker ( check& report ) {

	bodies_bench benches [ 2 ];
	world::snapshot mark;
	jobs::pool workers;

	for ( bodies_bench& bench : benches ) {

		lathe::force_zone_3d rungs;

		moving_start ( bench, 1.0 / 60.0 );
		rungs.kind = lathe::ZONE_CLIMB;
		rungs.push = { 0.0f, 0.0f, 1.0f };
		bodies_size ( bench.game, bodies_solid ( bench.game, 0.0, 1.5, -4.0, TYPES_COLLIDER_BOX, false ), 20.0f, 3.0f, 8.0f );

		for ( int32_t i = 0; i < 5; i++ ) {

			double across = static_cast < double > ( i ) * 1.7 - 3.4;
			world::entity one = moving_walker ( bench.game, across, 0.0, 1.0 + static_cast < double > ( i ) * 0.31 );
			lathe::walker who = moving_read ( bench.game, one );

			who.wish = { 0.02f * static_cast < float > ( i ), 0.0f, -1.0f };
			stock::bytes_copy ( world::world_write ( bench.game, one, bench.game.types.walker ), &who, sizeof ( who ) );
			zones_make ( bench.game, rungs, across, 1.5, 0.1, 0.8f, 3.0f, 0.2f );

		}

	}

	bodies_run ( benches [ 0 ], 60 );
	world::snapshot_take ( benches [ 0 ].game, mark );
	bodies_run ( benches [ 0 ], 60 );

	uint64_t hash = moving_hash ( benches [ 0 ].game );

	report.expect ( hash == CLIMBING_SCENE_HASH, stock::writer ( ).add ( "five climbers end in the known state; it is now " ).hex ( hash, 16 ).get ( ) );
	world::snapshot_restore ( benches [ 0 ].game, mark );
	bodies_run ( benches [ 0 ], 60 );
	report.expect ( moving_hash ( benches [ 0 ].game ) == hash, "going back a second and climbing again gives the same bits" );
	workers.start ( 8 );
	benches [ 1 ].plan.workers = &workers;
	bodies_run ( benches [ 1 ], 120 );
	workers.stop ( );
	report.expect ( moving_hash ( benches [ 1 ].game ) == hash, "and so do eight workers" );

}

void tests::climbing_editor_makes_and_draws_ladders ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < stock::vector3d > lines;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	int32_t steps = bench.doc.at;
	workshop::action_result solid = workshop::actions_command ( registry, at, "zone_add kind=climb" );
	workshop::action_result plain = workshop::actions_command ( registry, at, "zone_add kind=climb flat=true" );

	if ( !report.expect ( solid.fine && plain.fine && bench.doc.at == steps + 2, "a ladder is made in one step, in 3D and in 2D" ) )
		return;

	world::entity ladder = world::scenes_find ( bench.game, workshop::actions_id ( solid.value.get ( ) ) );
	world::entity vine = world::scenes_find ( bench.game, workshop::actions_id ( plain.value.get ( ) ) );
	lathe::force_zone_3d made;

	stock::bytes_copy ( &made, world::world_read ( bench.game, ladder, bench.game.types.force_zone_3d ), sizeof ( made ) );
	report.expect ( made.kind == lathe::ZONE_CLIMB && made.push.z == 1.0f && made.push.y == 0.0f, "it is climbed from its front" );
	report.expect ( world::world_read ( bench.game, ladder, bench.game.types.collider_3d ) [ __builtin_offsetof ( lathe::collider_3d, sensor ) ] == 1, "and stops nothing" );
	report.expect ( play::zone_lines ( bench.game, ladder, false, lines ) && lines.count ( ) == 2 * ( 2 + 14 + 5 ), "it draws two rails, a rung every 30 cm and the arrow of its side" );
	report.expect ( play::zone_lines ( bench.game, vine, true, lines ) && lines.count ( ) == 2 * ( 2 + 14 ), "one without a side draws no arrow" );

}

void tests::climbing_tests ( suite& into ) {

	into.add ( "climbing_goes_up_over_the_top_and_down_again", climbing_goes_up_over_the_top_and_down_again );
	into.add ( "climbing_hangs_jumps_and_lets_go", climbing_hangs_jumps_and_lets_go );
	into.add ( "climbing_ends_at_sides_and_stops_at_tops", climbing_ends_at_sides_and_stops_at_tops );
	into.add ( "climbing_is_the_same_at_every_tick_rate", climbing_is_the_same_at_every_tick_rate );
	into.add ( "climbing_works_from_zones_in_3d_and_2d", climbing_works_from_zones_in_3d_and_2d );
	into.add ( "climbing_gives_the_same_bits_again_and_on_every_worker", climbing_gives_the_same_bits_again_and_on_every_worker );
	into.add ( "climbing_editor_makes_and_draws_ladders", climbing_editor_makes_and_draws_ladders );

}