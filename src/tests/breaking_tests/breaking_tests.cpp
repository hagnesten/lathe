#include "tests/breaking_tests/breaking_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "jobs/pool/pool.h"
#include "play/break_looks/break_looks.h"
#include "play/breaking/breaking.h"
#include "play/moving/moving.h"
#include "play/forming/forming.h"
#include "workshop/actions/actions.h"
#include "world/cells/cells.h"
#include "world/commands/commands.h"
#include "world/events/events.h"
#include "world/snapshots/snapshots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

tests::breaking_bench::breaking_bench ( ) {

	bodies_bench_start ( bodies );
	surfaces_slab ( bodies.game, 0.0, -0.5, 0.0, 60.0f, 1.0f, 60.0f );

}

tests::breaking_bench::~breaking_bench ( ) {

	play::forming_close ( );

}

world::entity tests::breaking_add ( world::world& game, stock::vector3d at, stock::vector3 size, const lathe::breakable_3d& how, float mass ) {

	world::entity one = bodies_solid ( game, at.x, at.y, at.z, TYPES_COLLIDER_BOX, mass > 0.0f );

	world::cells_put ( game, one, game.types.scale, size );
	world::cells_put ( game, one, game.types.mesh_3d, lathe::mesh_3d ( ) );
	world::cells_put ( game, one, game.types.breakable_3d, how );

	if ( mass > 0.0f )
		world::cells_edit < lathe::rigid_body_3d > ( game, one, game.types.rigid_body_3d )->mass = mass;

	return one;

}

world::entity tests::breaking_ball ( world::world& game, stock::vector3d at, float mass, stock::vector3 velocity ) {

	world::entity one = bodies_solid ( game, at.x, at.y, at.z, TYPES_COLLIDER_SPHERE, true );
	lathe::rigid_body_3d* rigid = world::cells_edit < lathe::rigid_body_3d > ( game, one, game.types.rigid_body_3d );

	rigid->mass = mass;
	rigid->gravity_scale = 0.0f;
	rigid->velocity = { velocity.x, velocity.y, velocity.z };

	return one;

}

stock::list < world::entity > tests::breaking_all ( const world::world& game ) {

	stock::list < world::entity > all;

	play::moving_gather ( game, game.types.broken_3d, all );

	return all;

}

stock::list < world::entity > tests::breaking_ready ( const world::world& game ) {

	stock::list < world::entity > all;

	play::moving_gather ( game, game.types.breakable_3d, all );

	return all;

}

int32_t tests::breaking_pieces ( const world::world& game, world::entity one ) {

	lathe::broken_3d state;
	int32_t count = 0;

	world::cells_read ( game, one, game.types.broken_3d, state );

	for ( uint32_t word : state.held )
		for ( ; word; word &= word - 1 )
			count++;

	return count;

}

float tests::breaking_mass ( const world::world& game ) {

	float mass = 0.0f;

	for ( world::entity one : breaking_all ( game ) ) {

		lathe::rigid_body_3d rigid;

		if ( world::cells_read ( game, one, game.types.rigid_body_3d, rigid ) )
			mass += rigid.mass;

	}

	return mass;

}

void tests::breaking_wall ( breaking_bench& bench, float strength ) {

	lathe::breakable_3d how;

	how.pieces = 60;
	how.strength = strength;
	how.reach = 0.3f;
	how.density = 200.0f;
	breaking_add ( bench.bodies.game, { 0.0, 1.5, 0.0 }, { 4.0f, 3.0f, 0.3f }, how, 0.0f );

}

void tests::breaking_needs_a_hit_hard_enough ( check& report ) {

	const float strengths [ 2 ] = { 55.0f, 45.0f };
	int32_t broken [ 2 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		breaking_bench bench;

		breaking_wall ( bench, strengths [ i ] );
		breaking_ball ( bench.bodies.game, { 0.0, 1.5, 1.5 }, 10.0f, { 0.0f, 0.0f, -5.0f } );
		bodies_run ( bench.bodies, 30 );
		broken [ i ] = breaking_all ( bench.bodies.game ).count ( );

	}

	report.same ( broken [ 0 ], 0, "10 kg at 5 m/s do not break what withstands 55 newton seconds" );
	report.expect ( broken [ 1 ] > 1, "they break what withstands 45" );

}

void tests::breaking_leaves_what_is_held ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;

	breaking_wall ( bench, 50.0f );
	breaking_ball ( game, { 0.0, 1.8, 1.5 }, 20.0f, { 0.0f, 0.0f, -20.0f } );
	bodies_run ( bench.bodies, 240 );

	stock::list < world::entity > all = breaking_all ( game );
	int32_t standing = breaking_pieces ( game, all [ 0 ] );
	int32_t whole = 0;
	float high = 0.0f;

	for ( world::entity one : all )
		whole += breaking_pieces ( game, one );

	for ( int32_t i = 1; i < all.count ( ); i++ )
		high = stock::max ( high, static_cast < float > ( bodies_where ( game, all [ i ] ).y ) );

	report.same ( whole, 60, "every piece is somewhere, once" );
	report.expect ( standing > 25 && standing < 58, stock::writer ( ).number ( standing ).add ( " of 60 pieces still stand" ).get ( ) );
	report.expect ( bodies_where ( game, all [ 0 ] ).y == 1.5 && !world::world_has ( game, all [ 0 ], game.types.rigid_body_3d ), "where the wall stood" );
	report.expect ( high < 1.5f, stock::writer ( ).add ( "and the rest have come down, to " ).fixed ( static_cast < double > ( high ), 2 ).get ( ) );

}

void tests::breaking_drops_what_nothing_holds ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;
	lathe::breakable_3d how;

	how.pieces = 40;
	how.strength = 100.0f;
	how.reach = 0.2f;
	breaking_add ( game, { 0.0, 2.0, 0.0 }, { 0.5f, 4.0f, 0.5f }, how, 0.0f );
	breaking_ball ( game, { 0.0, 0.8, 1.5 }, 30.0f, { 0.0f, 0.0f, -20.0f } );
	bodies_run ( bench.bodies, 15 );

	stock::list < world::entity > all = breaking_all ( game );
	int32_t largest = 0;

	for ( int32_t i = 1; i < all.count ( ); i++ )
		largest = stock::max ( largest, breaking_pieces ( game, all [ i ] ) );

	report.expect ( largest > 8, stock::writer ( ).add ( "a post cut through near its foot loses its top in one piece of " ).number ( largest ).get ( ) );

}

void tests::breaking_shares_out_mass_and_speed ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;
	lathe::breakable_3d how;
	stock::vector3 sum;

	how.pieces = 20;
	how.strength = 5.0f;
	how.reach = 10.0f;

	world::entity crate = breaking_add ( game, { 0.0, 10.0, 0.0 }, { 1.0f, 1.0f, 1.0f }, how, 40.0f );
	lathe::rigid_body_3d* rigid = world::cells_edit < lathe::rigid_body_3d > ( game, crate, game.types.rigid_body_3d );

	rigid->gravity_scale = 0.0f;
	rigid->velocity = { 3.0f, 0.0f, 0.0f };
	rigid->angular_velocity = { 0.0f, 2.0f, 0.0f };
	rigid->angular_damping = 0.0f;

	world::entity zone = bodies_solid ( game, 0.0, 10.0, 0.0, TYPES_COLLIDER_BOX, false );
	lathe::force_zone_3d burst;

	burst.push = { };
	burst.smash = 5.0f;
	world::cells_edit < lathe::collider_3d > ( game, zone, game.types.collider_3d )->sensor = true;
	world::cells_edit < lathe::collider_3d > ( game, zone, game.types.collider_3d )->size = { 4.0f, 4.0f, 4.0f };
	world::cells_put ( game, zone, game.types.force_zone_3d, burst );
	bodies_run ( bench.bodies, 1 );

	for ( world::entity one : breaking_all ( game ) ) {

		lathe::rigid_body_3d part;

		world::cells_read ( game, one, game.types.rigid_body_3d, part );
		sum = sum + stock::vector3 { part.velocity.x, part.velocity.y, part.velocity.z } * part.mass;

	}

	report.same ( breaking_all ( game ).count ( ), 20, "a crate wholly inside a zone that smashes it falls into all its pieces" );
	report.close ( breaking_mass ( game ), 40.0, 0.001, "that weigh what it weighed" );
	report.close ( sum.x, 120.0, 0.01, "and go on with its momentum" );
	report.expect ( stock::abs ( sum.y ) < 0.01f && stock::abs ( sum.z ) < 0.01f, "along its way" );

}

void tests::breaking_costs_the_hitter_only_what_it_takes ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;
	lathe::rigid_body_3d rigid;
	float carried = 0.0f;

	breaking_wall ( bench, 40.0f );

	for ( world::entity one : breaking_ready ( game ) )
		world::cells_edit < lathe::breakable_3d > ( game, one, game.types.breakable_3d )->density = 50.0f;

	world::entity ball = breaking_ball ( game, { 0.0, 1.5, 1.5 }, 20.0f, { 0.0f, 0.0f, -20.0f } );

	while ( breaking_all ( game ).empty ( ) )
		bodies_run ( bench.bodies, 1 );

	world::cells_read ( game, ball, game.types.rigid_body_3d, rigid );

	for ( world::entity one : breaking_all ( game ) ) {

		lathe::rigid_body_3d part;

		if ( world::cells_read ( game, one, game.types.rigid_body_3d, part ) )
			carried -= part.velocity.z * part.mass;

	}

	report.close ( 400.0f + rigid.velocity.z * 20.0f, 40.0f + carried, 0.5, "a ball through a wall that withstands 40 newton seconds loses those and what it gives the pieces" );
	report.expect ( carried > 40.0f && rigid.velocity.z < -5.0f, stock::writer ( ).add ( "which fly off with " ).fixed ( static_cast < double > ( carried ), 1 ).get ( ) );
	bodies_run ( bench.bodies, 60 );
	report.expect ( bodies_where ( game, ball ).z < -1.0, "and comes out behind it" );

}

void tests::breaking_goes_on_with_what_is_left ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;

	breaking_wall ( bench, 50.0f );
	breaking_ball ( game, { -1.2, 2.0, 1.5 }, 20.0f, { 0.0f, 0.0f, -15.0f } );
	bodies_run ( bench.bodies, 60 );

	int32_t first = breaking_pieces ( game, breaking_all ( game ) [ 0 ] );

	breaking_ball ( game, { 1.2, 2.0, 1.5 }, 20.0f, { 0.0f, 0.0f, -15.0f } );
	bodies_run ( bench.bodies, 60 );

	int32_t second = breaking_pieces ( game, breaking_all ( game ) [ 0 ] );

	report.expect ( first < 60 && second < first - 2, stock::writer ( ).add ( "a broken wall breaks again where it is hit again: " ).number ( first ).add ( " pieces, then " ).number ( second ).get ( ) );

}

world::entity tests::breaking_burst ( world::world& game, stock::vector3d at, float radius, float smash ) {

	world::entity zone = bodies_solid ( game, at.x, at.y, at.z, TYPES_COLLIDER_SPHERE, false );
	lathe::force_zone_3d burst;

	burst.kind = lathe::ZONE_DRAW;
	burst.pull = -50.0f;
	burst.smash = smash;
	world::cells_edit < lathe::collider_3d > ( game, zone, game.types.collider_3d )->sensor = true;
	world::cells_edit < lathe::collider_3d > ( game, zone, game.types.collider_3d )->radius = radius;
	world::cells_put ( game, zone, game.types.force_zone_3d, burst );

	return zone;

}

void tests::breaking_loses_pieces_while_it_lies ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;
	lathe::breakable_3d how;
	int32_t held [ 3 ] = { };

	how.pieces = 40;

	world::entity block = breaking_add ( game, { 0.0, 0.25, 0.0 }, { 3.0f, 0.5f, 1.0f }, how, 50.0f );

	for ( int32_t i = 0; i < 3; i++ ) {

		world::entity zone = breaking_burst ( game, { 1.6 - i * 0.6, 0.25, 0.0 }, 0.7f, 50.0f );

		bodies_run ( bench.bodies, 1 );
		world::world_destroy ( game, zone );
		bodies_run ( bench.bodies, 60 );
		held [ i ] = breaking_pieces ( game, block );

	}

	breaking_burst ( game, { 0.0, 0.25, 0.0 }, 4.0f, 50.0f );
	bodies_run ( bench.bodies, 30 );
	report.same ( breaking_all ( game ).count ( ), 40, "until every piece lies by itself" );
	report.expect ( held [ 0 ] < 40 && held [ 1 ] < held [ 0 ] && held [ 2 ] < held [ 1 ] && held [ 2 ] > 0, stock::writer ( ).add ( "a block on the ground loses one end after the other: " ).number ( held [ 0 ] ).add ( ", " ).number ( held [ 1 ] ).add ( " and " ).number ( held [ 2 ] ).add ( " pieces are left" ).get ( ) );

}

void tests::breaking_wakes_what_slept_on_it ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;

	breaking_wall ( bench, 50.0f );

	world::entity sleeper = bodies_solid ( game, 0.0, 3.51, 0.0, TYPES_COLLIDER_BOX, true );

	world::cells_edit < lathe::collider_3d > ( game, sleeper, game.types.collider_3d )->layer = 1;

	world::entity zone = breaking_burst ( game, { -1.7, 2.6, 0.0 }, 0.8f, 50.0f );

	world::cells_edit < lathe::force_zone_3d > ( game, zone, game.types.force_zone_3d )->layers = 1;
	bodies_run ( bench.bodies, 120 );

	bool slept = world::cells_edit < lathe::rigid_body_3d > ( game, sleeper, game.types.rigid_body_3d )->asleep;

	zone = breaking_burst ( game, { 0.0, 2.0, 0.0 }, 1.8f, 50.0f );
	world::cells_edit < lathe::force_zone_3d > ( game, zone, game.types.force_zone_3d )->layers = 1;
	world::cells_edit < lathe::force_zone_3d > ( game, zone, game.types.force_zone_3d )->pull = 0.0f;
	bodies_run ( bench.bodies, 2 );
	report.expect ( slept && !world::cells_edit < lathe::rigid_body_3d > ( game, sleeper, game.types.rigid_body_3d )->asleep, "a crate asleep on a wall wakes when the wall breaks" );
	bodies_run ( bench.bodies, 120 );
	report.expect ( bodies_where ( game, sleeper ).y < 3.49, "and sinks on what is left" );

}

void tests::breaking_by_a_zone ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;

	breaking_wall ( bench, 50.0f );

	world::entity zone = breaking_burst ( game, { 1.5, 1.5, 0.0 }, 1.0f, 49.0f );

	bodies_run ( bench.bodies, 5 );
	report.same ( breaking_all ( game ).count ( ), 0, "a zone too weak breaks nothing" );
	world::cells_edit < lathe::force_zone_3d > ( game, zone, game.types.force_zone_3d )->smash = 50.0f;
	bodies_run ( bench.bodies, 40 );

	stock::list < world::entity > all = breaking_all ( game );
	int32_t standing = all.empty ( ) ? 0 : breaking_pieces ( game, all [ 0 ] );
	float fast = 0.0f;

	for ( int32_t i = 1; i < all.count ( ); i++ )
		fast = stock::max ( fast, stock::length ( surfaces_speed ( game, all [ i ] ) ) );

	report.expect ( standing > 30 && standing < 57, stock::writer ( ).add ( "one strong enough takes out what it reaches and leaves " ).number ( standing ).get ( ) );
	report.expect ( fast > 2.0f, "and blows it away" );

}

void tests::breaking_clears_its_debris ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;
	lathe::physics_settings settings;
	int32_t loose = 0;

	breaking_wall ( bench, 50.0f );
	breaking_ball ( game, { 0.0, 1.8, 1.5 }, 20.0f, { 0.0f, 0.0f, -20.0f } );
	bodies_run ( bench.bodies, 60 );
	loose = breaking_all ( game ).count ( ) - 1;
	settings.debris = 5;
	stock::bytes_copy ( world::resource_add ( game, game.types.physics_settings ), &settings, sizeof ( settings ) );
	bodies_run ( bench.bodies, 1 );
	report.expect ( loose > 5, "a wall leaves rubble" );
	report.same ( breaking_all ( game ).count ( ), 6, "of which the project keeps as many pieces as it wants, beside what stands" );

	int64_t first = 60;
	int64_t last = 0;

	for ( world::entity one : breaking_all ( game ) ) {

		lathe::broken_3d state;

		world::cells_edit < lathe::breakable_3d > ( game, one, game.types.breakable_3d )->keep = 2.0f;

		if ( !world::cells_read ( game, one, game.types.broken_3d, state ) || state.since == 0 )
			continue;

		first = stock::min ( first, state.since );
		last = stock::max ( last, state.since );

	}

	int64_t* number = reinterpret_cast < int64_t* > ( world::resource_write ( game, game.types.tick ) + 8 );

	*number = first + 118;
	bodies_run ( bench.bodies, 1 );
	report.same ( breaking_all ( game ).count ( ), 6, "just before their time they are there" );
	*number = last + 119;
	bodies_run ( bench.bodies, 1 );
	report.same ( breaking_all ( game ).count ( ), 1, "two seconds after they came loose they are gone, and the wall stands" );

}

void tests::breaking_tells_the_game ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;
	lathe::break_3d told;
	int32_t count = 0;

	breaking_wall ( bench, 50.0f );

	world::entity ball = breaking_ball ( game, { 0.5, 1.5, 1.5 }, 20.0f, { 0.0f, 0.0f, -20.0f } );

	while ( breaking_all ( game ).empty ( ) )
		bodies_run ( bench.bodies, 1 );

	world::events_advance ( game );

	const uint8_t* bytes = world::events_read ( game, game.types.break_3d, count );

	report.same ( count, 0, "the event of a tick is gone after it" );
	bodies_run ( bench.bodies, 60 );

	breaking_bench other;

	breaking_wall ( other, 50.0f );
	ball = breaking_ball ( other.bodies.game, { 0.5, 1.5, 1.5 }, 20.0f, { 0.0f, 0.0f, -20.0f } );

	while ( breaking_all ( other.bodies.game ).empty ( ) )
		world::schedule_run_phase ( other.bodies.plan, other.bodies.game, world::phase::TICK, nullptr );

	world::events_advance ( other.bodies.game );
	bytes = world::events_read ( other.bodies.game, other.bodies.game.types.break_3d, count );

	if ( !report.same ( count, 1, "a break is told once" ) )
		return;

	stock::bytes_copy ( &told, bytes, sizeof ( told ) );
	report.expect ( told.whole.index == breaking_all ( other.bodies.game ) [ 0 ].index && told.by.index == ball.index, "by whom and to what" );
	report.close ( told.impulse, 400.0, 4.0, "how hard" );
	report.close ( told.point.x, 0.5, 0.01, "where" );
	report.same ( told.loose, 60 - breaking_pieces ( other.bodies.game, breaking_all ( other.bodies.game ) [ 0 ] ), "and how many pieces came loose" );

}

void tests::breaking_draws_every_piece_once ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;
	stock::list < graphics::mesh_item > items;
	stock::list < stock::vector3d > lines;
	stock::list < uint8_t > drawn;
	bool once = true;

	breaking_wall ( bench, 50.0f );

	world::entity wall = { };

	for ( world::entity one : breaking_all ( game ) )
		wall = one;

	report.expect ( !wall.valid ( ), "a whole wall is drawn as what it is" );
	breaking_ball ( game, { 0.0, 1.8, 1.5 }, 20.0f, { 0.0f, 0.0f, -20.0f } );
	bodies_run ( bench.bodies, 20 );
	play::break_looks_gather ( game, { }, LATHE_LAYERS_ALL, items );

	if ( !report.expect ( !items.empty ( ) && items [ 0 ].sheet.get ( ), "a broken one by its pieces" ) )
		return;

	drawn.resize ( items [ 0 ].sheet.get ( )->corners.count ( ) );

	for ( const graphics::mesh_item& item : items ) {

		for ( int32_t i = 0; i < item.sheet_count; i++ ) {

			once = once && drawn [ item.sheet_first + i ] == 0;
			drawn [ item.sheet_first + i ] = 1;

		}

	}

	report.expect ( once && !drawn.has ( 0 ), "with every triangle once" );
	report.expect ( play::break_looks_lines ( game, breaking_all ( game ) [ 0 ], lines ) && lines.count ( ) > 200, "and outlined when chosen" );

}

void tests::breaking_gives_the_same_bits_however_it_runs ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;
	jobs::pool workers;
	world::snapshot halfway;
	lathe::breakable_3d how;

	breaking_wall ( bench, 50.0f );
	how.crowd = 0.7f;
	how.strength = 10.0f;
	breaking_add ( game, { 1.0, 5.0, -2.0 }, { 1.0f, 1.0f, 1.0f }, how, 30.0f );
	breaking_ball ( game, { 0.3, 1.8, 6.0 }, 20.0f, { 0.0f, 0.0f, -20.0f } );
	bodies_run ( bench.bodies, 10 );
	world::snapshot_take ( game, halfway );
	bodies_run ( bench.bodies, 120 );

	uint64_t first = bodies_hash ( game );
	int32_t parts = breaking_all ( game ).count ( );

	world::snapshot_restore ( game, halfway );
	play::forming_close ( );
	workers.start ( 3 );
	bench.bodies.plan.workers = &workers;
	bodies_run ( bench.bodies, 120 );
	workers.stop ( );
	report.expect ( parts > 20, stock::writer ( ).number ( parts ).add ( " parts lie about" ).get ( ) );
	report.expect ( bodies_hash ( game ) == first, "played again from before the breaks on three workers they lie the same to the bit" );
	report.expect ( first == BREAKING_SCENE_HASH, stock::writer ( ).add ( "and on every system and build, " ).hex ( first, 16 ).get ( ) );

}

void tests::breaking_is_made_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	lathe::breakable_3d what;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	const auto& types = bench.game.types;
	workshop::action_result ball = workshop::actions_command ( registry, at, "entity_create_3d kind=sphere" );
	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, stock::writer ( ).add ( "breakable_add hold=round id=" ).add ( ball.value ).get ( ) );

	if ( !report.expect ( made.fine, made.message.get ( ) ) )
		return;

	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) );

	world::cells_read ( bench.game, one, types.breakable_3d, what );
	report.expect ( bench.doc.at == steps + 1 && what.hold == lathe::BREAK_ROUND && world::world_has ( bench.game, one, types.collider_3d ), "a ball becomes breakable, with a collider, in one step" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "breakable_add id=" ).add ( ball.value ).get ( ) ).fine, "once" );
	report.expect ( workshop::actions_command ( registry, at, "breakable_add" ).fine, "and a wall is made from nothing" );

	workshop::action_result pane = workshop::actions_command ( registry, at, "breakable_add kind=glass" );

	if ( report.expect ( pane.fine, pane.message.get ( ) ) ) {

		world::cells_read ( bench.game, world::scenes_find ( bench.game, workshop::actions_id ( pane.value.get ( ) ) ), types.breakable_3d, what );
		report.expect ( what.hold == lathe::BREAK_ROUND && what.crowd > 0.5f && what.strength == 2.0f, "or a pane that is held all round and breaks at a light hit" );

	}

	workshop::action_result light = workshop::actions_command ( registry, at, "entity_create_3d kind=plane" );

	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "breakable_add id=" ).add ( light.value ).get ( ) ).fine, "a flat plane has nothing to break" );

}

void tests::breaking_shot ( world::world& game, world::entity who, stock::vector3 point, stock::vector3 impulse ) {

	lathe::hit_3d told;

	told.who = world::cells_entity ( who );
	told.point = { point.x, point.y, point.z };
	told.impulse = { impulse.x, impulse.y, impulse.z };
	world::events_post ( game, game.types.hit_3d, &told, sizeof ( told ) );

}

void tests::breaking_by_shots ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;
	lathe::breakable_3d how;
	stock::vector3 sum;

	how.pieces = 120;
	how.crowd = 0.8f;
	how.strength = 2.0f;
	how.reach = 0.12f;
	how.density = 2500.0f;
	how.hold = lathe::BREAK_ROUND;

	world::entity pane = breaking_add ( game, { 0.0, 1.5, 0.0 }, { 1.6f, 1.2f, 0.02f }, how, 0.0f );

	breaking_shot ( game, pane, { 0.3f, 1.6f, 0.01f }, { 0.0f, 0.0f, -1.9f } );
	bodies_run ( bench.bodies, 3 );
	report.same ( breaking_all ( game ).count ( ), 0, "a shot weaker than its strength leaves a pane whole" );
	breaking_shot ( game, pane, { 0.3f, 1.6f, 0.01f }, { 0.0f, 0.0f, -4.0f } );
	bodies_run ( bench.bodies, 2 );

	stock::list < world::entity > all = breaking_all ( game );

	if ( !report.expect ( all.count ( ) > 3, stock::writer ( ).add ( "a harder one breaks it into " ).number ( all.count ( ) ).add ( " things" ).get ( ) ) )
		return;

	int32_t standing = breaking_pieces ( game, all [ 0 ] );
	float far = 0.0f;

	for ( int32_t i = 1; i < all.count ( ); i++ ) {

		lathe::rigid_body_3d part;

		world::cells_read ( game, all [ i ], game.types.rigid_body_3d, part );
		sum = sum + stock::vector3 { part.velocity.x, 0.0f, part.velocity.z } * part.mass;
		far = stock::max ( far, stock::length ( stock::rough ( bodies_where ( game, all [ i ] ) - stock::vector3d { 0.3, 1.6, 0.0 } ) ) );

	}

	report.expect ( standing > 60 && far < 0.35f, stock::writer ( ).add ( "it leaves a hole where it went through: " ).number ( standing ).add ( " of 120 pieces stay, none is lost farther off than " ).fixed ( static_cast < double > ( far ) * 100.0, 0 ).add ( " cm" ).get ( ) );
	report.expect ( sum.z < -1.7f && sum.z > -2.0f, stock::writer ( ).add ( "the shards take along what the pane did not hold back, but for what the bullet keeps: " ).fixed ( static_cast < double > ( -sum.z ), 3 ).add ( " of 2 newton seconds" ).get ( ) );
	breaking_shot ( game, pane, { -0.5f, 1.3f, 0.01f }, { 0.0f, 0.0f, -4.0f } );
	bodies_run ( bench.bodies, 2 );
	report.expect ( breaking_pieces ( game, pane ) < standing, "a second shot makes a second hole" );

	world::entity crate = bodies_solid ( game, 5.0, 3.0, 0.0, TYPES_COLLIDER_BOX, true );
	lathe::rigid_body_3d* rigid = world::cells_edit < lathe::rigid_body_3d > ( game, crate, game.types.rigid_body_3d );

	rigid->mass = 2.0f;
	rigid->gravity_scale = 0.0f;
	rigid->angular_damping = 0.0f;
	bodies_run ( bench.bodies, 1 );
	breaking_shot ( game, crate, { 5.0f, 3.5f, 0.0f }, { 4.0f, 0.0f, 0.0f } );
	bodies_run ( bench.bodies, 2 );
	rigid = world::cells_edit < lathe::rigid_body_3d > ( game, crate, game.types.rigid_body_3d );
	report.close ( rigid->velocity.x, 2.0, 0.001, "4 newton seconds give 2 kg 2 m/s" );
	report.close ( rigid->angular_velocity.z, -6.0, 0.01, "and a turn, hit half a meter above the middle" );

}

void tests::breaking_tell ( world::system_context& context ) {

	breaking_teller& teller = *static_cast < breaking_teller* > ( context.record->given );

	if ( teller.told )
		return;

	teller.told = true;
	world::commands_emit ( *context.commands, teller.type, &teller.shot, sizeof ( teller.shot ) );

}

void tests::breaking_pass_on ( world::system_context& context ) {

	const breaking_teller& teller = *static_cast < const breaking_teller* > ( context.record->given );
	int32_t count = 0;
	const lathe::hit_3d* shots = reinterpret_cast < const lathe::hit_3d* > ( world::events_read ( *context.in, teller.type, count ) );

	for ( int32_t i = 0; i < count; i++ )
		world::commands_emit ( *context.commands, context.in->types.hit_3d, &shots [ i ], sizeof ( shots [ i ] ) );

}

void tests::breaking_hears_shots_of_every_phase ( check& report ) {

	const char* names [ BREAKING_TEST_PHASES ] = { "input", "before_tick", "tick", "after_tick", "frame", "draw", "before_swap", "after_swap" };

	for ( int32_t i = 0; i <= BREAKING_TEST_PHASES; i++ ) {

		bool passed_on = i == BREAKING_TEST_PHASES;
		world::phase when = passed_on ? world::phase::BEFORE_TICK : static_cast < world::phase > ( i );
		bool same_tick = !passed_on && ( when == world::phase::INPUT || when == world::phase::BEFORE_TICK );
		breaking_bench bench;
		world::world& game = bench.bodies.game;
		world::entity crate = bodies_solid ( game, 5.0, 3.0, 0.0, TYPES_COLLIDER_BOX, true );
		lathe::rigid_body_3d* rigid = world::cells_edit < lathe::rigid_body_3d > ( game, crate, game.types.rigid_body_3d );
		breaking_teller teller;
		world::system_record tells;
		world::system_record passes;
		float speeds [ 3 ] = { };
		stock::text why;

		rigid->mass = 2.0f;
		rigid->gravity_scale = 0.0f;
		rigid->linear_damping = 0.0f;
		teller.type = game.types.hit_3d;
		teller.shot.who = world::cells_entity ( crate );
		teller.shot.point = { 5.0f, 3.0f, 0.0f };
		teller.shot.impulse = { 4.0f, 0.0f, 0.0f };

		if ( passed_on ) {

			world::type_record landed = *world::types_at ( game.types, game.types.hit_3d );

			landed.name = stock::text ( "shot_landed" );
			landed.waits = false;

			if ( !report.expect ( world::types_add ( game.types, landed, teller.type, why ), why.get ( ) ) )
				return;

			passes.name = stock::text ( "pass_on" );
			passes.run = breaking_pass_on;
			passes.given = &teller;
			world::schedule_add ( bench.bodies.plan, passes );

		}

		tells.name = stock::text ( "tell" );
		tells.when = when;
		tells.run = breaking_tell;
		tells.given = &teller;
		world::schedule_add ( bench.bodies.plan, tells );

		if ( !report.expect ( world::schedule_build ( bench.bodies.plan ), bench.bodies.plan.problem.get ( ) ) )
			return;

		for ( float& speed : speeds ) {

			world::schedule_run_phase ( bench.bodies.plan, game, world::phase::INPUT, nullptr );
			bodies_run ( bench.bodies, 1 );
			speed = world::cells_edit < lathe::rigid_body_3d > ( game, crate, game.types.rigid_body_3d )->velocity.x;
			world::schedule_run_phase ( bench.bodies.plan, game, world::phase::FRAME, nullptr );
			world::schedule_run_phase ( bench.bodies.plan, game, world::phase::DRAW, nullptr );
			world::schedule_run_phase ( bench.bodies.plan, game, world::phase::BEFORE_SWAP, nullptr );
			world::schedule_run_phase ( bench.bodies.plan, game, world::phase::AFTER_SWAP, nullptr );

		}

		const char* name = passed_on ? "tick, for a shot heard from before_tick," : names [ i ];

		report.close ( speeds [ 0 ], same_tick ? 2.0 : 0.0, 0.001, stock::writer ( ).add ( "a hit told in " ).add ( name ).add ( same_tick ? " lands in the same tick" : " waits for the next tick" ).get ( ) );
		report.close ( speeds [ 1 ], 2.0, 0.001, stock::writer ( ).add ( "and one told in " ).add ( name ).add ( " has landed by then" ).get ( ) );
		report.close ( speeds [ 2 ], 2.0, 0.001, "and lands once" );

	}

}

void tests::breaking_tests ( suite& into ) {

	into.add ( "breaking_needs_a_hit_hard_enough", breaking_needs_a_hit_hard_enough );
	into.add ( "breaking_leaves_what_is_held", breaking_leaves_what_is_held );
	into.add ( "breaking_drops_what_nothing_holds", breaking_drops_what_nothing_holds );
	into.add ( "breaking_shares_out_mass_and_speed", breaking_shares_out_mass_and_speed );
	into.add ( "breaking_costs_the_hitter_only_what_it_takes", breaking_costs_the_hitter_only_what_it_takes );
	into.add ( "breaking_goes_on_with_what_is_left", breaking_goes_on_with_what_is_left );
	into.add ( "breaking_loses_pieces_while_it_lies", breaking_loses_pieces_while_it_lies );
	into.add ( "breaking_wakes_what_slept_on_it", breaking_wakes_what_slept_on_it );
	into.add ( "breaking_by_a_zone", breaking_by_a_zone );
	into.add ( "breaking_by_shots", breaking_by_shots );
	into.add ( "breaking_hears_shots_of_every_phase", breaking_hears_shots_of_every_phase );
	into.add ( "breaking_clears_its_debris", breaking_clears_its_debris );
	into.add ( "breaking_tells_the_game", breaking_tells_the_game );
	into.add ( "breaking_draws_every_piece_once", breaking_draws_every_piece_once );
	into.add ( "breaking_gives_the_same_bits_however_it_runs", breaking_gives_the_same_bits_however_it_runs );
	into.add ( "breaking_is_made_by_an_action", breaking_is_made_by_an_action );

}