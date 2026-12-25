#include "tests/replication_tests/replication_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "net/replication/messages/messages.h"
#include "code/reflect/emit/emit.h"
#include "sdk/lathe/lathe.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::replication_open ( replication_bench& bench, const net::sim_settings* rough ) {

	net::link_settings settings;

	settings.rate_most = 256000;
	settings.rate_start = 128000;
	world::world_start ( bench.server );
	world::world_start ( bench.client );

	if ( !transport_pair_open ( bench.link, settings, rough ) || !transport_pair_wait ( bench.link, 5000000000ll ) )
		return false;

	net::publisher_start ( bench.publisher, bench.server, 4 );
	net::publisher_join ( bench.publisher, 0 );
	net::mirror_start ( bench.mirror, bench.client );

	return bench.publisher.catalog.hash == bench.mirror.catalog.hash;

}

void tests::replication_tick ( replication_bench& bench ) {

	net::delivered got;
	stock::pack_writer message;

	bench.tick++;
	bench.link.now += REPLICATION_STEP;
	net::endpoint_update ( bench.link.server, bench.link.now );

	while ( net::endpoint_receive ( bench.link.server, 0, got ) ) {

		stock::pack_reader reader ( got.bytes.data ( ), got.bytes.count ( ) );

		if ( reader.u8 ( ) != MESSAGES_ACK )
			continue;

		uint64_t newest = reader.varint ( );
		uint32_t bits = reader.u32 ( );

		if ( !reader.failed )
			net::publisher_ack ( bench.publisher, 0, static_cast < uint32_t > ( newest ), bits );

	}

	bench.server.tick++;
	net::publisher_scan ( bench.publisher, bench.server );
	net::publisher_capture ( bench.publisher, bench.server, bench.tick, 1.0 / 60.0 );
	net::publisher_views ( bench.publisher, bench.server, 0 );

	for ( const net::outgoing& one : bench.publisher.reliable )
		net::endpoint_send ( bench.link.server, one.slot, net::channel::RELIABLE, one.bytes.data ( ), one.bytes.count ( ) );

	bench.publisher.reliable.clear ( );
	net::publisher_write ( bench.publisher, 0, bench.tick, 0, bench.budget, message );
	bench.snapshot_bytes += message.bytes.count ( );
	net::endpoint_send ( bench.link.server, 0, net::channel::UNRELIABLE, message.bytes.data ( ), message.bytes.count ( ) );
	net::endpoint_update ( bench.link.server, bench.link.now );
	net::endpoint_update ( bench.link.client, bench.link.now );

	bool heard = false;

	while ( net::endpoint_receive ( bench.link.client, 0, got ) ) {

		heard = heard || ( !got.bytes.empty ( ) && got.bytes [ 0 ] == MESSAGES_SNAPSHOT );
		net::mirror_take ( bench.mirror, bench.client, got.bytes.data ( ), got.bytes.count ( ) );

	}

	if ( heard ) {

		message.clear ( );
		net::mirror_ack ( bench.mirror, message );
		message.finish ( );
		net::endpoint_send ( bench.link.client, 0, net::channel::UNRELIABLE, message.bytes.data ( ), message.bytes.count ( ) );

	}

	net::endpoint_update ( bench.link.client, bench.link.now );

}

world::entity tests::replication_make ( world::world& in, double x, double y, double z, int32_t owner ) {

	const int32_t types [ 3 ] = { in.types.position, in.types.rotation, in.types.net_entity };
	world::entity made = world::world_create_with ( in, types, 3 );
	uint8_t* tag = world::world_write ( in, made, in.types.net_entity );

	stock::bytes_copy ( tag + 4, &owner, 4 );
	replication_place ( in, made, x, y, z, 0.0 );

	return made;

}

void tests::replication_place ( world::world& in, world::entity which, double x, double y, double z, double turn ) {

	const double place [ 3 ] = { x, y, z };
	float spin [ 4 ] = { 0.0f, static_cast < float > ( stock::sin ( turn * 0.5 ) ), 0.0f, static_cast < float > ( stock::cos ( turn * 0.5 ) ) };

	stock::bytes_copy ( world::world_write ( in, which, in.types.position ), place, 24 );
	stock::bytes_copy ( world::world_write ( in, which, in.types.rotation ), spin, 16 );

}

world::entity tests::replication_mirror_of ( replication_bench& bench, world::entity which ) {

	return net::ids_local ( bench.mirror.ids, net::ids_net ( bench.publisher.ids, which ) );

}

int32_t tests::replication_count ( world::world& in ) {

	world::query all;

	world::query_add ( all, in.types.net_entity, world::query_access::READ );

	return world::query_count ( in, all );

}

int32_t tests::replication_mismatches ( replication_bench& bench, double slack ) {

	int32_t wrong = 0;

	for ( const net::published& one : bench.publisher.entities ) {

		if ( !one.alive )
			continue;

		world::entity there = net::ids_local ( bench.mirror.ids, one.net );
		const uint8_t* a = world::world_read ( bench.server, one.local, bench.server.types.position );
		const uint8_t* b = there.valid ( ) ? world::world_read ( bench.client, there, bench.client.types.position ) : nullptr;
		const uint8_t* c = world::world_read ( bench.server, one.local, bench.server.types.rotation );
		const uint8_t* d = there.valid ( ) ? world::world_read ( bench.client, there, bench.client.types.rotation ) : nullptr;

		if ( !there.valid ( ) || !a != !b || !c != !d ) {

			wrong++;

			continue;

		}

		double p [ 3 ] = { };
		double q [ 3 ] = { };
		float r [ 4 ] = { };
		float s [ 4 ] = { };

		if ( a ) {

			stock::bytes_copy ( p, a, 24 );
			stock::bytes_copy ( q, b, 24 );

		}

		if ( c ) {

			stock::bytes_copy ( r, c, 16 );
			stock::bytes_copy ( s, d, 16 );

		}

		double dot = static_cast < double > ( r [ 0 ] * s [ 0 ] + r [ 1 ] * s [ 1 ] + r [ 2 ] * s [ 2 ] + r [ 3 ] * s [ 3 ] );
		bool fine = !c || stock::abs ( dot ) > 0.99999;

		for ( int32_t i = 0; i < 3; i++ )
			fine = fine && stock::abs ( p [ i ] - q [ i ] ) <= slack;

		wrong += fine ? 0 : 1;

	}

	return wrong;

}

void tests::replication_moving ( replication_bench& bench, const stock::list < world::entity >& moving, int64_t tick ) {

	for ( int32_t i = 0; i < moving.count ( ); i++ ) {

		double angle = static_cast < double > ( tick ) * 0.02 * ( 1.0 + i % 5 ) + i;
		double radius = 3.0 + i * 0.5;

		replication_place ( bench.server, moving [ i ], stock::cos ( angle ) * radius, 0.25 * ( i % 3 ), stock::sin ( angle ) * radius, angle );

	}

}

void tests::replication_remember ( replication_bench& bench, const stock::list < world::entity >& moving ) {

	while ( bench.history.count ( ) <= bench.tick )
		bench.history.push ( stock::list < double > ( ) );

	stock::list < double >& kept = bench.history [ static_cast < int32_t > ( bench.tick ) ];

	kept.clear ( );

	for ( world::entity one : moving ) {

		double place [ 3 ] = { };

		stock::bytes_copy ( place, world::world_read ( bench.server, one, bench.server.types.position ), 24 );
		kept.add ( place, 3 );

	}

}

int32_t tests::replication_behind ( replication_bench& bench, const stock::list < world::entity >& moving ) {

	int64_t seen = bench.mirror.server_tick;

	if ( seen <= 0 || seen >= bench.history.count ( ) || bench.history [ static_cast < int32_t > ( seen ) ].count ( ) != moving.count ( ) * 3 )
		return moving.count ( );

	const stock::list < double >& then = bench.history [ static_cast < int32_t > ( seen ) ];
	int32_t wrong = 0;

	for ( int32_t i = 0; i < moving.count ( ); i++ ) {

		world::entity there = replication_mirror_of ( bench, moving [ i ] );
		const uint8_t* cell = there.valid ( ) ? world::world_read ( bench.client, there, bench.client.types.position ) : nullptr;
		double place [ 3 ] = { };

		if ( !cell ) {

			wrong++;

			continue;

		}

		stock::bytes_copy ( place, cell, 24 );

		bool fine = true;

		for ( int32_t k = 0; k < 3; k++ )
			fine = fine && stock::abs ( place [ k ] - then [ i * 3 + k ] ) <= 0.0005;

		wrong += fine ? 0 : 1;

	}

	return wrong;

}

void tests::catalog_lists_replicated_types_in_name_order ( check& report ) {

	world::world a;
	world::world b;
	net::net_catalog one;
	net::net_catalog two;

	world::world_start ( a );
	world::world_start ( b );
	net::catalog_build ( a.types, one );
	net::catalog_build ( b.types, two );

	report.expect ( one.hash == two.hash && one.hash != 0, "two worlds with the same types agree on the catalog" );

	bool sorted = true;

	for ( int32_t i = 1; i < one.types.count ( ); i++ )
		sorted = sorted && one.types [ i - 1 ].name < one.types [ i ].name;

	report.expect ( sorted, "replicated types are listed by name, so both ends number them alike" );

	int32_t position = net::catalog_of ( one, a.types.position );
	int32_t rotation = net::catalog_of ( one, a.types.rotation );
	int32_t tag = net::catalog_of ( one, a.types.net_entity );

	report.expect ( position >= 0 && one.types [ position ].fields.count ( ) == 3 && one.types [ position ].fields [ 0 ].codec == net::net_codec::QUANTIZED && one.types [ position ].fields [ 2 ].offset == 16, "position is three doubles quantized to millimeters" );
	report.expect ( rotation >= 0 && one.types [ rotation ].fields.count ( ) == 1 && one.types [ rotation ].fields [ 0 ].codec == net::net_codec::ROTATION, "rotation is one quaternion sent as its smallest three" );
	report.expect ( tag >= 0 && one.types [ tag ].fields.count ( ) == 2, "net_entity sends its id and owner, not its priority or reach" );
	report.expect ( net::catalog_of ( one, a.types.mesh_3d ) == CATALOG_NONE, "a drawing component is not replicated" );
	report.expect ( sizeof ( lathe::net_entity ) == TYPES_NET_ENTITY_SIZE && sizeof ( lathe::net_input ) == TYPES_NET_INPUT_SIZE && sizeof ( lathe::network ) == TYPES_NETWORK_SIZE && sizeof ( lathe::net_peer ) == TYPES_NET_PEER_SIZE && sizeof ( lathe::net_away ) == TYPES_NET_AWAY_SIZE && sizeof ( lathe::net_odd ) == TYPES_NET_ODD_SIZE && sizeof ( lathe::net_sight ) == TYPES_NET_SIGHT_SIZE && sizeof ( lathe::net_wall ) == TYPES_NET_WALL_SIZE && sizeof ( lathe::net_input ) == sizeof ( lathe::input ), "the SDK's networking types match the engine's, and a player's input is laid out like the local input" );

	world::type_record health;
	stock::text why;
	int32_t id = TYPES_NONE;

	health.name = stock::text ( "test::health" );
	health.size = 8;
	health.align = 4;
	health.fields.push ( world::field_make ( "points", world::field_kind::INT32, 0 ) );
	health.fields.push ( world::field_make ( "armor", world::field_kind::FLOAT32, 4 ) );
	health.fields [ 1 ].replicate = TYPES_REPLICATE_ON;
	health.fields [ 1 ].step = 0.5f;
	world::types_add ( b.types, health, id, why );
	net::catalog_build ( b.types, two );

	int32_t found = net::catalog_of ( two, id );

	report.expect ( found >= 0 && two.types [ found ].fields.count ( ) == 1 && two.types [ found ].fields [ 0 ].step == 0.5, "a component with one marked field sends that field alone, at its step" );
	report.expect ( one.hash != two.hash, "and changes the catalog, so mismatched builds are caught" );

}

void tests::states_round_trip_quantized_values_and_rotations ( check& report ) {

	world::world in;
	net::net_catalog catalog;
	net::id_map ids;
	net::entity_state first;
	net::entity_state second;
	net::entity_state decoded;

	world::world_start ( in );
	net::catalog_build ( in.types, catalog );

	world::entity one = replication_make ( in, 1.2345678, -20.0004, 300.5, 2 );

	replication_place ( in, one, 1.2345678, -20.0004, 300.5, 2.5 );
	net::state_read ( in, catalog, one, ids, first );

	stock::pack_writer out;

	net::state_encode ( out, catalog, first, nullptr );
	out.finish ( );

	stock::pack_reader in_full ( out.bytes.data ( ), out.bytes.count ( ) );

	report.expect ( net::state_decode ( in_full, catalog, nullptr, decoded ) && net::state_same ( decoded, first ), "a full state reads back exactly" );

	int32_t full = out.bytes.count ( );

	replication_place ( in, one, 1.2355678, -20.0004, 300.5, 2.5 );
	net::state_read ( in, catalog, one, ids, second );
	out.clear ( );
	net::state_encode ( out, catalog, second, &first );
	out.finish ( );

	stock::pack_reader in_delta ( out.bytes.data ( ), out.bytes.count ( ) );

	report.expect ( net::state_decode ( in_delta, catalog, &first, decoded ) && net::state_same ( decoded, second ), "a delta against a baseline reads back exactly" );
	report.expect ( out.bytes.count ( ) <= 3 && full > 10, stock::text ( stock::writer ( ).add ( "and a one-millimeter move costs " ).number ( out.bytes.count ( ) ).add ( " bytes against " ).number ( full ).add ( " for the whole state" ).get ( ) ).get ( ) );

	world::world there;

	world::world_start ( there );

	world::entity copy = world::world_create ( there );

	net::state_write ( there, catalog, copy, second, ids );

	double place [ 3 ] = { };
	float spin [ 4 ] = { };

	stock::bytes_copy ( place, world::world_read ( there, copy, there.types.position ), 24 );
	stock::bytes_copy ( spin, world::world_read ( there, copy, there.types.rotation ), 16 );
	report.expect ( stock::abs ( place [ 0 ] - 1.2355678 ) <= 0.0005 && stock::abs ( place [ 1 ] + 20.0004 ) <= 0.0005 && stock::abs ( place [ 2 ] - 300.5 ) <= 0.0005, "positions land within half a millimeter" );

	double wanted [ 4 ] = { 0.0, stock::sin ( 1.25 ), 0.0, stock::cos ( 1.25 ) };
	double dot = spin [ 0 ] * wanted [ 0 ] + spin [ 1 ] * wanted [ 1 ] + spin [ 2 ] * wanted [ 2 ] + spin [ 3 ] * wanted [ 3 ];

	report.expect ( stock::abs ( dot ) > 0.999999, "rotations land within a ten-thousandth of a radian" );
	report.expect ( world::world_has ( there, copy, there.types.net_entity ), "and missing components are added" );

	const uint8_t garbage [ 6 ] = { 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F };
	stock::pack_reader broken ( garbage, 6 );

	report.expect ( !net::state_decode ( broken, catalog, nullptr, decoded ), "a damaged state is refused" );

}

void tests::generator_reads_replication_attributes ( check& report ) {

	const char* header =
		"namespace game {\n"
		"struct [[lathe::component ( replicated )]] health { int32_t points = 100; [[lathe::replicated ( off )]] float shown = 0.0f; };\n"
		"struct [[lathe::component]] mover { [[lathe::replicated ( step ( 0.01 ) )]] float speed = 0.0f; float local = 0.0f; };\n"
		"struct [[lathe::event ( to_server, unreliable )]] shoot { int32_t sender = 0; float aim = 0.0f; };\n"
		"struct [[lathe::event ( to_clients )]] news { int32_t target = -1; int32_t what = 0; };\n"
		"}\n";
	code::model made;
	code::problems problems;

	if ( !report.expect ( generator_build ( header, "", made, problems ) && problems.errors == 0, "a module with replicated types builds its model" ) )
		return;

	int32_t health = code::model_find_type ( made, stock::text ( "game::health" ), stock::text ( ) );
	int32_t mover = code::model_find_type ( made, stock::text ( "game::mover" ), stock::text ( ) );
	int32_t shoot = code::model_find_type ( made, stock::text ( "game::shoot" ), stock::text ( ) );
	int32_t news = code::model_find_type ( made, stock::text ( "game::news" ), stock::text ( ) );

	report.expect ( health >= 0 && made.types [ health ].replicated && made.types [ health ].fields [ 1 ].replicate == 2, "a replicated component, with one field kept at home" );
	report.expect ( mover >= 0 && !made.types [ mover ].replicated && made.types [ mover ].fields [ 0 ].replicate == 1 && made.types [ mover ].fields [ 0 ].step == "0.01" && made.types [ mover ].fields [ 1 ].replicate == 0, "a field marked on its own with a step" );
	report.expect ( shoot >= 0 && made.types [ shoot ].flow == 1 && made.types [ shoot ].unreliable, "an unreliable event to the server" );
	report.expect ( news >= 0 && made.types [ news ].flow == 2 && !made.types [ news ].unreliable, "a reliable event to the clients" );

	stock::writer emitted;

	code::emit_module ( made, emitted );

	stock::text glue ( emitted.get ( ) );

	report.expect ( glue.find ( "].step = static_cast < float > ( 0.01 );" ) >= 0 && glue.find ( "info.replicated = true;" ) >= 0 && glue.find ( "lathe::net_flow::TO_SERVER" ) >= 0 && glue.find ( "info.unreliable = true;" ) >= 0, "and the registration carries all of it to the engine" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] a { [[lathe::replicated ( step ( 0 ) )]] float x; };", "", "takes only off or step" ), "a step must be positive" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] a { [[lathe::replicated ( step ( 0.5 ) )]] int x; };", "", "only floating-point fields" ), "and is only for floating-point fields" );
	report.expect ( generator_refuses ( "struct [[lathe::resource ( replicated )]] a { int x; };", "", "takes only frame or interpolated" ), "resources are not replicated" );
	report.expect ( generator_refuses ( "struct [[lathe::event ( unreliable )]] a { int x; };", "", "is unreliable only when" ), "an event must have a direction to be unreliable" );

}

void tests::replication_converges_under_loss ( check& report ) {

	replication_bench bench;
	net::sim_settings rough;

	rough.delay = 40000000ll;
	rough.jitter = 10000000ll;
	rough.loss = 0.1f;
	rough.duplicate = 0.05f;
	rough.reorder = 0.05f;
	rough.seed = 61;

	if ( !report.expect ( replication_open ( bench, &rough ), "a server and a client agree on what replicates" ) )
		return;

	stock::list < world::entity > moving;

	for ( int32_t i = 0; i < 40; i++ )
		moving.push ( replication_make ( bench.server, 0.0, 0.0, 0.0, -1 ) );

	int64_t worst_lag = 0;
	int32_t during = 0;

	for ( int32_t t = 0; t < 200; t++ ) {

		replication_moving ( bench, moving, t );
		replication_tick ( bench );
		replication_remember ( bench, moving );

		if ( t > 50 && bench.tick - bench.mirror.server_tick > worst_lag )
			worst_lag = bench.tick - bench.mirror.server_tick;

		if ( t > 50 )
			during += replication_behind ( bench, moving );

	}

	for ( int32_t t = 0; t < 40; t++ )
		replication_tick ( bench );

	report.same ( replication_count ( bench.client ), 40, "the client holds all 40 entities" );
	report.same ( during, 0, "while moving through 10% loss, every entity on the client is exactly where the server had it at the tick of the newest snapshot" );
	report.expect ( worst_lag <= 12, stock::text ( stock::writer ( ).add ( "the client is never more than 12 ticks behind: " ).number ( worst_lag ).get ( ) ).get ( ) );
	report.same ( replication_mismatches ( bench, 0.0005 ), 0, "and once still, every position is within half a millimeter and every rotation matches" );
	report.same ( bench.mirror.broken, 0, "no snapshot could not be read" );

}

void tests::replication_still_scene_sends_almost_nothing ( check& report ) {

	replication_bench bench;

	if ( !report.expect ( replication_open ( bench, nullptr ), "a server and a client connect" ) )
		return;

	stock::list < world::entity > made;

	for ( int32_t i = 0; i < 200; i++ )
		made.push ( replication_make ( bench.server, i * 1.5, 0.0, ( i % 10 ) * 2.0, -1 ) );

	for ( int32_t t = 0; t < 60; t++ )
		replication_tick ( bench );

	int32_t biggest = 0;
	int32_t sent = 0;

	for ( int32_t t = 0; t < 30; t++ ) {

		replication_tick ( bench );

		const net::viewer& seen = bench.publisher.viewers [ 0 ];

		biggest = stock::max ( biggest, seen.last_bytes );
		sent += seen.last_entities;

	}

	report.same ( replication_count ( bench.client ), 200, "all 200 entities arrived" );
	report.same ( sent, 0, "a still scene sends no entity once the client has it" );
	report.expect ( biggest <= 10, stock::text ( stock::writer ( ).add ( "each snapshot is only its header: " ).number ( biggest ).add ( " bytes" ).get ( ) ).get ( ) );

	replication_place ( bench.server, made [ 7 ], 100.0, 1.0, 2.0, 0.5 );
	replication_tick ( bench );
	report.expect ( bench.publisher.viewers [ 0 ].last_entities == 1 && bench.publisher.viewers [ 0 ].last_bytes < 30, stock::text ( stock::writer ( ).add ( "one entity moving sends just that entity: " ).number ( bench.publisher.viewers [ 0 ].last_bytes ).add ( " bytes" ).get ( ) ).get ( ) );

	for ( int32_t t = 0; t < 10; t++ )
		replication_tick ( bench );

	report.same ( replication_mismatches ( bench, 0.0005 ), 0, "and it arrives" );

}

void tests::replication_recovers_after_dropping_many_snapshots ( check& report ) {

	replication_bench bench;
	net::sim_settings rough;

	rough.delay = 30000000ll;
	rough.loss = 0.05f;
	rough.seed = 71;

	if ( !report.expect ( replication_open ( bench, &rough ), "a server and a client connect" ) )
		return;

	stock::list < world::entity > moving;

	for ( int32_t i = 0; i < 30; i++ )
		moving.push ( replication_make ( bench.server, 0.0, 0.0, 0.0, -1 ) );

	for ( int32_t t = 0; t < 60; t++ ) {

		replication_moving ( bench, moving, t );
		replication_tick ( bench );

	}

	bench.link.server.sim.settings.loss = 1.0f;

	int64_t applied_before = 0;

	for ( int32_t t = 60; t < 160; t++ ) {

		replication_moving ( bench, moving, t );
		replication_tick ( bench );
		replication_remember ( bench, moving );

		if ( t == 65 )
			applied_before = bench.mirror.snapshots;

	}

	report.same ( bench.mirror.snapshots, applied_before, "two seconds of snapshots are all lost" );
	bench.link.server.sim.settings.loss = 0.05f;

	int32_t caught_up = -1;

	for ( int32_t t = 160; t < 260; t++ ) {

		replication_moving ( bench, moving, t );
		replication_tick ( bench );
		replication_remember ( bench, moving );

		if ( caught_up < 0 && bench.mirror.server_tick > 160 && replication_behind ( bench, moving ) == 0 )
			caught_up = t - 160;

	}

	for ( int32_t t = 0; t < 30; t++ )
		replication_tick ( bench );

	report.expect ( caught_up >= 0 && caught_up <= 30, stock::text ( stock::writer ( ).add ( "the client catches up within 30 ticks of the network coming back: " ).number ( caught_up ).get ( ) ).get ( ) );
	report.same ( replication_mismatches ( bench, 0.0005 ), 0, "and ends exactly where the server is" );
	report.same ( bench.mirror.broken, 0, "without a snapshot it could not read" );
	report.expect ( net::endpoint_connected ( bench.link.client, 0 ), "and the connection held" );

}

void tests::replication_relevance_cuts_far_entities ( check& report ) {

	replication_bench bench;

	if ( !report.expect ( replication_open ( bench, nullptr ), "a server and a client connect" ) )
		return;

	bench.publisher.relevance = 20.0f;

	world::entity eye = replication_make ( bench.server, 0.0, 0.0, 0.0, 0 );
	const double spots [ 5 ] = { 5.0, 15.0, 30.0, 60.0, 100.0 };
	world::entity others [ 5 ];

	for ( int32_t i = 0; i < 5; i++ )
		others [ i ] = replication_make ( bench.server, spots [ i ], 0.0, 0.0, -1 );

	for ( int32_t t = 0; t < 20; t++ )
		replication_tick ( bench );

	report.same ( replication_count ( bench.client ), 3, "within 20 m the client gets its own entity and the two near ones" );
	report.expect ( replication_mirror_of ( bench, others [ 1 ] ).valid ( ) && !replication_mirror_of ( bench, others [ 2 ] ).valid ( ), "15 m is in, 30 m is out" );

	replication_place ( bench.server, eye, 62.0, 0.0, 0.0, 0.0 );

	for ( int32_t t = 0; t < 20; t++ )
		replication_tick ( bench );

	report.same ( replication_count ( bench.client ), 2, "after walking to 62 m only the entity at 60 m is near" );
	report.expect ( replication_mirror_of ( bench, others [ 3 ] ).valid ( ) && !replication_mirror_of ( bench, others [ 0 ] ).valid ( ), "the far one arrived and the ones left behind were taken away" );
	report.expect ( bench.publisher.viewers [ 0 ].despawned >= 2, "by reliable messages" );

	net::published* far = net::publisher_find ( bench.publisher, net::ids_net ( bench.publisher.ids, others [ 4 ] ) );
	uint8_t* tag = world::world_write ( bench.server, others [ 4 ], bench.server.types.net_entity );
	float reach = 100.0f;

	stock::bytes_copy ( tag + 12, &reach, 4 );

	for ( int32_t t = 0; t < 10; t++ )
		replication_tick ( bench );

	report.expect ( far && replication_mirror_of ( bench, others [ 4 ] ).valid ( ), "an entity with its own longer reach is seen from farther" );

}

void tests::replication_spawns_carry_every_component ( check& report ) {

	replication_bench bench;
	net::sim_settings rough = transport_rough ( 81 );

	if ( !report.expect ( replication_open ( bench, &rough ), "a server and a client connect through 20% loss" ) )
		return;

	world::entity crate = replication_make ( bench.server, 3.0, 1.0, -2.0, -1 );
	const float color [ 4 ] = { 0.25f, 0.5f, 0.75f, 1.0f };
	world::store_handle path;

	world::world_add ( bench.server, crate, bench.server.types.mesh_3d );
	world::world_add ( bench.server, crate, bench.server.types.model_3d );
	stock::bytes_copy ( world::world_write ( bench.server, crate, bench.server.types.mesh_3d ) + 4, color, 16 );
	world::store_text_set ( bench.server.data, path, "art/crate.model" );
	stock::bytes_copy ( world::world_write ( bench.server, crate, bench.server.types.model_3d ), &path, 8 );

	world::entity follower = replication_make ( bench.server, 0.0, 0.0, 0.0, -1 );

	world::hierarchy_set_parent ( bench.server, follower, crate, 0 );

	for ( int32_t t = 0; t < 60; t++ )
		replication_tick ( bench );

	world::entity there = replication_mirror_of ( bench, crate );

	if ( !report.expect ( there.valid ( ), "the crate is spawned on the client" ) )
		return;

	float seen [ 4 ] = { };
	const uint8_t* mesh_there = world::world_read ( bench.client, there, bench.client.types.mesh_3d );
	const uint8_t* model_there = world::world_read ( bench.client, there, bench.client.types.model_3d );

	if ( mesh_there )
		stock::bytes_copy ( seen, mesh_there + 4, 16 );

	report.expect ( mesh_there && stock::bytes_equal ( seen, color, 16 ), "with its mesh and color, which are sent once and never replicated" );

	world::store_handle path_there;

	if ( model_there )
		stock::bytes_copy ( &path_there, model_there, 8 );

	const char* text_there = model_there ? world::store_text ( bench.client.data, path_there ) : nullptr;

	report.expect ( text_there && stock::equal ( text_there, "art/crate.model" ), "and its text, copied into the client's own store" );
	report.expect ( world::hierarchy_parent ( bench.client, replication_mirror_of ( bench, follower ) ) == there, "and what is below it is below it on the client" );

	world::world_destroy ( bench.server, crate );

	for ( int32_t t = 0; t < 60; t++ )
		replication_tick ( bench );

	report.expect ( !world::entities_alive ( bench.client.entities, there ) && replication_count ( bench.client ) == 1, "destroying it on the server takes it away on the client" );

}

void tests::replication_priority_keeps_to_the_budget ( check& report ) {

	replication_bench bench;

	if ( !report.expect ( replication_open ( bench, nullptr ), "a server and a client connect" ) )
		return;

	bench.budget = 600;

	stock::list < world::entity > moving;

	for ( int32_t i = 0; i < 300; i++ )
		moving.push ( replication_make ( bench.server, 0.0, 0.0, 0.0, -1 ) );

	int32_t biggest = 0;

	for ( int32_t t = 0; t < 150; t++ ) {

		replication_moving ( bench, moving, t );
		replication_tick ( bench );
		biggest = stock::max ( biggest, bench.publisher.viewers [ 0 ].last_bytes );

	}

	uint32_t oldest = 0xFFFFFFFFu;

	for ( const net::mirrored& one : bench.mirror.entities )
		if ( one.spawned && one.applied < oldest )
			oldest = one.applied;

	report.expect ( biggest <= 600, stock::text ( stock::writer ( ).add ( "no snapshot passes its 600-byte budget: " ).number ( biggest ).get ( ) ).get ( ) );
	report.same ( replication_count ( bench.client ), 300, "every entity is on the client" );
	report.expect ( oldest != 0xFFFFFFFFu && bench.publisher.snapshot - oldest <= 25, stock::text ( stock::writer ( ).add ( "and waiting raises priority, so even the least important is updated every few snapshots: oldest " ).number ( bench.publisher.snapshot - oldest ).add ( " behind" ).get ( ) ).get ( ) );

}

void tests::remote_events_cross_both_ways ( check& report ) {

	replication_bench bench;

	if ( !report.expect ( replication_open ( bench, nullptr ), "a server and a client connect" ) )
		return;

	world::type_record shout;
	world::type_record news;
	stock::text why;
	int32_t shout_ids [ 2 ] = { TYPES_NONE, TYPES_NONE };
	int32_t news_ids [ 2 ] = { TYPES_NONE, TYPES_NONE };

	shout.name = stock::text ( "test::shout" );
	shout.role = world::type_role::EVENT;
	shout.size = 8;
	shout.align = 4;
	shout.flow = TYPES_FLOW_TO_SERVER;
	shout.fields.push ( world::field_make ( "sender", world::field_kind::INT32, 0 ) );
	shout.fields.push ( world::field_make ( "value", world::field_kind::INT32, 4 ) );
	news.name = stock::text ( "test::news" );
	news.role = world::type_role::EVENT;
	news.size = 16;
	news.align = 8;
	news.flow = TYPES_FLOW_TO_CLIENTS;
	news.unreliable = true;
	news.fields.push ( world::field_make ( "who", world::field_kind::ENTITY, 0 ) );
	news.fields.push ( world::field_make ( "target", world::field_kind::INT32, 8 ) );
	news.fields.push ( world::field_make ( "value", world::field_kind::INT32, 12 ) );

	world::world* worlds [ 2 ] = { &bench.server, &bench.client };

	for ( int32_t w = 0; w < 2; w++ ) {

		world::types_add ( worlds [ w ]->types, shout, shout_ids [ w ], why );
		world::types_add ( worlds [ w ]->types, news, news_ids [ w ], why );

	}

	net::publisher_start ( bench.publisher, bench.server, 4 );
	net::publisher_join ( bench.publisher, 0 );
	net::mirror_start ( bench.mirror, bench.client );
	report.expect ( net::catalog_event_of ( bench.publisher.catalog, bench.server.types.carved_3d ) >= 0, "the engine tells players of cut volumes" );
	report.expect ( bench.publisher.catalog.events.count ( ) == 3 && bench.publisher.catalog.hash == bench.mirror.catalog.hash, "both ends list that and the two network events of the game" );

	world::entity hero = replication_make ( bench.server, 1.0, 2.0, 3.0, 0 );

	for ( int32_t t = 0; t < 10; t++ )
		replication_tick ( bench );

	world::schedule server_plan;
	world::schedule client_plan;
	net::remote_box server_box;
	net::remote_box client_box;

	server_box.catalog = &bench.publisher.catalog;
	server_box.ids = &bench.publisher.ids;
	server_box.flow = TYPES_FLOW_TO_CLIENTS;
	client_box.catalog = &bench.mirror.catalog;
	client_box.ids = &bench.mirror.ids;
	client_box.flow = TYPES_FLOW_TO_SERVER;
	net::remote_add ( server_plan, &server_box );
	net::remote_add ( client_plan, &client_box );

	const int32_t asked [ 2 ] = { 99, 7 };

	world::events_post ( bench.client, shout_ids [ 1 ], asked, 8 );
	world::schedule_tick ( client_plan, bench.client, nullptr );
	report.same ( client_box.out.count ( ), 1, "the client's event is picked up once from its tick" );
	world::schedule_tick ( client_plan, bench.client, nullptr );
	report.same ( client_box.out.count ( ), 1, "and not again on the next" );

	stock::pack_writer message;

	for ( const net::remote_out& one : client_box.out ) {

		message.clear ( );
		net::remote_write ( one, message );
		net::endpoint_send ( bench.link.client, 0, one.unreliable ? net::channel::UNRELIABLE : net::channel::RELIABLE, message.bytes.data ( ), message.bytes.count ( ) );

	}

	client_box.out.clear ( );

	uint8_t told [ 16 ] = { };
	int32_t target = -1;
	int32_t value = 42;

	stock::bytes_copy ( told, &hero, 8 );
	stock::bytes_copy ( told + 8, &target, 4 );
	stock::bytes_copy ( told + 12, &value, 4 );
	world::events_post ( bench.server, news_ids [ 0 ], told, 16 );
	world::schedule_tick ( server_plan, bench.server, nullptr );

	for ( const net::remote_out& one : server_box.out ) {

		message.clear ( );
		net::remote_write ( one, message );
		report.expect ( one.unreliable && one.target == -1, "the server's event is unreliable and goes to everyone" );
		net::endpoint_send ( bench.link.server, 0, one.unreliable ? net::channel::UNRELIABLE : net::channel::RELIABLE, message.bytes.data ( ), message.bytes.count ( ) );

	}

	server_box.out.clear ( );

	net::endpoint* both [ 2 ] = { &bench.link.server, &bench.link.client };

	for ( int32_t i = 0; i < 4; i++ )
		transport_step ( both, 2, bench.link.now, TRANSPORT_STEP );

	net::delivered got;
	int32_t heard_server = 0;
	int32_t heard_client = 0;

	while ( net::endpoint_receive ( bench.link.server, 0, got ) ) {

		stock::pack_reader reader ( got.bytes.data ( ), got.bytes.count ( ) );

		if ( !got.bytes.empty ( ) && got.bytes [ 0 ] == MESSAGES_EVENT )
			heard_server += net::remote_read ( reader, bench.server, server_box, 3 ) ? 1 : 0;

	}

	while ( net::endpoint_receive ( bench.link.client, 0, got ) ) {

		stock::pack_reader reader ( got.bytes.data ( ), got.bytes.count ( ) );

		if ( !got.bytes.empty ( ) && got.bytes [ 0 ] == MESSAGES_EVENT )
			heard_client += net::remote_read ( reader, bench.client, client_box, -1 ) ? 1 : 0;

	}

	world::events_advance ( bench.server );
	world::events_advance ( bench.client );

	int32_t count = 0;
	const uint8_t* arrived = world::events_read ( bench.server, shout_ids [ 0 ], count );
	int32_t fields [ 2 ] = { };

	if ( arrived )
		stock::bytes_copy ( fields, arrived, 8 );

	report.expect ( heard_server == 1 && count == 1 && fields [ 1 ] == 7, "the server gets the client's event" );
	report.same ( fields [ 0 ], 3, "stamped with the slot it came from, whatever the client wrote" );

	const uint8_t* told_there = world::events_read ( bench.client, news_ids [ 1 ], count );
	world::entity who;

	if ( told_there )
		stock::bytes_copy ( &who, told_there, 8 );

	report.expect ( heard_client == 1 && count == 1 && who == replication_mirror_of ( bench, hero ) && who.valid ( ), "the client gets the server's event, its entity turned into the client's own" );

	stock::pack_writer wrong;
	stock::pack_reader reader;

	wrong.u8 ( MESSAGES_EVENT );
	wrong.varint ( 0 );
	wrong.varint ( 8 );
	wrong.raw ( asked, 8 );
	reader = stock::pack_reader ( wrong.bytes.data ( ), wrong.bytes.count ( ) );
	report.expect ( !net::remote_read ( reader, bench.client, client_box, -1 ), "a client refuses an event meant for the server" );

}

void tests::replication_tests ( suite& into ) {

	into.add ( "catalog_lists_replicated_types_in_name_order", catalog_lists_replicated_types_in_name_order );
	into.add ( "states_round_trip_quantized_values_and_rotations", states_round_trip_quantized_values_and_rotations );
	into.add ( "generator_reads_replication_attributes", generator_reads_replication_attributes );
	into.add ( "replication_converges_under_loss", replication_converges_under_loss );
	into.add ( "replication_still_scene_sends_almost_nothing", replication_still_scene_sends_almost_nothing );
	into.add ( "replication_recovers_after_dropping_many_snapshots", replication_recovers_after_dropping_many_snapshots );
	into.add ( "replication_relevance_cuts_far_entities", replication_relevance_cuts_far_entities );
	into.add ( "replication_spawns_carry_every_component", replication_spawns_carry_every_component );
	into.add ( "replication_priority_keeps_to_the_budget", replication_priority_keeps_to_the_budget );
	into.add ( "remote_events_cross_both_ways", remote_events_cross_both_ways );

}