#include "tests/passage_tests/passage_tests.h"
#include "tests/online_tests/online_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "world/queries/queries.h"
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

const char* const passage_yard =
	"lathe scene 1\n"
	"@31 entity\n@31 position.value 4.0 0.0 0.0\n"
	"@32 entity\n@32 position.value 1.0 0.0 0.0\n@32 net_entity.owner -1\n@32 parent.entity @31\n@32 parent.order 0\n"
	"@33 entity\n@33 position.value 20.0 0.0 0.0\n@33 net_entity.owner -1\n";

int32_t tests::passage_networked ( world::world& in ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	int32_t count = 0;

	all.resting = true;
	world::query_add ( all, in.types.net_entity, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) )
		count += chunk.count;

	return count;

}

void tests::passage_offer_both ( world::world& game ) {

	world::passage_offer ( game, stock::text ( "cave.scene" ), stock::text ( passage_cave ) );
	world::passage_offer ( game, stock::text ( "yard.scene" ), stock::text ( passage_yard ) );

}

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

void tests::passage_brings_clients_along ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;
	lathe::input idle;

	rough.loss = 0.1;
	rough.jitter = 20000000ll;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a player joins over a line that loses and reorders packets" ) )
		return;

	passage_offer_both ( bench.server );
	passage_offer_both ( bench.client );
	world::world_add ( bench.server, bench.avatar, bench.server.types.stays );
	prediction_target ( bench, 5.0, 5.0, 0.0f, 1.0f );

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, idle );

	world::entity mine = net::client_side_owned ( bench.player );

	report.same ( passage_networked ( bench.client ), 2, "the player and a target stand in the first scene" );

	const char* scenes [ 3 ] = { "yard.scene", "cave.scene", "yard.scene" };

	for ( const char* scene : scenes ) {

		bool yard = scene [ 0 ] == 'y';

		passage_go ( bench.server, scene );

		for ( int32_t i = 0; i < PREDICTION_RATE * 2; i++ )
			prediction_step ( bench, idle );

		report.expect ( net::client_side_owned ( bench.player ) == mine && bench.player.open, "the player's own entity comes along, the same one as before" );
		report.same ( passage_networked ( bench.client ), passage_networked ( bench.server ), "what the server has is there once" );
		report.expect ( world::scenes_find ( bench.client, 31 ).valid ( ) == yard && world::scenes_find ( bench.client, 21 ).valid ( ) != yard, "the rest of the scene is the one the server went to" );

	}

	const world::entity* below = nullptr;
	world::entity shed = world::scenes_find ( bench.client, 31 );

	report.expect ( shed.valid ( ) && world::hierarchy_children ( bench.client, shed, below ) == 1, "a networked entity below a plain one hangs there again" );

}

void tests::passage_is_told_to_who_joins_later ( check& report ) {

	prediction_bench bench;
	lathe::input idle;

	passage_offer_both ( bench.server );
	passage_offer_both ( bench.client );

	if ( !report.expect ( prediction_open ( bench, nullptr, 2.0 ), "a game is hosted" ) )
		return;

	world::world_add ( bench.server, bench.avatar, bench.server.types.stays );
	passage_go ( bench.server, "yard.scene" );

	for ( int32_t i = 0; i < 8; i++ )
		prediction_step ( bench, idle );

	world::world late;
	world::schedule plan;
	net::client_side second;
	net::client_settings joining;
	stock::text why;

	world::world_start ( late );
	prediction_types ( late );
	passage_offer_both ( late );
	joining.link.seed = 503;

	if ( !report.expect ( net::client_side_open ( second, late, plan, joining, net::endpoint_address ( bench.authority.link ), &bench.hub, bench.now, why ), why.empty ( ) ? "a second player joins" : why.get ( ) ) )
		return;

	for ( int32_t i = 0; i < PREDICTION_RATE * 2; i++ ) {

		prediction_step ( bench, idle );
		net::client_side_update ( second, bench.now, &idle );

	}

	report.expect ( second.welcomed && world::scenes_find ( late, 31 ).valid ( ), "who joins after the change comes into the scene that is played" );
	report.same ( passage_networked ( late ), passage_networked ( bench.server ), "with what the server has in it" );

}

void tests::passage_a_client_without_the_scene_leaves ( check& report ) {

	prediction_bench bench;
	lathe::input idle;

	if ( !report.expect ( prediction_open ( bench, nullptr, 2.0 ), "a player joins without the next scene" ) )
		return;

	passage_offer_both ( bench.server );
	passage_go ( bench.server, "cave.scene" );

	for ( int32_t i = 0; i < 16; i++ )
		prediction_step ( bench, idle );

	report.expect ( bench.player.refused && bench.player.problem.find ( "a scene this game does not have" ) >= 0, "and leaves the game with the reason, instead of playing on in the wrong one" );

}

void tests::passage_go_along ( world::world& game, const char* scene ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	stock::list < world::entity > players;

	world::query_add ( all, game.types.net_input, world::query_access::READ );

	while ( world::query_next ( game, all, walk, chunk ) )
		players.add ( chunk.ids, chunk.count );

	for ( world::entity one : players )
		world::world_add ( game, one, game.types.stays );

	passage_go ( game, scene );

}

void tests::passage_reaches_late_watchers ( check& report ) {

	world::world scenes;
	online_bench host;
	online_bench guest;
	online_bench* both [ 2 ] = { &host, &guest };
	int64_t now = 1000000000ll;

	world::world_start ( scenes );
	passage_offer_both ( scenes );
	host.game.game.authored = &scenes;
	guest.game.game.authored = &scenes;

	if ( !host.open ( report ) || !guest.open ( report ) )
		return;

	host.game.game.rules.players = 1.0;
	host.game.game.rules.watchers = 1.0;
	host.game.game.rules.late = 1.0;
	host.host ( both, 2, now, nullptr );
	guest.ask ( lathe::online_act::WATCH, host.door ( ), nullptr );
	online_steps ( both, 2, now, 600 );

	if ( !report.expect ( host.game.playing && guest.game.playing, "one plays and one watches a second behind" ) )
		return;

	passage_go_along ( *host.game.served->play.in, "yard.scene" );
	online_steps ( both, 2, now, 100 );
	report.expect ( world::scenes_find ( *host.game.player->play->in, 31 ).valid ( ), "the player is in the next scene at once" );
	report.expect ( !world::scenes_find ( *guest.game.player->play->in, 31 ).valid ( ), "the watcher still sees the scene before it" );
	online_steps ( both, 2, now, 300 );
	report.expect ( world::scenes_find ( *guest.game.player->play->in, 31 ).valid ( ), "and goes along when the delayed game does" );
	report.same ( passage_networked ( *guest.game.player->play->in ), passage_networked ( *host.game.served->play.in ), "with what the server has in it" );

}

void tests::passage_goes_with_the_next_host ( check& report ) {

	world::world scenes;
	online_bench host;
	online_bench heir;
	online_bench other;
	online_bench* three [ 3 ] = { &host, &heir, &other };
	int64_t now = 1000000000ll;

	world::world_start ( scenes );
	passage_offer_both ( scenes );

	for ( online_bench* one : three )
		one->game.game.authored = &scenes;

	if ( !online_three ( report, three, now ) )
		return;

	passage_go_along ( *host.game.served->play.in, "yard.scene" );
	online_steps ( three, 3, now, 600 );
	report.expect ( world::scenes_find ( *other.game.player->play->in, 31 ).valid ( ), "three players go to the next scene" );
	host.ask ( lathe::online_act::LEAVE, stock::text ( ), nullptr );
	online_steps ( three, 3, now, 200 );

	if ( !report.expect ( heir.game.served && heir.game.playing && other.game.playing, "the host leaves and the next one takes over" ) )
		return;

	report.expect ( world::scenes_find ( *heir.game.served->play.in, 31 ).valid ( ), "its server is in the scene the game had gone to" );
	report.expect ( world::scenes_find ( *heir.game.player->play->in, 31 ).valid ( ) && world::scenes_find ( *other.game.player->play->in, 31 ).valid ( ), "and so are both players who are left" );

}

void tests::passage_tests ( suite& into ) {

	into.add ( "passage_reaches_late_watchers", passage_reaches_late_watchers );
	into.add ( "passage_goes_with_the_next_host", passage_goes_with_the_next_host );

	into.add ( "passage_brings_clients_along", passage_brings_clients_along );
	into.add ( "passage_is_told_to_who_joins_later", passage_is_told_to_who_joins_later );
	into.add ( "passage_a_client_without_the_scene_leaves", passage_a_client_without_the_scene_leaves );

	into.add ( "passage_keeps_what_stays", passage_keeps_what_stays );
	into.add ( "passage_makes_nobody_twice", passage_makes_nobody_twice );
	into.add ( "passage_is_the_same_every_time", passage_is_the_same_every_time );
	into.add ( "passage_leaves_the_world_when_a_scene_does_not_read", passage_leaves_the_world_when_a_scene_does_not_read );

}