#include "tests/jellies_tests/jellies_tests.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "tests/zones_tests/zones_tests.h"
#include "jobs/pool/pool.h"
#include "physics/soft/filling/filling.h"
#include "play/draping/draping.h"
#include "play/drape_looks/drape_looks.h"
#include "workshop/actions/actions.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

world::entity tests::jellies_add ( world::world& game, stock::vector3d at, const lathe::soft_body_3d& how ) {

	world::entity one = world::world_create ( game );

	surfaces_give ( game, one, game.types.position, &at, sizeof ( at ) );
	surfaces_give ( game, one, game.types.soft_body_3d, &how, sizeof ( how ) );

	return one;

}

void tests::jellies_fill_what_they_are_given ( check& report ) {

	physics::fill_surface surface;
	physics::soft_form form;
	physics::jelly how;
	stock::text why;
	float volume = 0.0f;
	float mass = 0.0f;
	float off = 0.0f;

	how.mass = 3.0f;
	how.cells = 4;
	physics::filling_box ( { 2.0f, 1.0f, 0.5f }, 4, surface );
	report.expect ( physics::filling_body ( surface, how, form, why ), "a box is filled" );
	report.same ( form.cells.count ( ), 4 * 2 * 1 * 5, "with 4 by 2 by 1 cubes of five cells each" );
	report.same ( form.rest.count ( ), 5 * 3 * 2, "that share their corners" );
	report.same ( form.faces.count ( ), ( 4 * 2 + 4 * 1 + 2 * 1 ) * 2 * 2, "and show two triangles a cube side outside" );

	for ( const physics::soft_cell& one : form.cells )
		volume += one.volume;

	for ( float light : form.light )
		mass += 1.0f / light;

	for ( int32_t i = 0; i < surface.points.count ( ); i++ )
		off = stock::max ( off, stock::length ( physics::forms_spot ( form.look.spots [ i ], form.rest ) - surface.points [ i ] ) );

	report.close ( volume, 1.0, 0.0001, "the cells fill the whole box" );
	report.close ( mass, 3.0, 0.0001, "and weigh what it weighs" );
	report.expect ( off < 0.00001f, "its surface rides on them where it was" );
	surface.corners.clear ( );
	report.expect ( !physics::filling_body ( surface, how, form, why ) && !why.empty ( ), "without a surface it says why it cannot" );

}

void tests::jellies_sink_under_their_own_weight ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::soft_body_3d how;

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	how.shape = lathe::SOFT_BOX;
	how.mass = 100.0f;
	how.stiffness = 20.0f;
	how.bulge = 0.0f;
	how.friction = 0.0f;
	how.damping = 2.0f;
	how.cells = 8;

	world::entity block = jellies_add ( game, { 0.0, 0.51, 0.0 }, how );

	bodies_run ( bench.bodies, 900 );

	stock::list < stock::vector3 > points = draping_points ( game, block );
	float least = 10.0f;
	float most = 0.0f;

	for ( stock::vector3 point : points ) {

		least = stock::min ( least, point.y );
		most = stock::max ( most, point.y );

	}

	report.close ( 1.0f - most + least, 0.02453, 0.0015, "a block a meter high of 100 kg and 20 kPa settles by its weight times its height over twice its stiffness" );
	report.close ( least, 0.005, 0.001, "and stands on the ground" );

}

void tests::jellies_keep_their_volume_when_squeezed ( check& report ) {

	const float bulges [ 2 ] = { 0.2f, 0.495f };
	float wide [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		draping_bench bench;
		world::world& game = bench.bodies.game;
		lathe::soft_body_3d how;

		bodies_bench_start ( bench.bodies );
		surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
		how.shape = lathe::SOFT_BOX;
		how.mass = 400.0f;
		how.bulge = bulges [ i ];
		how.friction = 0.0f;
		how.damping = 2.0f;

		world::entity block = jellies_add ( game, { 0.0, 0.51, 0.0 }, how );

		bodies_run ( bench.bodies, 600 );

		physics::bounds box;

		for ( stock::vector3 point : draping_points ( game, block ) )
			box = physics::bounds_add ( box, point );

		wide [ i ] = box.most.x - box.least.x;

	}

	report.expect ( wide [ 0 ] > 1.02f && wide [ 0 ] * 1.03f < wide [ 1 ] && wide [ 1 ] < 1.25f, stock::writer ( ).add ( "foam that sinks swells less at its foot than rubber, " ).fixed ( static_cast < double > ( wide [ 0 ] ), 3 ).add ( " and " ).fixed ( static_cast < double > ( wide [ 1 ] ), 3 ).add ( " m" ).get ( ) );

}

void tests::jellies_take_their_entity_along ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::soft_body_3d how;
	stock::vector3d at = { 5.0, 1.0, 0.0 };
	stock::quaternion turned = { 0.0f, 0.70710677f, 0.0f, 0.70710677f };

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 40.0f, 1.0f, 40.0f );

	world::entity holder = world::world_create ( game );

	surfaces_give ( game, holder, game.types.position, &at, sizeof ( at ) );
	surfaces_give ( game, holder, game.types.rotation, &turned, sizeof ( turned ) );

	world::entity ball = jellies_add ( game, { 0.0, 3.0, 0.0 }, how );
	world::entity below = jellies_add ( game, { 0.0, 3.0, 2.0 }, how );

	world::hierarchy_set_parent ( game, below, holder, 0 );
	bodies_run ( bench.bodies, 30 );
	report.close ( bodies_where ( game, ball ).y, 3.0 - 0.5 * 9.81 * 0.25, 0.08, "a falling ball takes its entity along" );
	bodies_run ( bench.bodies, 570 );
	report.close ( bodies_where ( game, ball ).y, 0.495, 0.02, "and it rests half its height above the ground" );
	report.close ( bodies_where ( game, below ).y, -0.505, 0.02, "under a parent, in the parent's own measure" );
	report.close ( bodies_where ( game, below ).z, 2.0, 0.2, "about where it fell" );

}

void tests::jellies_float_as_deep_as_they_weigh ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::force_zone_3d water;
	lathe::soft_body_3d how;

	bodies_bench_start ( bench.bodies );
	water.kind = lathe::ZONE_WATER;
	zones_make ( game, water, 0.0, -5.0, 0.0, 20.0f, 10.0f, 20.0f );
	how.shape = lathe::SOFT_BOX;
	how.mass = 500.0f;
	how.stiffness = 200.0f;
	how.cells = 8;

	world::entity raft = jellies_add ( game, { 0.0, 0.5, 0.0 }, how );

	bodies_run ( bench.bodies, 1200 );
	report.close ( bodies_where ( game, raft ).y, 0.0, 0.07, "half as dense as water, a block floats at its middle" );

}

void tests::jellies_push_and_carry_bodies ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::soft_body_3d how;

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );
	how.shape = lathe::SOFT_BOX;
	how.size = { 2.0f, 0.5f, 2.0f };
	how.mass = 40.0f;
	how.stiffness = 30.0f;
	how.damping = 1.0f;
	how.cells = 10;

	world::entity mattress = jellies_add ( game, { 0.0, 0.26, 0.0 }, how );
	world::entity crate = bodies_solid ( game, 0.0, 1.2, 0.0, TYPES_COLLIDER_BOX, true );

	zones_mass ( game, crate, 300.0f );
	bodies_run ( bench.bodies, 900 );

	stock::vector3d at = bodies_where ( game, crate );

	report.expect ( at.y > 0.9 && at.y < 1.0, stock::writer ( ).add ( "a crate lies on a mattress and dents it, its middle at " ).fixed ( at.y, 3 ).get ( ) );
	report.expect ( stock::abs ( at.x ) < 0.1 && stock::abs ( at.z ) < 0.1, "where it fell" );
	report.close ( bodies_where ( game, mattress ).x, 0.0, 0.05, "and the mattress stays under it" );

}

void tests::jellies_go_where_they_are_put_and_pinned ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::soft_body_3d how;

	bodies_bench_start ( bench.bodies );

	world::entity thrown = jellies_add ( game, { 0.0, 10.0, 0.0 }, how );
	world::entity hung = jellies_add ( game, { 10.0, 5.0, 0.0 }, how );

	draping_pin ( game, { 10.0, 5.5, 0.0 }, hung, 0.2f );
	bodies_run ( bench.bodies, 30 );

	stock::vector3d before = bodies_where ( game, thrown );

	draping_move ( game, thrown, { 3.0, 20.0, 0.0 } );
	bodies_run ( bench.bodies, 1 );

	stock::vector3d after = bodies_where ( game, thrown );

	report.close ( after.x, 3.0, 0.001, "a body whose entity is moved goes there" );
	report.expect ( after.y < 19.95 && before.y < 9.0, "and falls on as fast as it did" );
	bodies_run ( bench.bodies, 600 );
	report.expect ( bodies_where ( game, hung ).y > 4.6 && bodies_where ( game, hung ).y < 5.0, stock::writer ( ).add ( "one held by a pin hangs from it, " ).fixed ( bodies_where ( game, hung ).y, 3 ).get ( ) );

}

void tests::jellies_gain_no_energy_from_being_crushed ( check& report ) {

	const float weights [ 3 ] = { 10.0f, 64.0f, 1000.0f };

	for ( float rate = 480.0f; rate < 4000.0f; rate *= 4.0f )
		for ( float weight : weights ) {

			draping_bench bench;
			world::world& game = bench.bodies.game;
			lathe::soft_body_3d how;
			lathe::rigid_body_3d heavy;
			stock::list < stock::vector3 > before;
			float start = weight * 9.81f * 3.0f + how.mass * 9.81f * 0.52f;
			float most = 0.0f;

			how.rate = rate;
			bodies_bench_start ( bench.bodies );
			surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );

			world::entity ball = jellies_add ( game, { 0.0, 0.52, 0.0 }, how );
			world::entity box = bodies_solid ( game, 0.1, 3.0, 0.0, TYPES_COLLIDER_BOX, true );

			heavy.mass = weight;
			bodies_size ( game, box, 0.5f, 0.5f, 0.5f );
			surfaces_give ( game, box, game.types.rigid_body_3d, &heavy, sizeof ( heavy ) );

			for ( int32_t tick = 0; tick < 90; tick++ ) {

				bodies_run ( bench.bodies, 1 );

				stock::list < stock::vector3 > points = draping_points ( game, ball );
				lathe::rigid_body_3d now;
				float sum = 0.0f;
				float high = 0.0f;

				world::cells_read ( game, box, game.types.rigid_body_3d, now );

				float y = static_cast < float > ( play::drawing_place ( game, box ).position.y );

				for ( int32_t i = 0; i < before.count ( ); i++ ) {

					float one = stock::length ( points [ i ] - before [ i ] ) * 60.0f;

					sum += one * one / static_cast < float > ( before.count ( ) );
					high += points [ i ].y / static_cast < float > ( before.count ( ) );

				}

				float moving = 0.5f * how.mass * sum;
				float box_moving = 0.5f * weight * ( now.velocity.x * now.velocity.x + now.velocity.y * now.velocity.y + now.velocity.z * now.velocity.z );
				float whole = moving + how.mass * 9.81f * high + box_moving + weight * 9.81f * y;

				if ( before.count ( ) )
					most = stock::max ( most, whole );

				before = points;

			}

			report.expect ( most < start * 1.01f, stock::writer ( ).add ( "rate " ).fixed ( rate, 0 ).add ( " box " ).fixed ( weight, 0 ).add ( " kg: the fall gives " ).fixed ( start, 0 ).add ( " J and at most " ).fixed ( most, 0 ).add ( " J are there" ).get ( ) );

		}

}
void tests::jellies_give_the_same_bits_however_they_run ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::soft_body_3d how;
	jobs::pool workers;
	world::snapshot halfway;

	bodies_bench_start ( bench.bodies );
	surfaces_slab ( game, 0.0, -0.5, 0.0, 20.0f, 1.0f, 20.0f );

	for ( uint32_t i = 0; i < 4; i++ ) {

		how.shape = i % 2;
		how.bulge = i * 0.15f;
		jellies_add ( game, { i * 1.6 - 3.0, 2.0 + i * 0.3, 0.0 }, how );
		bodies_solid ( game, i * 1.6 - 2.9, 4.0, 0.1, i % 2 ? TYPES_COLLIDER_BOX : TYPES_COLLIDER_SPHERE, true );

	}

	bodies_run ( bench.bodies, 60 );
	world::snapshot_take ( game, halfway );
	bodies_run ( bench.bodies, 120 );

	uint64_t first = draping_hash ( game );

	world::snapshot_restore ( game, halfway );
	workers.start ( 3 );
	bench.bodies.plan.workers = &workers;
	bodies_run ( bench.bodies, 120 );
	workers.stop ( );
	report.expect ( draping_hash ( game ) == first, "played again from a snapshot on three workers, soft bodies do the same to the bit" );
	report.expect ( first == JELLIES_SCENE_HASH, stock::writer ( ).add ( "and on every system and build, " ).hex ( first, 16 ).get ( ) );

}

void tests::jellies_are_drawn_with_sharp_edges ( check& report ) {

	draping_bench bench;
	world::world& game = bench.bodies.game;
	lathe::soft_body_3d how;
	stock::list < graphics::mesh_item > items;
	stock::list < stock::vector3d > lines;
	float bent = 0.0f;

	bodies_bench_start ( bench.bodies );
	how.shape = lathe::SOFT_BOX;
	how.cells = 2;

	world::entity block = jellies_add ( game, { 0.0, 5.0, 0.0 }, how );

	play::drape_looks_gather ( game, { }, LATHE_LAYERS_ALL, items );

	if ( !report.expect ( items.count ( ) == 1 && items [ 0 ].sheet.get ( ), "a soft body is one thing to draw" ) )
		return;

	const graphics::mesh_sheet& made = *items [ 0 ].sheet.get ( );

	report.same ( made.corners.count ( ), 6 * 2 * 2 * 6, "two triangles for each of the four squares of a side, from outside only" );

	for ( int32_t i = 0; i < made.points.count ( ); i += 12 )
		bent = stock::max ( bent, 1.0f - stock::max ( stock::abs ( made.points [ i + 3 ] ), stock::max ( stock::abs ( made.points [ i + 4 ] ), stock::abs ( made.points [ i + 5 ] ) ) ) );

	report.expect ( bent < 0.0001f, "each side of a box faces straight out, to its edges" );
	report.expect ( play::drape_looks_lines ( game, block, lines ), "a chosen soft body is outlined" );
	report.same ( lines.count ( ), 72 * 2, "by the edges of its outer cells: 48 along the cubes' sides are shared by two, and one across each of 24 squares" );

}

void tests::jellies_are_made_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	lathe::soft_body_3d what;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	const auto& types = bench.game.types;
	workshop::action_result ball = workshop::actions_command ( registry, at, "entity_create_3d kind=sphere" );
	int32_t steps = bench.doc.at;

	if ( !report.expect ( ball.fine, ball.message.get ( ) ) )
		return;

	workshop::action_result made = workshop::actions_command ( registry, at, stock::writer ( ).add ( "soft_add id=" ).add ( ball.value ).get ( ) );

	if ( !report.expect ( made.fine, made.message.get ( ) ) )
		return;

	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) );

	stock::bytes_copy ( &what, world::world_read ( bench.game, one, types.soft_body_3d ), sizeof ( what ) );
	report.expect ( bench.doc.at == steps + 1 && what.shape == lathe::SOFT_BALL && !world::world_has ( bench.game, one, types.mesh_3d ), "a ball becomes soft in one step" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "soft_add id=" ).add ( ball.value ).get ( ) ).fine, "once" );
	report.expect ( workshop::actions_command ( registry, at, "soft_add shape=box" ).fine, "and one is made from nothing" );

}

void tests::jellies_tests ( suite& into ) {

	into.add ( "jellies_fill_what_they_are_given", jellies_fill_what_they_are_given );
	into.add ( "jellies_sink_under_their_own_weight", jellies_sink_under_their_own_weight );
	into.add ( "jellies_keep_their_volume_when_squeezed", jellies_keep_their_volume_when_squeezed );
	into.add ( "jellies_take_their_entity_along", jellies_take_their_entity_along );
	into.add ( "jellies_float_as_deep_as_they_weigh", jellies_float_as_deep_as_they_weigh );
	into.add ( "jellies_push_and_carry_bodies", jellies_push_and_carry_bodies );
	into.add ( "jellies_go_where_they_are_put_and_pinned", jellies_go_where_they_are_put_and_pinned );
	into.add ( "jellies_gain_no_energy_from_being_crushed", jellies_gain_no_energy_from_being_crushed );
	into.add ( "jellies_give_the_same_bits_however_they_run", jellies_give_the_same_bits_however_they_run );
	into.add ( "jellies_are_drawn_with_sharp_edges", jellies_are_drawn_with_sharp_edges );
	into.add ( "jellies_are_made_by_an_action", jellies_are_made_by_an_action );

}