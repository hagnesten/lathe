#include "tests/pouring_tests/pouring_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/ropes_tests/ropes_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "jobs/pool/pool.h"
#include "play/bodies/bodies.h"
#include "play/pour_looks/pour_looks.h"
#include "play/pouring/pouring.h"
#include "workshop/actions/actions.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

world::entity tests::pouring_add ( world::world& game, stock::vector3d at, const lathe::drops_3d& how ) {

	world::entity one = world::world_create ( game );

	surfaces_give ( game, one, game.types.position, &at, sizeof ( at ) );
	surfaces_give ( game, one, game.types.drops_3d, &how, sizeof ( how ) );

	return one;

}

world::entity tests::pouring_spout ( world::world& game, stock::vector3d at, world::entity liquid, float flow ) {

	world::entity one = world::world_create ( game );
	lathe::liquid_spout_3d how;

	how.liquid = ropes_name ( liquid );
	how.flow = flow;
	surfaces_give ( game, one, game.types.position, &at, sizeof ( at ) );
	surfaces_give ( game, one, game.types.liquid_spout_3d, &how, sizeof ( how ) );

	return one;

}

world::entity tests::pouring_meter ( world::world& game, stock::vector3d at, lathe::vector3 size ) {

	world::entity one = world::world_create ( game );
	lathe::liquid_meter_3d how;

	how.size = size;
	surfaces_give ( game, one, game.types.position, &at, sizeof ( at ) );
	surfaces_give ( game, one, game.types.liquid_meter_3d, &how, sizeof ( how ) );

	return one;

}

float tests::pouring_liters ( const world::world& game, world::entity meter ) {

	lathe::liquid_meter_3d what;

	stock::bytes_copy ( &what, world::world_read ( game, meter, game.types.liquid_meter_3d ), sizeof ( what ) );

	return what.liters;

}

void tests::pouring_tank ( world::world& game, double x, float half ) {

	float outer = half * 2.0f + 1.0f;

	surfaces_slab ( game, x, -0.25, 0.0, outer, 0.5f, outer );

	for ( double side = -1.0; side <= 1.0; side += 2.0 ) {

		surfaces_slab ( game, x + side * ( static_cast < double > ( half ) + 0.25 ), 1.0, 0.0, 0.5f, 2.0f, outer );
		surfaces_slab ( game, x, 1.0, side * ( static_cast < double > ( half ) + 0.25 ), half * 2.0f, 2.0f, 0.5f );

	}

}

int32_t tests::pouring_count ( const world::world& game, world::entity liquid ) {

	stock::list < play::pour > all;
	stock::list < stock::vector3 > points;
	stock::vector3 from;

	play::pouring_read ( game, all );
	play::pouring_shown ( game, liquid, all, points, from );

	return points.count ( );

}

void tests::pouring_fills_its_box ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::drops_3d how;

	bodies_bench_start ( bench.bodies );
	pouring_tank ( game, 100.0, 0.5f );
	how.size = { 1.0f, 0.4f, 1.0f };

	world::entity water = pouring_add ( game, { 100.0, 0.2, 0.0 }, how );
	world::entity low = pouring_meter ( game, { 100.0, 0.1, 0.0 }, { 1.0f, 0.2f, 1.0f } );
	world::entity whole = pouring_meter ( game, { 100.0, 1.0, 0.0 }, { 1.0f, 2.0f, 1.0f } );

	report.same ( pouring_count ( game, water ), 400, "a box of 400 liters is 400 drops a tenth of a meter apart" );
	bodies_run ( bench.bodies, 120 );
	report.close ( static_cast < double > ( pouring_liters ( game, whole ) ), 400.0, 0.01, "a meter around the tank reads what was poured" );
	report.close ( static_cast < double > ( pouring_liters ( game, low ) ), 200.0, 25.0, "and one around its lower half reads half" );
	how.most = 150;
	surfaces_give ( game, water, game.types.drops_3d, &how, sizeof ( how ) );
	how.size = { 0.5f, 0.4f, 1.0f };
	surfaces_give ( game, water, game.types.drops_3d, &how, sizeof ( how ) );
	bodies_run ( bench.bodies, 1 );
	report.same ( pouring_count ( game, water ), 150, "another size fills it anew, with no more drops than allowed" );

}

void tests::pouring_runs_from_a_spout ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::drops_3d how;

	bodies_bench_start ( bench.bodies );
	pouring_tank ( game, 0.0, 0.4f );
	how.size = { };

	world::entity water = pouring_add ( game, { 0.0, 0.0, 0.0 }, how );
	world::entity meter = pouring_meter ( game, { 0.0, 2.0, 0.0 }, { 0.8f, 4.0f, 0.8f } );
	world::entity tap = pouring_spout ( game, { 0.0, 1.5, 0.0 }, water, 30.0f );

	bodies_run ( bench.bodies, 240 );
	report.close ( static_cast < double > ( pouring_liters ( game, meter ) ), 120.0, 1.01, "30 liters a second are 120 in four seconds" );
	world::world_destroy ( game, tap );
	bodies_run ( bench.bodies, 60 );
	report.close ( static_cast < double > ( pouring_liters ( game, meter ) ), 120.0, 1.01, "and stay when the spout is gone" );

}

void tests::pouring_keeps_a_stream_together ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::drops_3d how;
	stock::list < play::pour > all;
	float widest = 0.0f;
	float lowest = 0.0f;

	bodies_bench_start ( bench.bodies );
	how.size = { };
	pouring_spout ( game, { 0.0, 0.0, 0.0 }, pouring_add ( game, { 0.0, 0.0, 0.0 }, how ), 30.0f );
	bodies_run ( bench.bodies, 60 );
	play::pouring_read ( game, all );

	for ( stock::vector3 point : all [ 0 ].state.points ) {

		widest = stock::max ( widest, stock::length ( stock::vector2 { point.x, point.z } ) );
		lowest = stock::min ( lowest, point.y );

	}

	report.close ( static_cast < double > ( widest ), 0.09, 0.02, "drops fall in a stream as wide as its opening" );
	report.close ( static_cast < double > ( lowest ), -6.71, 0.05, "and the first, sent off at 2 meters a second, is 1.97 + 4.74 meters down after 0.983 seconds" );

}

void tests::pouring_drains_and_dries ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::drops_3d how;

	bodies_bench_start ( bench.bodies );
	pouring_tank ( game, 0.0, 0.5f );
	how.size = { 1.0f, 0.3f, 1.0f };

	world::entity water = pouring_add ( game, { 0.0, 0.15, 0.0 }, how );
	world::entity drain = pouring_spout ( game, { 0.0, 0.0, 0.0 }, water, -60.0f );

	world::cells_edit < lathe::liquid_spout_3d > ( game, drain, game.types.liquid_spout_3d )->radius = 0.25f;
	bodies_run ( bench.bodies, 120 );
	report.close ( static_cast < double > ( pouring_count ( game, water ) ), 180.0, 12.0, "a drain takes 60 liters a second" );
	bodies_run ( bench.bodies, 600 );
	report.expect ( pouring_count ( game, water ) < 110, stock::writer ( ).add ( "until the last layer lies out of its reach, " ).number ( pouring_count ( game, water ) ).add ( " drops" ).get ( ) );
	world::cells_edit < lathe::drops_3d > ( game, water, game.types.drops_3d )->keep = 1.0f;
	bodies_run ( bench.bodies, 62 );
	report.same ( pouring_count ( game, water ), 0, "and what is left dries up" );

}

void tests::pouring_lifts_bodies_and_sleeps ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::drops_3d how;
	stock::list < play::pour > all;

	bodies_bench_start ( bench.bodies );
	pouring_tank ( game, 0.0, 0.5f );
	how.size = { 1.0f, 0.5f, 1.0f };
	pouring_add ( game, { 0.0, 0.25, 0.0 }, how );

	world::entity crate = bodies_solid ( game, 0.0, 1.0, 0.0, TYPES_COLLIDER_BOX, true );
	lathe::vector3 small = { 0.4f, 0.4f, 0.4f };

	world::cells_edit < lathe::collider_3d > ( game, crate, game.types.collider_3d )->size = small;
	world::cells_edit < lathe::rigid_body_3d > ( game, crate, game.types.rigid_body_3d )->mass = 32.0f;
	bodies_run ( bench.bodies, 300 );
	report.close ( bodies_where ( game, crate ).y, 0.532, 0.03, "a crate half as heavy as water floats half under" );
	world::world_destroy ( game, crate );
	bodies_run ( bench.bodies, 420 );
	play::pouring_read ( game, all );
	report.expect ( all.count ( ) == 1 && all [ 0 ].state.quiet >= 0.5f, "alone the water comes to rest" );

}

void tests::pouring_gives_the_same_bits_however_it_runs ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::drops_3d how;
	jobs::pool workers;
	world::snapshot halfway;

	auto hash = [ & ] {

		int32_t size = 0;
		const uint8_t* bytes = play::bodies_saved ( game, BODIES_LIQUIDS, size );

		return stock::hash_bytes ( bytes, size, bodies_hash ( game ) );

	};

	bodies_bench_start ( bench.bodies );
	pouring_tank ( game, 0.0, 0.5f );
	how.size = { 0.5f, 0.6f, 1.0f };
	how.cling = 2.0f;

	world::entity water = pouring_add ( game, { -0.25, 0.3, 0.0 }, how );

	pouring_spout ( game, { 0.2, 1.5, 0.0 }, water, 40.0f );
	bodies_solid ( game, 0.1, 1.2, 0.1, TYPES_COLLIDER_SPHERE, true );
	bodies_run ( bench.bodies, 30 );
	world::snapshot_take ( game, halfway );
	bodies_run ( bench.bodies, 60 );

	uint64_t first = hash ( );

	world::snapshot_restore ( game, halfway );
	workers.start ( 3 );
	bench.bodies.plan.workers = &workers;
	bodies_run ( bench.bodies, 60 );
	workers.stop ( );
	report.expect ( hash ( ) == first, "played again from a snapshot on three workers, liquid does the same to the bit" );
	report.expect ( first == POURING_SCENE_HASH, stock::writer ( ).add ( "and on every system and build, " ).hex ( first, 16 ).get ( ) );

}

void tests::pouring_is_drawn_and_outlined ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::drops_3d how;
	stock::list < graphics::mesh_item > items;
	stock::list < stock::vector3d > lines;
	physics::bounds box;

	bodies_bench_start ( bench.bodies );

	world::entity water = pouring_add ( game, { 50.0, 0.5, 0.0 }, how );
	world::entity tap = pouring_spout ( game, { 0.0, 3.0, 0.0 }, water, 10.0f );

	play::pour_looks_gather ( game, { 49.0, 0.5, 0.0 }, LATHE_LAYERS_ALL, items );

	if ( !report.expect ( items.count ( ) == 1 && items [ 0 ].sheet.get ( ), "a liquid is one thing to draw, before the game runs too" ) )
		return;

	float least = 100.0f;
	float most = -100.0f;

	for ( int32_t i = 0; i < items [ 0 ].sheet.get ( )->points.count ( ); i += 12 ) {

		least = stock::min ( least, items [ 0 ].sheet.get ( )->points [ i ] );
		most = stock::max ( most, items [ 0 ].sheet.get ( )->points [ i ] );

	}

	report.close ( static_cast < double > ( items [ 0 ].model [ 12 ] + ( least + most ) * 0.5f ), 1.0, 0.01, "a meter to the right of the eye" );
	report.close ( static_cast < double > ( most - least ), 1.0, 0.02, "and as wide as its box" );
	report.expect ( items [ 0 ].blend == MESH_BLEND_ALPHA, "you see through it" );
	play::pour_looks_gather ( game, { 49.0, 0.5, 0.0 }, LATHE_LAYERS_ALL, items );
	report.expect ( items.count ( ) == 2 && items [ 1 ].sheet.get ( ) == items [ 0 ].sheet.get ( ), "one that lies still is made once" );
	report.expect ( play::pour_looks_lines ( game, water, lines ) && lines.count ( ) == 24, "a chosen liquid draws the box it fills" );
	report.expect ( play::pour_looks_lines ( game, tap, lines ) && lines.count ( ) == 2 * BODIES_RING_STEPS + 10, "a spout its opening and an arrow" );
	report.expect ( play::pour_looks_box ( game, water, box ), "the view can frame it" );
	report.close ( static_cast < double > ( box.most.x ), 50.45, 0.001, "around its drops" );

}

void tests::pouring_is_made_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	int32_t steps = bench.doc.at;
	workshop::action_result pool = workshop::actions_command ( registry, at, "liquid_add" );

	if ( !report.expect ( pool.fine, pool.message.get ( ) ) )
		return;

	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( pool.value.get ( ) ) );

	report.expect ( bench.doc.at == steps + 1 && world::world_has ( bench.game, one, bench.game.types.drops_3d ), "a pool is one step" );

	workshop::action_result spout = workshop::actions_command ( registry, at, stock::writer ( ).add ( "liquid_add kind=spout id=" ).add ( pool.value ).get ( ) );

	if ( !report.expect ( spout.fine, spout.message.get ( ) ) )
		return;

	stock::list < play::pour_spout > spouts;

	play::pouring_spouts ( bench.game, spouts );
	report.expect ( spouts.count ( ) == 1 && spouts [ 0 ].liquid == one, "a spout pours into the liquid it is given" );

	workshop::action_result own = workshop::actions_command ( registry, at, "liquid_add kind=spout" );
	bool pours = false;

	play::pouring_spouts ( bench.game, spouts );

	for ( const play::pour_spout& each : spouts )
		pours = pours || each.liquid == world::scenes_find ( bench.game, workshop::actions_id ( own.value.get ( ) ) );

	report.expect ( own.fine, own.message.get ( ) );
	report.expect ( spouts.count ( ) == 2 && pours, "or into one of its own" );
	report.expect ( workshop::actions_command ( registry, at, "liquid_add kind=meter" ).fine, "a meter needs no liquid" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "liquid_add id=" ).add ( pool.value ).get ( ) ).fine, "and a liquid is not made liquid twice" );

}

void tests::pouring_tests ( suite& into ) {

	into.add ( "pouring_fills_its_box", pouring_fills_its_box );
	into.add ( "pouring_runs_from_a_spout", pouring_runs_from_a_spout );
	into.add ( "pouring_keeps_a_stream_together", pouring_keeps_a_stream_together );
	into.add ( "pouring_drains_and_dries", pouring_drains_and_dries );
	into.add ( "pouring_lifts_bodies_and_sleeps", pouring_lifts_bodies_and_sleeps );
	into.add ( "pouring_gives_the_same_bits_however_it_runs", pouring_gives_the_same_bits_however_it_runs );
	into.add ( "pouring_is_drawn_and_outlined", pouring_is_drawn_and_outlined );
	into.add ( "pouring_is_made_by_an_action", pouring_is_made_by_an_action );

}