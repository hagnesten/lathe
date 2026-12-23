#include "tests/passage_tests/passage_tests.h"
#include "world/cells/cells.h"
#include "world/commands/commands.h"
#include "world/layouts/rows/rows.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/passage/passage.h"
#include "world/patterns/patterns.h"
#include "world/scenes/scenes.h"
#include "world/snapshots/snapshots.h"
#include "stock/essentials/basics/basics.h"

const char* const passage_house =
	"lathe scene 1\n"
	"@1 entity\n@1 position.value 1.0 0.0 0.0\n@1 stays\n"
	"@2 entity\n@2 position.value 0.5 0.0 0.0\n@2 parent.entity @1\n@2 parent.order 0\n"
	"@3 entity\n@3 position.value 10.0 0.0 0.0\n"
	"@4 entity\n@4 position.value 2.0 0.0 0.0\n@4 stays\n@4 parent.entity @3\n@4 parent.order 0\n"
	"@5 entity\n@5 position.value 1.0 0.0 0.0\n@5 parent.entity @3\n@5 parent.order 1\n";

const char* const passage_cave =
	"lathe scene 1\n"
	"@21 entity\n@21 position.value 7.0 0.0 0.0\n"
	"@22 entity\n@22 position.value 3.0 0.0 0.0\n@22 parent.entity @21\n@22 parent.order 0\n";

void tests::passage_go ( world::world& game, const char* scene ) {

	world::command_list list;
	world::command_list* lists [ 1 ] = { &list };

	world::commands_open ( list, world::passage_find ( game, scene ) );
	world::commands_apply ( game, lists, 1 );

}

double tests::passage_across ( const world::world& game, uint64_t id ) {

	lathe::position at;

	return world::cells_read ( game, world::scenes_find ( game, id ), game.types.position, at ) ? at.value.x : -1.0;

}

void tests::passage_keeps_what_stays ( check& report ) {

	world::world game;
	world::scene_set set;
	stock::text why;

	world::world_start ( game );
	world::scenes_start ( set, 1 );

	if ( !report.expect ( world::scenes_load ( game, set, "house.scene", passage_house, stock::length ( passage_house ), why ) != SCENE_NONE, why.empty ( ) ? "a house is loaded" : why.get ( ) ) )
		return;

	world::passage_offer ( game, stock::text ( "cave.scene" ), stock::text ( passage_cave ) );

	world::entity player = world::scenes_find ( game, 1 );
	world::entity fresh = world::world_create ( game );

	passage_go ( game, "cave.scene" );
	report.expect ( world::scenes_find ( game, 1 ) == player && world::hierarchy_parent ( game, world::scenes_find ( game, 2 ) ) == player, "what stays is the same entity, with everything below it" );
	report.expect ( !world::scenes_find ( game, 3 ).valid ( ) && !world::scenes_find ( game, 5 ).valid ( ) && !world::entities_alive ( game.entities, fresh ), "the rest of the scene is gone, and so is what the game made" );
	report.expect ( !world::hierarchy_parent ( game, world::scenes_find ( game, 4 ) ).valid ( ) && passage_across ( game, 4 ) == 12.0, "one that stays under one that leaves is let go where it stood" );
	report.expect ( world::world_count ( game ) == 5 && passage_across ( game, 21 ) == 7.0 && world::hierarchy_parent ( game, world::scenes_find ( game, 22 ) ) == world::scenes_find ( game, 21 ), "and the next scene stands beside them, linked as it was saved" );

}

void tests::passage_makes_nobody_twice ( check& report ) {

	world::world game;

	world::world_start ( game );
	world::passage_offer ( game, stock::text ( "house.scene" ), stock::text ( passage_house ) );
	world::passage_offer ( game, stock::text ( "cave.scene" ), stock::text ( passage_cave ) );
	passage_go ( game, "house.scene" );

	world::entity player = world::scenes_find ( game, 1 );

	if ( !report.expect ( player.valid ( ) && world::world_count ( game ) == 5, "a scene opens in an empty world" ) )
		return;

	if ( lathe::position* at = world::cells_edit < lathe::position > ( game, player, game.types.position ) )
		at->value.x = 40.0;

	world::hierarchy_destroy_tree ( game, world::scenes_find ( game, 2 ) );
	passage_go ( game, "cave.scene" );
	passage_go ( game, "house.scene" );
	report.expect ( world::scenes_find ( game, 1 ) == player && passage_across ( game, 1 ) == 40.0, "coming back, the one that stayed is not made a second time" );
	report.expect ( !world::scenes_find ( game, 2 ).valid ( ), "nor is what it lost on the way" );
	report.expect ( world::world_count ( game ) == 4 && world::scenes_find ( game, 3 ).valid ( ) && world::scenes_find ( game, 5 ).valid ( ), "while the house itself is new" );

}

void tests::passage_is_the_same_every_time ( check& report ) {

	uint64_t hashes [ 2 ] = { };

	for ( uint64_t& hash : hashes ) {

		world::world authored;
		world::world game;

		world::world_start ( authored );
		world::world_start ( game );
		world::passage_offer ( authored, stock::text ( "house.scene" ), stock::text ( passage_house ) );
		world::passage_offer ( authored, stock::text ( "cave.scene" ), stock::text ( passage_cave ) );
		world::patterns_share ( authored, game );
		passage_go ( game, "house.scene" );
		passage_go ( game, "cave.scene" );
		passage_go ( game, "house.scene" );
		hash = world::snapshot_hash ( game );

	}

	report.expect ( hashes [ 0 ] == hashes [ 1 ] && hashes [ 0 ] != 0, "the same changes of scene make the same world" );

}

void tests::passage_leaves_the_world_when_a_scene_does_not_read ( check& report ) {

	world::world game;

	world::world_start ( game );
	world::passage_offer ( game, stock::text ( "house.scene" ), stock::text ( passage_house ) );
	world::passage_offer ( game, stock::text ( "torn.scene" ), stock::text ( "lathe scene 1\n@10 position.value 1.0\n" ) );
	passage_go ( game, "house.scene" );

	uint64_t before = world::snapshot_hash ( game );

	passage_go ( game, "torn.scene" );
	report.expect ( world::snapshot_hash ( game ) == before && game.scene_problem.find ( "torn.scene" ) >= 0, "a scene that does not read changes nothing and says why" );
	report.expect ( world::passage_find ( game, "attic.scene" ) < 0, "one that is not there is not found" );

}

void tests::passage_tests ( suite& into ) {

	into.add ( "passage_keeps_what_stays", passage_keeps_what_stays );
	into.add ( "passage_makes_nobody_twice", passage_makes_nobody_twice );
	into.add ( "passage_is_the_same_every_time", passage_is_the_same_every_time );
	into.add ( "passage_leaves_the_world_when_a_scene_does_not_read", passage_leaves_the_world_when_a_scene_does_not_read );

}