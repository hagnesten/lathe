#include "tests/parentage_tests/parentage_tests.h"
#include "net/replication/messages/messages.h"
#include "net/replication/parentage/parentage.h"
#include "net/prediction/rewinding/rewinding.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/links/transforms/transforms.h"

#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

world::entity tests::parentage_child ( world::world& in, world::entity above, int32_t order, double x, double y, double z ) {

	const int32_t types [ 2 ] = { in.types.position, in.types.rotation };
	world::entity made = world::world_create_with ( in, types, 2 );

	replication_place ( in, made, x, y, z, 0.0 );
	world::hierarchy_set_parent ( in, made, above, order );

	return made;

}

bool tests::parentage_under ( replication_bench& bench, world::entity child, world::entity parent ) {

	world::entity there = replication_mirror_of ( bench, child );

	return there.valid ( ) && world::hierarchy_parent ( bench.client, there ) == ( parent.valid ( ) ? replication_mirror_of ( bench, parent ) : world::entity ( ) );

}

double tests::parentage_apart ( const world::world& a, world::entity one, const world::world& b, world::entity other ) {

	stock::vector3d from = world::transforms_world ( a, one ).position;
	stock::vector3d to = world::transforms_world ( b, other ).position;

	return stock::abs ( from.x - to.x ) + stock::abs ( from.y - to.y ) + stock::abs ( from.z - to.z );

}

void tests::parentage_run ( replication_bench& bench, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks; i++ )
		replication_tick ( bench );

}

void tests::parentage_give ( replication_bench& bench, bool backward ) {

	stock::list < stock::list < uint8_t > > messages;
	stock::pack_writer snapshot;

	bench.tick++;
	bench.server.tick++;
	net::publisher_scan ( bench.publisher, bench.server );
	net::publisher_capture ( bench.publisher, bench.server, bench.tick, 1.0 / 60.0 );
	net::publisher_views ( bench.publisher, bench.server, 0 );
	net::publisher_write ( bench.publisher, 0, bench.tick, 0, bench.budget, snapshot );

	for ( const net::outgoing& one : bench.publisher.reliable )
		messages.push ( one.bytes );

	bench.publisher.reliable.clear ( );
	messages.push ( snapshot.bytes );

	for ( int32_t i = 0; i < messages.count ( ); i++ ) {

		const stock::list < uint8_t >& one = messages [ backward ? messages.count ( ) - 1 - i : i ];

		net::mirror_take ( bench.mirror, bench.client, one.data ( ), one.count ( ) );

	}

}

void tests::a_networked_entity_brings_what_is_below_it ( check& report ) {

	replication_bench bench;
	net::sim_settings rough;

	rough.loss = 0.1;

	if ( !report.expect ( replication_open ( bench, &rough ), "a client joins over a line that loses packets" ) )
		return;

	world::entity car = replication_make ( bench.server, 10.0, 0.0, 4.0, 2 );
	world::entity back = parentage_child ( bench.server, car, 1, -2.0, 0.5, 0.0 );
	world::entity front = parentage_child ( bench.server, car, 0, 2.0, 0.5, 0.0 );
	world::entity cap = parentage_child ( bench.server, front, 0, 0.0, 0.0, 0.25 );

	replication_place ( bench.server, car, 10.0, 0.0, 4.0, 1.0 );
	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );

	world::entity there = replication_mirror_of ( bench, car );
	const world::entity* below = nullptr;

	if ( !report.expect ( there.valid ( ) && world::hierarchy_children ( bench.client, there, below ) == 2, "a car arrives with its two wheels below it" ) )
		return;

	report.expect ( below [ 0 ] == replication_mirror_of ( bench, front ) && below [ 1 ] == replication_mirror_of ( bench, back ), "in the order they have on the server" );
	report.expect ( parentage_under ( bench, cap, front ), "and a cap below one of the wheels" );
	report.same ( replication_mismatches ( bench, 0.001 ), 0, "each at its place on its parent" );
	report.expect ( parentage_apart ( bench.server, cap, bench.client, replication_mirror_of ( bench, cap ) ) < 0.003, "so the cap stands where the server has it" );
	report.same ( replication_count ( bench.client ), 1, "only the car counts as a networked entity for the game's code" );
	report.expect ( net::parentage_owner ( bench.client, replication_mirror_of ( bench, cap ) ) == 2, "and what is below it belongs to its owner" );

	replication_place ( bench.server, front, 2.0, 0.25, 0.0, 0.5 );
	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
	report.same ( replication_mismatches ( bench, 0.001 ), 0, "a wheel that moves on the car moves for the client" );

	world::entity spare = parentage_child ( bench.server, back, 0, 0.0, 1.0, 0.0 );

	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
	report.expect ( parentage_under ( bench, spare, back ), "and so does one put below it later" );

	world::entity frame = world::world_create ( bench.server );
	world::entity lamp = replication_make ( bench.server, 1.0, 0.0, 0.0, -1 );

	world::cells_put ( bench.server, frame, bench.server.types.position, lathe::position { { 5.0, 0.0, 0.0 } } );
	world::hierarchy_set_parent ( bench.server, lamp, frame, 0 );
	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
	report.expect ( parentage_under ( bench, lamp, frame ) && parentage_apart ( bench.server, lamp, bench.client, replication_mirror_of ( bench, lamp ) ) < 0.003, "a lamp comes with the plain entity it hangs on, or it would hang in the wrong place" );

}

void tests::attaching_and_changing_parents_reaches_clients ( check& report ) {

	replication_bench bench;
	net::sim_settings rough;

	rough.loss = 0.2;
	rough.jitter = 30000000ll;

	if ( !report.expect ( replication_open ( bench, &rough ), "a client joins over a line that loses and reorders packets" ) )
		return;

	world::entity first = replication_make ( bench.server, 10.0, 0.0, 0.0, -1 );
	world::entity second = replication_make ( bench.server, -10.0, 0.0, 0.0, -1 );
	world::entity crate = replication_make ( bench.server, 11.0, 1.0, 0.0, -1 );
	world::entity none;
	auto alike = [ & ] ( world::entity above, const char* said ) {

		parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
		report.expect ( parentage_under ( bench, crate, above ) && parentage_apart ( bench.server, crate, bench.client, replication_mirror_of ( bench, crate ) ) < 0.003, said );

	};

	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );

	world::entity same = replication_mirror_of ( bench, crate );

	world::transforms_attach ( bench.server, crate, first, true );
	alike ( first, "a crate put on a cart is on it for the client" );
	world::transforms_attach ( bench.server, crate, second, false );
	alike ( second, "moved to another cart it is on that one" );
	world::transforms_attach ( bench.server, crate, none, true );
	alike ( none, "and taken off it stands alone" );
	report.expect ( replication_mirror_of ( bench, crate ) == same, "it stays the same entity all along" );

	world::entity wheel = parentage_child ( bench.server, first, 0, 0.0, 0.0, 1.0 );

	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
	world::transforms_attach ( bench.server, wheel, none, true );
	replication_place ( bench.server, wheel, 3.0, 0.0, 3.0, 0.0 );
	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
	report.expect ( parentage_under ( bench, wheel, none ) && parentage_apart ( bench.server, wheel, bench.client, replication_mirror_of ( bench, wheel ) ) < 0.003, "a wheel that comes off is still sent" );

	world::transforms_attach ( bench.server, second, first, true );
	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
	report.expect ( parentage_under ( bench, second, first ), "one cart stands on the other" );
	world::transforms_attach ( bench.server, second, none, true );
	world::transforms_attach ( bench.server, first, second, true );
	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
	report.expect ( parentage_under ( bench, first, second ) && parentage_under ( bench, second, none ), "and when they change places in one tick, so do the client's" );
	report.same ( replication_mismatches ( bench, 0.001 ), 0, "with nothing out of place" );

}

void tests::a_parent_from_the_scene_is_found_by_its_place_in_it ( check& report ) {

	replication_bench bench;
	world::world* worlds [ 2 ] = { &bench.server, &bench.client };
	world::entity rooms [ 2 ];

	if ( !report.expect ( replication_open ( bench, nullptr ), "a client joins" ) )
		return;

	for ( int32_t i = 0; i < 2; i++ ) {

		if ( i == 1 )
			world::world_create ( bench.client );

		rooms [ i ] = world::world_create ( *worlds [ i ] );
		world::cells_put ( *worlds [ i ], rooms [ i ], worlds [ i ]->types.scene_entry, world::own_scene_entry { 0x500000007ull, 1, 0 } );
		world::cells_put ( *worlds [ i ], rooms [ i ], worlds [ i ]->types.position, lathe::position { { 20.0, 0.0, 0.0 } } );

	}

	world::entity lamp = replication_make ( bench.server, 1.0, 2.0, 0.0, -1 );

	world::hierarchy_set_parent ( bench.server, lamp, rooms [ 0 ], 3 );
	parentage_give ( bench, false );

	world::entity there = replication_mirror_of ( bench, lamp );

	report.expect ( there.valid ( ) && world::hierarchy_parent ( bench.client, there ) == rooms [ 1 ] && world::hierarchy_order ( bench.client, there ) == 3, "a lamp in a room of the scene hangs in the client's own room" );
	report.close ( world::transforms_world ( bench.client, there ).position.x, 21.0, 0.002, "where the server has it" );
	report.same ( bench.publisher.entities.count ( ), 1, "and the room itself is not sent" );
	world::world_add ( bench.server, rooms [ 0 ], bench.server.types.switched_off );
	parentage_give ( bench, false );
	report.expect ( world::world_has ( bench.client, there, bench.client.types.resting ), "a room turned off on the server turns the lamp off" );
	world::world_remove ( bench.server, rooms [ 0 ], bench.server.types.switched_off );
	parentage_give ( bench, false );
	report.expect ( !world::world_has ( bench.client, there, bench.client.types.resting ), "and on again with it" );

}

void tests::a_destroyed_parent_takes_only_what_is_still_below_it ( check& report ) {

	replication_bench bench;
	net::sim_settings rough;

	rough.loss = 0.2;

	if ( !report.expect ( replication_open ( bench, &rough ), "a client joins over a line that loses packets" ) )
		return;

	world::entity car = replication_make ( bench.server, 10.0, 0.0, 0.0, -1 );
	world::entity wheel = parentage_child ( bench.server, car, 0, 1.0, 0.0, 0.0 );
	world::entity driver = replication_make ( bench.server, 0.0, 1.0, 0.0, -1 );

	world::hierarchy_set_parent ( bench.server, driver, car, 1 );
	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );

	world::entity there = replication_mirror_of ( bench, car );
	world::entity turning = replication_mirror_of ( bench, wheel );
	world::entity seated = replication_mirror_of ( bench, driver );
	world::entity sticker = world::world_create ( bench.client );

	world::hierarchy_set_parent ( bench.client, sticker, there, 5 );
	report.expect ( parentage_under ( bench, wheel, car ) && parentage_under ( bench, driver, car ), "a car has a wheel and a driver" );
	world::transforms_attach ( bench.server, driver, world::entity ( ), true );
	world::hierarchy_destroy_tree ( bench.server, car );

	int32_t gone = 0;

	for ( int32_t i = 0; i < PARENTAGE_TESTS_SETTLE; i++ ) {

		replication_tick ( bench );
		gone += world::entities_alive ( bench.client.entities, seated ) && parentage_apart ( bench.server, driver, bench.client, seated ) < 0.003 ? 0 : 1;

	}

	report.expect ( !world::entities_alive ( bench.client.entities, there ) && !world::entities_alive ( bench.client.entities, turning ) && !world::entities_alive ( bench.client.entities, sticker ), "destroyed, it takes its wheel along, and what the client itself had put on it" );
	report.same ( gone, 0, "the driver who got out in that very tick never leaves or moves" );
	report.expect ( parentage_under ( bench, driver, world::entity ( ) ), "and stands alone" );

}

void tests::a_player_who_joins_late_gets_whole_trees ( check& report ) {

	replication_bench bench;

	if ( !report.expect ( replication_open ( bench, nullptr ), "a client joins" ) )
		return;

	world::entity tank = replication_make ( bench.server, 4.0, 0.0, 0.0, -1 );
	world::entity tower = parentage_child ( bench.server, tank, 0, 0.0, 2.0, 0.0 );
	world::entity barrel = parentage_child ( bench.server, tower, 0, 0.0, 0.0, 3.0 );
	world::entity late = replication_make ( bench.server, 0.0, 0.0, 0.0, -1 );

	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
	world::hierarchy_set_parent ( bench.server, tank, late, 0 );
	net::publisher_leave ( bench.publisher, 0 );

	for ( int32_t i = 0; i < 200; i++ ) {

		replication_place ( bench.server, tower, 0.0, 2.0, 0.0, 0.01 * i );
		bench.server.tick++;
		net::publisher_scan ( bench.publisher, bench.server );
		net::publisher_capture ( bench.publisher, bench.server, ++bench.tick, 1.0 / 60.0 );

	}

	world::world_start ( bench.client );
	net::mirror_start ( bench.mirror, bench.client );
	net::publisher_join ( bench.publisher, 0 );
	parentage_give ( bench, false );
	report.expect ( parentage_under ( bench, tank, late ) && parentage_under ( bench, tower, tank ) && parentage_under ( bench, barrel, tower ), "someone who joins 200 ticks later has the whole tree with the first messages, also below what was made last" );
	report.expect ( parentage_apart ( bench.server, barrel, bench.client, replication_mirror_of ( bench, barrel ) ) < 0.003, "turned as it is now" );

}

void tests::children_out_of_reach_leave_their_parents_behind ( check& report ) {

	replication_bench bench;

	if ( !report.expect ( replication_open ( bench, nullptr ), "a client joins" ) )
		return;

	world::entity eye = replication_make ( bench.server, 0.0, 0.0, 0.0, 0 );
	world::entity ship = replication_make ( bench.server, 30.0, 0.0, 0.0, -1 );
	world::entity mast = parentage_child ( bench.server, ship, 0, 0.0, 5.0, 0.0 );
	world::entity sailor = replication_make ( bench.server, 20.0, 0.0, 0.0, -1 );
	auto reach = [ & ] ( world::entity one, float far ) {

		stock::bytes_copy ( world::world_write ( bench.server, one, bench.server.types.net_entity ) + 12, &far, 4 );

	};

	world::hierarchy_set_parent ( bench.server, sailor, ship, 1 );
	reach ( sailor, 40.0f );
	reach ( ship, 100.0f );
	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
	report.expect ( parentage_under ( bench, mast, ship ) && !replication_mirror_of ( bench, sailor ).valid ( ), "a sailor 50 m away is out of reach at 40 m, though the ship at 30 m is not" );
	replication_place ( bench.server, sailor, 5.0, 0.0, 0.0, 0.0 );
	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
	report.expect ( parentage_under ( bench, sailor, ship ), "who comes on deck where the client looks" );
	replication_place ( bench.server, ship, 150.0, 0.0, 0.0, 0.0 );
	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
	report.expect ( !replication_mirror_of ( bench, ship ).valid ( ) && !replication_mirror_of ( bench, mast ).valid ( ) && !replication_mirror_of ( bench, sailor ).valid ( ) && world::world_count ( bench.client ) == 1, "a ship that sails off takes all of it along" );
	world::hierarchy_set_parent ( bench.server, eye, ship, 2 );
	parentage_run ( bench, PARENTAGE_TESTS_SETTLE );
	report.expect ( parentage_under ( bench, eye, ship ) && parentage_under ( bench, mast, ship ), "and whoever stands on it always has it" );

}

void tests::a_child_waits_for_a_parent_that_arrives_later ( check& report ) {

	replication_bench bench;

	if ( !report.expect ( replication_open ( bench, nullptr ), "a client joins" ) )
		return;

	world::entity cart = replication_make ( bench.server, 10.0, 0.0, 0.0, -1 );
	world::entity crate = replication_make ( bench.server, 3.0, 0.0, 0.0, -1 );

	parentage_give ( bench, false );

	world::entity trailer = replication_make ( bench.server, 20.0, 0.0, 0.0, -1 );
	world::entity lid = parentage_child ( bench.server, trailer, 0, 0.0, 1.0, 0.0 );

	world::transforms_attach ( bench.server, crate, trailer, false );
	parentage_give ( bench, true );
	report.expect ( parentage_under ( bench, crate, trailer ) && parentage_under ( bench, lid, trailer ), "with every message in the wrong order, both are below the trailer once it is there" );
	report.expect ( parentage_apart ( bench.server, crate, bench.client, replication_mirror_of ( bench, crate ) ) < 0.003 && parentage_apart ( bench.server, lid, bench.client, replication_mirror_of ( bench, lid ) ) < 0.003, "in their places" );
	report.expect ( bench.mirror.waiting.empty ( ) && bench.mirror.broken == 0, "and nothing waits any longer" );

	world::entity crane = replication_make ( bench.server, 40.0, 0.0, 0.0, -1 );

	world::transforms_attach ( bench.server, crate, crane, false );
	bench.tick++;
	bench.server.tick++;
	net::publisher_scan ( bench.publisher, bench.server );
	net::publisher_capture ( bench.publisher, bench.server, bench.tick, 1.0 / 60.0 );
	net::publisher_views ( bench.publisher, bench.server, 0 );

	stock::pack_writer snapshot;
	world::entity there = replication_mirror_of ( bench, crate );
	double before = world::transforms_world ( bench.client, there ).position.x;

	net::publisher_write ( bench.publisher, 0, bench.tick, 0, bench.budget, snapshot );
	net::mirror_take ( bench.mirror, bench.client, snapshot.bytes.data ( ), snapshot.bytes.count ( ) );
	report.expect ( world::transforms_world ( bench.client, there ).position.x == before && parentage_under ( bench, crate, trailer ), "a crate whose new parent is not there yet stays where it is instead of jumping to the middle of the world" );
	report.expect ( parentage_under ( bench, cart, world::entity ( ) ), "and others are left alone" );

}

void tests::entity_fields_find_what_arrives_after_them ( check& report ) {

	replication_bench bench;
	world::type_record holder;
	stock::text why;
	int32_t types [ 2 ] = { TYPES_NONE, TYPES_NONE };
	world::world* worlds [ 2 ] = { &bench.server, &bench.client };

	holder.name = stock::text ( "test::holder" );
	holder.size = 24;
	holder.align = 8;
	holder.fields.push ( world::field_make ( "weapon", world::field_kind::ENTITY, 0 ) );
	holder.fields.push ( world::field_make ( "shown", world::field_kind::ENTITY, 8 ) );
	holder.fields.push ( world::field_make ( "itself", world::field_kind::ENTITY, 16 ) );
	holder.fields [ 1 ].replicate = TYPES_REPLICATE_ON;

	if ( !report.expect ( replication_open ( bench, nullptr ), "a client joins" ) )
		return;

	for ( int32_t i = 0; i < 2; i++ )
		world::types_add ( worlds [ i ]->types, holder, types [ i ], why );

	net::publisher_start ( bench.publisher, bench.server, 4 );
	net::publisher_join ( bench.publisher, 0 );
	net::mirror_start ( bench.mirror, bench.client );

	world::entity soldier = replication_make ( bench.server, 1.0, 0.0, 0.0, -1 );
	world::entity rifle = parentage_child ( bench.server, soldier, 0, 0.5, 1.0, 0.0 );
	world::entity scope = parentage_child ( bench.server, rifle, 0, 0.0, 0.1, 0.0 );
	const world::entity links [ 3 ] = { rifle, scope, soldier };

	stock::bytes_copy ( world::world_add ( bench.server, soldier, types [ 0 ] ), links, 24 );
	parentage_give ( bench, false );

	const uint8_t* cell = world::world_read ( bench.client, replication_mirror_of ( bench, soldier ), types [ 1 ] );
	world::entity seen [ 3 ];

	if ( !report.expect ( cell != nullptr, "a soldier arrives" ) )
		return;

	stock::bytes_copy ( seen, cell, 24 );
	report.expect ( seen [ 0 ].valid ( ) && seen [ 0 ] == replication_mirror_of ( bench, rifle ), "whose field for the rifle holds it, though the rifle came after" );
	report.expect ( seen [ 1 ].valid ( ) && seen [ 1 ] == replication_mirror_of ( bench, scope ), "as does a replicated one" );
	report.expect ( seen [ 2 ] == replication_mirror_of ( bench, soldier ) && bench.mirror.unmet.empty ( ), "and one that names the soldier" );

}

void tests::parent_links_from_strangers_stay_a_tree ( check& report ) {

	replication_bench bench;
	net::entity_link link;
	net::entity_link back;
	stock::random_state random = stock::random_seeded ( 7007 );
	bool alike = true;

	for ( int32_t i = 0; i < 2000; i++ ) {

		stock::pack_writer out;

		link.kind = static_cast < net::link_kind > ( i % 3 );
		link.above = i % 3 == 0 ? 0 : ( i % 3 == 2 ? static_cast < uint64_t > ( stock::random_next ( random ) ) << 32 : 0 ) + stock::random_next ( random ) % 1000 + 1;
		link.order = i % 3 == 0 ? 0 : static_cast < int32_t > ( stock::random_next ( random ) );
		net::parentage_put ( link, out );
		out.finish ( );

		stock::pack_reader in ( out.bytes.data ( ), out.bytes.count ( ) );

		alike = alike && net::parentage_take ( in, back ) && net::parentage_same ( link, back );

	}

	report.expect ( alike, "links read back as they were written" );

	stock::pack_writer odd;

	odd.bits ( 3, 2 );
	odd.varint ( 5 );
	odd.signed_varint ( 0 );
	odd.finish ( );

	stock::pack_reader third ( odd.bytes.data ( ), odd.bytes.count ( ) );

	report.expect ( !net::parentage_take ( third, back ), "a kind that does not exist is refused" );
	odd.clear ( );
	odd.bits ( 1, 2 );
	odd.varint ( 0x100000000ull );
	odd.signed_varint ( 0 );
	odd.finish ( );

	stock::pack_reader wide ( odd.bytes.data ( ), odd.bytes.count ( ) );

	report.expect ( !net::parentage_take ( wide, back ), "and a network id that is too large" );

	if ( !report.expect ( replication_open ( bench, nullptr ), "a client joins" ) )
		return;

	for ( int32_t i = 0; i < 100; i++ )
		replication_make ( bench.server, i, 0.0, 0.0, -1 );

	parentage_give ( bench, false );

	auto tell = [ & ] ( uint32_t number, uint32_t entries, uint32_t ( *above ) ( uint32_t net ) ) {

		stock::pack_writer out;

		out.u8 ( MESSAGES_SNAPSHOT );
		out.varint ( number );
		out.varint ( number );
		out.varint ( 0 );
		out.u8 ( 0 );

		if ( bench.publisher.catalog.guessing )
			out.u16 ( 0 );

		out.u16 ( static_cast < uint16_t > ( entries | net::halting_write ( net::halting ( ), lathe::flow ( ), number, out ) << MESSAGES_FACTS_AT ) );

		for ( uint32_t i = 0; i < entries; i++ ) {

			uint32_t net = i % 100 + 1;
			net::entity_state state = bench.publisher.entities [ static_cast < int32_t > ( net ) - 1 ].history.back ( ).state;

			state.link.kind = net::link_kind::NETWORK;
			state.link.above = above ( net );
			out.varint ( net );
			out.varint ( 0 );
			net::state_encode ( out, bench.publisher.catalog, state, nullptr );

		}

		out.finish ( );

		return net::mirror_take ( bench.mirror, bench.client, out.bytes.data ( ), out.bytes.count ( ) );

	};

	auto deepest = [ & ] ( ) {

		int32_t most = 0;

		for ( const net::mirrored& one : bench.mirror.entities ) {

			int32_t depth = 0;

			for ( world::entity at = one.local; at.valid ( ) && depth < 1000; at = world::hierarchy_parent ( bench.client, at ) )
				depth++;

			most = stock::max ( most, depth );

		}

		return most;

	};

	report.expect ( tell ( 1000, 100, [ ] ( uint32_t net ) { return net % 100 + 1; } ), "a server says that a hundred entities stand on each other in a ring" );
	report.expect ( deepest ( ) == TRANSFORMS_DEPTH, "the ring is not closed, and no chain is longer than the engine follows" );
	report.expect ( tell ( 1001, 100, [ ] ( uint32_t net ) { return net; } ) && deepest ( ) == 1, "none can stand on itself" );
	report.expect ( tell ( 1002, 150, [ ] ( uint32_t ) { return 1u; } ) && deepest ( ) == 2, "and naming half of them twice does no harm" );

	stock::list < stock::list < uint8_t > > heard;
	world::entity root = world::entities_at ( bench.server.entities, bench.publisher.entities [ 0 ].local.index );

	for ( int32_t i = 1; i < 8; i++ )
		world::hierarchy_set_parent ( bench.server, bench.publisher.entities [ i ].local, bench.publisher.entities [ i - 1 ].local, i );

	parentage_child ( bench.server, root, 9, 1.0, 1.0, 1.0 );
	net::publisher_leave ( bench.publisher, 0 );
	net::publisher_join ( bench.publisher, 0 );
	net::publisher_scan ( bench.publisher, bench.server );
	net::publisher_capture ( bench.publisher, bench.server, 2000, 1.0 / 60.0 );
	net::publisher_views ( bench.publisher, bench.server, 0 );

	for ( const net::outgoing& one : bench.publisher.reliable )
		heard.push ( one.bytes );

	bench.publisher.reliable.clear ( );

	stock::pack_writer snapshot;

	net::publisher_write ( bench.publisher, 0, 2000, 0, bench.budget, snapshot );
	heard.push ( snapshot.bytes );

	for ( int32_t i = 0; i < 20000; i++ ) {

		stock::list < uint8_t > bytes = heard [ static_cast < int32_t > ( stock::random_next ( random ) % static_cast < uint32_t > ( heard.count ( ) ) ) ];
		int32_t hits = static_cast < int32_t > ( stock::random_next ( random ) % 4 );

		for ( int32_t k = 0; k < hits; k++ )
			bytes [ static_cast < int32_t > ( stock::random_next ( random ) % static_cast < uint32_t > ( bytes.count ( ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( random ) );

		net::mirror_take ( bench.mirror, bench.client, bytes.data ( ), bytes.count ( ) );

	}

	report.expect ( deepest ( ) <= TRANSFORMS_DEPTH, "20,000 damaged messages leave a tree" );
	report.expect ( bench.mirror.unmet.count ( ) <= STATES_UNMET_MOST && bench.mirror.waiting.count ( ) <= bench.mirror.by_net.count ( ), "and what waits stays limited" );

}

void tests::what_a_player_drives_is_guessed_with_its_parts ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;

	rough.delay = 40000000ll;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a player joins, 40 ms away" ) )
		return;

	world::entity turret = parentage_child ( bench.server, bench.avatar, 0, 0.0, 2.0, 0.0 );
	lathe::input drive;

	world::world_add ( bench.server, turret, bench.server.types.net_input );
	world::world_add ( bench.server, turret, bench.runner );
	drive.move.x = 1.0f;

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, drive );

	world::entity owned = net::client_side_owned ( bench.player );
	const world::entity* below = nullptr;

	if ( !report.expect ( world::hierarchy_children ( bench.client, owned, below ) == 1 && net::ids_net ( bench.player.replicas.ids, owned ) == net::ids_net ( bench.authority.replicas.ids, bench.avatar ), "the player drives the hull, with a turret on it" ) )
		return;

	world::entity guessed = below [ 0 ];
	int64_t corrections = bench.player.corrections;
	double ahead = world::transforms_local ( bench.client, guessed ).position.x - world::transforms_local ( bench.server, turret ).position.x;

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, drive );

	report.expect ( ahead > 0.1, "the turret answers the player's keys at once, before the server says so" );
	report.same ( bench.player.corrections, corrections, "and every guess about it was right" );

	bench.player.traced.on = true;
	bench.player.traced.kept.clear ( );
	replication_place ( bench.server, turret, 0.0, 2.0, 7.0, 0.0 );

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, lathe::input ( ) );

	int32_t wrong = 0;

	for ( const net::traced_tick& one : bench.player.traced.kept )
		wrong += one.ruling != net::trace_ruling::RIGHT && one.net == net::ids_net ( bench.authority.replicas.ids, turret ) ? 1 : 0;

	report.expect ( bench.player.corrections > corrections && wrong > 0, "when the server alone moves the turret, the player's is put right, and the list of guesses names it" );
	report.expect ( stock::abs ( world::transforms_local ( bench.client, guessed ).position.z - world::transforms_local ( bench.server, turret ).position.z ) < 0.01 && parentage_apart ( bench.server, turret, bench.client, guessed ) < 0.02, "both have it in the same place again" );

	world::entity drone = replication_make ( bench.server, 5.0, 3.0, 5.0, 0 );

	world::world_add ( bench.server, drone, bench.server.types.net_input );
	world::world_add ( bench.server, drone, bench.runner );

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, lathe::input ( ) );

	corrections = bench.player.corrections;

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, drive );

	world::entity flown = net::ids_local ( bench.player.replicas.ids, net::ids_net ( bench.authority.replicas.ids, drone ) );

	report.expect ( flown.valid ( ) && world::transforms_world ( bench.client, flown ).position.x > world::transforms_world ( bench.server, drone ).position.x + 0.1, "a second entity the player owns, apart from the tank, is ahead of the server too" );
	report.same ( bench.player.corrections, corrections, "without a wrong guess" );
	report.expect ( net::client_side_owned ( bench.player ) == owned, "and the tank is still the player's own entity" );

}

void tests::what_a_pushed_body_carries_stays_on_it ( check& report ) {

	int64_t corrections [ 2 ] = { };
	double apart = 0.0;

	for ( int32_t loaded = 0; loaded < 2; loaded++ ) {

		ahead_bench bench;

		if ( !bench.open ( report, false, 8.0f ) )
			return;

		world::world& client = bench.match.client;
		net::client_side& player = bench.match.player;
		world::entity carriers [ 2 ] = { bench.crate, bench.player };
		world::entity loads [ 2 ];

		for ( int32_t i = 0; loaded == 1 && i < 2; i++ )
			loads [ i ] = parentage_child ( bench.match.server, carriers [ i ], 0, 0.0, 0.75, 0.0 );

		for ( int32_t t = 0; t < PREDICTION_RATE * 3; t++ ) {

			if ( t == PREDICTION_RATE )
				corrections [ loaded ] = player.corrections + player.ahead.corrections;

			bench.step ( t < PREDICTION_RATE ? 0.0f : 1.0f );

			if ( loaded == 0 || t < PREDICTION_RATE )
				continue;

			net::client_side_view_begin ( player, 0.0 );

			for ( int32_t i = 0; i < 2; i++ ) {

				world::entity load = net::ids_local ( player.replicas.ids, net::ids_net ( bench.match.authority.replicas.ids, loads [ i ] ) );
				world::entity carrier = i == 0 ? bench.seen : player.owned;
				stock::vector3 off = stock::relative ( world::transforms_world ( client, load ).position, world::transforms_world ( client, carrier ).position );

				apart = stock::max ( apart, load.valid ( ) ? static_cast < double > ( stock::abs ( stock::length ( off ) - 0.75f ) ) : 1.0 );

			}

			net::client_side_view_end ( player );

		}

		corrections [ loaded ] = player.corrections + player.ahead.corrections - corrections [ loaded ];
		report.expect ( ahead_place ( bench.match.server, bench.crate ) > 4.0, loaded == 1 ? "a player with a hat pushes a crate with a bottle on it" : "a player pushes a crate" );

	}

	report.expect ( apart < 0.001, stock::writer ( ).add ( "drawn ahead of the server, hat and bottle are at most " ).fixed ( apart * 1000.0, 3 ).add ( " mm off their places" ).get ( ) );
	report.expect ( corrections [ 1 ] <= corrections [ 0 ] + 2, stock::writer ( ).add ( "and the game is put right " ).number ( corrections [ 1 ] ).add ( " times, against " ).number ( corrections [ 0 ] ).add ( " without them" ).get ( ) );

}

void tests::a_seat_taken_on_the_server_is_taken_on_the_client ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;

	rough.delay = 40000000ll;
	rough.loss = 0.05;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a player joins over a line that loses packets" ) )
		return;

	world::entity ferry = prediction_target ( bench, 6.0, 0.0, 2.0f, 40.0f );
	lathe::input walk;

	walk.move.y = 0.5f;

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, lathe::input ( ) );

	world::transforms_attach ( bench.server, bench.avatar, ferry, true );

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, walk );

	world::entity owned = net::client_side_owned ( bench.player );

	report.expect ( world::hierarchy_parent ( bench.client, owned ) == net::ids_local ( bench.player.replicas.ids, net::ids_net ( bench.authority.replicas.ids, ferry ) ), "a player the server puts on a ferry is on it" );

	int64_t corrections = bench.player.corrections;

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, walk );

	report.same ( bench.player.corrections, corrections, "and walks on it without one wrong guess" );
	world::transforms_attach ( bench.server, bench.avatar, world::entity ( ), true );

	for ( int32_t i = 0; i < PREDICTION_RATE; i++ )
		prediction_step ( bench, lathe::input ( ) );

	report.expect ( !world::hierarchy_parent ( bench.client, owned ).valid ( ) && parentage_apart ( bench.server, bench.avatar, bench.client, owned ) < 0.02, "let off, the player stands where the server says" );

}

void tests::others_are_drawn_on_the_parent_they_had ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;

	rough.delay = 50000000ll;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a player joins, 50 ms away" ) )
		return;

	const float speed = 6.0f;
	world::entity cart = prediction_target ( bench, -10.0, 0.0, speed, 100.0f );
	world::entity rider = replication_make ( bench.server, -10.0, 1.0, 0.0, -1 );
	stock::list < double > stood;
	double most = 0.0;
	int32_t looked = 0;

	for ( int32_t i = 0; i < PREDICTION_RATE * 3; i++ ) {

		if ( i == PREDICTION_RATE )
			world::transforms_attach ( bench.server, rider, cart, true );

		if ( i == PREDICTION_RATE * 2 )
			world::transforms_attach ( bench.server, rider, world::entity ( ), true );

		prediction_step ( bench, lathe::input ( ) );

		while ( stood.count ( ) <= bench.authority.tick )
			stood.push ( world::transforms_world ( bench.server, rider ).position.x );

		world::entity there = net::ids_local ( bench.player.replicas.ids, net::ids_net ( bench.authority.replicas.ids, rider ) );
		int64_t from = static_cast < int64_t > ( bench.player.view_time );

		if ( i < PREDICTION_RATE / 2 || !there.valid ( ) || from + 1 >= stood.count ( ) )
			continue;

		net::client_side_view_begin ( bench.player, 0.0 );

		double part = bench.player.view_time - static_cast < double > ( from );
		double wanted = stood [ static_cast < int32_t > ( from ) ] * ( 1.0 - part ) + stood [ static_cast < int32_t > ( from ) + 1 ] * part;

		most = stock::max ( most, stock::abs ( world::transforms_world ( bench.client, there ).position.x - wanted ) );
		looked++;
		net::client_side_view_end ( bench.player );

	}

	report.expect ( looked > PREDICTION_RATE * 2, "a rider gets on a moving cart and off again while the player watches" );
	report.expect ( most <= static_cast < double > ( speed ) * 2.0 / PREDICTION_RATE + 0.01, "drawn in the past, the rider is never further off than the cart goes in two ticks" );

}

void tests::a_shot_finds_what_rode_on_something_when_it_was_fired ( check& report ) {

	world::world game;
	net::rewind_history history;

	world::world_start ( game );
	net::rewind_start ( history, 32, 1 );

	world::entity cart = replication_make ( game, 0.0, 0.0, 0.0, 2 );
	world::entity target = parentage_child ( game, cart, 0, 1.0, 0.0, 0.0 );
	world::entity driver = replication_make ( game, 0.0, 0.0, 0.0, 2 );
	world::entity enemy = replication_make ( game, 0.0, 0.0, 9.0, 3 );

	world::world_add ( game, target, game.types.collider_3d );
	net::parentage_mark ( game );

	for ( int64_t tick = 0; tick < 10; tick++ ) {

		replication_place ( game, cart, static_cast < double > ( tick ), 0.0, 0.0, 0.0 );

		if ( tick == 5 )
			world::transforms_attach ( game, target, world::entity ( ), true );

		if ( tick >= 5 )
			replication_place ( game, target, 50.0, 0.0, 0.0, 0.0 );

		if ( tick == 8 )
			world::hierarchy_set_parent ( game, target, enemy, 0 );

		net::rewind_record ( history, game, tick );

	}

	auto stands = [ & ] ( double when, world::entity shooter ) {

		stock::list < world::moved_transform > moved;

		net::rewind_places ( history, game, when, shooter, moved );

		return world::transforms_world ( game, target, &moved ).position.x;

	};

	report.close ( stands ( 3.5, enemy ), 4.5, 0.001, "half way between two ticks a target on the cart is one meter ahead of where the cart was" );
	report.close ( stands ( 6.0, enemy ), 50.0, 0.001, "after it came off it is where it stood, whatever it hangs on now" );
	world::hierarchy_set_parent ( game, target, cart, 0 );
	report.close ( stands ( 6.0, enemy ), 50.0, 0.001, "also when it is on the cart again" );
	replication_place ( game, target, 1.0, 0.0, 0.0, 0.0 );
	report.close ( stands ( 3.0, driver ), 10.0, 0.001, "for the player who drives the cart it stays in the present, where that player's own game has it" );

}

void tests::parentage_tests ( suite& into ) {

	into.add ( "a_networked_entity_brings_what_is_below_it", a_networked_entity_brings_what_is_below_it );
	into.add ( "attaching_and_changing_parents_reaches_clients", attaching_and_changing_parents_reaches_clients );
	into.add ( "a_parent_from_the_scene_is_found_by_its_place_in_it", a_parent_from_the_scene_is_found_by_its_place_in_it );
	into.add ( "a_destroyed_parent_takes_only_what_is_still_below_it", a_destroyed_parent_takes_only_what_is_still_below_it );
	into.add ( "a_player_who_joins_late_gets_whole_trees", a_player_who_joins_late_gets_whole_trees );
	into.add ( "children_out_of_reach_leave_their_parents_behind", children_out_of_reach_leave_their_parents_behind );
	into.add ( "a_child_waits_for_a_parent_that_arrives_later", a_child_waits_for_a_parent_that_arrives_later );
	into.add ( "entity_fields_find_what_arrives_after_them", entity_fields_find_what_arrives_after_them );
	into.add ( "parent_links_from_strangers_stay_a_tree", parent_links_from_strangers_stay_a_tree );
	into.add ( "what_a_player_drives_is_guessed_with_its_parts", what_a_player_drives_is_guessed_with_its_parts );
	into.add ( "what_a_pushed_body_carries_stays_on_it", what_a_pushed_body_carries_stays_on_it );
	into.add ( "a_seat_taken_on_the_server_is_taken_on_the_client", a_seat_taken_on_the_server_is_taken_on_the_client );
	into.add ( "others_are_drawn_on_the_parent_they_had", others_are_drawn_on_the_parent_they_had );
	into.add ( "a_shot_finds_what_rode_on_something_when_it_was_fired", a_shot_finds_what_rode_on_something_when_it_was_fired );

}