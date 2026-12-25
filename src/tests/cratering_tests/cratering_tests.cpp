#include "tests/cratering_tests/cratering_tests.h"
#include "tests/carving_tests/carving_tests.h"
#include "tests/passage_tests/passage_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "net/replication/messages/messages.h"
#include "play/bodies/bodies.h"
#include "play/carving/carving.h"
#include "play/forming/forming.h"
#include "world/cells/cells.h"
#include "world/events/events.h"

tests::craters_bench::~craters_bench ( ) {

	play::forming_close ( );
	play::carving_close ( );

}

bool tests::craters_player::open ( prediction_bench& match, uint64_t seed, bool watching ) {

	net::client_settings joining;
	stock::text why;

	world::world_start ( in );
	prediction_types ( in );
	play::bodies_add ( plan );
	craters_listen ( plan, heard );
	surfaces_slab ( in, 0.0, -0.5, 0.0, 60.0f, 1.0f, 60.0f );
	joining.link.seed = seed;
	joining.join.watching = watching;

	return net::client_side_open ( player, in, plan, joining, net::endpoint_address ( match.authority.link ), &match.hub, match.now, why );

}

bool tests::craters_bench::open ( check& report ) {

	net::sim_settings rough;

	rough.delay = 40000000ll;
	rough.jitter = 5000000ll;
	rough.loss = 0.05f;
	rough.seed = 17;
	play::bodies_add ( match.server_plan );
	play::bodies_add ( match.client_plan );
	craters_listen ( match.client_plan, heard );

	if ( !report.expect ( prediction_open ( match, &rough, 0.1 ), "a player connects through 40 ms each way with 5% loss" ) )
		return false;

	surfaces_slab ( match.server, 0.0, -0.5, 0.0, 60.0f, 1.0f, 60.0f );
	surfaces_slab ( match.client, 0.0, -0.5, 0.0, 60.0f, 1.0f, 60.0f );

	return true;

}

world::entity tests::craters_bench::wall ( stock::vector3d at, lathe::vector3 size, float cell ) {

	world::entity made = carving_block ( match.server, at, size, cell, false );

	world::cells_put ( match.server, made, match.server.types.net_entity, lathe::net_entity ( ) );

	return made;

}

void tests::craters_hear ( world::system_context& context ) {

	craters_heard& into = *static_cast < craters_heard* > ( context.record->given );
	int32_t count = 0;
	const lathe::carved_3d* events = reinterpret_cast < const lathe::carved_3d* > ( world::events_read ( *context.in, context.in->types.carved_3d, count ) );

	for ( int32_t i = 0; events && i < count; i++ )
		into.cells += events [ i ].cells;

	into.told += events ? count : 0;

}

void tests::craters_listen ( world::schedule& plan, craters_heard& into ) {

	world::system_record made;

	made.name = stock::text ( "test_hear" );
	made.run = craters_hear;
	made.given = &into;
	made.module = -1;
	world::schedule_add ( plan, made );

}

void tests::craters_bench::step ( int32_t ticks ) {

	for ( int32_t i = 0; i < ticks; i++ ) {

		prediction_step ( match, lathe::input ( ) );

		if ( joined )
			net::client_side_update ( late.player, match.now, nullptr );

	}

}

uint64_t tests::craters_cells ( const world::world& in, world::entity one ) {

	play::carving_volume what;

	return play::carving_open ( in, one, what ) ? sim::chunks_hash ( what.grid ) : 0;

}

bool tests::craters_agree ( const net::publisher& from, const world::world& server, const net::mirror& to, const world::world& client, int32_t& volumes ) {

	bool same = true;

	volumes = 0;

	for ( const net::published& one : from.entities ) {

		if ( !one.alive || !world::world_has ( server, one.local, server.types.voxels_3d ) )
			continue;

		world::entity seen = net::ids_local ( to.ids, one.net );

		volumes++;
		same = same && seen.valid ( ) && craters_cells ( server, one.local ) != 0 && craters_cells ( server, one.local ) == craters_cells ( client, seen );

	}

	return same;

}

void tests::craters_are_cut_for_every_player ( check& report ) {

	craters_bench bench;
	int32_t volumes = 0;

	if ( !bench.open ( report ) )
		return;

	world::world& game = bench.match.server;
	world::entity wall = bench.wall ( { 0.0, 1.5, 0.0 }, { 4.0f, 3.0f, 0.5f }, 0.1f );
	const net::publisher& from = bench.match.authority.replicas;
	const net::mirror& to = bench.match.player.replicas;

	carving_ball ( game, wall, { -1.0f, 1.5f, 0.0f }, 0.5f, 0.0f );
	bench.step ( 64 );
	report.expect ( craters_agree ( from, game, to, bench.match.client, volumes ) && volumes == 1, "a wall that was cut before the player ever saw it arrives with the hole" );

	world::entity seen = net::ids_local ( to.ids, net::ids_net ( from.ids, wall ) );
	int64_t before = bench.heard.told;
	uint64_t held = craters_cells ( bench.match.client, seen );

	carving_ball ( bench.match.client, seen, { 1.0f, 1.5f, 0.0f }, 0.5f, 0.0f );
	bench.step ( 32 );
	report.expect ( held != 0 && craters_cells ( bench.match.client, seen ) == held, "a cut made only on the player's computer changes nothing" );
	carving_box ( game, wall, { 0.0f, 2.0f, 0.0f }, { 3.0f, 0.1f, 1.0f } );
	bench.step ( 64 );
	report.expect ( craters_agree ( from, game, to, bench.match.client, volumes ) && volumes == 2, "the top cut off is a body of its own for the player too, with the same cells" );
	report.same ( bench.heard.told - before, 1, "and the player hears of the cut once" );
	report.expect ( bench.heard.cells > 0, "with the cells it took" );

	lathe::fill_3d told;

	told.into = world::cells_entity ( wall );
	told.at = { -1.0f, 1.5f, 0.0f };
	told.half = { 0.3f, 0.3f, 0.3f };
	told.shape = lathe::CARVE_BOX;
	told.kind = 5;
	world::events_post ( game, game.types.fill_3d, &told, sizeof ( told ) );
	bench.step ( 64 );
	report.expect ( craters_agree ( from, game, to, bench.match.client, volumes ), "what is filled is filled for the player" );

	int64_t sent = bench.match.authority.volumes.bytes;

	bench.step ( 64 );
	report.same ( bench.match.authority.volumes.bytes - sent, 0, "and nothing is sent while nothing changes" );

}

void tests::craters_reach_a_player_who_joins_late ( check& report ) {

	craters_bench bench;
	int32_t volumes = 0;

	if ( !bench.open ( report ) )
		return;

	world::world& game = bench.match.server;
	world::entity wall = bench.wall ( { 0.0, 1.5, 0.0 }, { 4.0f, 3.0f, 0.5f }, 0.1f );

	for ( int32_t i = 0; i < 12; i++ ) {

		carving_ball ( game, wall, { -1.7f + 0.3f * i, 0.9f + 0.15f * i, 0.2f }, 0.3f, 0.0f );
		bench.step ( 4 );

	}

	carving_box ( game, wall, { 0.0f, 2.8f, 0.0f }, { 3.0f, 0.06f, 1.0f } );
	bench.step ( 64 );

	if ( !report.expect ( bench.late.open ( bench.match, 905, false ), "a second player joins" ) )
		return;

	bench.joined = true;
	bench.step ( 192 );
	report.expect ( bench.late.player.welcomed && craters_agree ( bench.match.authority.replicas, game, bench.late.player.replicas, bench.late.in, volumes ) && volumes >= 2, "and has the wall as it is now and its loose pieces" );
	report.same ( bench.late.heard.told, 0, "without hearing of cuts from before" );
	carving_ball ( game, wall, { 1.5f, 0.6f, 0.0f }, 0.4f, 0.0f );
	bench.step ( 64 );
	report.expect ( craters_agree ( bench.match.authority.replicas, game, bench.late.player.replicas, bench.late.in, volumes ) && craters_agree ( bench.match.authority.replicas, game, bench.match.player.replicas, bench.match.client, volumes ), "the next cut reaches both" );
	report.same ( bench.late.heard.told, 1, "and is heard" );

}

void tests::craters_are_watched_as_late_as_the_rest ( check& report ) {

	craters_bench bench;

	bench.match.watchers = 1;
	bench.match.watch_delay = 1.0;

	if ( !bench.open ( report ) )
		return;

	world::world& game = bench.match.server;
	world::entity wall = bench.wall ( { 0.0, 1.5, 0.0 }, { 4.0f, 3.0f, 0.5f }, 0.1f );
	uint32_t number = 0;

	bench.step ( 32 );
	number = net::ids_net ( bench.match.authority.replicas.ids, wall );

	if ( !report.expect ( bench.late.open ( bench.match, 905, true ), "someone comes to watch, one second behind" ) )
		return;

	bench.joined = true;
	bench.step ( 128 );

	auto watched = [ & ] ( ) {

		return craters_cells ( bench.late.in, net::ids_local ( bench.late.player.replicas.ids, number ) );

	};

	uint64_t whole = craters_cells ( game, wall );

	report.expect ( whole != 0 && watched ( ) == whole, "they see the whole wall" );
	carving_ball ( game, wall, { 0.0f, 1.5f, 0.0f }, 0.5f, 0.0f );
	bench.step ( 48 );

	uint64_t cut = craters_cells ( game, wall );

	report.expect ( cut != whole && watched ( ) == whole, "three quarters of a second after a cut it is still whole for them" );
	report.expect ( craters_cells ( bench.match.client, net::ids_local ( bench.match.player.replicas.ids, number ) ) == cut, "while a player has the hole" );
	bench.step ( 32 );
	report.expect ( watched ( ) == cut, "and a quarter later they have it too" );
	report.same ( bench.late.heard.told, 1, "and heard of it once" );

}

void tests::craters_come_along_to_the_next_scene ( check& report ) {

	craters_bench bench;
	int32_t volumes = 0;

	if ( !bench.open ( report ) )
		return;

	world::world& game = bench.match.server;
	const net::publisher& from = bench.match.authority.replicas;
	const net::mirror& to = bench.match.player.replicas;
	world::entity kept = bench.wall ( { 0.0, 1.5, 0.0 }, { 4.0f, 3.0f, 0.5f }, 0.1f );
	world::entity left = bench.wall ( { 0.0, 1.5, 6.0 }, { 4.0f, 3.0f, 0.5f }, 0.1f );

	passage_offer_both ( game );
	passage_offer_both ( bench.match.client );
	world::world_add ( game, bench.match.avatar, game.types.stays );
	world::world_add ( game, kept, game.types.stays );
	carving_ball ( game, kept, { -1.0f, 1.5f, 0.0f }, 0.5f, 0.0f );
	carving_ball ( game, left, { 1.0f, 1.5f, 6.0f }, 0.5f, 0.0f );
	bench.step ( 64 );

	world::entity seen = net::ids_local ( to.ids, net::ids_net ( from.ids, kept ) );

	if ( !report.expect ( craters_agree ( from, game, to, bench.match.client, volumes ) && volumes == 2, "a player sees two walls with a hole in each" ) )
		return;

	passage_go ( game, "yard.scene" );

	world::entity built = bench.wall ( { 0.0, 1.5, -6.0 }, { 4.0f, 3.0f, 0.5f }, 0.1f );

	carving_ball ( game, built, { 0.0f, 1.5f, -6.0f }, 0.4f, 0.0f );
	bench.step ( 128 );
	report.expect ( !world::entities_alive ( game.entities, left ) && craters_agree ( from, game, to, bench.match.client, volumes ) && volumes == 2, "in the next scene the one that stays has its hole, one built there has its own and the third is gone" );
	report.expect ( net::ids_local ( to.ids, net::ids_net ( from.ids, kept ) ) == seen, "and the one that stays is the same entity for the player" );
	carving_ball ( game, kept, { 1.0f, 1.5f, 0.0f }, 0.5f, 0.0f );
	bench.step ( 64 );
	report.expect ( craters_agree ( from, game, to, bench.match.client, volumes ) && volumes == 2, "the next cut in it arrives as before" );

}

void tests::craters_are_sent_a_little_at_a_time ( check& report ) {

	craters_bench bench;
	int32_t volumes = 0;
	int64_t most = 0;

	if ( !bench.open ( report ) )
		return;

	world::world& game = bench.match.server;
	world::entity field = bench.wall ( { 0.0, 1.6, 0.0 }, { 19.2f, 3.2f, 19.2f }, 0.1f );

	for ( int32_t i = 0; i < 300; i++ ) {

		float x = static_cast < float > ( ( i * 7919 ) % 190 ) * 0.1f - 9.5f;
		float z = static_cast < float > ( ( i * 104729 ) % 190 ) * 0.1f - 9.5f;

		carving_ball ( game, field, { x, 3.2f, z }, 0.5f + 0.1f * ( i % 5 ), 0.0f );

	}

	for ( int32_t i = 0; i < 256; i++ ) {

		int64_t before = bench.match.authority.volumes.bytes;

		bench.step ( 1 );
		most = most > bench.match.authority.volumes.bytes - before ? most : bench.match.authority.volumes.bytes - before;

	}

	report.expect ( bench.match.authority.volumes.bytes > VOLUMES_BYTES * 2, "300 craters are more than fits in one go" );
	report.expect ( most <= VOLUMES_BYTES + CHUNKS_CELLS * 2, "each go stays small" );
	report.expect ( craters_agree ( bench.match.authority.replicas, game, bench.match.player.replicas, bench.match.client, volumes ), "and in the end every crater is there" );

}

void tests::craters_refuse_broken_messages ( check& report ) {

	craters_bench bench;

	if ( !bench.open ( report ) )
		return;

	world::entity wall = bench.wall ( { 0.0, 1.5, 0.0 }, { 4.0f, 3.0f, 0.5f }, 0.1f );

	bench.step ( 64 );

	uint32_t number = net::ids_net ( bench.match.authority.replicas.ids, wall );
	world::entity seen = net::ids_local ( bench.match.player.replicas.ids, number );
	uint64_t held = craters_cells ( bench.match.client, seen );
	const uint8_t whole [ 3 ] = { 2, 0x80, 0x20 };
	const uint8_t short_run [ 3 ] = { 2, 0x80, 0x10 };
	const uint8_t long_run [ 3 ] = { 2, 0x81, 0x20 };
	const uint8_t none [ 2 ] = { 2, 0 };

	auto take = [ & ] ( uint32_t net, uint64_t slot, const uint8_t* runs, int32_t size, int32_t cut ) {

		stock::pack_writer message;

		message.u8 ( MESSAGES_CELLS );
		message.varint ( net );
		message.u8 ( 0 );
		message.varint ( slot );
		message.varint ( static_cast < uint64_t > ( size ) );
		message.raw ( runs, size );
		message.varint ( 0 );
		message.finish ( );

		return net::volumes_take ( bench.match.player.replicas, bench.match.client, message.bytes.data ( ), message.bytes.count ( ) - cut );

	};

	report.expect ( !take ( number + 500, 1, whole, 3, 0 ), "a volume nobody has is refused" );
	report.expect ( !take ( number, 1000, whole, 3, 0 ), "a chunk outside of it" );
	report.expect ( !take ( number, 1, short_run, 3, 0 ), "too few cells" );
	report.expect ( !take ( number, 1, long_run, 3, 0 ), "too many cells" );
	report.expect ( !take ( number, 1, none, 2, 0 ), "a run of nothing" );
	report.expect ( !take ( number, 1, whole, 3, 3 ), "a message that ends early" );
	report.expect ( held != 0 && craters_cells ( bench.match.client, seen ) == held, "and none of them changes a cell" );
	report.expect ( take ( number, 1, whole, 3, 0 ) && craters_cells ( bench.match.client, seen ) != held, "a whole one is taken" );

}

void tests::cratering_tests ( suite& into ) {

	into.add ( "craters_are_cut_for_every_player", craters_are_cut_for_every_player );
	into.add ( "craters_reach_a_player_who_joins_late", craters_reach_a_player_who_joins_late );
	into.add ( "craters_are_watched_as_late_as_the_rest", craters_are_watched_as_late_as_the_rest );
	into.add ( "craters_are_sent_a_little_at_a_time", craters_are_sent_a_little_at_a_time );
	into.add ( "craters_come_along_to_the_next_scene", craters_come_along_to_the_next_scene );
	into.add ( "craters_refuse_broken_messages", craters_refuse_broken_messages );

}