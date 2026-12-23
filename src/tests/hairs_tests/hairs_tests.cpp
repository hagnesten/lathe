#include "tests/hairs_tests/hairs_tests.h"
#include "tests/borrowing_tests/borrowing_tests.h"
#include "tests/dolls_tests/dolls_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/figures_tests/figures_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "jobs/pool/pool.h"
#include "play/bodies/bodies.h"
#include "play/drape_looks/drape_looks.h"
#include "play/draping/draping.h"
#include "play/forming/forming.h"
#include "workshop/actions/actions.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::hairs_strand_make ( stock::vector3 out, const physics::hair_rule& how, float length, hairs_strand& made ) {

	stock::list < physics::soft_fold > folds;

	made.form.hair.points = how.points;
	made.form.hair.width = how.width;
	physics::growing_strand ( { { }, out }, how, length, made.form, folds );
	physics::forms_pack_links ( made.form );
	physics::growing_bends ( folds, made.form );
	made.space.settings.sleeping = false;
	made.rule.collide = false;
	made.rule.damping = 2.0f;
	physics::softness_start ( made.form, physics::pose ( ), { }, made.state );
	made.pins.push ( { 0, { }, made.form.rest [ 0 ] } );
	made.pins.push ( { 1, { }, made.form.rest [ 1 ] } );

}

void tests::hairs_strand_run ( hairs_strand& of, float seconds ) {

	for ( int32_t i = 0; i < stock::round_to_int32 ( seconds * 60.0f ); i++ ) {

		physics::soft_run run;

		physics::softness_solve ( of.space, of.form, of.rule, of.zones, of.pins, of.state, 1.0f / 60.0f, run );

	}

}

world::entity tests::hairs_head ( world::world& game, stock::vector3d at, const lathe::hair_3d& how ) {

	world::entity one = world::world_create ( game );

	world::cells_put ( game, one, game.types.position, at );
	world::cells_put ( game, one, game.types.rotation, stock::quaternion ( ) );
	world::cells_put ( game, one, game.types.scale, stock::vector3 { 0.2f, 0.2f, 0.2f } );
	world::cells_put ( game, one, game.types.hair_3d, how );

	return one;

}

void tests::hairs_grow_evenly_over_the_top ( check& report ) {

	physics::fill_surface scalp;
	physics::hair_rule how;
	physics::soft_form form;
	physics::soft_form again;
	stock::text why;
	int32_t low = 0;
	int32_t inside = 0;
	float nearest = 1.0f;
	float shares = 0.0f;

	how.cover = 0.5f;
	how.strands = 200;
	how.locks = 500;
	how.points = 8;
	physics::filling_ball ( { 0.2f, 0.2f, 0.2f }, 16, scalp );
	report.expect ( physics::growing_hair ( scalp, how, form, why ) && form.rest.count ( ) == 1600 && form.hair.locks.count ( ) == 500, "200 strands of 8 points grow, with 500 locks" );

	for ( int32_t i = 0; i < 200; i++ ) {

		low += form.rest [ i * 8 ].y < -0.01f ? 1 : 0;
		inside += stock::length ( form.rest [ i * 8 + 7 ] ) < 0.1f ? 1 : 0;

		for ( int32_t k = 0; k < i; k++ )
			nearest = stock::min ( nearest, stock::length ( form.rest [ i * 8 ] - form.rest [ k * 8 ] ) );

	}

	for ( const physics::soft_lock& lock : form.hair.locks )
		shares = stock::max ( shares, stock::abs ( lock.shares [ 0 ] + lock.shares [ 1 ] + lock.shares [ 2 ] - 1.0f ) );

	report.same ( low, 0, "none on the lower half" );
	report.same ( inside, 0, "and none ends inside the ball" );
	report.expect ( nearest > 0.004f, stock::writer ( ).add ( "roots are at least " ).fixed ( nearest * 1000.0f, 1 ).add ( " mm apart, where even ones are 18" ).get ( ) );
	report.expect ( shares < 1.0e-5f, "every lock is shared out between three strands" );
	how.locks = 100;
	physics::growing_hair ( scalp, how, again, why );
	report.expect ( again.rest [ 1599 ] == form.rest [ 1599 ], "more locks leave the strands where they were" );
	scalp.corners.clear ( );
	report.expect ( !physics::growing_hair ( scalp, how, again, why ) && !why.empty ( ), "nothing grows on nothing" );

}

void tests::hairs_bend_as_a_beam ( check& report ) {

	hairs_strand strand;
	physics::hair_rule how;

	how.points = 32;
	how.weight = 0.001f;
	how.bend = 2.0e-5f;
	how.hold = 0.0f;
	hairs_strand_make ( { 1.0f, 0.0f, 0.0f }, how, 0.1f, strand );
	strand.rule.air = 0.0f;
	hairs_strand_run ( strand, 6.0f );

	float free = 0.1f - 0.1f / 31.0f;
	float wanted = 0.001f * stock::length ( strand.space.settings.gravity ) * free * free * free * free / ( 8.0f * how.bend );

	report.close ( -strand.state.points [ 31 ].y, wanted, wanted * 0.1f, "a stiff strand held level at one end sags by w L^4 / 8 EI, about 5 mm" );

}

void tests::hairs_lean_in_the_wind ( check& report ) {

	hairs_strand strand;
	physics::hair_rule how;
	physics::zone wind;

	how.points = 12;
	how.weight = 0.001f;
	how.bend = 0.0f;
	how.hold = 0.0f;
	how.width = 0.004f;
	hairs_strand_make ( { 0.0f, -1.0f, 0.0f }, how, 0.3f, strand );
	wind.flow = { 2.0f, 0.0f, 0.0f };
	strand.zones.push ( wind );
	hairs_strand_run ( strand, 6.0f );

	stock::vector3 along = stock::normalize ( strand.state.points [ 11 ] - strand.state.points [ 1 ] );
	float blown = 0.5f * 1.2f * SOFTNESS_ROUND * 0.004f * 4.0f / ( 0.001f * stock::length ( strand.space.settings.gravity ) );
	float lean = ( stock::sqrt ( 1.0f + 4.0f * blown * blown ) - 1.0f ) / ( 2.0f * blown );

	report.close ( along.x, lean, 0.02f, "in a wind of 2 m/s it leans where the push across it and its weight balance" );

}

void tests::hairs_keep_their_length_and_stay_outside ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::hair_3d how;
	float longest = 0.0f;
	float deepest = 1.0f;
	float lowest = 0.0f;

	how.cover = 0.6f;
	how.hold = 0.0f;
	bodies_bench_start ( bench.bodies );

	world::entity head = hairs_head ( game, { 0.0, 2.0, 0.0 }, how );

	bodies_run ( bench.bodies, 180 );

	stock::list < stock::vector3 > points = draping_points ( game, head );

	if ( !report.expect ( points.count ( ) == how.strands * how.points, "every strand is there" ) )
		return;

	for ( int32_t i = 0; i < points.count ( ); i++ ) {

		stock::vector3 from = points [ i ] - stock::vector3 { 0.0f, 2.0f, 0.0f };

		deepest = stock::min ( deepest, i % how.points > 1 ? stock::length ( from ) : 1.0f );
		lowest = stock::min ( lowest, from.y );

		if ( i % how.points > 0 )
			longest = stock::max ( longest, stock::length ( points [ i ] - points [ i - 1 ] ) );

	}

	report.expect ( longest < how.length / static_cast < float > ( how.points - 1 ) * 1.02f, "no part of a strand is stretched by 2 %" );
	report.expect ( deepest > 0.1f, stock::writer ( ).add ( "none is inside the head, the nearest " ).fixed ( ( deepest - 0.1f ) * 1000.0f, 2 ).add ( " mm outside" ).get ( ) );
	report.expect ( lowest < -0.2f, "and they hang down past it" );

}

void tests::hairs_go_back_to_how_they_were_combed ( check& report ) {

	float off [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		hairs_strand strand;
		physics::hair_rule how;

		how.hold = i == 0 ? 0.0f : 1.0f;
		how.bend = 0.0f;
		hairs_strand_make ( { 1.0f, 0.0f, 0.0f }, how, 0.2f, strand );
		hairs_strand_run ( strand, 5.0f );

		for ( int32_t k = 0; k < how.points / 2; k++ )
			off [ i ] = stock::max ( off [ i ], stock::length ( strand.state.points [ k ] - strand.form.rest [ k ] ) );

	}

	report.expect ( off [ 0 ] > 0.05f && off [ 1 ] < 0.01f, stock::writer ( ).add ( "held to its shape the upper half is " ).fixed ( off [ 1 ] * 1000.0f, 1 ).add ( " mm off, where one left alone falls " ).fixed ( off [ 0 ] * 1000.0f, 1 ).get ( ) );

}

void tests::hairs_ride_on_the_head ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::hair_3d how;
	float apart = 0.0f;
	float behind = 0.0f;

	bodies_bench_start ( bench.bodies );

	world::entity head = hairs_head ( game, { 0.0, 2.0, 0.0 }, how );
	stock::list < stock::vector3 > rest = draping_points ( game, head );

	bodies_run ( bench.bodies, 60 );

	stock::list < stock::vector3 > hung = draping_points ( game, head );

	for ( int32_t i = 1; i <= 30; i++ ) {

		draping_move ( game, head, { static_cast < double > ( i ) * 0.05, 2.0, 0.0 } );
		bodies_run ( bench.bodies, 1 );

		stock::list < stock::vector3 > now = draping_points ( game, head );
		stock::vector3 moved = { static_cast < float > ( i ) * 0.05f, 0.0f, 0.0f };

		for ( int32_t k = 0; k < now.count ( ); k += how.points )
			apart = stock::max ( apart, stock::length ( now [ k ] - rest [ k ] - moved ) );

		for ( int32_t k = how.points - 1; k < now.count ( ) && i == 30; k += how.points )
			behind += ( now [ k ].x - hung [ k ].x - moved.x ) / static_cast < float > ( how.strands );

	}

	report.expect ( apart < 1.0e-4f, "every root stays where it grows on a head moving 3 m/s" );
	report.expect ( behind < -0.03f, stock::writer ( ).add ( "and the tips trail " ).fixed ( -behind * 100.0f, 1 ).add ( " cm behind" ).get ( ) );
	draping_move ( game, head, { 50.0, 2.0, 0.0 } );

	stock::list < stock::vector3 > drawn = draping_points ( game, head );

	report.expect ( stock::length ( drawn [ 0 ] - rest [ 0 ] - stock::vector3 { 50.0f, 0.0f, 0.0f } ) < 1.0e-4f, "it is drawn on the head where the head is drawn, before the physics has run" );

}

void tests::hairs_rest_on_a_collider ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::hair_3d how;
	float lowest = 10.0f;

	how.length = 0.4f;
	how.hold = 0.0f;
	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 4.0f, 1.0f, 4.0f );

	world::entity head = hairs_head ( game, { 0.0, 0.2, 0.0 }, how );

	bodies_run ( bench.bodies, 180 );

	for ( stock::vector3 point : draping_points ( game, head ) )
		lowest = stock::min ( lowest, point.y );

	report.expect ( lowest > 0.0f && lowest < 0.01f, stock::writer ( ).add ( "long hair lies on the ground, the lowest point " ).fixed ( lowest * 1000.0f, 2 ).add ( " mm above it" ).get ( ) );

}

void tests::hairs_hang_from_the_first_tick ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::hair_3d how;
	float moved = 0.0f;

	bodies_bench_start ( bench.bodies );
	how.length = 0.4f;

	world::entity head = hairs_head ( game, { 0.0, 1.5, 0.0 }, how );

	bodies_run ( bench.bodies, 1 );

	stock::list < stock::vector3 > first = draping_points ( game, head );

	for ( int32_t tick = 0; tick < 120; tick++ ) {

		bodies_run ( bench.bodies, 1 );

		stock::list < stock::vector3 > now = draping_points ( game, head );
		float mean = 0.0f;

		for ( int32_t i = 0; i < how.strands; i++ )
			mean += stock::length ( now [ ( i + 1 ) * how.points - 1 ] - first [ ( i + 1 ) * how.points - 1 ] ) / static_cast < float > ( how.strands );

		moved = stock::max ( moved, mean );

	}

	report.expect ( moved < 0.02f, stock::writer ( ).add ( "in still air the tips of 40 cm hair move " ).fixed ( moved * 1000.0f, 1 ).add ( " mm on average in the first two seconds" ).get ( ) );

}

void tests::hairs_give_the_same_bits_however_they_run ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	jobs::pool workers;
	world::snapshot halfway;
	lathe::hair_3d how;

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 4.0f, 1.0f, 4.0f );
	hairs_head ( game, { 0.0, 0.2, 0.0 }, how );
	how.seed = 7;
	how.lie = 0.1f;
	hairs_head ( game, { 0.5, 0.6, 0.1 }, how );
	bodies_run ( bench.bodies, 20 );
	world::snapshot_take ( game, halfway );
	bodies_run ( bench.bodies, 60 );

	uint64_t first = draping_hash ( game );

	world::snapshot_restore ( game, halfway );
	play::forming_close ( );
	workers.start ( 3 );
	bench.bodies.plan.workers = &workers;
	bodies_run ( bench.bodies, 60 );
	workers.stop ( );
	report.expect ( draping_hash ( game ) == first, "gone back and played again on three workers they hang the same to the bit" );
	report.expect ( first == HAIRS_SCENE_HASH, stock::writer ( ).add ( "and on every system and build, " ).hex ( first, 16 ).get ( ) );

}

void tests::hairs_are_added_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < graphics::mesh_item > items;
	stock::list < stock::vector3d > lines;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	const auto& types = bench.game.types;
	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, "hair_add" );
	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) );

	if ( !report.expect ( made.fine && one.valid ( ), made.message.get ( ) ) )
		return;

	report.expect ( bench.doc.at == steps + 1 && world::world_has ( bench.game, one, types.hair_3d ) && world::world_has ( bench.game, one, types.mesh_3d ), "a ball with hair is made in one step" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "hair_add id=" ).add ( made.value ).get ( ) ).fine, "it grows once" );

	workshop::action_result cube = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" );

	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "hair_add id=" ).add ( cube.value ).get ( ) ).fine, "and not on a cube" );
	play::drape_looks_gather ( bench.game, { }, LATHE_LAYERS_ALL, items );

	lathe::hair_3d how;

	if ( report.expect ( items.count ( ) == 1 && items [ 0 ].sheet.get ( ), "it is drawn" ) )
		report.same ( items [ 0 ].sheet.get ( )->corners.count ( ), how.locks * ( how.points - 1 ) * 18, "every lock as a tube of three sides" );

	report.expect ( play::drape_looks_lines ( bench.game, one, lines ) && lines.count ( ) == how.strands * ( how.points - 1 ) * 2, "and every strand is outlined when chosen" );
	play::forming_close ( );

}

void tests::hairs_are_carried_by_a_characters_head ( check& report ) {

	figures_bench made;

	if ( !figures_bench_open ( report, made ) || !report.expect ( dolls_act ( made, "character_create", "" ).fine, "a character is made" ) ) {

		figures_bench_close ( made );

		return;

	}

	workshop::action_result hair = dolls_act ( made, "hair_add", "" );
	world::world& game = made.bench.game;
	world::entity one = world::scenes_find ( game, workshop::actions_id ( hair.value.get ( ) ) );

	if ( report.expect ( hair.fine && one.valid ( ), hair.message.get ( ) ) ) {

		stock::list < stock::vector3 > points = draping_points ( game, one );
		world::entity hero = world::scenes_find ( game, made.hero );
		int32_t joint = -1;

		report.expect ( play::draping_character ( game, one, joint ) == hero, "the hair is below the character and carried by its head" );

		stock::vector3 before = points [ 0 ];

		report.expect ( before.y > 1.4f && before.y < 2.2f && stock::abs ( before.x - 2.0f ) < 0.3f, "it grows where the head is" );
		draping_move ( game, hero, { 5.0, 0.0, -1.0 } );
		points = draping_points ( game, one );
		report.close ( points [ 0 ].x - before.x, 3.0f, 1.0e-3f, "and goes where the character goes" );

		stock::list < physics::soft_guard > guards;

		play::draping_guards ( game, world::entity ( ), one, play::draping_place ( game, world::entity ( ), one ), 0.3f, guards );
		report.expect ( guards.count ( ) >= 2, "the parts of the body near the head keep it out" );

	}

	play::forming_close ( );
	figures_bench_close ( made );

}

void tests::hairs_tests ( suite& into ) {

	into.add ( "hairs_grow_evenly_over_the_top", hairs_grow_evenly_over_the_top );
	into.add ( "hairs_bend_as_a_beam", hairs_bend_as_a_beam );
	into.add ( "hairs_lean_in_the_wind", hairs_lean_in_the_wind );
	into.add ( "hairs_keep_their_length_and_stay_outside", hairs_keep_their_length_and_stay_outside );
	into.add ( "hairs_go_back_to_how_they_were_combed", hairs_go_back_to_how_they_were_combed );
	into.add ( "hairs_ride_on_the_head", hairs_ride_on_the_head );
	into.add ( "hairs_rest_on_a_collider", hairs_rest_on_a_collider );
	into.add ( "hairs_hang_from_the_first_tick", hairs_hang_from_the_first_tick );
	into.add ( "hairs_give_the_same_bits_however_they_run", hairs_give_the_same_bits_however_they_run );
	into.add ( "hairs_are_added_by_an_action", hairs_are_added_by_an_action );
	into.add ( "hairs_are_carried_by_a_characters_head", hairs_are_carried_by_a_characters_head );

}