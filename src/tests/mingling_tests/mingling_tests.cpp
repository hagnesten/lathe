#include "tests/mingling_tests/mingling_tests.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/jellies_tests/jellies_tests.h"
#include "tests/pouring_tests/pouring_tests.h"
#include "play/draping/draping.h"
#include "play/pouring/pouring.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "jobs/pool/pool.h"
#include "physics/soft/filling/filling.h"
#include "physics/soft/folding/folding.h"
#include "physics/mingling/mingling.h"
#include "world/snapshots/snapshots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/strings/writer/writer.h"

world::entity tests::mingling_sheet ( world::world& game, stock::vector3d at, float size ) {

	lathe::cloth_3d how;
	stock::quaternion flat = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -stock::pi_float * 0.5f );

	how.size = { size, size };
	how.columns = 24;
	how.rows = 24;
	how.hold = lathe::CLOTH_LOOSE;

	world::entity one = draping_add ( game, at, how );

	surfaces_give ( game, one, game.types.rotation, &flat, sizeof ( flat ) );

	return one;

}

int32_t tests::mingling_inside ( const world::world& game, world::entity body, const stock::list < stock::vector3 >& points ) {

	stock::list < play::drape > all;
	play::forming_cloth cloth;
	stock::list < stock::vector3 > held;
	stock::vector3 block;
	int32_t inside = 0;

	play::draping_read ( game, all );
	play::draping_shown ( game, body, all, cloth, held, block );

	const physics::soft_look& look = cloth.form.get ( )->look;

	for ( stock::vector3 point : points ) {

		float around = 0.0f;

		for ( int32_t i = 0; i + 2 < look.corners.count ( ); i += 3 ) {

			stock::vector3 a = physics::forms_spot ( look.spots [ look.corners [ i ] ], held ) - point;
			stock::vector3 b = physics::forms_spot ( look.spots [ look.corners [ i + 1 ] ], held ) - point;
			stock::vector3 c = physics::forms_spot ( look.spots [ look.corners [ i + 2 ] ], held ) - point;
			float x = stock::length ( a );
			float y = stock::length ( b );
			float z = stock::length ( c );

			around += 2.0f * stock::atan2 ( stock::dot ( a, stock::cross ( b, c ) ), x * y * z + stock::dot ( a, b ) * z + stock::dot ( b, c ) * x + stock::dot ( c, a ) * y );

		}

		inside += stock::abs ( around ) > 2.0f * stock::pi_float ? 1 : 0;

	}
	return inside;

}

stock::list < stock::vector3 > tests::mingling_shown ( const world::world& game, world::entity body ) {

	stock::list < play::drape > all;
	play::forming_cloth cloth;
	stock::list < stock::vector3 > held;
	stock::vector3 block;
	stock::list < stock::vector3 > shown;

	play::draping_read ( game, all );
	play::draping_shown ( game, body, all, cloth, held, block );

	for ( const physics::soft_spot& spot : cloth.form.get ( )->look.spots )
		shown.push ( physics::forms_spot ( spot, held ) );

	return shown;

}

stock::list < stock::vector3 > tests::mingling_drops ( const world::world& game, world::entity liquid ) {

	stock::list < play::pour > all;
	stock::list < stock::vector3 > drops;
	stock::vector3 from;

	play::pouring_read ( game, all );
	play::pouring_shown ( game, liquid, all, drops, from );

	for ( stock::vector3& drop : drops )
		drop = drop + from;

	return drops;

}

double tests::mingling_top ( const world::world& game, world::entity one ) {

	float top = -1000.0f;

	for ( stock::vector3 point : draping_points ( game, one ) )
		top = stock::max ( top, point.y );

	return static_cast < double > ( top );

}

void tests::mingling_a_sheet_lies_over_a_soft_body ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::soft_body_3d how;

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	how.size = { 1.0f, 1.0f, 1.0f };
	how.cells = 8;

	world::entity ball = jellies_add ( game, { 0.0, 0.52, 0.0 }, how );
	world::entity sheet = mingling_sheet ( game, { 0.0, 1.5, 0.0 }, 2.4f );
	int32_t through = 0;

	for ( int32_t tick = 0; tick < 300; tick++ ) {

		bodies_run ( bench.bodies, 1 );
		through += tick % 10 == 0 ? mingling_inside ( game, ball, draping_points ( game, sheet ) ) : 0;

	}

	report.same ( through, 0, "a sheet falls on a soft ball, and in 300 ticks none of its points is ever inside" );
	report.expect ( mingling_top ( game, ball ) > 0.75, "the ball bears it" );
	report.expect ( draping_height ( game, sheet ) < mingling_top ( game, ball ) - 0.2, "and the sheet hangs down around it" );

}

void tests::mingling_two_sheets_lie_on_each_other ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );

	world::entity lower = mingling_sheet ( game, { 0.0, 0.3, 0.0 }, 1.0f );
	world::entity upper = mingling_sheet ( game, { 0.1, 0.9, 0.07 }, 1.0f );

	bodies_run ( bench.bodies, 240 );

	double apart = draping_height ( game, upper ) - draping_height ( game, lower );

	report.expect ( apart > 0.006 && apart < 0.03, stock::writer ( ).add ( "a sheet dropped on another lies on it, " ).fixed ( apart * 1000.0, 1 ).add ( " mm higher, where both are 10 mm thick" ).get ( ) );

}

void tests::mingling_two_sheets_lie_over_a_soft_body ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::soft_body_3d how;
	lathe::cloth_3d wide;
	stock::quaternion flat = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -stock::pi_float * 0.5f );
	stock::quaternion turned = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.25f ) * flat;
	float fastest = 0.0f;
	int32_t at_tick = 0;

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	how.size = { 0.9f, 0.6f, 0.9f };
	how.mass = 8.0f;
	how.stiffness = 40.0f;
	how.cells = 8;
	wide.size = { 1.5f, 1.5f };
	wide.columns = 30;
	wide.rows = 30;
	wide.hold = lathe::CLOTH_LOOSE;
	wide.thickness = 0.02f;

	world::entity cushion = jellies_add ( game, { 0.0, 0.32, 0.0 }, how );
	world::entity lower = draping_add ( game, { 0.0, 0.95, 0.0 }, wide );

	wide.size = { 1.0f, 1.0f };
	wide.columns = 22;
	wide.rows = 22;

	world::entity upper = draping_add ( game, { 0.0, 1.3, 0.0 }, wide );
	world::entity all [ 3 ] = { cushion, lower, upper };
	stock::list < stock::vector3 > before [ 3 ];

	surfaces_give ( game, lower, game.types.rotation, &flat, sizeof ( flat ) );
	surfaces_give ( game, upper, game.types.rotation, &turned, sizeof ( turned ) );

	for ( int32_t tick = 0; tick < 300 && fastest < 15.0f; tick++ ) {

		bodies_run ( bench.bodies, 1 );

		for ( int32_t i = 0; i < 3; i++ ) {

			stock::list < stock::vector3 > now = draping_points ( game, all [ i ] );
			float most = 0.0f;

			for ( int32_t k = 0; k < now.count ( ) && now.count ( ) == before [ i ].count ( ); k++ )
				most = stock::max ( most, stock::length ( now [ k ] - before [ i ] [ k ] ) * 60.0f );

			at_tick = most > fastest ? tick : at_tick;
			fastest = stock::max ( fastest, most );
			before [ i ] = now;

		}

	}

	report.expect ( fastest < 8.0f, stock::writer ( ).add ( "two sheets fall on a soft ball, and nothing ever moves faster than " ).fixed ( fastest, 1 ).add ( " m/s, in tick " ).number ( at_tick ).get ( ) );
	report.same ( mingling_inside ( game, cushion, draping_points ( game, upper ) ), 0, "none of the upper one's points is inside the ball" );

}

void tests::mingling_soft_bodies_stack ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::soft_body_3d how;

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	how.shape = lathe::SOFT_BOX;
	how.size = { 1.0f, 0.5f, 1.0f };
	how.mass = 10.0f;
	how.stiffness = 50.0f;
	how.damping = 1.0f;
	how.cells = 5;

	world::entity lower = jellies_add ( game, { 0.0, 0.26, 0.0 }, how );
	world::entity upper = jellies_add ( game, { 0.05, 1.0, 0.03 }, how );

	int32_t through = 0;

	for ( int32_t tick = 0; tick < 600; tick++ ) {

		bodies_run ( bench.bodies, 1 );
		through += tick % 10 == 0 ? mingling_inside ( game, lower, mingling_shown ( game, upper ) ) : 0;

	}

	double apart = bodies_where ( game, upper ).y - bodies_where ( game, lower ).y;

	report.same ( through, 0, "a soft box falls on another, and in 600 ticks none of its points is ever inside" );

	report.expect ( apart > 0.46 && apart < 0.52, stock::writer ( ).add ( "a soft box half a meter high lies on another, their middles " ).fixed ( apart, 3 ).add ( " m apart" ).get ( ) );
	report.close ( bodies_where ( game, upper ).x - bodies_where ( game, lower ).x, 0.05, 0.03, "where it was dropped" );

}

void tests::mingling_soft_bodies_bounce_apart ( check& report ) {

	physics::space space;
	physics::space_settings settings;
	physics::fill_surface surface;
	physics::soft_form form;
	physics::jelly how;
	physics::soft_rule rules [ 2 ];
	physics::soft_state states [ 2 ];
	stock::list < physics::soft_pin > pins;
	stock::list < physics::zone > zones;
	stock::text why;

	settings.gravity = { };
	physics::space_start ( space, settings );
	how.mass = 2.0f;
	how.cells = 4;
	physics::filling_box ( { 1.0f, 1.0f, 1.0f }, 4, surface );
	physics::filling_body ( surface, how, form, why );

	for ( int32_t round = 0; round < 2; round++ ) {

		stock::vector3 moved [ 2 ];
		stock::vector3 middle [ 2 ];

		for ( int32_t i = 0; i < 2; i++ ) {

			rules [ i ].damping = 0.0f;
			rules [ i ].air = 0.0f;
			rules [ i ].layer = static_cast < uint32_t > ( i );
			physics::softness_start ( form, { { i ? 0.8f : -0.8f, i ? 0.13f : 0.0f, 0.0f }, { } }, { }, states [ i ] );
			states [ i ].velocities.fill ( form.rest.count ( ), { i ? -1.0f : 3.0f, 0.0f, 0.0f } );

		}

		space.settings.layers [ 0 ] = round ? 0xFFFFFFFDu : 0xFFFFFFFFu;

		for ( int32_t tick = 0; tick < 60; tick++ ) {

			physics::soft_run runs [ 2 ];
			stock::list < physics::soft_mate > mates;

			for ( int32_t i = 0; i < 2; i++ )
				mates.push ( { &form, &rules [ i ], &pins, &states [ i ], &runs [ i ], nullptr, nullptr, physics::softness_box ( states [ i ], 1.0f / 60.0f ) } );

			physics::mingling_solve ( space, zones, mates, 1.0f / 60.0f, nullptr );

		}

		for ( int32_t i = 0; i < 2; i++ ) {

			for ( int32_t p = 0; p < form.rest.count ( ); p++ ) {

				moved [ i ] = moved [ i ] + states [ i ].velocities [ p ] / ( form.light [ p ] * 2.0f );
				middle [ i ] = middle [ i ] + ( states [ i ].points [ p ] + states [ i ].from ) / ( form.light [ p ] * 2.0f );

			}

		}

		if ( round == 0 ) {

			report.close ( static_cast < double > ( moved [ 0 ].x + moved [ 1 ].x ), 2.0, 0.01, "two soft boxes of one weight that meet at 3 and 1 m/s keep the 2 m/s they have together" );
			report.expect ( moved [ 0 ].x < 1.0f && moved [ 1 ].x > 1.0f, "the faster one is held back and the other is driven off" );
			report.expect ( middle [ 1 ].x - middle [ 0 ].x > 0.95f, "and neither goes into the other" );

		} else {

			report.expect ( middle [ 0 ].x > middle [ 1 ].x, "on layers that do not touch they fly through each other" );
			report.close ( static_cast < double > ( moved [ 0 ].x ), 3.0, 0.001, "as fast as before" );

		}

	}

}

void tests::mingling_a_sheet_falls_when_what_held_it_goes ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::soft_body_3d how;

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	how.shape = lathe::SOFT_BOX;
	how.size = { 1.0f, 1.0f, 1.0f };
	how.damping = 4.0f;
	how.cells = 4;

	world::entity block = jellies_add ( game, { 0.0, 0.51, 0.0 }, how );
	world::entity sheet = mingling_sheet ( game, { 0.0, 1.1, 0.0 }, 0.8f );

	bodies_run ( bench.bodies, 900 );

	uint64_t before = draping_hash ( game );

	bodies_run ( bench.bodies, 30 );
	report.expect ( draping_hash ( game ) == before, "a sheet on a soft block comes to rest with it" );
	report.expect ( draping_height ( game, sheet ) > 0.8, "on top of it" );
	world::world_destroy ( game, block );
	bodies_run ( bench.bodies, 120 );
	report.expect ( draping_height ( game, sheet ) < 0.1, "and falls to the ground when the block is taken away" );

}

int32_t tests::mingling_sides ( const world::world& game, world::entity sheet, const stock::list < stock::vector3 >& drops, stock::list < int8_t >& sides ) {

	stock::list < play::drape > all;
	play::forming_cloth cloth;
	stock::list < stock::vector3 > held;
	stock::vector3 block;
	int32_t through = 0;

	play::draping_read ( game, all );
	play::draping_shown ( game, sheet, all, cloth, held, block );

	for ( int32_t i = 0; i < drops.count ( ); i++ ) {

		float nearest = 0.1f;
		int8_t side = 0;

		for ( const physics::soft_face& face : cloth.form.get ( )->faces ) {

			stock::vector3 a = held [ face.points [ 0 ] ];
			stock::vector3 b = held [ face.points [ 1 ] ];
			stock::vector3 c = held [ face.points [ 2 ] ];

			if ( stock::length ( drops [ i ] - a ) > 0.4f )
				continue;

			physics::fold_near near = physics::folding_closest ( a, b, c, drops [ i ] );
			float far = stock::length ( drops [ i ] - near.point );

			if ( far >= nearest )
				continue;

			nearest = far;
			side = near.shares [ 0 ] * near.shares [ 1 ] * near.shares [ 2 ] == 0.0f ? 0 : stock::dot ( stock::cross ( b - a, c - a ), drops [ i ] - a ) < 0.0f ? -1 : 1;

		}

		if ( i == sides.count ( ) )
			sides.push ( 0 );

		through += side * sides [ i ] < 0 ? 1 : 0;
		sides [ i ] = side;

	}

	return through;

}

void tests::mingling_a_sheet_carries_water ( check& report ) {

	const float weights [ 3 ] = { 0.05f, 0.2f, 2.0f };

	for ( float weight : weights ) {

		draping_bench bench;
		world::world& game = bench.bodies.game;
		lathe::cloth_3d how;
		lathe::drops_3d water;
		stock::quaternion flat = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -stock::pi_float * 0.5f );
		stock::list < int8_t > sides;
		int32_t through = 0;
		int32_t held = 0;

		bodies_bench_start ( bench.bodies );
		how.size = { 1.6f, 1.6f };
		how.columns = 24;
		how.rows = 24;
		how.hold = lathe::CLOTH_ROUND;
		how.weight = weight;

		world::entity sheet = draping_add ( game, { 0.0, 2.0, 0.0 }, how );

		surfaces_give ( game, sheet, game.types.rotation, &flat, sizeof ( flat ) );
		bodies_run ( bench.bodies, 60 );

		double before = draping_height ( game, sheet );

		water.size = { 0.4f, 0.2f, 0.4f };
		water.spacing = 0.05f;

		world::entity poured = pouring_add ( game, { 0.0, 2.3, 0.0 }, water );

		for ( int32_t tick = 0; tick < 180; tick++ ) {

			bodies_run ( bench.bodies, 1 );
			through += mingling_sides ( game, sheet, mingling_drops ( game, poured ), sides );

		}

		stock::list < stock::vector3 > drops = mingling_drops ( game, poured );

		for ( stock::vector3 drop : drops )
			held += drop.y > 1.0f;

		report.same ( drops.count ( ), 8 * 4 * 8, stock::writer ( ).add ( "32 liters are poured into a sheet of " ).real ( weight ).add ( " kilograms a square meter held all round" ).get ( ) );
		report.same ( through, 0, "and in 180 ticks none goes through it" );
		report.expect ( held >= drops.count ( ) * 9 / 10, stock::writer ( ).add ( "it holds " ).number ( held ).add ( " of them, the rest runs over the rim" ).get ( ) );
		report.expect ( draping_height ( game, sheet ) < before - 0.002, "which sags under them" );

	}

}

void tests::mingling_a_filled_sheet_spills_over_its_rim ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::cloth_3d how;
	lathe::drops_3d water;
	stock::quaternion flat = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -stock::pi_float * 0.5f );
	stock::list < int8_t > sides;
	int32_t through = 0;
	int32_t held = 0;
	int32_t spilled = 0;

	bodies_bench_start ( bench.bodies );
	how.size = { 1.0f, 1.0f };
	how.columns = 16;
	how.rows = 16;
	how.hold = lathe::CLOTH_LOOSE;

	world::entity sheet = draping_add ( game, { 0.0, 2.0, 0.0 }, how );

	surfaces_give ( game, sheet, game.types.rotation, &flat, sizeof ( flat ) );

	for ( int32_t i = 0; i < 4; i++ )
		draping_pin ( game, { i % 2 ? 0.45 : -0.45, 2.0, i / 2 ? 0.45 : -0.45 }, sheet, 0.08f );

	bodies_run ( bench.bodies, 60 );
	water.size = { 0.0f, 0.0f, 0.0f };
	water.spacing = 0.05f;
	water.most = 600;

	world::entity poured = pouring_add ( game, { 0.0, 2.4, 0.0 }, water );
	world::entity spout = pouring_spout ( game, { 0.0, 2.5, 0.0 }, poured, 20.0f );

	for ( int32_t tick = 0; tick < 90; tick++ ) {

		bodies_run ( bench.bodies, 4 );
		through += mingling_sides ( game, sheet, mingling_drops ( game, poured ), sides );

	}

	for ( stock::vector3 drop : mingling_drops ( game, poured ) ) {

		held += drop.y > 1.0f;
		spilled += drop.y < 0.0f;

	}

	report.expect ( world::entities_alive ( game.entities, spout ) && held > 50, stock::writer ( ).add ( "a sheet held at its corners fills under a tap and keeps " ).number ( held ).add ( " drops" ).get ( ) );
	report.expect ( spilled > 50, stock::writer ( ).add ( "what does not fit runs over its rim, " ).number ( spilled ).get ( ) );
	report.same ( through, 0, "and in 360 ticks none goes through the sheet" );

}

void tests::mingling_soft_bodies_float_as_they_weigh ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::soft_body_3d how;
	lathe::drops_3d water;

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 6.0f, 1.0f, 6.0f );
	surfaces_slab ( game, -1.1, 0.75, 0.0, 0.2f, 1.5f, 2.4f );
	surfaces_slab ( game, 1.1, 0.75, 0.0, 0.2f, 1.5f, 2.4f );
	surfaces_slab ( game, 0.0, 0.75, -1.1, 2.4f, 1.5f, 0.2f );
	surfaces_slab ( game, 0.0, 0.75, 1.1, 2.4f, 1.5f, 0.2f );
	water.size = { 1.9f, 0.8f, 1.9f };

	world::entity pool = pouring_add ( game, { 0.0, 0.42, 0.0 }, water );

	how.shape = lathe::SOFT_BOX;
	how.size = { 0.5f, 0.5f, 0.5f };
	how.stiffness = 50.0f;
	how.cells = 4;
	how.mass = 40.0f;

	world::entity light = jellies_add ( game, { -0.45, 1.2, 0.0 }, how );

	how.mass = 250.0f;

	world::entity heavy = jellies_add ( game, { 0.45, 1.2, 0.0 }, how );

	int32_t through = 0;

	for ( int32_t tick = 0; tick < 420; tick++ ) {

		bodies_run ( bench.bodies, 1 );
		through += tick % 20 == 0 ? mingling_inside ( game, light, mingling_drops ( game, pool ) ) + mingling_inside ( game, heavy, mingling_drops ( game, pool ) ) : 0;

	}

	double floats = bodies_where ( game, light ).y;
	double sinks = bodies_where ( game, heavy ).y;

	report.same ( through, 0, "no drop is inside a soft body that falls into it" );
	report.expect ( floats > 0.6, stock::writer ( ).add ( "a soft box a third as dense as water floats, its middle at " ).fixed ( floats, 3 ).get ( ) );
	report.expect ( sinks < 0.35, stock::writer ( ).add ( "one twice as dense sinks until at most one drop is under it, its middle at " ).fixed ( sinks, 3 ).get ( ) );

}

void tests::mingling_gives_the_same_bits_however_it_runs ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::soft_body_3d how;
	jobs::pool workers;
	world::snapshot halfway;
	draping_bench other;

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );

	for ( uint32_t i = 0; i < 3; i++ ) {

		how.shape = i % 2;
		how.size = { 1.0f, 1.0f, 1.0f };
		jellies_add ( game, { i * 0.9 - 1.0, 1.0 + i * 1.1, 5.0 }, how );
		mingling_sheet ( game, { i * 4.0 - 4.0, 2.5 + i * 0.2, 0.0 }, 1.5f );
		jellies_add ( game, { i * 4.0 - 4.0, 1.0, 0.0 }, how );

	}

	lathe::drops_3d water;

	water.size = { 0.3f, 0.3f, 0.3f };
	pouring_add ( game, { 0.1, 2.9, 0.0 }, water );
	bodies_run ( bench.bodies, 40 );
	world::snapshot_take ( game, halfway );
	bodies_run ( bench.bodies, 60 );

	uint64_t first = draping_hash ( game );

	world::snapshot_restore ( game, halfway );
	workers.start ( 3 );
	bench.bodies.plan.workers = &workers;
	bodies_run ( bench.bodies, 60 );
	workers.stop ( );
	bodies_bench_start ( other.bodies );
	world::snapshot_restore ( other.bodies.game, halfway );
	bodies_run ( other.bodies, 60 );
	report.expect ( draping_hash ( other.bodies.game ) == first, "loaded halfway into a world that never ran, sheets, soft bodies and water do the same to the bit" );
	report.expect ( draping_hash ( game ) == first, "played again from a snapshot on three workers, sheets and soft bodies in heaps do the same to the bit" );
	report.expect ( first == MINGLING_SCENE_HASH, stock::writer ( ).add ( "and on every system and build, " ).hex ( first, 16 ).get ( ) );

}

void tests::mingling_tests ( suite& into ) {

	into.add ( "mingling_a_sheet_lies_over_a_soft_body", mingling_a_sheet_lies_over_a_soft_body );
	into.add ( "mingling_two_sheets_lie_on_each_other", mingling_two_sheets_lie_on_each_other );
	into.add ( "mingling_two_sheets_lie_over_a_soft_body", mingling_two_sheets_lie_over_a_soft_body );
	into.add ( "mingling_soft_bodies_stack", mingling_soft_bodies_stack );
	into.add ( "mingling_soft_bodies_bounce_apart", mingling_soft_bodies_bounce_apart );
	into.add ( "mingling_a_sheet_falls_when_what_held_it_goes", mingling_a_sheet_falls_when_what_held_it_goes );
	into.add ( "mingling_a_sheet_carries_water", mingling_a_sheet_carries_water );
	into.add ( "mingling_a_filled_sheet_spills_over_its_rim", mingling_a_filled_sheet_spills_over_its_rim );
	into.add ( "mingling_soft_bodies_float_as_they_weigh", mingling_soft_bodies_float_as_they_weigh );
	into.add ( "mingling_gives_the_same_bits_however_it_runs", mingling_gives_the_same_bits_however_it_runs );

}