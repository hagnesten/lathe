#include "tests/halting_tests/halting_tests.h"
#include "tests/animator_tests/animator_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "code/loader/load/load.h"
#include "os/files/folders/folders.h"
#include "play/characters/characters.h"
#include "world/cells/cells.h"
#include "world/resources/resources.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const char* tests::halting_header ( ) {

	return R"(#pragma once
#include "lathe.h"
namespace game {
struct [[lathe::event ( to_server )]] ask_pause { int32_t sender = -1; };
}
)";

}

const char* tests::halting_code ( ) {

	return R"(#include "game.h"
#define PAUSE 1u
namespace game {

[[lathe::system ( tick, always )]]
void want_pause ( const lathe::input& given, const lathe::network& net, lathe::emit < ask_pause > ask ) {

	if ( net.slot >= 0 && ( given.pressed & PAUSE ) != 0 )
		ask ( { } );

}

[[lathe::system ( tick, always )]]
void answer_pause ( lathe::events < ask_pause > asked, const lathe::network& net, lathe::flow& game ) {

	for ( const ask_pause& one : asked )
		if ( net.role == lathe::NETWORK_SERVER && one.sender == 0 )
			game.paused = game.paused == 0;

}

}
)";

}

void tests::halting_presses ( void* given, int64_t, int64_t, lathe::input& out ) {

	bool& pressed = *static_cast < bool* > ( given );

	out.pressed = pressed ? 1 : 0;
	input::moments_plain ( out );
	pressed = false;

}

bool tests::halting_paused ( const world::world& in ) {

	lathe::flow now;

	return world::cells_resource ( in, in.types.flow, now ) && now.paused != 0;

}

void tests::halting_ask ( workshop::network_play& playing, int32_t slot ) {

	bool pressed [ 2 ] = { slot == 0, slot == 1 };

	for ( int32_t t = 0; t < 32; t++ ) {

		match::hosted_tick ( *playing.served, playing.now );

		for ( int32_t i = 0; i < 2; i++ )
			net::client_side_update ( playing.guests [ i ]->session, playing.now, { &pressed [ i ], halting_presses } );

		playing.now += static_cast < int64_t > ( net::server_side_interval ( playing.served->server ) * 1.0e9 );

	}

}

void tests::halting_order ( world::system_context& context ) {

	const halting_plan& orders = *static_cast < const halting_plan* > ( context.record->given );
	int64_t now = world::schedule_tick_number ( *context.in );
	lathe::flow told;

	if ( now >= orders.from && now < orders.to )
		told = orders.flow;

	stock::bytes_copy ( world::resource_add ( *context.in, context.in->types.flow ), &told, sizeof ( lathe::flow ) );

}

void tests::halting_schedule ( world::schedule& plan, halting_plan& orders, world::phase when ) {

	world::system_record made;

	made.name = stock::writer ( ).add ( "test_orders_" ).add ( world::phase_name ( when ) ).take ( );
	made.run = halting_order;
	made.given = &orders;
	made.when = when;
	made.module = -1;
	made.always = true;
	world::schedule_add ( plan, made );

}

uint64_t tests::halting_hash ( const world::world& in, const net::net_catalog& catalog, const net::id_map& ids ) {

	stock::pack_writer all;

	for ( uint32_t net = 1; net < 64; net++ ) {

		world::entity one = net::ids_local ( ids, net );
		net::entity_state state;

		if ( !one.valid ( ) || !world::entities_alive ( in.entities, one ) )
			continue;

		net::state_read ( in, catalog, one, ids, state );
		all.varint ( net );
		net::state_encode ( all, catalog, state, nullptr );

	}

	all.finish ( );

	return stock::hash_bytes ( all.bytes.data ( ), all.bytes.count ( ) );

}

void tests::halting_seconds ( prediction_bench& bench, double seconds, double& ahead ) {

	int64_t until = bench.now + static_cast < int64_t > ( seconds * 1.0e9 );
	int64_t due = bench.now;
	int32_t looks = 0;
	lathe::input idle;

	ahead = 0.0;

	for ( ; bench.now < until; bench.now += HALTING_FRAME ) {

		for ( ; bench.now >= due; due += static_cast < int64_t > ( net::server_side_interval ( bench.authority ) * 1.0e9 ) )
			net::server_side_tick ( bench.authority, bench.now );

		net::client_side_update ( bench.player, bench.now, &idle );

		if ( until - bench.now > 1000000000ll )
			continue;

		ahead += static_cast < double > ( bench.player.tick - bench.authority.tick );
		looks++;

	}

	ahead /= looks;

}

void tests::the_ticks_that_ran_are_counted ( check& report ) {

	net::halting server;
	net::halting late;
	lathe::flow now;

	for ( int64_t tick = 1; tick <= 400; tick++ )
		net::halting_note ( server, tick, ( tick >= 100 && tick < 150 ) || tick >= 300 );

	report.expect ( net::halting_ran ( server, 99.0 ) == 99.0 && net::halting_ran ( server, 99.5 ) == 99.0 && net::halting_ran ( server, 120.0 ) == 99.0, "a game that stands still from tick 100 has run 99 ticks until it goes on" );
	report.expect ( net::halting_ran ( server, 149.0 ) == 99.0 && net::halting_ran ( server, 149.5 ) == 99.5 && net::halting_ran ( server, 200.0 ) == 150.0, "ticks 100 to 149 are left out of every later count" );
	report.expect ( net::halting_ran ( server, 299.0 ) == 249.0 && net::halting_ran ( server, 400.0 ) == 249.0, "and so are those of a second pause" );

	stock::pack_writer out;
	net::halt last;

	now.paused = 1;
	now.speed = 0.5f;

	uint32_t facts = net::halting_write ( server, now, 400, out );

	out.finish ( );

	stock::pack_reader in ( out.bytes.data ( ), out.bytes.count ( ) );
	lathe::flow heard;

	if ( !report.expect ( net::halting_read ( in, facts, 400, heard, last ), "a snapshot tells of the last pause" ) )
		return;

	net::halting_take ( late, last );
	report.expect ( heard.paused == 1 && heard.speed == 0.5f && net::halting_ran ( late, 400.0 ) == 249.0 && net::halting_ran ( late, 299.0 ) == 249.0, "so a player who joins now counts the same, without having seen the first" );
	out.clear ( );
	facts = net::halting_write ( server, lathe::flow ( ), 140, out );
	out.finish ( );

	stock::pack_reader early ( out.bytes.data ( ), out.bytes.count ( ) );

	report.expect ( net::halting_read ( early, facts, 140, heard, last ) && last.from == 100 && last.to == 0 && last.before == 0, "and someone who watches with a delay is told nothing of what comes" );
	report.expect ( heard.paused == 0 && heard.speed == 1.0f, "a game at its own speed says no more" );

}

void tests::damaged_pauses_are_refused ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 1911 );
	int32_t wrong = 0;
	int32_t taken = 0;

	for ( int32_t i = 0; i < 20000; i++ ) {

		uint8_t bytes [ 24 ];
		lathe::flow now;
		net::halt last;
		int64_t tick = static_cast < int64_t > ( stock::random_below ( dice, 300 ) );

		for ( uint8_t& one : bytes )
			one = static_cast < uint8_t > ( stock::random_below ( dice, 256 ) );

		stock::pack_reader in ( bytes, static_cast < int32_t > ( stock::random_below ( dice, 25 ) ) );

		if ( !net::halting_read ( in, stock::random_below ( dice, 16 ), tick, now, last ) || last.from == 0 )
			continue;

		taken++;
		wrong += last.from < 1 || last.from > tick || ( last.to != 0 && ( last.to <= last.from || last.to > tick ) ) || last.before < 0 || last.before >= last.from ? 1 : 0;

	}

	report.expect ( taken > 100, "some random bytes read as a pause" );
	report.same ( wrong, 0, "and none of them as one that began before the first tick, ends before it began or lies ahead" );

}

void tests::a_pause_online_holds_every_player ( check& report ) {

	acting_bench bench;
	prediction_bench& duel = bench.duel;
	net::sim_settings rough;
	halting_plan orders;
	lathe::input given;

	orders.from = PREDICTION_RATE * 6;
	orders.to = PREDICTION_RATE * 11;
	orders.flow.paused = 1;
	halting_schedule ( duel.server_plan, orders, world::phase::AFTER_TICK );
	rough.delay = 40000000ll;
	rough.jitter = 10000000ll;
	rough.loss = 0.05f;
	rough.seed = 1911;

	if ( !acting_open ( report, bench, &rough ) ) {

		acting_close ( bench );

		return;

	}

	animation::animator_input input;
	world::world& in = duel.server;

	play::characters_input_read ( in, world::world_read ( in, bench.hero, in.types.animator_3d ), input );
	animation::animators_value_set ( input, animation::machines_key ( "speed" ), 1.4f );
	play::characters_input_write ( in, bench.hero, input );
	prediction_target ( duel, 0.0, 12.0, 3.0f, 4.0f );
	given.move = { 0.5f, 1.0f };

	int32_t sent = 0;
	int64_t snapshots = 0;
	double stood [ 3 ] = { };
	double stands [ 3 ] = { };
	uint64_t here = 0;
	uint64_t there = 0;
	int64_t corrections = 0;
	int64_t jumps = duel.player.snaps + duel.player.resyncs;

	while ( duel.authority.tick < orders.to ) {

		int64_t before = duel.authority.snapshots;

		prediction_step ( duel, given );

		if ( duel.authority.tick == orders.from )
			prediction_place ( in, duel.avatar, stood );

		if ( duel.authority.tick == orders.from + PREDICTION_RATE )
			corrections = duel.player.corrections;

		if ( duel.authority.tick <= orders.from + PREDICTION_RATE )
			continue;

		sent += duel.authority.replicas.viewers [ duel.player.slot ].last_entities;
		snapshots += duel.authority.snapshots - before;

	}

	prediction_place ( in, duel.avatar, stands );
	here = halting_hash ( in, duel.authority.replicas.catalog, duel.authority.replicas.ids );
	there = halting_hash ( duel.client, duel.player.replicas.catalog, duel.player.replicas.ids );
	report.expect ( stands [ 0 ] == stood [ 0 ] && stands [ 2 ] == stood [ 2 ] && stood [ 2 ] > 1.0, "a player who keeps walking stands still while the server's game is paused" );
	report.expect ( here == there, "and everything the server sends is the same on both computers" );
	report.same ( snapshots, orders.to - orders.from - PREDICTION_RATE, "snapshots go on for the length of the pause" );
	report.same ( sent, 0, "but nothing in them is sent again, not even a character in the middle of a step" );
	report.same ( duel.player.corrections, corrections, "and the player guesses the pause right" );

	for ( int32_t i = 0; i < PREDICTION_RATE * 2; i++ )
		prediction_step ( duel, given );

	given = lathe::input ( );

	for ( int32_t i = 0; i < PREDICTION_RATE * 3; i++ )
		prediction_step ( duel, given );

	double seen [ 3 ] = { };

	prediction_place ( in, duel.avatar, stands );
	prediction_place ( duel.client, net::client_side_owned ( duel.player ), seen );
	report.expect ( stands [ 2 ] > stood [ 2 ] + 5.0 && stock::abs ( stands [ 2 ] - seen [ 2 ] ) < 0.005 && stock::abs ( stands [ 0 ] - seen [ 0 ] ) < 0.005, stock::writer ( ).add ( "afterwards the player walks on, to the same place on both: " ).fixed ( stands [ 2 ], 3 ).add ( " and " ).fixed ( seen [ 2 ], 3 ).get ( ) );
	report.same ( duel.player.snaps + duel.player.resyncs, jumps, "without a jump" );
	acting_close ( bench );

}

void tests::a_player_who_pauses_alone_changes_nothing ( check& report ) {

	uint64_t hashes [ 2 ] = { };
	int64_t corrections [ 2 ] = { };

	for ( int32_t round = 0; round < 2; round++ ) {

		prediction_bench bench;
		net::sim_settings rough;
		halting_plan orders [ 3 ];
		const world::phase phases [ 3 ] = { world::phase::INPUT, world::phase::BEFORE_TICK, world::phase::AFTER_TICK };
		lathe::input given;
		lathe::flow left;

		rough.delay = 40000000ll;
		rough.jitter = 10000000ll;
		rough.loss = 0.05f;
		rough.seed = 1911;

		for ( int32_t i = 0; i < 3 && round == 1; i++ ) {

			orders [ i ].to = PREDICTION_RATE * 100;
			orders [ i ].flow.paused = 1;
			orders [ i ].flow.speed = 0.1f;
			halting_schedule ( bench.client_plan, orders [ i ], phases [ i ] );

		}

		if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "the player joins" ) )
			return;

		given.move = { 0.5f, 1.0f };

		for ( int32_t i = 0; i < PREDICTION_RATE * 5; i++ )
			prediction_step ( bench, given );

		world::cells_resource ( bench.client, bench.client.types.flow, left );
		report.expect ( left.paused == 0 && left.speed == 1.0f, "the player's game runs as the server's does" );
		hashes [ round ] = halting_hash ( bench.client, bench.player.replicas.catalog, bench.player.replicas.ids );
		corrections [ round ] = bench.player.corrections;

	}

	report.expect ( hashes [ 0 ] == hashes [ 1 ], "a player whose own code pauses and slows the game walks exactly as one whose code does not" );
	report.same ( corrections [ 1 ], corrections [ 0 ], "and is corrected no more often" );

}

void tests::players_follow_the_speed_of_the_server ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;
	halting_plan orders;
	double before = 0.0;
	double after = 0.0;

	rough.delay = 60000000ll;
	rough.seed = 1911;
	orders.flow.speed = 0.5f;
	halting_schedule ( bench.server_plan, orders, world::phase::AFTER_TICK );

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "the player joins" ) )
		return;

	halting_seconds ( bench, 4.0, before );

	int64_t missing = bench.authority.seats [ bench.player.slot ].missing;
	int64_t began = bench.authority.tick;

	orders.from = began + 1;
	orders.to = began + 321;
	halting_seconds ( bench, 10.0, after );
	report.expect ( stock::abs ( bench.authority.tick - began - 320 ) <= 1, stock::writer ( ).add ( "at half speed the server runs 320 of 640 ticks in ten seconds: " ).number ( bench.authority.tick - began ).get ( ) );
	report.expect ( bench.player.slack >= bench.player.settings.lead - 1 && bench.player.slack <= bench.player.settings.lead + 3, stock::writer ( ).add ( "the player's input still arrives a few ticks early: " ).number ( bench.player.slack ).get ( ) );

	int64_t late = bench.authority.seats [ bench.player.slot ].missing - missing;

	report.expect ( late == 0, stock::writer ( ).add ( "no input comes late for it: " ).number ( late ).get ( ) );
	halting_seconds ( bench, 2.0, after );
	report.expect ( stock::abs ( after - before ) <= 1.0, stock::writer ( ).add ( "and within a second of going back to full speed is as far ahead as before: " ).fixed ( after, 1 ).get ( ) );
	report.same ( bench.player.resyncs + bench.player.snaps, 0, "without a jump" );

}

void tests::a_player_asks_and_the_server_pauses ( check& report ) {

	code::toolset tools;
	code::loaded_module loaded;
	code::build_request asked;
	code::build_result made;
	stock::text sdk;
	stock::text root;
	stock::text why;

	if ( !driver_prepare ( "a_player_asks_and_the_server_pauses", tools, sdk, root ) )
		return;

	build_write ( root, "game.h", halting_header ( ) );
	build_write ( root, "game.cpp", halting_code ( ) );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game.h" ) );
	asked.sources.push ( stock::path_join ( root, "game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;
	asked.debug_info = false;

	bool built = code::build_module ( tools, asked, made ) && code::load_module ( made.library, 1, loaded, why );

	for ( int32_t together = 0; together < 2 && report.expect ( built, "the manual's code builds" ); together++ ) {

		world::world authored;
		workshop::network_play playing;
		workshop::network_setup setup;
		stock::list < code::module_entry > modules;

		world::world_start ( authored );
		modules.push ( loaded.entry );
		setup.rules.together = together;

		if ( !report.expect ( workshop::networking_begin ( playing, authored, modules, setup, why ), why.get ( ) ) )
			break;

		const world::world& server = *playing.served->play.in;
		const world::world& first = *playing.guests [ 0 ]->play->in;
		const world::world& second = *playing.guests [ 1 ]->play->in;

		halting_ask ( playing, -1 );
		halting_ask ( playing, 1 );
		report.expect ( !halting_paused ( server ) && !halting_paused ( first ) && !halting_paused ( second ), "a player who may not pause asks for nothing" );
		halting_ask ( playing, 0 );
		report.expect ( halting_paused ( server ) && halting_paused ( first ) && halting_paused ( second ), "the first player pauses the game for both" );
		halting_ask ( playing, 0 );
		report.expect ( !halting_paused ( server ) && !halting_paused ( first ) && !halting_paused ( second ), "and lets it go on" );
		workshop::networking_end ( playing );

	}

	code::load_release ( loaded );
	os::folder_remove_tree ( root );

}

void tests::halting_tests ( suite& into ) {

	into.add ( "the_ticks_that_ran_are_counted", the_ticks_that_ran_are_counted );
	into.add ( "damaged_pauses_are_refused", damaged_pauses_are_refused );
	into.add ( "a_pause_online_holds_every_player", a_pause_online_holds_every_player );
	into.add ( "a_player_who_pauses_alone_changes_nothing", a_player_who_pauses_alone_changes_nothing );
	into.add ( "players_follow_the_speed_of_the_server", players_follow_the_speed_of_the_server );
	into.add ( "a_player_asks_and_the_server_pauses", a_player_asks_and_the_server_pauses );

}