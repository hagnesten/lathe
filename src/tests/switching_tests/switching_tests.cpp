#include "tests/switching_tests/switching_tests.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/replication_tests/replication_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "play/bodies/bodies.h"
#include "play/session/session.h"
#include "play/tiling/tiling.h"
#include "world/cells/cells.h"
#include "world/commands/commands.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/queries/queries.h"
#include "stock/strings/writer/writer.h"

int32_t tests::switching_seen ( world::world& in, int32_t type ) {

	world::query_walk walk;
	world::query_chunk chunk;
	int32_t seen = 0;

	while ( world::query_each ( in, type, walk, chunk ) )
		seen += chunk.count;

	return seen;

}

void tests::switching_rests_whole_trees ( check& report ) {

	world::world game;

	world::world_start ( game );

	world::entity root = world::world_create ( game );
	world::entity arm = world::world_create ( game );
	world::entity hand = world::world_create ( game );
	world::entity other = world::world_create ( game );
	int32_t off = game.types.switched_off;
	int32_t rest = game.types.resting;

	world::hierarchy_set_parent ( game, arm, root, 0 );
	world::hierarchy_set_parent ( game, hand, arm, 0 );
	world::world_add ( game, root, off );
	report.expect ( world::world_has ( game, root, rest ) && world::world_has ( game, arm, rest ) && world::world_has ( game, hand, rest ) && !world::world_has ( game, other, rest ), "turning an entity off rests everything under it, and nothing else" );
	report.expect ( !world::world_has ( game, arm, off ), "without turning its children off themselves" );

	world::world_add ( game, arm, off );
	world::world_remove ( game, root, off );
	report.expect ( !world::world_has ( game, root, rest ) && world::world_has ( game, arm, rest ) && world::world_has ( game, hand, rest ), "a child that is off itself stays so when its parent is turned on" );

	world::hierarchy_set_parent ( game, hand, root, 1 );
	report.expect ( !world::world_has ( game, hand, rest ), "moving out from under what is off wakes an entity" );
	world::hierarchy_set_parent ( game, other, arm, 0 );
	report.expect ( world::world_has ( game, other, rest ), "moving under it puts one to rest" );
	world::hierarchy_set_parent ( game, other, world::entity ( ), 0 );
	report.expect ( !world::world_has ( game, other, rest ), "and leaving to stand alone wakes it" );

	world::entity made = world::world_create_with ( game, &off, 1 );

	report.expect ( world::world_has ( game, made, rest ), "one made turned off rests from the start" );

}

void tests::switching_queries_skip_what_rests ( check& report ) {

	world::world game;

	world::world_start ( game );

	int32_t type = game.types.position;
	world::entity shown = world::world_create_with ( game, &type, 1 );
	world::entity gone = world::world_create_with ( game, &type, 1 );
	world::query plain;
	world::query asking;
	world::query whole;

	whole.resting = true;
	world::query_add ( plain, type, world::query_access::READ );
	world::query_add ( asking, type, world::query_access::READ );
	world::query_add ( asking, game.types.resting, world::query_access::WITH );
	world::query_add ( whole, type, world::query_access::READ );
	report.expect ( world::query_count ( game, plain ) == 2 && world::query_count ( game, asking ) == 0, "both are found while both are on" );
	world::world_add ( game, gone, game.types.switched_off );
	report.expect ( world::query_count ( game, plain ) == 1 && switching_seen ( game, type ) == 1, "a query passes over one that is off" );
	report.expect ( world::query_count ( game, asking ) == 1 && world::query_count ( game, whole ) == 2, "unless it asks for what rests" );

	world::cells_put ( game, gone, type, lathe::position { { 3.0, 4.0, 5.0 } } );
	world::transforms_update ( game );
	report.expect ( world::transforms_world ( game, gone ).position.y == 4.0, "where it stands is still known" );
	world::world_remove ( game, gone, game.types.switched_off );

	lathe::position at;

	report.expect ( world::query_count ( game, plain ) == 2 && world::cells_read ( game, gone, type, at ) && at.value.x == 3.0, "and it comes back with the values it had" );
	report.expect ( shown.valid ( ), "beside the other" );

}

void tests::switching_is_kept_in_scenes ( check& report ) {

	world::world game;
	world::world back;
	stock::lines_writer out;
	stock::text why;

	world::world_start ( game );
	world::world_start ( back );

	world::entity root = world::world_create ( game );
	world::entity child = world::world_create ( game );

	world::hierarchy_set_parent ( game, child, root, 0 );
	world::world_add ( game, root, game.types.switched_off );
	world::scene_write ( game, out );

	stock::text letters ( out.out.get ( ), out.out.size ( ) );

	report.expect ( letters.find ( "switched_off" ) >= 0 && letters.find ( "resting" ) < 0, letters.get ( ) );
	report.expect ( world::scene_read ( back, letters.get ( ), letters.size ( ), why ), why.empty ( ) ? "the scene is read back" : why.get ( ) );

	int32_t resting = 0;

	for ( int32_t index = 0; index < back.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( back.entities, static_cast < uint32_t > ( index ) );

		resting += one.valid ( ) && world::world_has ( back, one, back.types.resting );

	}

	report.same ( resting, 2, "both rest again, though only one line says so" );

}

void tests::switching_stops_bodies_until_turned_on ( check& report ) {

	world::world authored;
	play::play_state play;
	stock::list < code::module_entry > none;

	world::world_start ( authored );

	const int32_t types [ 4 ] = { authored.types.position, authored.types.rotation, authored.types.rigid_body_3d, authored.types.collider_3d };
	world::entity ball = world::world_create_with ( authored, types, 4 );

	world::cells_put ( authored, ball, authored.types.position, lathe::position { { 0.0, 100.0, 0.0 } } );

	if ( !report.expect ( play::play_start ( play, authored, none ), "the game starts" ) )
		return;

	world::world& in = *play.in;
	double heights [ 4 ] = { };

	for ( int32_t leg = 0; leg < 4; leg++ ) {

		lathe::position at;

		world::cells_read ( in, ball, in.types.position, at );
		heights [ leg ] = at.value.y;

		if ( leg == 1 )
			world::world_add ( in, ball, in.types.switched_off );

		if ( leg == 2 )
			world::world_remove ( in, ball, in.types.switched_off );

		for ( int32_t tick = 0; tick < 20; tick++ )
			play::play_run_tick ( play, nullptr );

	}

	lathe::position last;

	world::cells_read ( in, ball, in.types.position, last );
	report.expect ( heights [ 1 ] < heights [ 0 ], "a ball falls" );
	report.expect ( heights [ 2 ] == heights [ 1 ], "hangs still while it is off" );
	report.expect ( heights [ 3 ] - last.value.y > heights [ 0 ] - heights [ 1 ], "and falls on at the speed it had" );
	play::play_stop ( play );

}

void tests::switching_takes_tile_maps_out_of_the_way ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	lathe::tile_map_2d map;
	const float from [ 3 ] = { 0.5f, 5.0f, 0.0f };
	const float down [ 3 ] = { 0.0f, -1.0f, 0.0f };

	bodies_bench_start ( bench );

	world::entity ground = world::world_create ( game );

	map.width = 1;
	map.height = 1;
	map.solid = true;
	world::cells_put ( game, ground, game.types.position, lathe::position ( ) );
	world::cells_put ( game, ground, game.types.tile_map_2d, map );
	play::tiling_set ( game, ground, 0, 0, 1 );

	auto stands = [ & ] {

		lathe::hit found;

		bodies_run ( bench, 1 );

		return play::bodies_ray ( game, true, from, down, 20.0f, 0xFFFFFFFFu, world::entity ( ), found );

	};

	report.expect ( stands ( ), "a ray meets a solid tile" );
	world::world_add ( game, ground, game.types.switched_off );
	report.expect ( !stands ( ), "nothing is met once the map is turned off while the game runs" );
	world::world_remove ( game, ground, game.types.switched_off );
	report.expect ( stands ( ), "and the tile is back when the map is turned on" );

}

void tests::switching_works_from_the_editor ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t top = workshop::journal_create ( bench.doc );
	uint64_t below = workshop::journal_create ( bench.doc );

	workshop::journal_move ( bench.doc, below, top, 0 );
	shell_bench_open ( bench );

	const world::world& in = *bench.doc.in;
	auto rests = [ & ] ( uint64_t id ) {

		return world::world_has ( in, workshop::journal_entity ( bench.doc, id ), in.types.resting );

	};

	workshop::shell_act ( made, stock::text ( stock::writer ( ).add ( "selection_set ids=@" ).natural ( top ).get ( ) ).get ( ) );
	report.expect ( workshop::shell_shortcut ( made, "Alt+Shift+A" ) && rests ( top ) && rests ( below ), "the shortcut turns the selected entity off, with what is under it" );
	workshop::journal_undo ( bench.doc );
	report.expect ( !rests ( top ) && !rests ( below ), "undo turns it on again" );
	workshop::journal_redo ( bench.doc );
	report.expect ( rests ( top ) && rests ( below ), "and redo off" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* box = nullptr;
	int32_t dim = 0;

	for ( const gui::node& node : made.ui.nodes ) {

		if ( node.kind == gui::node_kind::CHECK && !box )
			box = &node;

		dim += node.kind == gui::node_kind::SELECTABLE && node.fold != 0 && node.ink == gui::tone::TEXT_DIM;

	}

	report.expect ( dim > 0, "what rests is dim in the hierarchy" );

	if ( !report.expect ( box && !box->selected, "the inspector has a check box for it, now empty" ) )
		return;

	gui::node shown = *box;

	shell_frame_at ( made, &shown, false );
	shell_frame_at ( made, &shown, true );
	shell_frame_at ( made, &shown, false );
	report.expect ( !rests ( top ) && !rests ( below ), "clicking it turns the entity on" );

}

void tests::switching_reaches_clients ( check& report ) {

	replication_bench bench;
	net::sim_settings rough;

	rough.loss = 0.1;

	if ( !report.expect ( replication_open ( bench, &rough ), "a client joins over a line that loses packets" ) )
		return;

	world::entity door = replication_make ( bench.server, 1.0, 2.0, 3.0, -1 );
	world::entity wall = replication_make ( bench.server, 4.0, 2.0, 3.0, -1 );
	world::entity frame = world::world_create ( bench.server );
	int32_t off = bench.server.types.switched_off;
	auto run = [ & ] ( ) {

		for ( int32_t tick = 0; tick < 90; tick++ )
			replication_tick ( bench );

	};

	run ( );

	world::entity there = replication_mirror_of ( bench, door );
	world::entity beside = replication_mirror_of ( bench, wall );

	report.expect ( there.valid ( ) && beside.valid ( ) && !world::world_has ( bench.client, there, bench.client.types.resting ), "the client sees a door and a wall" );
	world::hierarchy_set_parent ( bench.server, door, frame, 0 );
	world::world_add ( bench.server, frame, off );
	run ( );
	report.expect ( replication_mirror_of ( bench, door ) == there && world::world_has ( bench.client, there, bench.client.types.resting ) && !world::world_has ( bench.client, beside, bench.client.types.resting ), "what the server turns off is off for the client, and still the same entity" );
	replication_place ( bench.server, door, 9.0, 2.0, 3.0, 0.0 );
	run ( );
	report.same ( replication_mismatches ( bench, 0.01 ), 0, "it is kept up to date while it is off" );
	world::entity late = replication_make ( bench.server, 6.0, 2.0, 3.0, -1 );

	world::world_add ( bench.server, late, off );
	run ( );
	report.expect ( replication_mirror_of ( bench, late ).valid ( ) && world::world_has ( bench.client, replication_mirror_of ( bench, late ), bench.client.types.resting ), "one that is off when the client first hears of it is off there too" );
	world::world_remove ( bench.server, frame, off );
	run ( );
	report.expect ( !world::world_has ( bench.client, there, bench.client.types.switched_off ) && !world::world_has ( bench.client, there, bench.client.types.resting ), "and on again when the server turns it on" );

}

void tests::attaching_keeps_things_in_place ( check& report ) {

	world::world game;

	world::world_start ( game );

	world::entity cart = world::world_create ( game );
	world::entity crate = world::world_create ( game );
	world::placed_transform turned;

	turned.position = { 10.0, 0.0, 0.0 };
	turned.rotation = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, 1.0f );
	turned.scale = { 2.0f, 2.0f, 2.0f };
	world::transforms_put ( game, cart, turned );
	world::cells_put ( game, crate, game.types.position, lathe::position { { 12.0, 3.0, 4.0 } } );
	report.expect ( world::transforms_attach ( game, crate, cart, true ), "a crate is attached to a cart" );

	world::placed_transform kept = world::transforms_world ( game, crate );

	report.expect ( stock::abs ( kept.position.x - 12.0 ) < 0.0001 && stock::abs ( kept.position.y - 3.0 ) < 0.0001 && stock::abs ( kept.position.z - 4.0 ) < 0.0001, "and stays where it stood" );
	report.expect ( stock::abs ( kept.scale.x - 1.0f ) < 0.0001f && stock::abs ( kept.rotation.w ) > 0.9999f, "with the turn and size it had" );
	turned.position = { 20.0, 0.0, 0.0 };
	world::transforms_put ( game, cart, turned );
	report.expect ( stock::abs ( world::transforms_world ( game, crate ).position.x - 22.0 ) < 0.0001, "it rides along when the cart moves" );
	report.expect ( world::transforms_attach ( game, crate, world::entity ( ), true ) && stock::abs ( world::transforms_world ( game, crate ).position.x - 22.0 ) < 0.0001 && !world::hierarchy_parent ( game, crate ).valid ( ), "and stays there once it is taken off" );
	world::cells_put ( game, crate, game.types.position, lathe::position { { 0.0, 1.0, 0.0 } } );
	world::transforms_attach ( game, crate, cart, false );
	report.expect ( stock::abs ( world::transforms_world ( game, crate ).position.y - 2.0 ) < 0.0001, "attached without staying, its position counts from the cart" );
	report.expect ( !world::transforms_attach ( game, cart, crate, true ), "a cart cannot be attached to its own load" );

}

void tests::attaching_works_through_commands ( check& report ) {

	world::world game;

	world::world_start ( game );

	int32_t type = game.types.position;
	world::command_list first;
	world::command_list second;

	world::commands_at ( first, 1, 0, 0 );
	world::commands_create ( first, &type, 1 );
	world::commands_at ( second, 2, 0, 0 );

	world::entity hull = world::commands_create ( second, &type, 1 );
	world::entity wheel = world::commands_create ( second, &type, 1 );

	world::commands_attach ( second, wheel, hull, true );
	world::commands_join ( first, second );

	world::command_list* lists [ 1 ] = { &first };

	world::commands_apply ( game, lists, 1 );

	world::entity root;
	int32_t held = 0;

	for ( int32_t index = 0; index < game.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( game.entities, static_cast < uint32_t > ( index ) );
		world::entity above = world::hierarchy_parent ( game, one );

		if ( above.valid ( ) ) {

			held++;
			root = above;

		}

	}

	if ( !report.expect ( world::world_count ( game ) == 3 && held == 1, "two entities made in one tick are attached in that tick" ) )
		return;

	world::commands_at ( first, 1, 0, 0 );
	world::commands_destroy ( first, root );
	world::commands_apply ( game, lists, 1 );
	report.same ( world::world_count ( game ), 1, "destroying one takes what is attached to it along" );

}

void tests::switching_tests ( suite& into ) {

	into.add ( "switching_rests_whole_trees", switching_rests_whole_trees );
	into.add ( "switching_queries_skip_what_rests", switching_queries_skip_what_rests );
	into.add ( "switching_is_kept_in_scenes", switching_is_kept_in_scenes );
	into.add ( "switching_stops_bodies_until_turned_on", switching_stops_bodies_until_turned_on );
	into.add ( "switching_takes_tile_maps_out_of_the_way", switching_takes_tile_maps_out_of_the_way );
	into.add ( "switching_works_from_the_editor", switching_works_from_the_editor );
	into.add ( "switching_reaches_clients", switching_reaches_clients );
	into.add ( "attaching_keeps_things_in_place", attaching_keeps_things_in_place );
	into.add ( "attaching_works_through_commands", attaching_works_through_commands );

}