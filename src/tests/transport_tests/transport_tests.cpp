#include "tests/transport_tests/transport_tests.h"
#include "stock/ciphers/curve25519/curve25519.h"
#include "stock/codecs/packing/packing.h"
#include "stock/codecs/hmac/hmac.h"
#include "stock/codecs/hex/hex.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"
#include "os/time/clock/clock.h"

void tests::transport_step ( net::endpoint* const* all, int32_t count, int64_t& now, int64_t step ) {

	now += step;

	for ( int32_t i = 0; i < count; i++ )
		net::endpoint_update ( *all [ i ], now );

}

bool tests::transport_pair_open ( transport_pair& pair, const net::link_settings& settings, const net::sim_settings* conditions ) {

	net::link_settings server_settings = settings;
	net::link_settings client_settings = settings;

	server_settings.seed = settings.seed == 0 ? 11 : settings.seed;
	client_settings.seed = server_settings.seed + 1;

	stock::text why;

	if ( !net::endpoint_open_hub ( pair.server, server_settings, pair.hub, why ) || !net::endpoint_open_hub ( pair.client, client_settings, pair.hub, why ) )
		return false;

	if ( conditions ) {

		net::sim_settings server_side = *conditions;
		net::sim_settings client_side = *conditions;

		client_side.seed = conditions->seed + 7;
		net::endpoint_simulate ( pair.server, server_side );
		net::endpoint_simulate ( pair.client, client_side );

	}

	net::endpoint_serve ( pair.server );

	return net::endpoint_connect ( pair.client, net::endpoint_address ( pair.server ), pair.now, why );

}

bool tests::transport_no_entropy ( void*, int64_t ) {

	return false;

}

bool tests::transport_known_entropy ( void* into, int64_t size ) {

	stock::bytes_fill ( into, 0xA5, size );

	return true;

}

bool tests::transport_pair_wait ( transport_pair& pair, int64_t most ) {

	net::endpoint* both [ 2 ] = { &pair.server, &pair.client };
	int64_t until = pair.now + most;

	while ( pair.now < until ) {

		transport_step ( both, 2, pair.now, TRANSPORT_STEP );

		if ( net::endpoint_connected ( pair.client, 0 ) && net::endpoint_count ( pair.server ) == 1 )
			return true;

	}

	return false;

}

void tests::transport_payload ( int32_t index, int32_t size, stock::list < uint8_t >& out ) {

	out.clear ( );

	if ( size < 8 )
		size = 8;

	out.resize ( size );
	stock::bytes_copy ( out.data ( ), &index, 4 );
	stock::bytes_copy ( out.data ( ) + 4, &size, 4 );

	for ( int32_t i = 8; i < size; i++ )
		out [ i ] = static_cast < uint8_t > ( ( index * 31 + i * 7 ) ^ ( i >> 8 ) );

}

int32_t tests::transport_payload_index ( const stock::list < uint8_t >& bytes ) {

	int32_t index = -1;

	if ( bytes.count ( ) >= 8 )
		stock::bytes_copy ( &index, bytes.data ( ), 4 );

	return index;

}

bool tests::transport_payload_fine ( const stock::list < uint8_t >& bytes ) {

	if ( bytes.count ( ) < 8 )
		return false;

	int32_t index = 0;
	int32_t size = 0;

	stock::bytes_copy ( &index, bytes.data ( ), 4 );
	stock::bytes_copy ( &size, bytes.data ( ) + 4, 4 );

	if ( size != bytes.count ( ) )
		return false;

	for ( int32_t i = 8; i < size; i++ )
		if ( bytes [ i ] != static_cast < uint8_t > ( ( index * 31 + i * 7 ) ^ ( i >> 8 ) ) )
			return false;

	return true;

}

net::sim_settings tests::transport_rough ( uint64_t seed ) {

	net::sim_settings rough;

	rough.delay = 30000000ll;
	rough.jitter = 20000000ll;
	rough.loss = 0.2f;
	rough.duplicate = 0.1f;
	rough.reorder = 0.1f;
	rough.seed = seed;

	return rough;

}

void tests::packing_reads_back_what_it_wrote ( check& report ) {

	stock::pack_writer out;
	const uint8_t raw [ 5 ] = { 1, 2, 3, 250, 255 };

	out.bits ( 5, 3 );
	out.flag ( true );
	out.u16 ( 0xBEEF );
	out.varint ( 0 );
	out.varint ( 127 );
	out.varint ( 128 );
	out.varint ( 0xFFFFFFFFFFFFFFFFull );
	out.signed_varint ( -1 );
	out.signed_varint ( -1000000 );
	out.f32 ( -2.5f );
	out.f64 ( 1.0 / 3.0 );
	out.raw ( raw, 5 );
	out.bits ( 0x12345, 17 );
	out.u64 ( 0x0123456789ABCDEFull );
	out.finish ( );

	stock::pack_reader in ( out.bytes.data ( ), out.bytes.count ( ) );
	uint8_t back [ 5 ] = { };

	report.same ( in.bits ( 3 ), 5, "three bits" );
	report.expect ( in.flag ( ), "a flag" );
	report.same ( in.u16 ( ), 0xBEEF, "a 16-bit value across a byte edge" );
	report.expect ( in.varint ( ) == 0 && in.varint ( ) == 127 && in.varint ( ) == 128, "small varints" );
	report.expect ( in.varint ( ) == 0xFFFFFFFFFFFFFFFFull, "the largest varint" );
	report.expect ( in.signed_varint ( ) == -1 && in.signed_varint ( ) == -1000000, "signed varints" );
	report.expect ( in.f32 ( ) == -2.5f && in.f64 ( ) == 1.0 / 3.0, "floats keep every bit" );
	report.expect ( in.raw ( back, 5 ) && stock::bytes_equal ( back, raw, 5 ), "raw bytes off the byte edge" );
	report.same ( in.bits ( 17 ), 0x12345, "seventeen bits" );
	report.expect ( in.u64 ( ) == 0x0123456789ABCDEFull, "a 64-bit value" );
	report.expect ( !in.failed && in.left_bits ( ) < 8, "and nothing is left but padding" );
	report.same ( stock::pack_varint_size ( 127 ), 1, "127 takes one byte" );
	report.same ( stock::pack_varint_size ( 128 ), 2, "128 takes two" );
	report.same ( stock::pack_varint_size ( 0xFFFFFFFFFFFFFFFFull ), 10, "and the largest takes ten" );

}

void tests::packing_refuses_to_read_past_the_end ( check& report ) {

	const uint8_t two [ 2 ] = { 0xFF, 0x01 };
	stock::pack_reader short_read ( two, 2 );

	report.same ( short_read.u16 ( ), 0x01FF, "two bytes read" );
	report.expect ( short_read.u8 ( ) == 0 && short_read.failed, "a third is refused and marks the reader" );
	report.expect ( short_read.u32 ( ) == 0 && short_read.left_bits ( ) == 0, "and the reader stays failed" );

	const uint8_t endless [ 12 ] = { 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x01 };
	stock::pack_reader overlong ( endless, 12 );

	overlong.varint ( );
	report.expect ( overlong.failed, "a varint longer than ten bytes is refused" );

	const uint8_t too_high [ 10 ] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x02 };
	stock::pack_reader overflow ( too_high, 10 );

	overflow.varint ( );
	report.expect ( overflow.failed, "and so is one past 64 bits" );

	uint8_t room [ 4 ] = { };
	stock::pack_reader raw ( two, 2 );

	report.expect ( !raw.raw ( room, 3 ) && raw.failed, "raw bytes past the end are refused" );

	stock::pack_reader skip ( two, 2 );

	report.expect ( !skip.skip ( 3 ) && !skip.skip ( -1 ), "and so are skips past the end" );

}

void tests::hmac_sha256_matches_rfc_4231 ( check& report ) {

	uint8_t key_one [ 20 ];
	uint8_t key_six [ 131 ];
	uint8_t made [ SHA256_SIZE ] = { };

	stock::bytes_fill ( key_one, 0x0B, 20 );
	stock::bytes_fill ( key_six, 0xAA, 131 );
	stock::hmac_sha256_of ( key_one, 20, "Hi There", 8, made );
	report.same ( stock::hex_write ( made, SHA256_SIZE ), "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7", "test case 1" );
	stock::hmac_sha256_of ( "Jefe", 4, "what do ya want for nothing?", 28, made );
	report.same ( stock::hex_write ( made, SHA256_SIZE ), "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843", "test case 2, a key shorter than the output" );

	const char* long_data = "Test Using Larger Than Block-Size Key - Hash Key First";

	stock::hmac_sha256_of ( key_six, 131, long_data, stock::length ( long_data ), made );
	report.same ( stock::hex_write ( made, SHA256_SIZE ), "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54", "test case 6, a key longer than a block" );

}

void tests::acks_cover_the_last_33_packets ( check& report ) {

	net::received_window window;

	report.expect ( net::received_note ( window, 65530 ), "the first packet is new" );
	report.expect ( !net::received_note ( window, 65530 ), "and a second copy is not" );

	for ( uint16_t s = 65531; s != 4; s++ )
		if ( s % 3 != 0 )
			net::received_note ( window, s );

	report.same ( window.latest, 2, "the newest wraps past 65535" );
	report.expect ( net::received_seen ( window, 65534 ) && net::received_seen ( window, 1 ) && !net::received_seen ( window, 65535 ) && !net::received_seen ( window, 0 ), "the bits remember what came across the wrap, and the gaps" );
	report.expect ( net::received_note ( window, 0 ) && net::received_seen ( window, 0 ), "a late packet fills its gap" );
	report.expect ( !net::received_note ( window, 0 ), "but only once" );

	for ( uint16_t s = 3; s <= 33; s++ )
		net::received_note ( window, s );

	report.expect ( net::received_seen ( window, 1 ) && !net::received_note ( window, 0 ), "32 back is still known, and 33 back is too old to take" );
	report.expect ( net::sequence_newer ( 1, 65535 ) && !net::sequence_newer ( 65535, 1 ) && !net::sequence_newer ( 7, 7 ), "newer is judged across the wrap" );

}

void tests::transport_connects_and_trades_messages ( check& report ) {

	transport_pair pair;
	net::link_settings settings;

	if ( !report.expect ( transport_pair_open ( pair, settings, nullptr ), "a server and a client open on the hub" ) )
		return;

	if ( !report.expect ( transport_pair_wait ( pair, 1000000000ll ), "the client connects within a second" ) )
		return;

	report.expect ( pair.server.events.count ( ) == 1 && pair.server.events [ 0 ].kind == net::link_event_kind::CONNECTED, "the server tells of one new connection" );
	report.expect ( pair.client.events.count ( ) == 1 && pair.client.events [ 0 ].kind == net::link_event_kind::CONNECTED && pair.client.links [ 0 ].slot == 0, "and the client of its own, in slot 0" );
	report.expect ( stock::bytes_equal ( pair.server.links [ 0 ].keys.sending, pair.client.links [ 0 ].keys.receiving, PACKETS_KEY_BYTES ) && stock::bytes_equal ( pair.client.links [ 0 ].keys.sending, pair.server.links [ 0 ].keys.receiving, PACKETS_KEY_BYTES ) && !stock::bytes_equal ( pair.client.links [ 0 ].keys.sending, pair.client.links [ 0 ].keys.receiving, PACKETS_KEY_BYTES ), "both sides reach the same two keys, one for each way" );

	stock::list < uint8_t > bytes;
	net::endpoint* both [ 2 ] = { &pair.server, &pair.client };

	transport_payload ( 1, 100, bytes );
	report.expect ( net::endpoint_send ( pair.client, 0, net::channel::UNRELIABLE, bytes.data ( ), bytes.count ( ) ), "an unreliable message is queued" );
	transport_payload ( 2, 200, bytes );
	net::endpoint_send ( pair.client, 0, net::channel::SEQUENCED, bytes.data ( ), bytes.count ( ) );
	transport_payload ( 3, 3000, bytes );
	net::endpoint_send ( pair.client, 0, net::channel::RELIABLE, bytes.data ( ), bytes.count ( ) );
	transport_payload ( 4, 50, bytes );
	net::endpoint_send ( pair.server, 0, net::channel::RELIABLE, bytes.data ( ), bytes.count ( ) );

	for ( int32_t i = 0; i < 20; i++ )
		transport_step ( both, 2, pair.now, TRANSPORT_STEP );

	net::delivered got;
	int32_t seen = 0;
	bool fine = true;

	while ( net::endpoint_receive ( pair.server, 0, got ) ) {

		seen++;
		fine = fine && transport_payload_fine ( got.bytes );

	}

	report.same ( seen, 3, "the server gets all three" );
	report.expect ( fine, "whole and unchanged" );
	report.expect ( net::endpoint_receive ( pair.client, 0, got ) && transport_payload_index ( got.bytes ) == 4 && got.on == net::channel::RELIABLE, "and the client gets the server's" );

	transport_payload ( 5, LINKS_SINGLE_MOST + 1, bytes );
	report.expect ( !net::endpoint_send ( pair.client, 0, net::channel::UNRELIABLE, bytes.data ( ), bytes.count ( ) ), "an unreliable message larger than a packet is refused" );
	report.expect ( !net::endpoint_send ( pair.client, 3, net::channel::RELIABLE, bytes.data ( ), bytes.count ( ) ), "and so is a send on a link that does not exist" );

}

void tests::transport_connects_over_udp_loopback ( check& report ) {

	net::endpoint server;
	net::endpoint client;
	net::link_settings settings;
	stock::text why;

	if ( !report.expect ( net::endpoint_open_socket ( server, settings, os::address_loopback ( os::address_family::V4, 0 ), why ), why.get ( ) ) )
		return;

	if ( !report.expect ( net::endpoint_open_socket ( client, settings, os::address_loopback ( os::address_family::V4, 0 ), why ), why.get ( ) ) )
		return;

	net::endpoint_serve ( server );
	net::endpoint_connect ( client, net::endpoint_address ( server ), os::clock_now ( ), why );

	stock::list < uint8_t > bytes;
	net::delivered got;
	bool sent = false;
	bool answered = false;
	int64_t deadline = os::clock_now ( ) + 3000000000ll;

	transport_payload ( 9, 5000, bytes );

	while ( os::clock_now ( ) < deadline && !answered ) {

		os::udp_socket* sockets [ 2 ] = { &server.wire.socket, &client.wire.socket };
		bool ready [ 2 ] = { };

		os::udp_wait ( sockets, 2, 2000000ll, ready );
		net::endpoint_update ( server, os::clock_now ( ) );
		net::endpoint_update ( client, os::clock_now ( ) );

		if ( !sent && net::endpoint_connected ( client, 0 ) )
			sent = net::endpoint_send ( client, 0, net::channel::RELIABLE, bytes.data ( ), bytes.count ( ) );

		while ( net::endpoint_receive ( server, 0, got ) )
			if ( transport_payload_fine ( got.bytes ) && transport_payload_index ( got.bytes ) == 9 )
				net::endpoint_send ( server, 0, net::channel::RELIABLE, got.bytes.data ( ), 16 );

		while ( net::endpoint_receive ( client, 0, got ) )
			answered = answered || got.bytes.count ( ) == 16;

	}

	report.expect ( sent, "the client connects over real loopback sockets" );
	report.expect ( answered, stock::text ( stock::writer ( ).add ( "and a 5000-byte message goes over and an answer comes back; client sent " ).number ( client.counters.sent_packets ).add ( " got " ).number ( client.counters.received_packets ).add ( ", server sent " ).number ( server.counters.sent_packets ).add ( " got " ).number ( server.counters.received_packets ).add ( " malformed " ).number ( server.counters.malformed ).add ( " forged " ).number ( server.counters.forged ).add ( " stale " ).number ( server.counters.stale ).add ( " client stale " ).number ( client.counters.stale ).add ( " forged " ).number ( client.counters.forged ).get ( ) ).get ( ) );
	report.expect ( os::address_is_loopback ( net::endpoint_address ( server ) ), "the server never left loopback" );
	net::endpoint_close ( client, os::clock_now ( ) );
	net::endpoint_close ( server, os::clock_now ( ) );

}

void tests::transport_refuses_another_version ( check& report ) {

	transport_pair pair;
	net::link_settings settings;

	transport_pair_open ( pair, settings, nullptr );
	pair.client.settings.version = LINKS_VERSION + 1;
	transport_pair_wait ( pair, 500000000ll );
	report.expect ( !net::endpoint_connected ( pair.client, 0 ) && pair.client.links [ 0 ].ended == net::link_end::DENIED_VERSION, "a client of another version is turned away and told why" );
	report.same ( net::endpoint_count ( pair.server ), 0, "and the server holds nothing for it" );

	transport_pair other;

	transport_pair_open ( other, settings, nullptr );
	other.client.settings.protocol = 77;
	transport_pair_wait ( other, 500000000ll );
	report.expect ( !net::endpoint_connected ( other.client, 0 ) && other.server.counters.refused > 0, "a client of another game is not even answered" );

}

void tests::reliable_messages_survive_loss_reordering_and_duplicates ( check& report ) {

	transport_pair pair;
	net::link_settings settings;
	net::sim_settings rough = transport_rough ( 21 );

	settings.rate_most = 400000;

	if ( !report.expect ( transport_pair_open ( pair, settings, &rough ) && transport_pair_wait ( pair, 5000000000ll ), "the client connects through 20% loss" ) )
		return;

	stock::list < uint8_t > bytes;
	net::endpoint* both [ 2 ] = { &pair.server, &pair.client };
	int32_t count = 500;
	int32_t next_server = 0;
	int32_t next_client = 0;
	bool order = true;
	bool whole = true;
	net::delivered got;

	for ( int32_t i = 0; i < count; i++ ) {

		transport_payload ( i, 8 + ( i * 37 ) % 300, bytes );
		net::endpoint_send ( pair.client, 0, net::channel::RELIABLE, bytes.data ( ), bytes.count ( ) );
		transport_payload ( i, 8 + ( i * 53 ) % 400, bytes );
		net::endpoint_send ( pair.server, 0, net::channel::RELIABLE, bytes.data ( ), bytes.count ( ) );

	}

	for ( int32_t step = 0; step < 4000 && ( next_server < count || next_client < count ); step++ ) {

		transport_step ( both, 2, pair.now, TRANSPORT_STEP );

		while ( net::endpoint_receive ( pair.server, 0, got ) ) {

			order = order && transport_payload_index ( got.bytes ) == next_server;
			whole = whole && transport_payload_fine ( got.bytes );
			next_server++;

		}

		while ( net::endpoint_receive ( pair.client, 0, got ) ) {

			order = order && transport_payload_index ( got.bytes ) == next_client;
			whole = whole && transport_payload_fine ( got.bytes );
			next_client++;

		}

	}

	report.same ( next_server, count, "the server gets every one of 500 messages" );
	report.same ( next_client, count, "and so does the client" );
	report.expect ( order, "in the order they were sent, once each" );
	report.expect ( whole, "with every byte intact" );
	report.expect ( pair.client.links [ 0 ].counters.resent > 0 && pair.server.links [ 0 ].counters.duplicates > 0 && pair.client.sim.counts.reordered > 0, "while the network lost, repeated and reordered packets" );
	report.expect ( net::endpoint_connected ( pair.client, 0 ) && net::endpoint_connected ( pair.server, 0 ), "and the connection holds" );

}

void tests::a_link_learns_a_delay_that_suddenly_grows ( check& report ) {

	transport_pair pair;
	net::endpoint* both [ 2 ] = { &pair.server, &pair.client };
	net::sim_settings far;
	int32_t arrived = 0;

	if ( !report.expect ( transport_pair_open ( pair, net::link_settings ( ), nullptr ) && transport_pair_wait ( pair, 1000000000ll ), "a client connects over a network without delay" ) )
		return;

	for ( int32_t i = 0; i < 50; i++ ) {

		net::endpoint_send ( pair.client, 0, net::channel::RELIABLE, &i, 4 );
		transport_step ( both, 2, pair.now, TRANSPORT_STEP );

	}

	report.expect ( net::rtt_value ( pair.client.links [ 0 ].rtt ) < 30000000ll, "and measures next to none" );
	far.delay = 150000000ll;
	net::endpoint_simulate ( pair.server, far );
	net::endpoint_simulate ( pair.client, far );

	for ( int32_t i = 50; i < 150; i++ ) {

		net::endpoint_send ( pair.client, 0, net::channel::RELIABLE, &i, 4 );
		transport_step ( both, 2, pair.now, 20000000ll );

	}

	for ( int32_t i = 0; i < 50; i++ )
		transport_step ( both, 2, pair.now, 20000000ll );

	for ( net::delivered got; net::endpoint_receive ( pair.server, 0, got ); arrived++ )
		report.expect ( got.bytes.count ( ) == 4 && stock::bytes_equal ( got.bytes.data ( ), &arrived, 4 ), "each message arrives once and in order" );

	report.same ( arrived, 150, "all of them, those sent before and after the delay grew to 150 ms each way" );
	report.same ( net::reliable_waiting ( pair.client.links [ 0 ].reliable_out ), 0, "and the sender knows that they did" );
	report.expect ( net::rtt_value ( pair.client.links [ 0 ].rtt ) > 290000000ll, "it has learned the new round trip" );
	report.expect ( pair.client.links [ 0 ].counters.lost == 0, "and counts nothing as lost, for nothing was" );

}

void tests::fragments_carry_a_256_kb_message ( check& report ) {

	transport_pair pair;
	net::link_settings settings;
	net::sim_settings rough = transport_rough ( 33 );

	settings.rate_most = 1000000;
	settings.rate_start = 400000;

	if ( !report.expect ( transport_pair_open ( pair, settings, &rough ) && transport_pair_wait ( pair, 5000000000ll ), "the client connects" ) )
		return;

	stock::list < uint8_t > big;
	stock::list < uint8_t > small;
	net::endpoint* both [ 2 ] = { &pair.server, &pair.client };
	net::delivered got;
	int32_t arrived = 0;
	bool whole = false;
	bool after = false;

	transport_payload ( 7, 262144, big );
	transport_payload ( 8, 40, small );
	report.expect ( net::endpoint_send ( pair.client, 0, net::channel::RELIABLE, big.data ( ), big.count ( ) ), "a 256 KB message is queued in 256 parts" );
	net::endpoint_send ( pair.client, 0, net::channel::RELIABLE, small.data ( ), small.count ( ) );

	for ( int32_t step = 0; step < 6000 && !after; step++ ) {

		transport_step ( both, 2, pair.now, TRANSPORT_STEP );

		while ( net::endpoint_receive ( pair.server, 0, got ) ) {

			arrived++;

			if ( arrived == 1 )
				whole = got.bytes.count ( ) == 262144 && transport_payload_fine ( got.bytes );

			if ( arrived == 2 )
				after = transport_payload_index ( got.bytes ) == 8;

		}

	}

	report.expect ( whole, "the server gets it whole through 20% loss" );
	report.expect ( after, "and the message sent after it comes after it" );

	stock::list < uint8_t > huge;

	huge.resize ( settings.message_most + 1 );
	report.expect ( !net::endpoint_send ( pair.client, 0, net::channel::RELIABLE, huge.data ( ), huge.count ( ) ), "a message over the limit is refused" );

	net::reliable_receiver receiver;
	stock::list < net::delivered > out;
	uint8_t part [ FRAGMENTS_PART_BYTES ] = { };

	net::reliable_start ( receiver );
	report.expect ( net::reliable_take ( receiver, 0, 0, 3, part, FRAGMENTS_PART_BYTES, 2000, out ) == net::take_result::FINE, "a first part is held" );
	report.expect ( net::reliable_take ( receiver, 1, 1, 3, part, FRAGMENTS_PART_BYTES, 2000, out ) == net::take_result::BROKEN && out.empty ( ), "parts that would pass the receiver's limit are thrown away" );
	report.expect ( net::reliable_take ( receiver, 2, 5, 3, part, 10, 2000, out ) == net::take_result::BROKEN, "a part number past the count is refused" );
	report.expect ( net::reliable_take ( receiver, 2, 0, 1, part, 10, 2000, out ) == net::take_result::FINE && out.count ( ) == 1, "and the stream carries on after it" );

}

void tests::sequenced_channel_keeps_only_the_newest ( check& report ) {

	transport_pair pair;
	net::link_settings settings;
	net::sim_settings rough = transport_rough ( 45 );

	rough.loss = 0.05f;
	rough.reorder = 0.3f;
	rough.jitter = 2000000ll;

	if ( !report.expect ( transport_pair_open ( pair, settings, &rough ) && transport_pair_wait ( pair, 5000000000ll ), "the client connects" ) )
		return;

	net::endpoint* both [ 2 ] = { &pair.server, &pair.client };
	net::delivered got;
	int32_t last = -1;
	int32_t taken = 0;
	bool rising = true;

	for ( int32_t i = 0; i < 400; i++ ) {

		stock::list < uint8_t > bytes;

		transport_payload ( i, 40, bytes );
		net::endpoint_send ( pair.client, 0, net::channel::SEQUENCED, bytes.data ( ), bytes.count ( ) );

		if ( i % 3 == 0 ) {

			transport_payload ( 100000 + i, 40, bytes );
			net::endpoint_send ( pair.client, 0, net::channel::SEQUENCED, bytes.data ( ), bytes.count ( ) );
			transport_payload ( i, 40, bytes );
			net::endpoint_send ( pair.client, 0, net::channel::SEQUENCED, bytes.data ( ), bytes.count ( ) );

		}

		transport_step ( both, 2, pair.now, TRANSPORT_STEP );

		while ( net::endpoint_receive ( pair.server, 0, got ) ) {

			int32_t index = transport_payload_index ( got.bytes );

			rising = rising && index > last && index < 100000;
			last = index;
			taken++;

		}

	}

	report.expect ( rising, "every message delivered is newer than the last, and a replaced one is never sent" );
	report.expect ( taken > 200 && taken < 400, stock::text ( stock::writer ( ).add ( "most arrive, the late and lost ones do not: " ).number ( taken ).get ( ) ).get ( ) );

}

void tests::links_time_out_when_the_other_side_goes_quiet ( check& report ) {

	transport_pair pair;
	net::link_settings settings;

	settings.timeout = 1000000000ll;

	if ( !report.expect ( transport_pair_open ( pair, settings, nullptr ) && transport_pair_wait ( pair, 1000000000ll ), "the client connects" ) )
		return;

	net::endpoint* both [ 2 ] = { &pair.server, &pair.client };
	net::endpoint* client_only [ 1 ] = { &pair.client };

	for ( int32_t i = 0; i < 200; i++ )
		transport_step ( both, 2, pair.now, TRANSPORT_STEP );

	report.expect ( net::endpoint_connected ( pair.client, 0 ) && net::endpoint_count ( pair.server ) == 1, "keep-alives hold an idle connection open past the time-out" );

	for ( int32_t i = 0; i < 180; i++ )
		transport_step ( client_only, 1, pair.now, TRANSPORT_STEP );

	report.expect ( net::endpoint_connected ( pair.client, 0 ), "a client still waits at 0.9 s of silence" );

	for ( int32_t i = 0; i < 40; i++ )
		transport_step ( client_only, 1, pair.now, TRANSPORT_STEP );

	report.expect ( !net::endpoint_connected ( pair.client, 0 ) && pair.client.links [ 0 ].ended == net::link_end::TIMED_OUT, "and gives up after a second" );
	report.expect ( !pair.client.events.empty ( ) && pair.client.events.back ( ).kind == net::link_event_kind::ENDED && pair.client.events.back ( ).why == net::link_end::TIMED_OUT, "telling the game why" );

	net::endpoint* server_only [ 1 ] = { &pair.server };

	for ( int32_t i = 0; i < 220; i++ )
		transport_step ( server_only, 1, pair.now, TRANSPORT_STEP );

	report.same ( net::endpoint_count ( pair.server ), 0, "the server lets the silent client go too" );

	transport_pair lonely;

	transport_pair_open ( lonely, settings, nullptr );
	lonely.client.settings.connect_most = 500000000ll;

	net::endpoint* nobody [ 1 ] = { &lonely.client };

	for ( int32_t i = 0; i < 120; i++ )
		transport_step ( nobody, 1, lonely.now, TRANSPORT_STEP );

	report.expect ( lonely.client.links [ 0 ].ended == net::link_end::TIMED_OUT, "a client whose server never answers stops asking" );

}

void tests::a_computer_that_stands_still_keeps_its_game ( check& report ) {

	transport_pair pair;
	net::link_settings settings;

	settings.timeout = 1000000000ll;

	if ( !report.expect ( transport_pair_open ( pair, settings, nullptr ), "a game is hosted" ) )
		return;

	net::endpoint* both [ 2 ] = { &pair.server, &pair.client };
	net::endpoint* client_only [ 1 ] = { &pair.client };

	for ( int32_t i = 0; i < 40; i++ )
		transport_step ( both, 2, pair.now, 2000000000ll );

	report.expect ( net::endpoint_connected ( pair.client, 0 ), "its own player gets in though each picture takes two seconds" );

	for ( int32_t i = 0; i < 100; i++ )
		transport_step ( both, 2, pair.now, TRANSPORT_STEP );

	for ( int32_t i = 0; i < 20; i++ )
		transport_step ( client_only, 1, pair.now, TRANSPORT_STEP );

	transport_step ( client_only, 1, pair.now, 60000000000ll );
	report.expect ( net::endpoint_connected ( pair.client, 0 ), "a minute in which nobody read the connection does not end it" );

	for ( int32_t i = 0; i < 160; i++ )
		transport_step ( client_only, 1, pair.now, TRANSPORT_STEP );

	report.expect ( net::endpoint_connected ( pair.client, 0 ), "after 0.1 s before it, 0.1 s for it and 0.8 s since" );

	for ( int32_t i = 0; i < 40; i++ )
		transport_step ( client_only, 1, pair.now, TRANSPORT_STEP );

	report.expect ( pair.client.links [ 0 ].ended == net::link_end::TIMED_OUT, "but silence it listened to still does, at one second" );

}

void tests::disconnect_reaches_the_other_side ( check& report ) {

	transport_pair pair;
	net::link_settings settings;
	net::sim_settings rough;

	rough.delay = 20000000ll;
	rough.loss = 0.3f;
	rough.seed = 5;

	if ( !report.expect ( transport_pair_open ( pair, settings, &rough ) && transport_pair_wait ( pair, 5000000000ll ), "the client connects" ) )
		return;

	net::endpoint* both [ 2 ] = { &pair.server, &pair.client };

	pair.server.events.clear ( );
	net::endpoint_disconnect ( pair.client, 0, pair.now );
	report.expect ( !net::endpoint_connected ( pair.client, 0 ) && pair.client.links [ 0 ].ended == net::link_end::CLOSED, "the client closes its end" );

	for ( int32_t i = 0; i < 20; i++ )
		transport_step ( both, 2, pair.now, TRANSPORT_STEP );

	report.same ( net::endpoint_count ( pair.server ), 0, "the server hears the goodbye at once, not after a time-out, even through 30% loss" );
	report.expect ( !pair.server.events.empty ( ) && pair.server.events.back ( ).why == net::link_end::DISCONNECTED, "and says the client left" );
	report.expect ( pair.server.links [ 0 ].state == net::link_state::FREE, "its slot is free again" );

}

void tests::garbage_and_forgeries_open_nothing ( check& report ) {

	transport_pair pair;
	net::link_settings settings;

	if ( !report.expect ( transport_pair_open ( pair, settings, nullptr ) && transport_pair_wait ( pair, 1000000000ll ), "the honest client connects" ) )
		return;

	net::endpoint* both [ 2 ] = { &pair.server, &pair.client };
	net::net_wire hostile;
	stock::random_state chance = stock::random_seeded ( 1234, 5 );
	stock::list < uint8_t > packet;
	os::net_address server_at = net::endpoint_address ( pair.server );
	os::net_address honest_at = net::endpoint_address ( pair.client );

	net::wire_open_hub ( hostile, pair.hub );

	net::hello asked;

	asked.kind = net::packet_kind::REQUEST;
	asked.protocol = settings.protocol;
	asked.version = settings.version;
	asked.salt = 99;

	for ( int32_t round = 0; round < 3000; round++ ) {

		int32_t kind = static_cast < int32_t > ( stock::random_below ( chance, 8 ) );
		int32_t size = 1 + static_cast < int32_t > ( stock::random_below ( chance, 1400 ) );

		packet.resize ( size );

		for ( int32_t i = 0; i < size; i++ )
			packet [ i ] = static_cast < uint8_t > ( stock::random_next ( chance ) );

		if ( kind == 1 ) {

			net::hello_write ( asked, packet );
			packet [ stock::random_below ( chance, static_cast < uint32_t > ( packet.count ( ) ) ) ] ^= static_cast < uint8_t > ( 1u << stock::random_below ( chance, 8 ) );

		} else if ( kind == 2 ) {

			net::hello forged = asked;

			forged.kind = net::packet_kind::RESPONSE;

			for ( int32_t i = 0; i < PACKETS_TOKEN_BYTES; i++ )
				forged.token [ i ] = static_cast < uint8_t > ( stock::random_next ( chance ) );

			net::hello_write ( forged, packet );

		} else if ( kind == 3 ) {

			net::hello stolen = asked;

			stolen.kind = net::packet_kind::RESPONSE;
			stolen.salt = 1000 + round;
			net::handshake_token ( pair.server.secret, honest_at, stolen.salt, pair.now / HANDSHAKE_WINDOW, stolen.token );
			net::hello_write ( stolen, packet );

		} else if ( kind == 4 ) {

			packet [ 0 ] = static_cast < uint8_t > ( net::packet_kind::PAYLOAD );
			net::endpoint_take ( pair.server, packet.data ( ), packet.count ( ), honest_at, pair.now );

			continue;

		} else if ( kind == 5 ) {

			packet [ 0 ] = static_cast < uint8_t > ( 1 + stock::random_below ( chance, 7 ) );

		} else if ( kind == 6 ) {

			net::hello other = asked;

			other.kind = static_cast < net::packet_kind > ( 2 + stock::random_below ( chance, 3 ) * 2 );
			other.salt = pair.client.links [ 0 ].salt;
			net::hello_write ( other, packet );
			net::endpoint_take ( pair.client, packet.data ( ), packet.count ( ), server_at, pair.now );

			continue;

		}

		net::wire_send ( hostile, server_at, packet.data ( ), packet.count ( ) );

		if ( round % 50 == 0 )
			transport_step ( both, 2, pair.now, 1000000ll );

	}

	net::endpoint* all [ 2 ] = { &pair.server, &pair.client };

	for ( int32_t i = 0; i < 20; i++ )
		transport_step ( all, 2, pair.now, TRANSPORT_STEP );

	int32_t held = 0;

	for ( const net::link& one : pair.server.links )
		held += one.state != net::link_state::FREE ? 1 : 0;

	report.same ( held, 1, "3000 garbage and forged packets open no connection" );
	report.expect ( pair.server.counters.malformed > 0 && pair.server.counters.forged > 0 && pair.server.counters.refused > 0, stock::text ( stock::writer ( ).add ( "they are counted: " ).number ( pair.server.counters.malformed ).add ( " malformed, " ).number ( pair.server.counters.forged ).add ( " failed their check, " ).number ( pair.server.counters.refused ).add ( " refused tokens" ).get ( ) ).get ( ) );

	stock::list < uint8_t > bytes;
	net::delivered got;
	bool heard = false;

	transport_payload ( 77, 600, bytes );
	net::endpoint_send ( pair.client, 0, net::channel::RELIABLE, bytes.data ( ), bytes.count ( ) );

	for ( int32_t i = 0; i < 20 && !heard; i++ ) {

		transport_step ( all, 2, pair.now, TRANSPORT_STEP );

		while ( net::endpoint_receive ( pair.server, 0, got ) )
			heard = heard || ( transport_payload_index ( got.bytes ) == 77 && transport_payload_fine ( got.bytes ) );

	}

	report.expect ( heard && net::endpoint_connected ( pair.client, 0 ), "and the honest client is still heard afterwards" );
	net::wire_close ( hostile );

}

void tests::clients_refuse_a_server_without_the_expected_key ( check& report ) {

	transport_pair pair;
	net::link_settings settings;
	stock::text why;
	uint8_t expected [ PACKETS_KEY_BYTES ] = { };

	stock::bytes_fill ( settings.identity, 0x42, PACKETS_KEY_BYTES );
	stock::curve25519_public ( settings.identity, expected );

	if ( !report.expect ( net::endpoint_open_hub ( pair.server, settings, pair.hub, why ), "a server opens with a lasting identity" ) )
		return;

	net::endpoint_serve ( pair.server );
	report.expect ( stock::bytes_equal ( pair.server.open_key, expected, PACKETS_KEY_BYTES ), "and shows the public key that belongs to it" );
	settings = net::link_settings ( );
	stock::bytes_copy ( settings.server_key, expected, PACKETS_KEY_BYTES );
	net::endpoint_open_hub ( pair.client, settings, pair.hub, why );
	net::endpoint_connect ( pair.client, net::endpoint_address ( pair.server ), pair.now, why );
	report.expect ( transport_pair_wait ( pair, 1000000000ll ), "a client that expects that key connects" );

	transport_pair other;

	net::endpoint_open_hub ( other.server, net::link_settings ( ), other.hub, why );
	net::endpoint_serve ( other.server );
	net::endpoint_open_hub ( other.client, settings, other.hub, why );
	net::endpoint_connect ( other.client, net::endpoint_address ( other.server ), other.now, why );
	report.expect ( !transport_pair_wait ( other, 1000000000ll ) && other.client.links [ 0 ].ended == net::link_end::WRONG_SERVER && net::endpoint_count ( other.server ) == 0, "and refuses a server that has another" );

	transport_pair forged;

	net::endpoint_open_hub ( forged.server, net::link_settings ( ), forged.hub, why );
	net::endpoint_serve ( forged.server );
	stock::bytes_copy ( forged.server.open_key, expected, PACKETS_KEY_BYTES );
	net::endpoint_open_hub ( forged.client, settings, forged.hub, why );
	net::endpoint_connect ( forged.client, net::endpoint_address ( forged.server ), forged.now, why );
	report.expect ( !transport_pair_wait ( forged, 1000000000ll ) && forged.client.counters.forged > 0, "a server that shows the right key without its secret cannot prove it" );

	net::hello answer;
	stock::list < uint8_t > packet;

	answer.kind = net::packet_kind::ACCEPT;
	answer.protocol = settings.protocol;
	answer.version = settings.version;
	settings = net::link_settings ( );

	transport_pair weak;

	net::endpoint_open_hub ( weak.server, settings, weak.hub, why );
	net::endpoint_open_hub ( weak.client, settings, weak.hub, why );
	net::endpoint_connect ( weak.client, net::endpoint_address ( weak.server ), weak.now, why );
	weak.client.links [ 0 ].state = net::link_state::RESPONDING;
	answer.salt = weak.client.links [ 0 ].salt;
	net::handshake_proof ( weak.client.links [ 0 ].keys.receiving, answer.slot, answer.tag );
	net::hello_write ( answer, packet );
	net::endpoint_take ( weak.client, packet.data ( ), packet.count ( ), net::endpoint_address ( weak.server ), weak.now );
	report.expect ( !net::endpoint_connected ( weak.client, 0 ) && weak.client.counters.forged == 1, "and a key that would give every client the same secret is refused" );

}

void tests::packets_hide_and_prove_what_they_carry ( check& report ) {

	transport_pair pair;

	if ( !report.expect ( transport_pair_open ( pair, net::link_settings ( ), nullptr ) && transport_pair_wait ( pair, 1000000000ll ), "the client connects" ) )
		return;

	const char* said = "the bomb is at the second site";
	int32_t length = static_cast < int32_t > ( stock::length ( said ) );
	net::link& from = pair.client.links [ 0 ];
	net::link& to = pair.server.links [ 0 ];
	stock::list < uint8_t > packet;
	net::delivered got;

	while ( net::link_receive ( to, got ) );

	net::link_send ( from, net::channel::UNRELIABLE, reinterpret_cast < const uint8_t* > ( said ), length, pair.client.settings );
	net::link_build ( from, pair.now, true, packet );

	bool shown = false;

	for ( int32_t i = 0; i + 8 <= packet.count ( ); i++ )
		shown = shown || stock::bytes_equal ( packet.data ( ) + i, said, 8 );

	report.expect ( !shown, "the words are nowhere in the packet" );

	int32_t opened = 0;

	for ( int32_t bit = 0; bit < packet.count ( ) * 8; bit++ ) {

		stock::list < uint8_t > changed = packet;

		changed [ bit / 8 ] ^= static_cast < uint8_t > ( 1 << ( bit % 8 ) );
		opened += net::link_read ( to, changed.data ( ), changed.count ( ), pair.now, pair.server.settings ) ? 1 : 0;

	}

	report.same ( opened, 0, "with any one bit changed it does not open" );
	report.expect ( !net::link_read ( from, packet.data ( ), packet.count ( ), pair.now, pair.client.settings ), "nor does it open when sent back to its sender" );
	report.expect ( net::link_read ( to, packet.data ( ), packet.count ( ), pair.now, pair.server.settings ) && net::link_receive ( to, got ) && got.bytes.count ( ) == length && stock::bytes_equal ( got.bytes.data ( ), said, length ), "unchanged it arrives whole" );

	int64_t heard = to.last_received;

	net::link_read ( to, packet.data ( ), packet.count ( ), pair.now + 1000000000ll, pair.server.settings );
	report.expect ( !net::link_receive ( to, got ) && to.last_received == heard && to.counters.duplicates == 1, "sent again it gives nothing and does not keep the connection alive" );

}

void tests::packet_numbers_grow_past_the_16_bits_sent ( check& report ) {

	report.expect ( net::link_number ( 0, 0 ) == 0 && net::link_number ( 0, 7 ) == 7 && net::link_number ( 0, 40000 ) == 40000, "the first packets have the number they carry" );
	report.expect ( net::link_number ( 65535, 0 ) == 65536 && net::link_number ( 65534, 2 ) == 65538, "after 65535 comes 65536" );
	report.expect ( net::link_number ( 65537, 65535 ) == 65535 && net::link_number ( 200000, 3390 ) == 199998, "a late packet keeps its older number" );

	transport_pair pair;

	if ( !report.expect ( transport_pair_open ( pair, net::link_settings ( ), nullptr ) && transport_pair_wait ( pair, 1000000000ll ), "the client connects" ) )
		return;

	net::link& from = pair.client.links [ 0 ];
	net::link& to = pair.server.links [ 0 ];
	stock::list < uint8_t > packet;
	stock::list < uint8_t > early;
	int32_t refused = 0;

	for ( int32_t i = 0; i < 70000; i++ ) {

		net::link_build ( from, pair.now, false, packet );
		refused += net::link_read ( to, packet.data ( ), packet.count ( ), pair.now, pair.server.settings ) ? 0 : 1;

		if ( i == 1000 )
			early = packet;

	}

	report.expect ( refused == 0 && to.newest_number >= 70000, "70000 packets in a row all open" );
	report.expect ( !net::link_read ( to, early.data ( ), early.count ( ), pair.now, pair.server.settings ), "and one recorded 69000 packets ago, whose 16 bits have come round again, does not" );

}

void tests::nothing_opens_without_system_randomness ( check& report ) {

	transport_pair pair;
	net::link_settings settings;
	stock::text why;

	settings.entropy = transport_no_entropy;
	report.expect ( !net::endpoint_open_hub ( pair.server, settings, pair.hub, why ) && why == ENDPOINT_NO_RANDOM, "an endpoint on the in-process network does not open, and says why" );
	why = stock::text ( );
	report.expect ( !net::endpoint_open_socket ( pair.server, settings, os::address_loopback ( os::address_family::V4, 0 ), why ) && why == ENDPOINT_NO_RANDOM, "neither does one on a socket" );
	report.expect ( !net::wire_is_open ( pair.server.wire ) && pair.hub.boxes.empty ( ), "and nothing is left listening" );

	settings.entropy = os::entropy_fill;

	if ( !report.expect ( net::endpoint_open_hub ( pair.server, settings, pair.hub, why ) && net::endpoint_open_hub ( pair.client, settings, pair.hub, why ), "both open once the system answers" ) )
		return;

	net::endpoint_serve ( pair.server );
	pair.client.settings.entropy = transport_no_entropy;
	report.expect ( !net::endpoint_connect ( pair.client, net::endpoint_address ( pair.server ), pair.now, why ) && why == ENDPOINT_NO_RANDOM, "a client with no salt does not connect" );

	pair.client.settings.entropy = os::entropy_fill;
	pair.server.settings.entropy = transport_no_entropy;
	net::endpoint_connect ( pair.client, net::endpoint_address ( pair.server ), pair.now, why );
	report.expect ( !transport_pair_wait ( pair, 1000000000ll ) && net::endpoint_count ( pair.server ) == 0 && pair.server.counters.refused > 0, "a server with no key to give refuses the client and counts it" );

	pair.server.settings.entropy = os::entropy_fill;
	report.expect ( transport_pair_wait ( pair, 1000000000ll ), "and takes it at the next try once it has one" );

}

void tests::secrets_come_straight_from_the_system ( check& report ) {

	transport_pair pair;
	net::link_settings settings;
	stock::text why;
	uint8_t drawn [ HANDSHAKE_SECRET_BYTES ] = { };

	settings.entropy = transport_known_entropy;
	transport_known_entropy ( drawn, HANDSHAKE_SECRET_BYTES );

	if ( !report.expect ( net::endpoint_open_hub ( pair.server, settings, pair.hub, why ) && net::endpoint_open_hub ( pair.client, settings, pair.hub, why ), "both open" ) )
		return;

	net::endpoint_serve ( pair.server );
	net::endpoint_connect ( pair.client, net::endpoint_address ( pair.server ), pair.now, why );

	if ( !report.expect ( transport_pair_wait ( pair, 1000000000ll ), "and connect" ) )
		return;

	uint8_t open_key [ PACKETS_KEY_BYTES ] = { };

	stock::curve25519_public ( drawn, open_key );
	report.expect ( stock::bytes_equal ( pair.server.secret, drawn, HANDSHAKE_SECRET_BYTES ) && stock::bytes_equal ( pair.server.identity, drawn, PACKETS_KEY_BYTES ), "the server's secret and its identity are the bytes the system gave" );
	report.expect ( stock::bytes_equal ( pair.client.links [ 0 ].script.client, open_key, PACKETS_KEY_BYTES ) && stock::bytes_equal ( pair.client.links [ 0 ].script.fresh, open_key, PACKETS_KEY_BYTES ), "and so are the one-time secrets behind both sides' keys" );
	report.expect ( pair.client.links [ 0 ].salt == 0xA5A5A5A5A5A5A5A5ull, "and the client's salt" );

	net::endpoint seeded [ 2 ];

	settings.seed = 5;

	for ( net::endpoint& one : seeded )
		net::endpoint_open_hub ( one, settings, pair.hub, why );

	report.expect ( stock::bytes_equal ( seeded [ 0 ].secret, seeded [ 1 ].secret, HANDSHAKE_SECRET_BYTES ) && !stock::bytes_equal ( seeded [ 0 ].secret, drawn, HANDSHAKE_SECRET_BYTES ), "a test that names a seed gets the same secret every time" );

}

void tests::many_connections_at_once ( check& report ) {

	net::wire_hub hub;
	net::endpoint server;
	net::endpoint* clients = static_cast < net::endpoint* > ( stock::allocate ( sizeof ( net::endpoint ) * 65, stock::memory_tag::TESTS ) );
	net::link_settings settings;
	int64_t now = 1000000000ll;

	stock::text why;

	settings.seed = 100;
	net::endpoint_open_hub ( server, settings, hub, why );
	net::endpoint_serve ( server );

	for ( int32_t i = 0; i < 65; i++ ) {

		net::link_settings own = settings;

		stock::construct < net::endpoint > ( clients + i );
		own.seed = 200 + i;
		net::endpoint_open_hub ( clients [ i ], own, hub, why );

	}

	for ( int32_t i = 0; i < 64; i++ )
		net::endpoint_connect ( clients [ i ], net::endpoint_address ( server ), now, why );

	for ( int32_t step = 0; step < 40; step++ ) {

		now += TRANSPORT_STEP;
		net::endpoint_update ( server, now );

		for ( int32_t i = 0; i < 64; i++ )
			net::endpoint_update ( clients [ i ], now );

	}

	int32_t joined = 0;

	for ( int32_t i = 0; i < 64; i++ )
		joined += net::endpoint_connected ( clients [ i ], 0 ) ? 1 : 0;

	report.same ( joined, 64, "64 clients connect at once" );
	report.same ( net::endpoint_count ( server ), 64, "and the server holds all 64" );

	net::endpoint_connect ( clients [ 64 ], net::endpoint_address ( server ), now, why );

	for ( int32_t step = 0; step < 20; step++ ) {

		now += TRANSPORT_STEP;
		net::endpoint_update ( server, now );
		net::endpoint_update ( clients [ 64 ], now );

	}

	report.expect ( !net::endpoint_connected ( clients [ 64 ], 0 ) && clients [ 64 ].links [ 0 ].ended == net::link_end::DENIED_FULL, "a 65th is told the server is full" );

	for ( int32_t i = 0; i < 64; i++ ) {

		stock::list < uint8_t > bytes;

		transport_payload ( 1000 + i, 30 + i * 10, bytes );
		net::endpoint_send ( clients [ i ], 0, net::channel::RELIABLE, bytes.data ( ), bytes.count ( ) );

	}

	for ( int32_t step = 0; step < 10; step++ ) {

		now += TRANSPORT_STEP;
		net::endpoint_update ( server, now );

		for ( int32_t i = 0; i < 64; i++ )
			net::endpoint_update ( clients [ i ], now );

	}

	int32_t matched = 0;

	for ( int32_t slot = 0; slot < 64; slot++ ) {

		net::delivered got;
		const net::link* one = net::endpoint_link ( server, slot );
		int32_t owner = -1;

		for ( int32_t i = 0; i < 64; i++ )
			if ( one && os::address_same ( one->peer, net::endpoint_address ( clients [ i ] ) ) )
				owner = i;

		while ( net::endpoint_receive ( server, slot, got ) )
			matched += transport_payload_fine ( got.bytes ) && transport_payload_index ( got.bytes ) == 1000 + owner ? 1 : 0;

	}

	report.same ( matched, 64, "each client's message arrives on its own link" );

	for ( int32_t i = 0; i < 65; i++ )
		stock::destruct ( clients + i );

	stock::release ( clients );

}

void tests::simulator_follows_its_seed ( check& report ) {

	uint64_t hashes [ 3 ] = { };
	net::sim_counts counts [ 3 ];

	for ( int32_t run = 0; run < 3; run++ ) {

		net::wire_hub hub;
		net::net_wire from;
		net::net_wire to;
		net::simulator sim;
		net::sim_settings settings;
		uint8_t room [ 64 ] = { };
		uint64_t hash = 0;

		settings.delay = 50000000ll;
		settings.jitter = 20000000ll;
		settings.loss = 0.1f;
		settings.duplicate = 0.05f;
		settings.reorder = 0.05f;
		settings.rate = 40000;
		settings.seed = run == 2 ? 8 : 7;
		net::wire_open_hub ( from, hub );
		net::wire_open_hub ( to, hub );
		net::sim_start ( sim, settings );

		for ( int64_t now = 0; now < 4000000000ll; now += 1000000ll ) {

			if ( now % 4000000ll == 0 && now < 3000000000ll ) {

				uint32_t index = static_cast < uint32_t > ( now / 4000000ll );

				net::sim_send ( sim, now, to.address, reinterpret_cast < const uint8_t* > ( &index ), 4 );

			}

			net::sim_flush ( sim, now, from );

			int32_t got = 0;
			os::net_address source;

			while ( net::wire_receive ( to, room, 64, got, source ) ) {

				uint64_t facts [ 2 ] = { static_cast < uint64_t > ( now ), 0 };

				stock::bytes_copy ( &facts [ 1 ], room, 4 );
				hash = stock::hash_bytes ( facts, 16, hash );

			}

		}

		hashes [ run ] = hash;
		counts [ run ] = sim.counts;

	}

	report.expect ( hashes [ 0 ] == hashes [ 1 ], "the same seed gives the same deliveries at the same times" );
	report.expect ( hashes [ 0 ] != hashes [ 2 ], "another seed gives other ones" );
	report.expect ( hashes [ 0 ] == 0xD9C2765666712B50ull, stock::text ( stock::writer ( ).add ( "and the deliveries are the same on every system and build: " ).hex ( hashes [ 0 ], 16 ).get ( ) ).get ( ) );
	report.expect ( counts [ 0 ].sent == 750 && counts [ 0 ].lost > 50 && counts [ 0 ].lost < 100 && counts [ 0 ].duplicated > 20 && counts [ 0 ].reordered > 20, stock::text ( stock::writer ( ).add ( "about a tenth is lost and a twentieth repeated and reordered: " ).number ( counts [ 0 ].lost ).letter ( ' ' ).number ( counts [ 0 ].duplicated ).letter ( ' ' ).number ( counts [ 0 ].reordered ).get ( ) ).get ( ) );
	report.same ( counts [ 0 ].delivered, counts [ 0 ].sent - counts [ 0 ].lost - counts [ 0 ].capped + counts [ 0 ].duplicated, "everything else is delivered" );

}

void tests::congestion_backs_off_and_grows_again ( check& report ) {

	transport_pair pair;
	net::link_settings settings;
	net::sim_settings capped;

	settings.rate_start = 100000;
	settings.rate_most = 400000;
	settings.rate_least = 8000;
	capped.delay = 20000000ll;
	capped.rate = 50000;
	capped.queue_most = 100000000ll;
	capped.seed = 3;

	if ( !report.expect ( transport_pair_open ( pair, settings, &capped ) && transport_pair_wait ( pair, 5000000000ll ), "the client connects through a 50 KB/s link" ) )
		return;

	net::endpoint* both [ 2 ] = { &pair.server, &pair.client };
	stock::list < uint8_t > bytes;
	net::delivered got;

	transport_payload ( 1, 1000, bytes );

	int64_t summed = 0;
	int64_t carried = 0;

	for ( int32_t step = 0; step < 2000; step++ ) {

		for ( int32_t i = 0; i < 4; i++ )
			net::endpoint_send ( pair.client, 0, net::channel::UNRELIABLE, bytes.data ( ), bytes.count ( ) );

		transport_step ( both, 2, pair.now, TRANSPORT_STEP );

		if ( step >= 1000 )
			summed += pair.client.links [ 0 ].pace.rate;

		while ( net::endpoint_receive ( pair.server, 0, got ) )
			carried += step >= 1000 ? got.bytes.count ( ) : 0;

	}

	const net::link& sender = pair.client.links [ 0 ];
	int32_t settled = static_cast < int32_t > ( summed / 1000 );

	report.expect ( sender.pace.cuts > 0, "losses at the cap make the sender back off" );
	report.expect ( settled < 100000, stock::text ( stock::writer ( ).add ( "to near the link's 50 KB/s instead of the 400 KB/s it may use, on average " ).number ( settled ).add ( " bytes a second" ).get ( ) ).get ( ) );
	report.expect ( carried > 150000, stock::text ( stock::writer ( ).add ( "while the link stays busy: " ).number ( carried ).add ( " bytes in the last five seconds" ).get ( ) ).get ( ) );
	report.expect ( net::endpoint_connected ( pair.client, 0 ), "and the connection survives the squeeze" );

	pair.client.sim.settings.rate = 0;
	pair.server.sim.settings.rate = 0;

	for ( int32_t step = 0; step < 1000; step++ ) {

		for ( int32_t i = 0; i < 4; i++ )
			net::endpoint_send ( pair.client, 0, net::channel::UNRELIABLE, bytes.data ( ), bytes.count ( ) );

		transport_step ( both, 2, pair.now, TRANSPORT_STEP );

		while ( net::endpoint_receive ( pair.server, 0, got ) ) {

		}

	}

	report.expect ( pair.client.links [ 0 ].pace.rate > settled * 2 && pair.client.links [ 0 ].pace.grows > 0, stock::text ( stock::writer ( ).add ( "once the link is clear the rate grows again: " ).number ( pair.client.links [ 0 ].pace.rate ).get ( ) ).get ( ) );

}

void tests::transport_tests ( suite& into ) {

	into.add ( "packing_reads_back_what_it_wrote", packing_reads_back_what_it_wrote );
	into.add ( "packing_refuses_to_read_past_the_end", packing_refuses_to_read_past_the_end );
	into.add ( "hmac_sha256_matches_rfc_4231", hmac_sha256_matches_rfc_4231 );
	into.add ( "acks_cover_the_last_33_packets", acks_cover_the_last_33_packets );
	into.add ( "transport_connects_and_trades_messages", transport_connects_and_trades_messages );
	into.add ( "transport_connects_over_udp_loopback", transport_connects_over_udp_loopback );
	into.add ( "transport_refuses_another_version", transport_refuses_another_version );
	into.add ( "reliable_messages_survive_loss_reordering_and_duplicates", reliable_messages_survive_loss_reordering_and_duplicates );
	into.add ( "a_link_learns_a_delay_that_suddenly_grows", a_link_learns_a_delay_that_suddenly_grows );
	into.add ( "fragments_carry_a_256_kb_message", fragments_carry_a_256_kb_message );
	into.add ( "sequenced_channel_keeps_only_the_newest", sequenced_channel_keeps_only_the_newest );
	into.add ( "links_time_out_when_the_other_side_goes_quiet", links_time_out_when_the_other_side_goes_quiet );
	into.add ( "a_computer_that_stands_still_keeps_its_game", a_computer_that_stands_still_keeps_its_game );
	into.add ( "disconnect_reaches_the_other_side", disconnect_reaches_the_other_side );
	into.add ( "garbage_and_forgeries_open_nothing", garbage_and_forgeries_open_nothing );
	into.add ( "clients_refuse_a_server_without_the_expected_key", clients_refuse_a_server_without_the_expected_key );
	into.add ( "packets_hide_and_prove_what_they_carry", packets_hide_and_prove_what_they_carry );
	into.add ( "packet_numbers_grow_past_the_16_bits_sent", packet_numbers_grow_past_the_16_bits_sent );
	into.add ( "nothing_opens_without_system_randomness", nothing_opens_without_system_randomness );
	into.add ( "secrets_come_straight_from_the_system", secrets_come_straight_from_the_system );
	into.add ( "many_connections_at_once", many_connections_at_once );
	into.add ( "simulator_follows_its_seed", simulator_follows_its_seed );
	into.add ( "congestion_backs_off_and_grows_again", congestion_backs_off_and_grows_again );

}