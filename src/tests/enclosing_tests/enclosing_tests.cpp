#include "tests/enclosing_tests/enclosing_tests.h"
#include "tests/draping_tests/draping_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/moving_tests/moving_tests.h"
#include "play/bodies/bodies.h"
#include "play/enclosure_lines/enclosure_lines.h"
#include "play/moving/moving.h"
#include "play/probing/probing.h"
#include "play/sharing/sharing.h"
#include "workshop/actions/actions.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/snapshots/snapshots.h"
#include "jobs/pool/pool.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

world::entity tests::enclosing_make ( bodies_bench& bench, const lathe::enclosure& what, double x, double y, double z ) {

	world::entity one = world::world_create ( bench.game );

	world::cells_put ( bench.game, one, bench.game.types.enclosure, what );
	enclosing_put ( bench, one, { x, y, z }, { } );

	return one;

}

world::entity tests::enclosing_solid ( bodies_bench& bench, world::entity within, double x, double y, double z, uint32_t shape, bool moving ) {

	world::entity one = bodies_solid ( bench.game, x, y, z, shape, moving );
	const world::entity* beside = nullptr;

	world::hierarchy_set_parent ( bench.game, one, within, world::hierarchy_children ( bench.game, within, beside ) );

	return one;

}

void tests::enclosing_put ( bodies_bench& bench, world::entity one, stock::vector3d place, stock::quaternion turn ) {

	world::cells_put ( bench.game, one, bench.game.types.position, place );
	world::cells_put ( bench.game, one, bench.game.types.rotation, turn );

}

void tests::enclosing_speed ( bodies_bench& bench, world::entity one, stock::vector3 velocity ) {

	world::cells_edit < lathe::rigid_body_3d > ( bench.game, one, bench.game.types.rigid_body_3d )->velocity = { velocity.x, velocity.y, velocity.z };

}

stock::vector3 tests::enclosing_speed_of ( const bodies_bench& bench, world::entity one ) {

	lathe::rigid_body_3d body;

	world::cells_read ( bench.game, one, bench.game.types.rigid_body_3d, body );

	return { body.velocity.x, body.velocity.y, body.velocity.z };

}

bool tests::enclosing_is_in ( const bodies_bench& bench, world::entity one, world::entity within ) {

	return world::hierarchy_parent ( bench.game, one ) == within;

}

void tests::enclosing_a_moving_ship_keeps_its_inside_to_the_bit ( check& report ) {

	bodies_bench benches [ 2 ];
	world::entity ships [ 2 ];
	stock::list < world::entity > loads [ 2 ];
	bool same = true;

	for ( int32_t b = 0; b < 2; b++ ) {

		lathe::enclosure what;

		what.gravity_from = lathe::ENCLOSURE_OWN;
		bodies_bench_start ( benches [ b ] );
		ships [ b ] = enclosing_make ( benches [ b ], what, 0.0, 0.0, 0.0 );
		bodies_size ( benches [ b ].game, enclosing_solid ( benches [ b ], ships [ b ], 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 20.0f, 1.0f, 20.0f );

		for ( int32_t i = 0; i < 6; i++ )
			loads [ b ].push ( enclosing_solid ( benches [ b ], ships [ b ], 0.3 * i, 1.0 + 1.1 * i, 0.1 * i, i % 2 == 0 ? TYPES_COLLIDER_BOX : TYPES_COLLIDER_SPHERE, true ) );

	}

	for ( int32_t i = 1; i <= 180; i++ ) {

		enclosing_put ( benches [ 1 ], ships [ 1 ], { 1000.0 + 0.9 * i, 3.0 * stock::sin ( i * 0.02 ), -0.4 * i }, stock::axis_angle ( stock::normalize ( stock::vector3 { 1.0f, 2.0f, 0.5f } ), i * 0.03f ) );
		bodies_run ( benches [ 0 ], 1 );
		bodies_run ( benches [ 1 ], 1 );

	}

	for ( int32_t i = 0; i < loads [ 0 ].count ( ); i++ )
		same = same && bodies_where ( benches [ 0 ].game, loads [ 0 ] [ i ] ) == bodies_where ( benches [ 1 ].game, loads [ 1 ] [ i ] ) && enclosing_speed_of ( benches [ 0 ], loads [ 0 ] [ i ] ) == enclosing_speed_of ( benches [ 1 ], loads [ 1 ] [ i ] );

	report.expect ( same, "in a ship that flies and rolls the load falls as in one that stands still" );
	report.close ( bodies_where ( benches [ 1 ].game, loads [ 1 ] [ 0 ] ).y, 0.5, 0.01, "and lies on its deck" );

}

void tests::enclosing_a_sleeping_inside_costs_a_moving_ship_nothing ( check& report ) {

	bodies_bench bench;
	lathe::enclosure what;

	what.gravity_from = lathe::ENCLOSURE_OWN;
	bodies_bench_start ( bench );

	world::entity ship = enclosing_make ( bench, what, 0.0, 0.0, 0.0 );

	bodies_size ( bench.game, enclosing_solid ( bench, ship, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 40.0f, 1.0f, 40.0f );

	for ( int32_t i = 0; i < 100; i++ )
		enclosing_solid ( bench, ship, ( i % 10 ) * 1.5 - 7.0, 0.5, ( i / 10 ) * 1.5 - 7.0, TYPES_COLLIDER_BOX, true );

	auto fly = [ & ] ( int32_t from, int32_t ticks ) {

		for ( int32_t i = from; i < from + ticks; i++ ) {

			enclosing_put ( bench, ship, { 0.5 * i, 0.0, 0.0 }, stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, i * 0.01f ) );
			bodies_run ( bench, 1 );

		}

	};

	fly ( 0, 120 );

	const play::shared_space& kept = play::sharing_of ( bench.game, false );
	int32_t reads = static_cast < int32_t > ( kept.reads );
	int32_t builds = static_cast < int32_t > ( kept.builds );

	fly ( 120, 60 );
	report.same ( static_cast < int32_t > ( kept.reads ), reads, "no body inside is read again while the ship flies on" );
	report.same ( static_cast < int32_t > ( kept.builds ), builds, "and the space is not built again" );

	bool asleep = true;

	for ( const physics::body& one : kept.space.bodies )
		asleep = asleep && ( one.sleeping || one.kind != physics::body_kind::DYNAMIC );

	report.expect ( asleep, "all of them sleep" );

}

void tests::enclosing_ropes_cloth_and_liquids_move_with_their_ship ( check& report ) {

	const int32_t slots [ 3 ] = { BODIES_ROPES_3D, BODIES_CLOTHS, BODIES_LIQUIDS };
	const char* names [ 3 ] = { "a rope", "a cloth", "a liquid" };
	draping_bench benches [ 2 ];
	world::entity ships [ 2 ];

	for ( int32_t b = 0; b < 2; b++ ) {

		bodies_bench& bench = benches [ b ].bodies;
		lathe::enclosure what;
		lathe::rope_3d rope;
		lathe::cloth_3d cloth;
		lathe::liquid_3d liquid;

		what.gravity_from = lathe::ENCLOSURE_OWN;
		bodies_bench_start ( bench );
		ships [ b ] = enclosing_make ( bench, what, 0.0, 0.0, 0.0 );
		bodies_size ( bench.game, enclosing_solid ( bench, ships [ b ], 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 20.0f, 1.0f, 20.0f );

		world::entity post = enclosing_solid ( bench, ships [ b ], -4.0, 3.0, 0.0, TYPES_COLLIDER_BOX, false );

		rope.to = world::cells_entity ( enclosing_solid ( bench, ships [ b ], -2.0, 3.0, 0.0, TYPES_COLLIDER_BOX, true ) );
		cloth.hold = lathe::CLOTH_TOP;
		cloth.columns = 6;
		cloth.rows = 6;
		liquid.size = { 0.6f, 0.6f, 0.6f };
		world::cells_put ( bench.game, post, bench.game.types.rope_3d, rope );

		world::entity sheet = enclosing_solid ( bench, ships [ b ], 0.0, 2.0, 0.0, TYPES_COLLIDER_BOX, false );
		world::entity pool = enclosing_solid ( bench, ships [ b ], 3.0, 1.0, 0.0, TYPES_COLLIDER_BOX, false );

		world::world_remove ( bench.game, sheet, bench.game.types.collider_3d );
		world::world_remove ( bench.game, pool, bench.game.types.collider_3d );
		world::cells_put ( bench.game, sheet, bench.game.types.cloth_3d, cloth );
		world::cells_put ( bench.game, pool, bench.game.types.liquid_3d, liquid );

	}

	for ( int32_t i = 1; i <= 90; i++ ) {

		enclosing_put ( benches [ 1 ].bodies, ships [ 1 ], { 200.0 + 0.7 * i, 0.1 * i, -0.4 * i }, stock::axis_angle ( stock::normalize ( stock::vector3 { 1.0f, 2.0f, 0.5f } ), i * 0.03f ) );
		bodies_run ( benches [ 0 ].bodies, 1 );
		bodies_run ( benches [ 1 ].bodies, 1 );

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t still = 0;
		int32_t moving = 0;
		const uint8_t* before = play::bodies_saved ( benches [ 0 ].bodies.game, slots [ i ], still );
		const uint8_t* after = play::bodies_saved ( benches [ 1 ].bodies.game, slots [ i ], moving );

		report.expect ( still > 0 && still == moving && stock::bytes_equal ( before, after, still ), stock::writer ( ).add ( names [ i ] ).add ( " in a flying ship does what it does in one that stands still" ).get ( ) );

	}

}

void tests::enclosing_a_ship_that_is_a_body_carries_and_lets_go ( check& report ) {

	bodies_bench bench;
	lathe::enclosure what;

	what.gravity_from = lathe::ENCLOSURE_OWN;
	what.size = { 6.0f, 4.0f, 6.0f };
	what.center = { 0.0f, 2.0f, 0.0f };
	what.gathers = true;
	bodies_bench_start ( bench );

	world::entity ship = bodies_solid ( bench.game, 0.0, 50.0, 0.0, TYPES_COLLIDER_BOX, true );

	world::cells_edit < lathe::collider_3d > ( bench.game, ship, bench.game.types.collider_3d )->size = { 6.0f, 0.4f, 6.0f };
	world::cells_put ( bench.game, ship, bench.game.types.enclosure, what );
	world::cells_edit < lathe::rigid_body_3d > ( bench.game, ship, bench.game.types.rigid_body_3d )->gravity_scale = 0.0f;
	enclosing_speed ( bench, ship, { 4.0f, 0.0f, 0.0f } );
	bodies_size ( bench.game, enclosing_solid ( bench, ship, 0.0, 0.0, 0.0, TYPES_COLLIDER_BOX, false ), 6.0f, 0.4f, 6.0f );

	world::entity crate = bodies_solid ( bench.game, 0.0, 51.0, 0.0, TYPES_COLLIDER_BOX, true );

	enclosing_speed ( bench, crate, { 4.0f, 0.0f, 0.0f } );
	bodies_run ( bench, 90 );
	report.expect ( enclosing_is_in ( bench, crate, ship ), "a crate over its deck comes aboard" );
	report.close ( bodies_where ( bench.game, crate ).y, 0.7, 0.01, "and lies on the deck" );
	report.close ( bodies_where ( bench.game, crate ).x, 0.0, 0.01, "at the place it came down on" );
	report.close ( world::transforms_world ( bench.game, crate ).position.x, 6.0, 0.02, "carried 6 m in 1.5 seconds at 4 m/s" );
	enclosing_speed ( bench, crate, { 0.0f, 0.0f, 9.0f } );
	bodies_run ( bench, 40 );
	report.expect ( enclosing_is_in ( bench, crate, { } ), "pushed over the side it is let go" );
	report.close ( enclosing_speed_of ( bench, crate ).x, 4.0, 0.01, "still at the speed of the ship" );

}

void tests::enclosing_speeding_up_is_felt_as_asked ( check& report ) {

	bodies_bench bench;
	lathe::enclosure calm;
	lathe::enclosure half;
	lathe::enclosure whole;

	calm.gravity_from = half.gravity_from = whole.gravity_from = lathe::ENCLOSURE_OWN;
	calm.gravity = half.gravity = whole.gravity = { };
	half.felt = 0.5f;
	whole.felt = 1.0f;
	bodies_bench_start ( bench );

	const world::entity ships [ 3 ] = { enclosing_make ( bench, calm, 0.0, 0.0, 0.0 ), enclosing_make ( bench, half, 0.0, 0.0, 50.0 ), enclosing_make ( bench, whole, 0.0, 0.0, 100.0 ) };
	world::entity balls [ 3 ];
	float before [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ )
		balls [ i ] = enclosing_solid ( bench, ships [ i ], 0.0, 0.0, 0.0, TYPES_COLLIDER_SPHERE, true );

	for ( int32_t tick = 1; tick <= 70; tick++ ) {

		double time = tick / 60.0;

		for ( int32_t i = 0; i < 3; i++ )
			enclosing_put ( bench, ships [ i ], { time * time, 0.0, i * 50.0 }, { } );

		bodies_run ( bench, 1 );

		for ( int32_t i = 0; i < 3 && tick == 10; i++ )
			before [ i ] = enclosing_speed_of ( bench, balls [ i ] ).x;

	}

	report.close ( enclosing_speed_of ( bench, balls [ 0 ] ).x - before [ 0 ], 0.0, 0.0001, "a calm ship that gains 2 m/s each second does not push what is in it" );
	report.close ( enclosing_speed_of ( bench, balls [ 1 ] ).x - before [ 1 ], -1.0, 0.002, "felt by half, it leaves a floating ball behind by 1 m/s each second" );
	report.close ( enclosing_speed_of ( bench, balls [ 2 ] ).x - before [ 2 ], -2.0, 0.002, "felt whole, by the 2 m/s it gains" );

	bodies_bench falling;
	lathe::enclosure lift;

	lift.felt = 1.0f;
	bodies_bench_start ( falling );

	world::entity cabin = enclosing_make ( falling, lift, 0.0, 0.0, 0.0 );
	world::entity ball = enclosing_solid ( falling, cabin, 0.0, 0.0, 0.0, TYPES_COLLIDER_SPHERE, true );
	stock::vector3 early;

	for ( int32_t tick = 1; tick <= 70; tick++ ) {

		double time = tick / 60.0;

		enclosing_put ( falling, cabin, { 0.0, -0.5 * 9.81 * time * time, 0.0 }, { } );
		bodies_run ( falling, 1 );

		if ( tick == 10 )
			early = enclosing_speed_of ( falling, ball );

	}

	report.close ( enclosing_speed_of ( falling, ball ).y - early.y, 0.0, 0.002, "in a cabin that falls freely nothing has weight" );

}

void tests::enclosing_a_turning_station_leaves_a_free_ball_where_it_is ( check& report ) {

	bodies_bench bench;
	lathe::enclosure what;
	const stock::vector3 up = { 0.0f, 1.0f, 0.0f };
	float rate = stock::pi_float * 0.5f;

	what.gravity_from = lathe::ENCLOSURE_OWN;
	what.gravity = { };
	what.felt = 1.0f;
	bodies_bench_start ( bench );

	world::entity station = enclosing_make ( bench, what, 0.0, 0.0, 0.0 );
	world::entity ball;

	for ( int32_t tick = 1; tick <= 65; tick++ ) {

		stock::quaternion turn = stock::axis_angle ( up, rate * static_cast < float > ( tick ) / 60.0f );

		enclosing_put ( bench, station, { }, turn );

		if ( tick == 6 ) {

			stock::vector3 at = stock::rotate ( stock::conjugate ( stock::axis_angle ( up, rate * 5.0f / 60.0f ) ), { 2.0f, 0.0f, 0.0f } );

			ball = enclosing_solid ( bench, station, at.x, at.y, at.z, TYPES_COLLIDER_SPHERE, true );
			enclosing_speed ( bench, ball, stock::cross ( up * rate, at ) * -1.0f );

		}

		bodies_run ( bench, 1 );

	}

	stock::vector3d now = world::transforms_world ( bench.game, ball ).position;

	report.close ( now.x, 2.0, 0.02, "seen from outside, a ball the station turns around stays 2 m from its middle" );
	report.close ( now.z, 0.0, 0.03, "and does not turn with it in a quarter of a turn" );
	report.close ( bodies_where ( bench.game, ball ).z, 2.0, 0.2, "while inside it went a quarter of the way around" );

}

void tests::enclosing_a_tilted_deck_lets_its_load_slide ( check& report ) {

	bodies_bench bench;
	bodies_bench_start ( bench );

	world::entity deck = enclosing_make ( bench, { }, 0.0, 10.0, 0.0 );
	world::entity floor = enclosing_solid ( bench, deck, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false );
	world::entity crate = enclosing_solid ( bench, deck, 0.0, 0.5, 0.0, TYPES_COLLIDER_BOX, true );

	bodies_size ( bench.game, floor, 60.0f, 1.0f, 60.0f );
	world::cells_edit < lathe::collider_3d > ( bench.game, floor, bench.game.types.collider_3d )->friction = 0.0f;
	world::cells_edit < lathe::collider_3d > ( bench.game, crate, bench.game.types.collider_3d )->friction = 0.0f;
	bodies_run ( bench, 90 );
	report.close ( bodies_where ( bench.game, crate ).x, 0.0, 0.001, "on a level deck the crate rests" );
	enclosing_put ( bench, deck, { 0.0, 10.0, 0.0 }, stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, stock::pi_float / 6.0f ) );
	bodies_run ( bench, 60 );
	report.close ( enclosing_speed_of ( bench, crate ).x, -9.81 * 0.5, 0.05, "tilted by 30 degrees it slides down with half of gravity" );
	report.close ( bodies_where ( bench.game, crate ).y, 0.5, 0.01, "along the deck" );

}

void tests::enclosing_crossing_keeps_the_way_through_the_world ( check& report ) {

	bodies_bench bench;
	lathe::enclosure what;

	what.gravity_from = lathe::ENCLOSURE_OWN;
	what.gravity = { };
	what.size = { 4.0f, 4.0f, 40.0f };
	what.gathers = true;
	bodies_bench_start ( bench );

	world::entity ship = enclosing_make ( bench, what, 0.0, 0.0, 0.0 );
	world::entity ball = bodies_solid ( bench.game, -4.0, 0.0, 0.0, TYPES_COLLIDER_SPHERE, true );
	int32_t entered = 0;
	int32_t left = 0;

	world::cells_edit < lathe::rigid_body_3d > ( bench.game, ball, bench.game.types.rigid_body_3d )->gravity_scale = 0.0f;
	enclosing_speed ( bench, ball, { 5.0f, 0.0f, 0.0f } );

	for ( int32_t tick = 1; tick <= 120; tick++ ) {

		int32_t count = 0;

		enclosing_put ( bench, ship, { 0.0, 0.0, tick * 0.05 }, stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, 0.4f ) );
		bodies_run ( bench, 1 );

		const lathe::enclosure_event* told = reinterpret_cast < const lathe::enclosure_event* > ( world::events_read ( bench.game, bench.game.types.enclosure_event, count ) );

		for ( int32_t i = 0; i < count; i++ ) {

			entered += told [ i ].entered ? 1 : 0;
			left += told [ i ].entered ? 0 : 1;

		}

		if ( tick != 48 )
			continue;

		stock::vector3d now = world::transforms_world ( bench.game, ball ).position;

		report.expect ( enclosing_is_in ( bench, ball, ship ), "halfway through, the ball belongs to the ship" );
		report.close ( now.x, 0.0, 0.01, "4 m on in 0.8 seconds, as without the ship" );
		report.close ( now.z, 0.0, 0.01, "though the ship slides past it at 3 m/s" );

	}

	stock::vector3 speed = enclosing_speed_of ( bench, ball );

	report.expect ( enclosing_is_in ( bench, ball, { } ), "on the far side it is let go" );
	report.close ( speed.x, 5.0, 0.001, "with the speed it came with" );
	report.close ( speed.z, 0.0, 0.001, "and no other" );
	report.expect ( entered == 1 && left == 1, "and the game heard of both once" );

}

void tests::enclosing_a_walker_boards_a_moving_deck ( check& report ) {

	bodies_bench bench;
	lathe::enclosure what;

	what.size = { 8.0f, 4.0f, 8.0f };
	what.center = { 0.0f, 2.0f, 0.0f };
	what.gathers = true;
	moving_start ( bench, 1.0 / 60.0 );

	world::entity raft = enclosing_make ( bench, what, 0.0, 0.0, 20.0 );
	world::entity hero = moving_walker ( bench.game, 0.0, 0.3, 20.0 );

	bodies_size ( bench.game, enclosing_solid ( bench, raft, 0.0, 0.1, 0.0, TYPES_COLLIDER_BOX, false ), 8.0f, 0.4f, 8.0f );

	auto sail = [ & ] ( int32_t from, int32_t ticks, lathe::vector3 wish ) {

		for ( int32_t i = from; i < from + ticks; i++ ) {

			enclosing_put ( bench, raft, { 0.1 * i, 0.0, 20.0 }, stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f ) );
			world::cells_edit < lathe::walker > ( bench.game, hero, bench.game.types.walker )->wish = wish;
			bodies_run ( bench, 1 );

		}

	};

	sail ( 0, 60, { } );
	report.expect ( enclosing_is_in ( bench, hero, raft ) && moving_read ( bench.game, hero ).grounded, "the walker stands on the raft" );

	stock::vector3d stood = bodies_where ( bench.game, hero );

	sail ( 60, 60, { } );
	report.expect ( bodies_where ( bench.game, hero ) == stood, "and does not move on it while it sails" );
	report.close ( stood.y, 0.3, 0.002, "with both feet on its planks" );
	sail ( 120, 30, { 0.0f, 0.0f, 1.0f } );

	stock::vector3d walked = world::transforms_world ( bench.game, hero ).position;
	stock::vector3d started = stock::offset ( { 0.1 * 149, 0.0, 20.0 }, stock::rotate ( stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f ), stock::rough ( stood ) ) );

	report.close ( walked.x, started.x, 0.01, "a wish is a way in the world, not on the raft" );
	report.expect ( walked.z - started.z > 2.0 && walked.z - started.z < 2.5, "half a second at 5 m/s goes just under 2.5 m" );

}

void tests::enclosing_probes_look_into_every_enclosure ( check& report ) {

	bodies_bench bench;
	lathe::enclosure what;

	bodies_bench_start ( bench );

	world::entity ship = enclosing_make ( bench, what, 10.0, 0.0, 0.0 );
	world::entity wall = enclosing_solid ( bench, ship, 0.0, 0.0, 0.0, TYPES_COLLIDER_BOX, false );
	world::entity post = bodies_solid ( bench.game, 14.0, 0.0, 0.0, TYPES_COLLIDER_BOX, false );
	lathe::probe line;
	lathe::hit met;
	lathe::passage passed [ 4 ];

	auto is = [ ] ( lathe::entity a, world::entity b ) {

		return a.index == b.index && a.generation == b.generation;

	};

	bodies_size ( bench.game, wall, 4.0f, 2.0f, 1.0f );
	enclosing_put ( bench, ship, { 10.0, 0.0, 0.0 }, stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f ) );
	line.direction = { 1.0f, 0.0f, 0.0f };
	line.distance = 20.0f;
	report.expect ( play::probing_run ( bench.game, line, &met, nullptr, 1 ) == 1 && is ( met.what, wall ), "a ray meets the wall inside the ship first" );
	report.close ( met.distance, 9.5, 0.001, "at the face of a wall that is turned with it" );
	report.close ( met.point.x, 9.5, 0.001, "told in the world" );
	report.close ( met.normal.x, -1.0, 0.001, "with the way it faces" );
	line.kind = lathe::PROBE_THROUGH;

	if ( report.same ( play::probing_run ( bench.game, line, nullptr, passed, 4 ), 2, "a line passes the wall and the post behind" ) )
		report.expect ( is ( passed [ 0 ].what, wall ) && is ( passed [ 1 ].what, post ), "in their order" );

	line.kind = lathe::PROBE_RAY;
	world::cells_edit < lathe::enclosure > ( bench.game, ship, bench.game.types.enclosure )->apart = true;
	report.expect ( play::probing_run ( bench.game, line, &met, nullptr, 1 ) == 1 && is ( met.what, post ), "a ship that is apart is passed over" );
	line.within = world::cells_entity ( ship );
	report.expect ( play::probing_run ( bench.game, line, &met, nullptr, 1 ) == 1 && is ( met.what, wall ), "unless the ray asks for it" );
	line.from = { 12.0f, 0.0f, 0.0f };
	report.same ( play::probing_run ( bench.game, line, &met, nullptr, 1 ), 0, "and then it meets nothing else" );

}

void tests::enclosing_small_flat_worlds_share_one_place ( check& report ) {

	bodies_bench bench;
	world::entity crates [ 8 ];
	const world::entity* beside = nullptr;

	bodies_bench_start ( bench );

	for ( int32_t i = 0; i < 8; i++ ) {

		lathe::enclosure what;

		what.gravity_from = lathe::ENCLOSURE_OWN;
		what.gravity = { 0.0f, i % 2 == 0 ? -10.0f : 10.0f, 0.0f };
		what.apart = true;

		world::entity room = world::world_create ( bench.game );
		world::entity ground = bodies_flat ( bench.game, 0.0, i % 2 == 0 ? -3.0 : 3.0, TYPES_COLLIDER_BOX, false );

		world::cells_put ( bench.game, room, bench.game.types.position_2d, lathe::vector2d { } );
		world::cells_put ( bench.game, room, bench.game.types.enclosure, what );
		crates [ i ] = bodies_flat ( bench.game, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
		world::hierarchy_set_parent ( bench.game, ground, room, world::hierarchy_children ( bench.game, room, beside ) );
		world::hierarchy_set_parent ( bench.game, crates [ i ], room, world::hierarchy_children ( bench.game, room, beside ) );

	}

	bodies_run ( bench, 180 );

	bool apart = true;

	for ( int32_t i = 0; i < 8; i++ ) {

		lathe::vector2d at;

		world::cells_read ( bench.game, crates [ i ], bench.game.types.position_2d, at );
		apart = apart && stock::abs ( at.x ) < 0.001 && stock::abs ( at.y - ( i % 2 == 0 ? -2.0 : 2.0 ) ) < 0.01;

	}

	report.expect ( apart, "in eight worlds at one place each crate falls its own way onto its own ground" );

}

void tests::enclosing_scene ( bodies_bench& bench, stock::list < world::entity >& ships ) {

	bodies_bench_start ( bench );
	bodies_size ( bench.game, bodies_solid ( bench.game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 80.0f, 1.0f, 80.0f );

	for ( int32_t s = 0; s < 3; s++ ) {

		lathe::enclosure what;

		what.felt = 0.5f * static_cast < float > ( s );
		what.size = { 6.0f, 4.0f, 6.0f };
		what.center = { 0.0f, 2.0f, 0.0f };
		what.gathers = true;
		ships.push ( enclosing_make ( bench, what, s * 8.0 - 8.0, 1.0, 0.0 ) );
		bodies_size ( bench.game, enclosing_solid ( bench, ships [ s ], 0.0, -0.1, 0.0, TYPES_COLLIDER_BOX, false ), 6.0f, 0.2f, 6.0f );

		for ( int32_t i = 0; i < 8; i++ )
			enclosing_solid ( bench, ships [ s ], ( i % 3 ) * 1.2 - 1.2, 0.6 + ( i / 3 ) * 1.1, 0.2 * i - 0.8, static_cast < uint32_t > ( i % 4 ), true );

		bodies_solid ( bench.game, s * 8.0 - 8.0, 7.0, 0.4, TYPES_COLLIDER_BOX, true );

	}

}

void tests::enclosing_scene_run ( bodies_bench& bench, const stock::list < world::entity >& ships, int32_t from, int32_t ticks ) {

	for ( int32_t i = from; i < from + ticks; i++ ) {

		float sway = 0.35f * stock::sin ( static_cast < float > ( i ) * 0.05f );

		for ( int32_t s = 0; s < ships.count ( ); s++ )
			enclosing_put ( bench, ships [ s ], { s * 8.0 - 8.0, 1.0, 3.0 * static_cast < double > ( sway ) }, stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, sway ) );

		bodies_run ( bench, 1 );

	}

}

void tests::enclosing_scene_ends_in_fixed_bits ( check& report ) {

	bodies_bench bench;
	bodies_bench shared;
	stock::list < world::entity > ships;
	stock::list < world::entity > others;
	world::snapshot halfway;
	jobs::pool workers;

	enclosing_scene ( bench, ships );
	enclosing_scene_run ( bench, ships, 0, 120 );
	world::snapshot_take ( bench.game, halfway );
	enclosing_scene_run ( bench, ships, 120, 180 );

	uint64_t first = bodies_hash ( bench.game );

	world::snapshot_restore ( bench.game, halfway );
	enclosing_scene_run ( bench, ships, 120, 180 );
	report.expect ( bodies_hash ( bench.game ) == first, "played again from a snapshot, three rolling decks do the same to the bit" );
	enclosing_scene ( shared, others );
	workers.start ( 5 );
	shared.plan.workers = &workers;
	enclosing_scene_run ( shared, others, 0, 300 );
	workers.stop ( );
	report.expect ( bodies_hash ( shared.game ) == first, "and with five workers" );
	report.expect ( first == ENCLOSING_SCENE_HASH, stock::writer ( ).add ( "and on every system and build, " ).hex ( first, 16 ).get ( ) );

}

void tests::enclosing_are_made_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < stock::vector3d > lines;
	lathe::enclosure what;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	int32_t steps = bench.doc.at;
	workshop::action_result room = workshop::actions_command ( registry, at, "enclosure_add" );
	workshop::action_result flat = workshop::actions_command ( registry, at, "enclosure_add flat=true" );

	if ( !report.expect ( room.fine && flat.fine, room.message.get ( ) ) )
		return;

	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( room.value.get ( ) ) );
	world::entity two = world::scenes_find ( bench.game, workshop::actions_id ( flat.value.get ( ) ) );

	report.expect ( world::cells_read ( bench.game, one, bench.game.types.enclosure, what ) && what.gathers && what.size.x == 10.0f && what.size.y == 4.0f, "an enclosure is made that gathers in a box 10 m wide" );
	report.expect ( world::world_has ( bench.game, two, bench.game.types.position_2d ), "a flat one is made in the 2D world" );
	report.expect ( bench.doc.at == steps + 2, "each in one step" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "enclosure_add id=" ).add ( room.value ).get ( ) ).fine, "an entity is one enclosure" );
	report.expect ( play::enclosure_lines ( bench.game, one, false, lines ) && lines.count ( ) == 34, "it draws the 12 edges of its box and the arrow of its gravity" );
	report.close ( lines [ 25 ].y - lines [ 24 ].y, -1.5, 0.0001, "which points down" );
	report.expect ( play::enclosure_lines ( bench.game, two, true, lines ) && lines.count ( ) == 14, "a flat one the 4 sides of its frame" );

}

void tests::enclosing_tests ( suite& into ) {

	into.add ( "enclosing_a_moving_ship_keeps_its_inside_to_the_bit", enclosing_a_moving_ship_keeps_its_inside_to_the_bit );
	into.add ( "enclosing_a_sleeping_inside_costs_a_moving_ship_nothing", enclosing_a_sleeping_inside_costs_a_moving_ship_nothing );
	into.add ( "enclosing_ropes_cloth_and_liquids_move_with_their_ship", enclosing_ropes_cloth_and_liquids_move_with_their_ship );
	into.add ( "enclosing_a_ship_that_is_a_body_carries_and_lets_go", enclosing_a_ship_that_is_a_body_carries_and_lets_go );
	into.add ( "enclosing_speeding_up_is_felt_as_asked", enclosing_speeding_up_is_felt_as_asked );
	into.add ( "enclosing_a_turning_station_leaves_a_free_ball_where_it_is", enclosing_a_turning_station_leaves_a_free_ball_where_it_is );
	into.add ( "enclosing_a_tilted_deck_lets_its_load_slide", enclosing_a_tilted_deck_lets_its_load_slide );
	into.add ( "enclosing_crossing_keeps_the_way_through_the_world", enclosing_crossing_keeps_the_way_through_the_world );
	into.add ( "enclosing_a_walker_boards_a_moving_deck", enclosing_a_walker_boards_a_moving_deck );
	into.add ( "enclosing_probes_look_into_every_enclosure", enclosing_probes_look_into_every_enclosure );
	into.add ( "enclosing_small_flat_worlds_share_one_place", enclosing_small_flat_worlds_share_one_place );
	into.add ( "enclosing_scene_ends_in_fixed_bits", enclosing_scene_ends_in_fixed_bits );
	into.add ( "enclosing_are_made_by_an_action", enclosing_are_made_by_an_action );

}