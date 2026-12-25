#include "tests/beside_tests/beside_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/passage_tests/passage_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "tests/ship_tests/ship_tests.h"
#include "workshop/views/scening/scening.h"
#include "ship/bundle/bundle.h"
#include "program/running/running.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "stock/strings/paths/paths.h"
#include "world/beside/beside.h"
#include "world/commands/commands.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"
#include "world/passage/passage.h"
#include "world/queries/queries.h"
#include "world/scenes/scenes.h"
#include "world/snapshots/snapshots.h"
#include "stock/codecs/hashing/hashing.h"

const char* const beside_square =
	"lathe scene 1\n"
	"@1 entity\n@1 position.value 1.0 0.0 0.0\n@1 stays\n"
	"@2 entity\n@2 position.value 2.0 0.0 0.0\n";

const char* const beside_shop =
	"lathe scene 1\n"
	"@50 entity\n@50 position.value 1.0 0.0 0.0\n@50 parent.entity @70\n@50 parent.order 0\n"
	"@60 entity\n@60 position.value 6.0 0.0 0.0\n@60 switched_off\n"
	"@61 entity\n@61 position.value 1.0 0.0 0.0\n@61 parent.entity @60\n@61 parent.order 0\n"
	"@70 entity\n@70 position.value 7.0 0.0 0.0\n"
	"@80 entity\n@80 position.value 8.0 0.0 0.0\n";

void tests::beside_bench ( world::world& game ) {

	world::world_start ( game );
	world::passage_offer ( game, stock::text ( "square.scene" ), stock::text ( beside_square ) );
	world::passage_offer ( game, stock::text ( "shop.scene" ), stock::text ( beside_shop ) );
	world::passage_offer ( game, stock::text ( "torn.scene" ), stock::text ( "lathe scene 1\n@10 position.value 1.0\n" ) );
	passage_go ( game, "square.scene" );

}

void tests::beside_ask ( world::world& game, const char* scene, int32_t pace ) {

	world::command_list list;
	world::command_list* lists [ 1 ] = { &list };

	world::commands_beside ( list, world::passage_find ( game, scene ), pace );
	world::commands_apply ( game, lists, 1 );

}

void tests::beside_drop ( world::world& game, const char* scene ) {

	world::command_list list;
	world::command_list* lists [ 1 ] = { &list };

	world::commands_shut ( list, stock::hash_of ( stock::text ( scene ) ) );
	world::commands_apply ( game, lists, 1 );

}

int32_t tests::beside_seen ( world::world& game ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	int32_t count = 0;

	world::query_add ( all, game.types.position, world::query_access::READ );

	while ( world::query_next ( game, all, walk, chunk ) )
		count += chunk.count;

	return count;

}

void tests::beside_scenes_come_whole ( check& report ) {

	world::world game;
	uint64_t shop = stock::hash_of ( stock::text ( "shop.scene" ) );

	beside_bench ( game );
	report.expect ( world::beside_look ( game, shop ) == world::beside_state::SHUT, "a scene nobody asked for is shut" );
	beside_ask ( game, "shop.scene", 2 );

	for ( int32_t tick = 1; tick <= 2; tick++ ) {

		world::beside_step ( game );
		report.same ( world::world_count ( game ), 2 + tick * 2, "each tick places as many entities as asked" );
		report.expect ( beside_seen ( game ) == 2 && world::beside_look ( game, shop ) == world::beside_state::COMING, "and no system sees them before the scene is whole" );

	}

	world::beside_step ( game );

	world::entity counter = world::scenes_find ( game, 70 );

	report.expect ( world::beside_look ( game, shop ) == world::beside_state::OPEN && world::world_count ( game ) == 7, "then the whole scene is there" );
	report.same ( beside_seen ( game ), 5, "all of it at once, but for what was saved switched off" );
	report.expect ( counter.valid ( ) && world::hierarchy_parent ( game, world::scenes_find ( game, 50 ) ) == counter, "one placed ticks before its parent hangs below it" );
	report.expect ( world::scenes_find ( game, 2 ).valid ( ) && game.scenes_ready.empty ( ), "the first scene is still open, and nothing is kept once the second is" );

}

void tests::beside_scenes_go_alone ( check& report ) {

	world::world game;

	beside_bench ( game );
	beside_ask ( game, "shop.scene", 0 );
	world::beside_step ( game );

	world::entity player = world::scenes_find ( game, 1 );

	if ( !report.expect ( world::world_count ( game ) == 7 && player.valid ( ), "no pace places the whole scene in one tick" ) )
		return;

	world::transforms_attach ( game, player, world::scenes_find ( game, 70 ), true );
	world::transforms_attach ( game, world::scenes_find ( game, 2 ), world::scenes_find ( game, 80 ), true );
	beside_drop ( game, "shop.scene" );
	report.same ( world::world_count ( game ), 2, "a dropped scene takes its own entities with it" );
	report.expect ( world::scenes_find ( game, 1 ) == player && world::scenes_find ( game, 2 ).valid ( ) && !world::hierarchy_parent ( game, player ).valid ( ), "and lets go of what came from another" );
	beside_ask ( game, "shop.scene", 0 );
	world::beside_step ( game );
	report.same ( world::world_count ( game ), 7, "it can come again" );
	passage_go ( game, "square.scene" );
	report.expect ( world::world_count ( game ) == 2 && world::beside_look ( game, stock::hash_of ( stock::text ( "shop.scene" ) ) ) == world::beside_state::SHUT, "going to another scene shuts those beside it" );

}

void tests::beside_loading_survives_rewinding ( check& report ) {

	world::world game;
	world::world other;
	world::snapshot half;

	beside_bench ( game );
	beside_bench ( other );
	beside_ask ( game, "shop.scene", 2 );
	world::beside_step ( game );
	world::snapshot_take ( game, half );
	world::beside_step ( game );
	world::beside_step ( game );

	uint64_t whole = world::snapshot_hash ( game );

	world::snapshot_restore ( game, half );
	world::beside_step ( game );
	world::beside_step ( game );
	report.expect ( world::snapshot_hash ( game ) == whole, "rewound into the middle of loading, a scene ends the same" );
	world::snapshot_restore ( other, half );
	world::beside_step ( other );
	world::beside_step ( other );
	report.expect ( world::snapshot_hash ( other ) == whole, "and so does a game that starts from there" );

}

void tests::beside_mistakes_change_nothing ( check& report ) {

	world::world game;

	beside_bench ( game );

	uint64_t before = world::snapshot_hash ( game );

	beside_ask ( game, "torn.scene", 2 );
	world::beside_step ( game );
	report.expect ( world::snapshot_hash ( game ) == before && game.scene_problem.find ( "torn.scene" ) >= 0, "a scene that does not read changes nothing and says why" );
	beside_ask ( game, "shop.scene", 0 );
	world::beside_step ( game );
	before = world::snapshot_hash ( game );
	beside_ask ( game, "shop.scene", 0 );
	world::beside_step ( game );
	report.expect ( world::snapshot_hash ( game ) == before, "one that is open is not opened twice" );
	beside_drop ( game, "attic.scene" );
	report.expect ( world::snapshot_hash ( game ) == before, "and one that is not there is not dropped" );

}

void tests::beside_clients_follow ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;
	lathe::input idle;
	uint64_t yard = stock::hash_of ( stock::text ( "yard.scene" ) );

	rough.loss = 0.1;
	rough.jitter = 20000000ll;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a player joins over a line that loses and reorders packets" ) )
		return;

	passage_offer_both ( bench.server );
	passage_offer_both ( bench.client );

	int32_t before = passage_networked ( bench.server );

	for ( int32_t round = 0; round < 2; round++ ) {

		beside_ask ( bench.server, "yard.scene", 1 );

		for ( int32_t i = 0; i < PREDICTION_RATE * 2; i++ )
			prediction_step ( bench, idle );

		const world::entity* below = nullptr;
		world::entity shed = world::scenes_find ( bench.client, 31 );

		report.expect ( bench.player.open && world::beside_look ( bench.client, yard ) == world::beside_state::OPEN, "a client opens the scene the server opened beside the first" );
		report.same ( passage_networked ( bench.server ), before + 2, "the server has the networked entities of that scene" );
		report.same ( passage_networked ( bench.client ), before + 2, "and the client has each of them once" );
		report.expect ( shed.valid ( ) && world::hierarchy_children ( bench.client, shed, below ) == 1, "one below a plain entity of the scene hangs there" );
		report.expect ( below && !world::world_has ( bench.client, below [ 0 ], bench.client.types.resting ), "and is switched on" );
		beside_drop ( bench.server, "yard.scene" );

		if ( round == 0 )
			beside_ask ( bench.server, "yard.scene", 0 );

		for ( int32_t i = 0; i < PREDICTION_RATE * 2; i++ )
			prediction_step ( bench, idle );

		report.expect ( world::scenes_find ( bench.client, 31 ).valid ( ) == ( round == 0 ), "a scene dropped and opened again in one tick is there, and a dropped one is not" );
		report.same ( passage_networked ( bench.client ), passage_networked ( bench.server ), "with the entities the server has" );
		beside_drop ( bench.server, "yard.scene" );

	}

	passage_offer_both ( bench.server );
	world::passage_offer ( bench.server, stock::text ( "shop.scene" ), stock::text ( beside_shop ) );
	beside_ask ( bench.server, "shop.scene", 2 );

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, idle );

	report.expect ( bench.player.refused && bench.player.problem.find ( "a scene this game does not have" ) >= 0, "a client without the scene leaves and says why" );

}

void tests::beside_game_code_opens_and_drops ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	stock::text root;

	if ( !driver_prepare ( "beside_game_code_opens_and_drops", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void visit ( const lathe::tick& now, lathe::commands make ) {\n"
		"\tif ( now.number == 2 && make.look_scene ( \"scenes/shop.scene\" ) == lathe::scene_state::SHUT && !make.drop_scene ( \"scenes/shop.scene\" ) )\n"
		"\t\tmake.add_scene ( \"scenes/shop.scene\", 2 );\n"
		"\tif ( now.number == 3 && make.look_scene ( \"scenes/shop.scene\" ) == lathe::scene_state::COMING && !make.add_scene ( \"scenes/shop.scene\" ) )\n"
		"\t\tmake.add_scene ( \"scenes/cave.scene\" );\n"
		"\tif ( now.number == 20 && make.look_scene ( \"scenes/shop.scene\" ) == lathe::scene_state::OPEN )\n"
		"\t\tmake.drop_scene ( \"scenes/cave.scene\" );\n"
		"}\n"
		"}\n";

	os::folder_create ( module );
	os::folder_create ( stock::path_join ( root, "scenes" ) );
	build_write ( module, "game.h", driver_header ( ) );
	build_write ( module, "game.cpp", code );
	build_write ( root, "scenes/shop.scene", beside_shop );
	build_write ( root, "scenes/cave.scene", "lathe scene 1\n@21 entity\n@21 position.value 7.0 0.0 0.0\n" );
	build_write ( root, "level.scene", beside_square );
	os::program_path ( asked.program );
	asked.name = stock::text ( "Visits" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.content = root;
	asked.out = stock::path_join ( root, "Visits" );
	asked.build = stock::path_join ( root, "objects" );

	ship::ship_result made;

	if ( report.expect ( ship::ship_make ( asked, tools, made ), made.problem.get ( ) ) ) {

		ship::player_state played;
		stock::text why;

		if ( report.expect ( ship::player_open ( played, made.game, why ), why.empty ( ) ? "the shipped game opens" : why.get ( ) ) ) {

			ship::player_ticks ( played, 12, nullptr );

			const world::world& in = *played.play.in;

			report.expect ( world::scenes_find ( in, 2 ).valid ( ) && world::scenes_find ( in, 80 ).valid ( ) && world::scenes_find ( in, 21 ).valid ( ), "game code opens two scenes beside the first" );
			ship::player_ticks ( played, 24, nullptr );
			report.expect ( world::scenes_find ( in, 2 ).valid ( ) && world::scenes_find ( in, 80 ).valid ( ) && !world::scenes_find ( in, 21 ).valid ( ), "and drops the one it names" );

		}

	}

	os::folder_remove_tree ( root );

}

void tests::beside_scenes_show_in_the_hierarchy ( check& report ) {

	shell_bench bench;

	shell_bench_start ( bench );
	shell_bench_open ( bench );

	world::passage_offer ( *bench.doc.in, stock::text ( "shop.scene" ), stock::text ( beside_shop ) );
	workshop::shell_act ( bench.made, "play_start paused=true" );

	if ( !report.expect ( bench.made.play.playing, bench.made.status.get ( ) ) )
		return;

	world::world& played = *bench.made.play.in;
	stock::list < uint32_t > scenes;
	uint32_t shop = world::beside_number ( stock::hash_of ( stock::text ( "shop.scene" ) ) );
	bool coming = false;

	workshop::views_scening_open ( bench.doc, played, scenes );
	report.same ( scenes.count ( ), 1, "a game with one scene has no bars" );
	beside_ask ( played, "shop.scene", 2 );
	world::beside_step ( played );
	scenes.clear ( );
	workshop::views_scening_open ( bench.doc, played, scenes );
	report.expect ( scenes.count ( ) == 2 && scenes [ 1 ] == shop, "a scene the game opens beside it gets its own" );
	report.expect ( workshop::views_scening_title ( bench.doc, played, shop, coming ) == "shop.scene" && coming, "with its name, and that it is still coming" );

	while ( world::beside_coming ( played ) > 0 )
		world::beside_step ( played );

	report.expect ( workshop::views_scening_title ( bench.doc, played, shop, coming ) == "shop.scene" && !coming, "until it is whole" );
	workshop::shell_act ( bench.made, "play_stop" );
	scenes.clear ( );
	workshop::views_scening_open ( bench.doc, *bench.doc.in, scenes );
	report.same ( scenes.count ( ), 1, "and none is left when the game stops" );

}

void tests::beside_tests ( suite& into ) {

	into.add ( "beside_scenes_show_in_the_hierarchy", beside_scenes_show_in_the_hierarchy );

	into.add ( "beside_clients_follow", beside_clients_follow );
	into.add ( "beside_game_code_opens_and_drops", beside_game_code_opens_and_drops );

	into.add ( "beside_scenes_come_whole", beside_scenes_come_whole );
	into.add ( "beside_scenes_go_alone", beside_scenes_go_alone );
	into.add ( "beside_loading_survives_rewinding", beside_loading_survives_rewinding );
	into.add ( "beside_mistakes_change_nothing", beside_mistakes_change_nothing );

}