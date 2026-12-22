#include "tests/evenness_tests/evenness_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "code/loader/load/load.h"
#include "jobs/pool/pool.h"
#include "os/files/folders/folders.h"
#include "world/queries/queries.h"
#include "world/snapshots/snapshots.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const char* tests::evenness_header ( ) {

	return R"(#pragma once
#include "lathe.h"
namespace game {
struct [[lathe::component ( replicated )]] fighter { int32_t health = 60; int32_t wins = 0; };
struct [[lathe::component]] pebble { float speed = 1.0f; };
struct [[lathe::component]] ember { float heat = 0.0f; };
struct [[lathe::resource]] tally { double heat = 0.0; int32_t pebbles = 0; bool scattered = false; bool spare [ 3 ] = { }; };
struct [[lathe::resource]] crowd { double near = 0.0; };
struct [[lathe::event]] clang { int32_t by = -1; };
}
)";

}

const char* tests::evenness_code ( ) {

	return R"(#include "game.h"
namespace game {

[[lathe::system ( tick )]]
void scatter ( tally& count, lathe::commands make, lathe::random dice ) {
	if ( count.scattered )
		return;
	lathe::random_stream drawn = dice.start ( );
	count.scattered = true;
	for ( int32_t i = 0; i < 3000; i++ ) {
		lathe::entity made = make.create < lathe::position, lathe::scale, pebble, ember > ( );
		pebble one;
		one.speed = drawn.between ( 0.5f, 2.0f );
		make.set < pebble > ( made, one );
	}
}

[[lathe::system ( tick )]]
void arrive ( lathe::events < lathe::net_peer > peers, lathe::query < const fighter&, const lathe::net_entity& > players, const lathe::network& net, lathe::commands make, lathe::seats who ) {
	for ( const lathe::net_peer& one : peers ) {
		if ( net.role != lathe::NETWORK_SERVER )
			continue;
		if ( !one.joined ) {
			for ( auto walk = players.begin ( ); walk != players.end ( ); ++walk ) {
				auto [ me, tag ] = *walk;
				if ( tag.owner == one.slot )
					make.destroy ( walk.id ( ) );
			}
			continue;
		}
		lathe::entity made = make.create < lathe::position, lathe::net_entity, lathe::net_input, fighter, lathe::collider_3d > ( );
		lathe::position place;
		lathe::net_entity tag;
		place.value = { one.slot * 4.0, 0.0, one.slot * 3.0 };
		tag.owner = one.slot;
		make.set < lathe::position > ( made, place );
		make.set < lathe::net_entity > ( made, tag );
		who.allow ( one.slot, "mark", one.slot == 0 );
	}
}

[[lathe::system ( tick, ahead, after ( arrive ) )]]
void walk ( lathe::query < lathe::position&, const lathe::net_input&, const fighter& > players, const lathe::tick& now ) {
	for ( auto [ at, given, me ] : players )
		for ( lathe::stretch part : lathe::stretches ( given, now.step ) ) {
			at.value.x += static_cast < double > ( part.move.x * 5.0f * part.seconds );
			at.value.z += static_cast < double > ( part.move.y * 5.0f * part.seconds );
		}
}

[[lathe::system ( tick, after ( walk ) )]]
void fire ( lathe::query < const lathe::position&, const lathe::net_input&, fighter& > players, const lathe::network& net, const lathe::tick& now, lathe::rays seen, lathe::emit < clang > tell, lathe::query < const lathe::net_entity& > tags ) {
	for ( auto shooter = players.begin ( ); shooter != players.end ( ); ++shooter ) {
		auto [ at, given, me ] = *shooter;
		for ( lathe::stretch part : lathe::stretches ( given, now.step ) ) {
			if ( ( part.pressed & 1u ) == 0 )
				continue;
			lathe::vector3 eye = { static_cast < float > ( at.value.x ), static_cast < float > ( at.value.y ), static_cast < float > ( at.value.z ) };
			lathe::vector3 way = { lathe::sin ( part.aim.x ) * lathe::cos ( part.aim.y ), lathe::sin ( part.aim.y ), lathe::cos ( part.aim.x ) * lathe::cos ( part.aim.y ) };
			lathe::hit found;
			if ( !seen.cast_3d_seen_by ( shooter.id ( ), eye, way, 80.0f, found, 0xFFFFFFFFu, lathe::entity ( ), part.from ) )
				continue;
			clang made;
			for ( auto tag = tags.begin ( ); tag != tags.end ( ); ++tag ) {
				auto [ mine ] = *tag;
				if ( tag.id ( ) == shooter.id ( ) )
					made.by = mine.owner;
			}
			tell ( made );
			if ( net.role != lathe::NETWORK_SERVER )
				continue;
			for ( auto other = players.begin ( ); other != players.end ( ); ++other ) {
				auto [ there, theirs, them ] = *other;
				if ( !( other.id ( ) == found.what ) )
					continue;
				them.health -= 20;
				if ( them.health > 0 )
					continue;
				them.health = 60;
				me.wins++;
			}
		}
	}
}

[[lathe::system ( tick, after ( walk ) )]]
void gather ( lathe::query < const pebble& > stones, lathe::query < const lathe::position&, const lathe::net_entity& > players, crowd& seen ) {
	seen.near = 0.0;
	for ( auto [ one ] : stones )
		for ( auto [ at, tag ] : players )
			seen.near += at.value.x * static_cast < double > ( one.speed ) + at.value.z;
}

[[lathe::system ( tick, parallel, after ( fire, gather ) )]]
void drift ( lathe::query < lathe::position&, const pebble& > stones, const lathe::tick& now, lathe::random dice, lathe::commands make ) {
	for ( auto walk = stones.begin ( ); walk != stones.end ( ); ++walk ) {
		auto [ at, one ] = *walk;
		lathe::random_stream drawn = dice.start ( walk.id ( ) );
		at.value.x += static_cast < double > ( one.speed * drawn.between ( -1.0f, 1.0f ) ) * now.step;
		at.value.y += static_cast < double > ( one.speed ) * now.step;
		if ( drawn.below ( 400 ) == 0 )
			make.destroy ( walk.id ( ) );
		if ( drawn.below ( 400 ) != 0 )
			continue;
		lathe::entity made = make.create < lathe::position, lathe::scale, pebble, ember > ( );
		pebble own;
		own.speed = one.speed * 0.5f + drawn.unit ( );
		make.set < pebble > ( made, own );
	}
}

[[lathe::system ( tick, parallel, after ( drift ) )]]
void warm ( lathe::query < ember&, const lathe::position& > embers ) {
	for ( auto [ one, at ] : embers )
		one.heat = one.heat * 0.9f + static_cast < float > ( at.value.x * 0.1 );
}

[[lathe::system ( tick, parallel, after ( drift ) )]]
void grow ( lathe::query < lathe::scale&, const pebble& > stones, const lathe::tick& now ) {
	for ( auto [ size, one ] : stones )
		size.value.x += one.speed * static_cast < float > ( now.step );
}

[[lathe::system ( tick, after ( warm ) )]]
void add_up ( lathe::query < const ember& > embers, tally& count ) {
	count.heat = 0.0;
	count.pebbles = 0;
	for ( auto [ one ] : embers ) {
		count.heat += static_cast < double > ( one.heat );
		count.pebbles++;
	}
}

[[lathe::system ( after_tick )]]
void ring ( lathe::events < clang > heard, lathe::sounds noise, lathe::random dice, lathe::seats who, lathe::replay tape ) {
	lathe::random_stream drawn = dice.start ( );
	for ( const clang& one : heard ) {
		noise.play ( "clang", drawn.unit ( ) );
		if ( who.allowed ( one.by, "mark" ) )
			tape.mark ( "hit" );
	}
}

[[lathe::system ( after_tick )]]
void hum ( const tally& count, const lathe::tick& now, lathe::sounds noise ) {
	if ( now.number % 16 == 0 )
		noise.play ( "hum", 0.5f, 1.0f + static_cast < float > ( count.pebbles % 7 ) );
}

[[lathe::system ( tick, after ( arrive ) )]]
void show_out ( const lathe::tick& now, const lathe::network& net, lathe::seats who ) {
	if ( net.role == lathe::NETWORK_SERVER && now.number == 512 )
		who.remove ( 2 );
}

}
)";

}

bool tests::evenness_aim ( const evenness_hand& hand, lathe::vector2& out ) {

	world::world& in = *hand.player->play->in;
	world::entity own = net::client_side_owned ( hand.player->session );
	double self [ 3 ] = { };
	double nearest = 0.0;
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	if ( !own.valid ( ) || !world::world_has ( in, own, in.types.position ) )
		return false;

	stock::bytes_copy ( self, world::world_read ( in, own, in.types.position ), 24 );
	world::query_add ( all, world::types_find ( in.types, "game::fighter" ), world::query_access::READ );
	world::query_add ( all, in.types.position, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		const double* places = reinterpret_cast < const double* > ( chunk.arrays [ 1 ] );

		for ( int32_t i = 0; i < chunk.count; i++ ) {

			double x = places [ i * 3 ] - self [ 0 ];
			double z = places [ i * 3 + 2 ] - self [ 2 ];
			double far = x * x + z * z;

			if ( far == 0.0 || ( nearest > 0.0 && far >= nearest ) )
				continue;

			nearest = far;
			out.x = static_cast < float > ( stock::atan2 ( x, z ) );

		}

	}

	return nearest > 0.0;

}

void tests::evenness_sample ( void* given, int64_t, int64_t, lathe::input& out ) {

	evenness_hand& hand = *static_cast < evenness_hand* > ( given );
	play::play_state& play = *hand.player->play;
	int64_t tick = play.ticks++;

	out.start_move = hand.move;
	out.start_aim = hand.aim;
	hand.move = { ( tick / 40 + hand.slot ) % 2 == 0 ? 1.0f : -1.0f, ( tick / 56 ) % 2 == 0 ? 0.5f : -0.5f };

	if ( evenness_aim ( hand, hand.aim ) && ( tick + hand.slot * 5 ) % 12 == 0 ) {

		out.event_count = 2;
		out.events [ 0 ] = { 0u, 1u, EVENNESS_PRESS, hand.move, hand.aim };
		out.events [ 1 ] = { 0u, 0u, EVENNESS_RELEASE, hand.move, hand.aim };
		out.pressed = 1;

	}

	out.move = hand.move;
	out.aim = hand.aim;
	play::hearing_begin ( play.hearing, play.ticks, play::hearing_moment::TICK );

}

void tests::evenness_note ( evenness_match& into, int32_t side, play::play_state& play ) {

	uint64_t hash = world::snapshot_hash ( *play.in );

	into.sounds [ side ] += play.hearing.noted.count ( );
	hash = stock::hash_bytes ( play.hearing.noted.data ( ), play.hearing.noted.count ( ), hash );

	for ( const world::replay_mark& one : play.marks )
		hash = stock::hash_bytes ( &one.tick, sizeof ( one.tick ), hash );

	into.marks += play.marks.count ( );
	into.sides [ side ].push ( hash );
	play.hearing.noted.clear ( );
	play.marks.clear ( );

}

bool tests::evenness_play ( check& report, const stock::list < code::module_entry >& modules, evenness_cores cores, evenness_match& out ) {

	world::world authored;
	workshop::network_play playing;
	workshop::network_setup setup;
	evenness_hand hands [ EVENNESS_PLAYERS ];
	jobs::pool one;
	stock::text why;

	world::world_start ( authored );
	setup.clients = EVENNESS_PLAYERS;
	setup.time.rate = EVENNESS_RATE;
	setup.conditions.delay = 40000000ll;
	setup.conditions.jitter = 10000000ll;
	setup.conditions.loss = 0.05f;
	setup.conditions.seed = 1911;

	if ( !report.expect ( workshop::networking_begin ( playing, authored, modules, setup, why ), why.get ( ) ) )
		return false;

	net::server_side& server = playing.served->server;
	play::play_state& served = playing.served->play;

	if ( !report.expect ( cores != evenness_cores::ONE || one.start ( 1 ), "a pool of one worker starts" ) || !report.expect ( server.jobs && server.jobs->running ( ), "a match that is hosted has every core" ) )
		return false;

	served.hearing.noting = true;

	if ( cores != evenness_cores::EVERY )
		server.jobs = cores == evenness_cores::ONE ? &one : nullptr;

	for ( int32_t i = 0; i < EVENNESS_PLAYERS; i++ ) {

		hands [ i ].player = playing.guests [ i ];
		hands [ i ].slot = i;
		hands [ i ].player->play->hearing.noting = true;
		hands [ i ].player->session.jobs = server.jobs;

	}

	bool fine = true;

	for ( int32_t t = 0; t < EVENNESS_TICKS && fine; t++ ) {

		fine = match::hosted_tick ( *playing.served, playing.now );
		evenness_note ( out, 0, served );

		for ( const code::module_system* each : served.host.systems )
			out.blocks = stock::max ( out.blocks, each->split.blocks.count ( ) );

		for ( int32_t i = 0; i < EVENNESS_PLAYERS; i++ ) {

			net::client_side_update ( hands [ i ].player->session, playing.now, { &hands [ i ], evenness_sample } );
			evenness_note ( out, i + 1, *hands [ i ].player->play );

		}

		playing.now += 1000000000ll / EVENNESS_RATE;

	}

	report.expect ( fine, server.problem.get ( ) );
	out.players = net::server_side_clients ( server );

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, world::types_find ( served.in->types, "game::fighter" ), world::query_access::READ );

	while ( world::query_next ( *served.in, all, walk, chunk ) )
		for ( int32_t i = 0; i < chunk.count; i++ )
			out.wins += reinterpret_cast < const int32_t* > ( chunk.arrays [ 0 ] ) [ i * 2 + 1 ];

	workshop::networking_end ( playing );

	if ( one.running ( ) )
		one.stop ( );

	return fine;

}

void tests::evenness_compare ( check& report, const evenness_match& plain, const evenness_match& other, const char* cores ) {

	for ( int32_t side = 0; side <= EVENNESS_PLAYERS; side++ ) {

		int32_t same = 0;

		while ( same < EVENNESS_TICKS && plain.sides [ side ] [ same ] == other.sides [ side ] [ same ] )
			same++;

		stock::writer said;

		said.add ( "with " ).add ( cores ).add ( ", " );

		if ( side == 0 )
			said.add ( "the server" );
		else
			said.add ( "player " ).number ( side );

		report.same ( same, EVENNESS_TICKS, said.add ( " has the same world, sounds and marks in every tick" ).get ( ) );

	}

}

void tests::a_match_is_the_same_on_any_cores ( check& report ) {

	code::toolset tools;
	code::loaded_module loaded;
	code::build_request asked;
	code::build_result made;
	stock::text sdk;
	stock::text root;
	stock::text why;

	if ( !driver_prepare ( "a_match_is_the_same_on_any_cores", tools, sdk, root ) )
		return;

	build_write ( root, "game.h", evenness_header ( ) );
	build_write ( root, "game.cpp", evenness_code ( ) );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game.h" ) );
	asked.sources.push ( stock::path_join ( root, "game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;
	asked.debug_info = false;

	bool built = code::build_module ( tools, asked, made );

	if ( built && code::load_module ( made.library, 1, loaded, why ) ) {

		stock::list < code::module_entry > modules;
		evenness_match plain;
		evenness_match one;
		evenness_match every;

		modules.push ( loaded.entry );

		if ( evenness_play ( report, modules, evenness_cores::NONE, plain ) && evenness_play ( report, modules, evenness_cores::ONE, one ) && evenness_play ( report, modules, evenness_cores::EVERY, every ) ) {

			report.expect ( plain.wins > 0 && plain.marks > 0, stock::writer ( ).add ( "players hit each other as they move: " ).number ( plain.wins ).add ( " wins, " ).number ( plain.marks ).add ( " marks" ).get ( ) );
			report.expect ( plain.sounds [ 0 ] > 0 && plain.sounds [ 1 ] > 0, "sounds play on the server and on a client" );
			report.same ( plain.players, EVENNESS_PLAYERS - 1, "and the game shows one player out" );
			report.expect ( plain.blocks > 4, "its split systems have several blocks to share" );
			evenness_compare ( report, plain, one, "one worker" );
			evenness_compare ( report, plain, every, "every core" );

		}

	} else {

		stock::writer said;

		code::problems_write ( made.report, said );
		report.expect ( false, why.empty ( ) ? said.get ( ) : why.get ( ) );

	}

	code::load_release ( loaded );
	os::folder_remove_tree ( root );

}

void tests::evenness_tests ( suite& into ) {

	into.add ( "a_match_is_the_same_on_any_cores", a_match_is_the_same_on_any_cores );

}