#pragma once

#include "tests/suite/suite.h"
#include "net/transport/endpoint/endpoint.h"

#define TRANSPORT_STEP 5000000ll

namespace tests {

	struct transport_pair {

		net::wire_hub hub;
		net::endpoint server;
		net::endpoint client;
		int64_t now = 1000000000ll;

	};

	void transport_step ( net::endpoint* const* all, int32_t count, int64_t& now, int64_t step );

	bool transport_pair_open ( transport_pair& pair, const net::link_settings& settings, const net::sim_settings* conditions );

	bool transport_no_entropy ( void* into, int64_t size );

	bool transport_known_entropy ( void* into, int64_t size );

	bool transport_pair_wait ( transport_pair& pair, int64_t most );

	void transport_payload ( int32_t index, int32_t size, stock::list < uint8_t >& out );

	int32_t transport_payload_index ( const stock::list < uint8_t >& bytes );

	bool transport_payload_fine ( const stock::list < uint8_t >& bytes );

	net::sim_settings transport_rough ( uint64_t seed );

	void packing_reads_back_what_it_wrote ( check& report );

	void packing_refuses_to_read_past_the_end ( check& report );

	void hmac_sha256_matches_rfc_4231 ( check& report );

	void acks_cover_the_last_33_packets ( check& report );

	void transport_connects_and_trades_messages ( check& report );

	void transport_connects_over_udp_loopback ( check& report );

	void transport_refuses_another_version ( check& report );

	void reliable_messages_survive_loss_reordering_and_duplicates ( check& report );

	void a_link_learns_a_delay_that_suddenly_grows ( check& report );

	void fragments_carry_a_256_kb_message ( check& report );

	void sequenced_channel_keeps_only_the_newest ( check& report );

	void links_time_out_when_the_other_side_goes_quiet ( check& report );

	void a_computer_that_stands_still_keeps_its_game ( check& report );

	void disconnect_reaches_the_other_side ( check& report );

	void garbage_and_forgeries_open_nothing ( check& report );

	void clients_refuse_a_server_without_the_expected_key ( check& report );

	void packets_hide_and_prove_what_they_carry ( check& report );

	void packet_numbers_grow_past_the_16_bits_sent ( check& report );

	void nothing_opens_without_system_randomness ( check& report );

	void secrets_come_straight_from_the_system ( check& report );

	void many_connections_at_once ( check& report );

	void simulator_follows_its_seed ( check& report );

	void congestion_backs_off_and_grows_again ( check& report );

	void transport_tests ( suite& into );

}